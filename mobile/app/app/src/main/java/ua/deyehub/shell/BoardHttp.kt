package ua.deyehub.shell

import org.json.JSONObject
import java.io.ByteArrayOutputStream
import java.io.InputStream
import java.net.HttpURLConnection
import java.net.InetSocketAddress
import java.net.URL
import java.net.Socket

/**
 * HTTP GET to the ESP32 deye-hub board (/api/live, /status).
 *
 * The address is entered explicitly by the owner (LAN IP or forwarded public
 * IP:port), so plain HTTP is allowed for it. HTTPS uses HttpURLConnection with
 * platform certificate validation. When login is set, HTTP Basic Auth header
 * is sent with every request.
 */
object BoardHttp {

    private const val UA = "DeyeHub/0.14"

    fun get(url: String, timeoutMs: Int = 8000, user: String = "", pass: String = ""): String {
        return try {
            if (url.startsWith("https://", ignoreCase = true)) {
                httpsGet(url, timeoutMs, user, pass)
            } else {
                rawGet(url, timeoutMs, user, pass)
            }
        } catch (e: Exception) {
            error(NetError.of(e), NetError.describe(e))
        }
    }

    internal fun authHeader(user: String, pass: String): String {
        if (user.isEmpty()) return ""
        return "Basic " + base64("$user:$pass".toByteArray(Charsets.ISO_8859_1))
    }

    /** RFC 4648 Base64 without platform dependency (minSdk 24 + JVM unit tests). */
    internal fun base64(input: ByteArray): String {
        val table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
        val out = StringBuilder((input.size + 2) / 3 * 4)
        var i = 0
        while (i < input.size) {
            val b0 = input[i].toInt() and 255
            val b1 = if (i + 1 < input.size) input[i + 1].toInt() and 255 else 0
            val b2 = if (i + 2 < input.size) input[i + 2].toInt() and 255 else 0
            out.append(table[(b0 shr 2) and 63])
            out.append(table[((b0 shl 4) or (b1 shr 4)) and 63])
            out.append(if (i + 1 < input.size) table[((b1 shl 2) or (b2 shr 6)) and 63] else '=')
            out.append(if (i + 2 < input.size) table[b2 and 63] else '=')
            i += 3
        }
        return out.toString()
    }

    private fun httpsGet(url: String, timeoutMs: Int, user: String, pass: String): String {
        val conn = (URL(url).openConnection() as HttpURLConnection).apply {
            connectTimeout = minOf(timeoutMs, 4000)
            readTimeout = timeoutMs
            requestMethod = "GET"
            setRequestProperty("Accept", "application/json")
            setRequestProperty("User-Agent", UA)
            val auth = authHeader(user, pass)
            if (auth.isNotEmpty()) setRequestProperty("Authorization", auth)
        }
        val code = conn.responseCode
        val body = try {
            (if (code in 200..299) conn.inputStream else conn.errorStream)
                ?.bufferedReader()?.use { it.readText() } ?: ""
        } finally {
            conn.disconnect()
        }
        return if (code in 200..299) body else httpError(code, body)
    }

    private fun rawGet(url: String, timeoutMs: Int, user: String, pass: String): String {
        val u = URL(url)
        val port = if (u.port > 0) u.port else 80
        val path = u.file.ifEmpty { "/" }
        val hostLine = if (u.port > 0) "${u.host}:$port" else u.host
        var request = "GET $path HTTP/1.1\r\nHost: $hostLine\r\nAccept: application/json\r\n" +
            "User-Agent: $UA\r\nConnection: close\r\n"
        val auth = authHeader(user, pass)
        if (auth.isNotEmpty()) request += "Authorization: $auth\r\n"
        request += "\r\n"
        val socket = Socket()
        try {
            socket.connect(InetSocketAddress(u.host, port), minOf(timeoutMs, 4000))
            socket.soTimeout = timeoutMs
            socket.getOutputStream().apply {
                write(request.toByteArray(Charsets.ISO_8859_1))
                flush()
            }
            val raw = readAll(socket.getInputStream())
            return parse(raw)
        } finally {
            try { socket.close() } catch (e: Exception) { }
        }
    }

    private fun readAll(input: InputStream): ByteArray {
        val out = ByteArrayOutputStream()
        val buffer = ByteArray(4096)
        while (true) {
            val n = input.read(buffer)
            if (n < 0) break
            out.write(buffer, 0, n)
            if (out.size() > 512 * 1024) break
        }
        return out.toByteArray()
    }

    private fun parse(raw: ByteArray): String {
        val marker = indexOfHeaderEnd(raw)
        if (marker < 0) return error("http", "Некоректна відповідь плати")
        val head = String(raw, 0, marker, Charsets.ISO_8859_1)
        val lines = head.split("\r\n")
        val status = lines.firstOrNull()?.split(" ") ?: emptyList()
        val code = status.getOrNull(1)?.toIntOrNull() ?: 0
        val headers = lines.drop(1)
        var body = raw.copyOfRange(marker + 4, raw.size)
        val chunked = headers.any {
            it.startsWith("Transfer-Encoding:", ignoreCase = true) && it.contains("chunked", ignoreCase = true)
        }
        if (chunked) body = dechunk(body)
        val text = String(body, Charsets.UTF_8)
        if (code == 0) return error("http", "Некоректна відповідь плати")
        return if (code in 200..299) text else httpError(code, text)
    }

    private fun httpError(code: Int, body: String): String {
        val text = when (code) {
            401, 403 -> "HTTP $code: перевір логін і пароль плати"
            else -> "HTTP $code: " + body.take(200)
        }
        return error(NetError.ofHttp(code), text)
    }

    private fun indexOfHeaderEnd(raw: ByteArray): Int {
        for (i in 0 until raw.size - 3) {
            if (raw[i] == 13.toByte() && raw[i + 1] == 10.toByte() &&
                raw[i + 2] == 13.toByte() && raw[i + 3] == 10.toByte()
            ) return i
        }
        return -1
    }

    private fun dechunk(body: ByteArray): ByteArray {
        val out = ByteArrayOutputStream()
        var i = 0
        while (i < body.size) {
            var lineEnd = -1
            var j = i
            while (j < body.size - 1) {
                if (body[j] == 13.toByte() && body[j + 1] == 10.toByte()) { lineEnd = j; break }
                j++
            }
            if (lineEnd < 0) break
            val sizeText = String(body, i, lineEnd - i, Charsets.ISO_8859_1)
                .substringBefore(";").trim()
            val size = sizeText.toIntOrNull(16) ?: return out.toByteArray()
            i = lineEnd + 2
            if (size <= 0) break
            val end = minOf(i + size, body.size)
            out.write(body, i, end - i)
            i = end + 2
        }
        return out.toByteArray()
    }

    private fun error(kind: String, text: String): String =
        JSONObject().put("error", text).put("kind", kind).toString()
}
