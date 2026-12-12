package ua.deyehub.shell

import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL

/**
 * Exchanges the one-time code of a v2 QR code for read-only broker credentials.
 *
 * POST <server>/api/v1/pair with {"code","device_id","app_id"}.
 * The server answers {"user","password","expires_at"}. The answer is kept in
 * EncryptedSharedPreferences and never leaves the phone again.
 * The endpoint itself is only described in docs/pairing.md; it is not part of
 * this app.
 */
object PairingClient {

    const val PATH = "/api/v1/pair"

    fun pair(baseUrl: String, code: String, deviceId: String, appId: String): JSONObject {
        val base = baseUrl.trim().trimEnd('/')
        if (base.isEmpty()) return error(NetError.OTHER, "Не задано адресу сервера для спарювання")
        if (!base.startsWith("https://", ignoreCase = true)) {
            return error(NetError.TLS, "Спарювання дозволено лише через HTTPS")
        }
        if (code.isEmpty()) return error(NetError.OTHER, "У QR-коді немає одноразового коду")
        val body = JSONObject()
            .put("code", code)
            .put("device_id", deviceId)
            .put("app_id", appId)
            .toString()
        return try {
            val conn = (URL(base + PATH).openConnection() as HttpURLConnection).apply {
                requestMethod = "POST"
                connectTimeout = 5000
                readTimeout = 10000
                doOutput = true
                setRequestProperty("Content-Type", "application/json; charset=utf-8")
                setRequestProperty("Accept", "application/json")
                setRequestProperty("User-Agent", "DeyeHub/0.12")
            }
            conn.outputStream.use { it.write(body.toByteArray(Charsets.UTF_8)) }
            val httpCode = conn.responseCode
            val text = try {
                (if (httpCode in 200..299) conn.inputStream else conn.errorStream)
                    ?.bufferedReader()?.use { it.readText() } ?: ""
            } finally {
                conn.disconnect()
            }
            if (httpCode !in 200..299) {
                val reason = when (httpCode) {
                    401, 403 -> "код недійсний або прострочений"
                    404 -> "сервер не має /api/v1/pair"
                    409 -> "код уже використано"
                    else -> "сервер відповів HTTP $httpCode"
                }
                return error(NetError.ofHttp(httpCode), "Спарювання: " + reason)
            }
            val answer = try { JSONObject(text) } catch (e: Exception) {
                return error(NetError.HTTP, "Спарювання: сервер повернув не JSON")
            }
            if (answer.optString("user").isEmpty() || answer.optString("password").isEmpty()) {
                return error(NetError.HTTP, "Спарювання: у відповіді немає user і password")
            }
            answer
        } catch (e: Exception) {
            error(NetError.of(e), "Спарювання: " + NetError.describe(e))
        }
    }

    private fun error(kind: String, text: String): JSONObject =
        JSONObject().put("error", text).put("kind", kind)
}
