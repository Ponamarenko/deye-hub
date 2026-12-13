package ua.deyehub.shell

import org.json.JSONObject
import java.net.UnknownHostException
import java.security.cert.CertificateException
import java.security.cert.CertificateExpiredException
import java.security.cert.CertificateNotYetValidException
import javax.net.ssl.SSLHandshakeException

/** Short reason for a network failure, without a stack trace. */
object NetError {

    const val DNS = "dns"
    const val TCP = "tcp"
    const val TLS = "tls"
    const val AUTH = "auth"
    const val TIMEOUT = "timeout"
    const val HTTP = "http"
    const val OTHER = "other"

    fun of(t: Throwable): String {
        var cur: Throwable? = t
        var depth = 0
        while (cur != null && depth < 6) {
            val e = cur
            if (e is UnknownHostException) return DNS
            if (e is java.net.SocketTimeoutException) return TIMEOUT
            if (e is SSLHandshakeException) return TLS
            if (e is CertificateException) return TLS
            if (e is java.net.ConnectException) return TCP
            if (e is java.net.NoRouteToHostException) return TCP
            if (e is java.net.PortUnreachableException) return TCP
            cur = e.cause
            depth++
        }
        return OTHER
    }

    fun ofHttp(code: Int): String = when (code) {
        401, 403 -> AUTH
        408 -> TIMEOUT
        else -> HTTP
    }

    fun describe(t: Throwable): String = when (val kind = of(t)) {
        DNS -> "DNS: адресу не знайдено"
        TIMEOUT -> "тайм-аут: пристрій не відповів"
        TLS -> tlsReason(t)
        TCP -> "TCP: з'єднання відхилено або недоступне"
        else -> kind + ": " + (t.message ?: t.javaClass.simpleName)
    }

    /** Why TLS failed: certificate, host name or validity period. */
    fun tlsReason(t: Throwable): String {
        var cur: Throwable? = t
        var depth = 0
        while (cur != null && depth < 8) {
            val e = cur
            if (e is CertificateExpiredException) return "TLS: сертифікат прострочено"
            if (e is CertificateNotYetValidException) return "TLS: сертифікат ще не дійсний"
            val msg = e.message ?: ""
            if (msg.contains("No subject alternative", ignoreCase = true) ||
                msg.contains("hostname", ignoreCase = true)
            ) return "TLS: ім'я в сертифікаті не збігається з адресою"
            if (msg.contains("Trust anchor", ignoreCase = true) ||
                msg.contains("PKIX", ignoreCase = true) ||
                msg.contains("unable to find valid certification path", ignoreCase = true)
            ) return "TLS: сертифікат не від довіреного центру"
            cur = e.cause
            depth++
        }
        return "TLS: перевірка сертифіката не пройдена"
    }
}

/**
 * What the app shows about the link: active source, address, age of the data
 * and the last error. Kept in one place so the "Зв'язок" screen and the badge
 * read the same values.
 */
object LinkState {

    @Volatile var kind: String = "none"
        private set
    @Volatile var address: String = ""
        private set
    @Volatile var device: String = ""
        private set
    @Volatile var lastOkAt: Long = 0L
        private set
    @Volatile var lastError: String = ""
        private set
    @Volatile var lastErrorKind: String = ""
        private set
    @Volatile var lastErrorAt: Long = 0L
        private set

    private var telemetry: String? = null

    @Synchronized
    fun source(kind: String, address: String, device: String = "") {
        this.kind = kind
        this.address = address
        if (device.isNotEmpty()) this.device = device
    }

    @Synchronized
    fun ok(kind: String, address: String, device: String = "") {
        this.kind = kind
        if (address.isNotEmpty()) this.address = address
        if (device.isNotEmpty()) this.device = device
        lastOkAt = System.currentTimeMillis()
        lastError = ""
        lastErrorKind = ""
    }

    @Synchronized
    fun fail(text: String, errorKind: String = NetError.OTHER) {
        lastError = text
        lastErrorKind = errorKind
        lastErrorAt = System.currentTimeMillis()
    }

    @Synchronized
    fun remember(json: JSONObject) {
        telemetry = json.toString()
    }

    @Synchronized
    fun lastTelemetry(): JSONObject? {
        val raw = telemetry ?: return null
        return try { JSONObject(raw) } catch (e: Exception) { null }
    }

    @Synchronized
    fun ageSeconds(now: Long = System.currentTimeMillis()): Long {
        if (lastOkAt <= 0L) return -1L
        val age = (now - lastOkAt) / 1000L
        return if (age < 0L) 0L else age
    }

    @Synchronized
    fun hasData(): Boolean = telemetry != null

    @Synchronized
    fun reset() {
        kind = "none"
        address = ""
        device = ""
        lastOkAt = 0L
        lastError = ""
        lastErrorKind = ""
        lastErrorAt = 0L
        telemetry = null
    }

    @Synchronized
    fun status(version: String, versionCode: Long, pairBase: String, hasSettings: Boolean): JSONObject {
        val out = JSONObject()
        out.put("kind", kind)
        out.put("label", labelOf(kind))
        out.put("address", address)
        out.put("device", device)
        out.put("lastOkAt", lastOkAt)
        out.put("ageSeconds", ageSeconds())
        out.put("lastError", lastError)
        out.put("lastErrorKind", lastErrorKind)
        out.put("lastErrorAt", lastErrorAt)
        out.put("hasData", hasData())
        out.put("version", version)
        out.put("versionCode", versionCode)
        out.put("pairBase", pairBase)
        out.put("hasSettings", hasSettings)
        return out
    }

    @Synchronized
    fun report(version: String, versionCode: Long): String {
        val lines = ArrayList<String>()
        lines.add("Deye Hub " + version + " (" + versionCode + ")")
        lines.add("Джерело: " + labelOf(kind) + if (address.isEmpty()) "" else " · " + address)
        if (device.isNotEmpty()) lines.add("Device ID: " + device)
        lines.add("Остання відповідь: " + when {
            lastOkAt <= 0L -> "не було"
            else -> time(lastOkAt) + " (" + ago(ageSeconds()) + ")"
        })
        lines.add("Вік даних: " + if (lastOkAt <= 0L) "немає даних" else ago(ageSeconds()))
        if (lastError.isNotEmpty()) {
            lines.add("Остання помилка: " + lastError + " (" + lastErrorKind + ", " + time(lastErrorAt) + ")")
        } else {
            lines.add("Остання помилка: немає")
        }
        return lines.joinToString("\n")
    }

    fun labelOf(kind: String): String = when (kind) {
        "board" -> "локальна плата"
        "mqtt" -> "хмара MQTT"
        "direct" -> "логер напряму"
        else -> "джерело не вибране"
    }

    fun ago(seconds: Long): String = when {
        seconds < 0L -> "немає даних"
        seconds < 5L -> "щойно"
        seconds < 90L -> seconds.toString() + " с тому"
        else -> (seconds / 60L).toString() + " хв тому"
    }

    private fun time(at: Long): String {
        if (at <= 0L) return "—"
        return try {
            java.text.SimpleDateFormat("yyyy-MM-dd HH:mm:ss", java.util.Locale.US).format(java.util.Date(at))
        } catch (e: Exception) {
            "—"
        }
    }
}
