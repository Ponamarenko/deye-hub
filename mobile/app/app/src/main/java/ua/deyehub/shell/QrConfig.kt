package ua.deyehub.shell

import org.json.JSONObject

/**
 * Settings carried by the board QR code.
 *
 * v1 (old, still accepted): {"v":1,"h":"host","p":8883,"d":"device","u":"user","pw":"secret","t":"deye","tls":true}
 * v2 (no password): {"v":2,"d":"device","h":"host","p":8883,"tls":true,"t":"deye","c":"one-time code"}
 *
 * A v2 code is exchanged for read-only broker credentials by PairingClient.
 */
data class QrPayload(
    val version: Int,
    val deviceId: String,
    val host: String,
    val port: Int,
    val tls: Boolean,
    val topicPrefix: String,
    val code: String,
    val legacyUser: String,
    val legacyPassword: String
) {
    fun hasPassword(): Boolean = legacyPassword.isNotEmpty()
}

object QrConfig {

    /** Longer strings are not a QR code of this app. */
    const val MAX_LENGTH = 2048

    private val TOPIC = Regex("[A-Za-z0-9_/-]{1,64}")
    private val CODE = Regex("[A-Za-z0-9._~-]{4,512}")

    fun parse(raw: String): QrPayload {
        val text = raw.trim()
        if (text.isEmpty()) throw IllegalArgumentException("Порожній QR-код")
        if (text.length > MAX_LENGTH) throw IllegalArgumentException("QR-код задовгий")
        if (!text.startsWith("{")) throw IllegalArgumentException("QR-код не є JSON-об'єктом")
        val root = try {
            JSONObject(text)
        } catch (e: Exception) {
            throw IllegalArgumentException("QR-код не є коректним JSON")
        }
        if (!root.has("v")) throw IllegalArgumentException("У QR-коді немає версії")
        return when (val version = root.optInt("v", -1)) {
            1 -> parseV1(root)
            2 -> parseV2(root)
            else -> throw IllegalArgumentException("Непідтримувана версія QR: $version")
        }
    }

    private fun parseV1(root: JSONObject): QrPayload {
        val tls = root.optBoolean("tls", true)
        val port = if (root.has("p")) port(root.optInt("p", 0)) else if (tls) 8883 else 1883
        return QrPayload(
            version = 1,
            deviceId = device(root.optString("d", "")),
            host = host(root.optString("h", "")),
            port = port,
            tls = tls,
            topicPrefix = topic(root.optString("t", "deye")),
            code = "",
            legacyUser = root.optString("u", "").trim(),
            legacyPassword = root.optString("pw", "")
        )
    }

    private fun parseV2(root: JSONObject): QrPayload {
        val tls = root.optBoolean("tls", true)
        val port = if (root.has("p")) port(root.optInt("p", 0)) else if (tls) 8883 else 1883
        val code = root.optString("c", "").trim()
        if (!CODE.matches(code)) throw IllegalArgumentException("Некоректний одноразовий код")
        return QrPayload(
            version = 2,
            deviceId = device(root.optString("d", "")),
            host = host(root.optString("h", "")),
            port = port,
            tls = tls,
            topicPrefix = topic(root.optString("t", "deye")),
            code = code,
            legacyUser = "",
            legacyPassword = ""
        )
    }

    private fun host(value: String): String {
        val h = value.trim()
        if (h.isEmpty()) throw IllegalArgumentException("Порожня адреса в QR-коді")
        if (h.length > 255) throw IllegalArgumentException("Адреса в QR-коді задовга")
        if (h.contains("/") || h.contains("://") || h.contains(" ") || h.contains("\\")) {
            throw IllegalArgumentException("Некоректна адреса в QR-коді")
        }
        return h
    }

    private fun port(value: Int): Int {
        if (value !in 1..65535) throw IllegalArgumentException("Порт поза діапазоном 1..65535")
        return value
    }

    private fun device(value: String): String {
        val d = value.trim()
        if (d.isEmpty()) throw IllegalArgumentException("У QR-коді немає Device ID")
        if (d.length > 128) throw IllegalArgumentException("Device ID задовгий")
        return d
    }

    private fun topic(value: String): String {
        val t = value.trim().ifEmpty { "deye" }
        if (!TOPIC.matches(t)) throw IllegalArgumentException("Некоректний префікс теми")
        return t
    }
}
