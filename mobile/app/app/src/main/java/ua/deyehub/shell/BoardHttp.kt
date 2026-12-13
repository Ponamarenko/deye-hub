package ua.deyehub.shell

import org.json.JSONObject
import java.io.ByteArrayOutputStream
import java.io.InputStream
import java.net.HttpURLConnection
import java.net.InetSocketAddress
import java.net.URL
import java.net.Socket

/**
 * Small HTTP GET for the board.
 *
 * HTTPS goes through HttpURLConnection, so the platform checks the host name
 * and the certificate chain. Plain HTTP is allowed only for a private address
 * (NetworkPolicy) and is sent over a plain socket: the cleartext policy in
 * network_security_config.xml cannot describe 10/8, 172.16/12 and 192.168/16.
 */
object BoardHttp {

    private const val UA = "DeyeHub/0.12"

    fun get(url: String, timeoutMs: Int = 8000): String {
        if (!NetworkPolicy.allowed(url)) {
            return error("tls", "HTTP дозволено лише для приватних адрес; для цієї адреси потрібен HTTPS")
        }
        return try {
            if (url.startsWith("https://", ignoreCase = true)) httpsGet(url, timeoutMs) else rawGet(url, timeoutMs)
        } catch (e: Exception) {
            error(NetError.of(e), NetError.describe(e))
        }
    }

    private fun httpsGet(url: String, timeoutMs: Int): String {
        val conn = (URL(url).openConnection() as HttpURLConnection).apply {
            connectTimeout = minOf(timeoutMs, 4000)
            readTimeout = timeoutMs
            requestMethod = "GET"
            setRequestProperty("Accept", "application/json")
            setRequestProperty("User-Agent", UA)
        }
        val code = conn.responseCode
        val body = try {
            (if (code in 200..299) conn.inputStream else conn.errorStream)
                ?.bufferedReader()?.use { it.readText() } ?: ""
        } finally {
            conn.disconnect()
        }
        return if (code in 200..299) body else error(NetError.ofHttp(code), "HTTP $code: " + body.take(200))
    }

    private fun rawGet(url: String, timeoutMs: Int): String {
        val u = URL(url)
        val port = if (u.port > 0) u.port else 80
        val path = u.file.ifEmpty { "/" }
        val request = "GET $path HTTP/1.1\r\nHost: ${u.host}\r\nAccept: application/json\r\n" +
            "User-Agent: $UA\r\nConnection: close\r\n\r\n"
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
        return if (code in 200..299) text else error(NetError.ofHttp(code), "HTTP $code: " + text.take(200))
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
