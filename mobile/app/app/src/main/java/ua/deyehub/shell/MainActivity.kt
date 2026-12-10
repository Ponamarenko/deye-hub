package ua.deyehub.shell

import android.app.Activity
import android.content.Intent
import android.content.SharedPreferences
import android.net.Uri
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.ViewGroup
import android.webkit.JavascriptInterface
import android.webkit.WebResourceRequest
import android.webkit.WebResourceResponse
import android.webkit.WebView
import android.webkit.WebViewClient
import androidx.webkit.WebViewAssetLoader
import org.json.JSONArray
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL

class MainActivity : Activity() {

    private lateinit var web: WebView
    private lateinit var prefs: SharedPreferences
    private val handler = Handler(Looper.getMainLooper())
    private var polling = false
    private var appReadySent = false

    private val assetLoader: WebViewAssetLoader by lazy {
        WebViewAssetLoader.Builder()
            .addPathHandler("/assets/", WebViewAssetLoader.AssetsPathHandler(this))
            .build()
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        prefs = getSharedPreferences("shell", MODE_PRIVATE)

        web = WebView(this)
        web.settings.javaScriptEnabled = true
        web.settings.domStorageEnabled = true
        web.webViewClient = object : WebViewClient() {
            override fun shouldInterceptRequest(
                view: WebView,
                request: WebResourceRequest
            ): WebResourceResponse? = assetLoader.shouldInterceptRequest(request.url)

            override fun onPageFinished(view: WebView?, url: String?) {
                super.onPageFinished(view, url)
                startPolling()
            }
        }
        web.addJavascriptInterface(Bridge(), "Shell")
        web.loadUrl("https://appassets.androidplatform.net/assets/index.html")

        setContentView(web, ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT))
    }

    override fun onDestroy() {
        stopPolling()
        web.destroy()
        super.onDestroy()
    }

    private fun startPolling() {
        if (polling) return
        polling = true
        scheduleRefresh()
    }

    private fun stopPolling() {
        polling = false
        handler.removeCallbacksAndMessages(null)
    }

    private fun scheduleRefresh() {
        if (!polling) return
        refreshAsync()
        handler.postDelayed({ scheduleRefresh() }, 5000)
    }

    private fun sendAppReady() {
        val base = getBaseUrl()
        val serial = prefs.getString("serial", "") ?: ""
        val info = JSONObject()
        info.put("serial", serial)
        info.put("host", base)
        info.put("profile", "auto")
        info.put("label", "")
        runOnUiThread {
            web.evaluateJavascript("if(window.onAppReady)window.onAppReady($info);", null)
        }
    }

    private fun refreshAsync() {
        Thread {
            val base = getBaseUrl()
            val statusRaw = httpGet("/status")
            val liveRaw = httpGet("/api/live")

            val status = try { JSONObject(statusRaw) } catch (e: Exception) { JSONObject() }
            val live = try { JSONObject(liveRaw) } catch (e: Exception) { JSONObject() }

            if (live.has("error") || liveRaw.startsWith("{\"error\"")) {
                val err = live.optString("error", liveRaw)
                runOnUiThread {
                    val info = JSONObject()
                    info.put("kind", "error")
                    info.put("text", err)
                    web.evaluateJavascript("if(window.onConnectionStatus)window.onConnectionStatus($info);", null)
                }
                return@Thread
            }

            val fields = live.optJSONObject("fields") ?: JSONObject()
            val serial = status.optString("logger_sn", prefs.getString("serial", "") ?: "")
            if (serial.isNotEmpty()) prefs.edit().putString("serial", serial).apply()

            val stale = live.optBoolean("stale", false)
            val ageSec = live.optInt("age_ms", -1) / 1000
            val transportError = status.optString("transport_error", "")
            val lastOk = status.optJSONObject("poll")?.optBoolean("last_ok", true) ?: true

            val pv = fields.opt("pv_power")
            val grid = fields.opt("grid_power")
            val load = fields.opt("load_power")
            val battery = fields.opt("battery_power")
            val soc = fields.opt("battery_soc")
            val gridVoltage = fields.opt("grid_voltage")
            val batteryVoltage = fields.opt("battery_voltage")

            val inverterStatus = fields.optString("inverter_status", "")
            val stateCode = when {
                inverterStatus.contains("ON", true) -> 2
                inverterStatus.contains("Wait", true) -> 0
                inverterStatus.contains("Check", true) -> 1
                inverterStatus.contains("Alarm", true) -> 3
                inverterStatus.contains("Fault", true) -> 4
                else -> 2
            }
            val gridConnected = when {
                fields.has("grid_connected") -> fields.optString("grid_connected") == "on"
                else -> null
            }

            val now = System.currentTimeMillis()
            val telemetry = JSONObject()
            telemetry.put("serial", serial)
            telemetry.put("profile", "auto")
            telemetry.put("pv", pv)
            telemetry.put("grid", grid)
            telemetry.put("load", load)
            telemetry.put("battery", battery)
            telemetry.put("soc", soc)
            telemetry.put("gridConnected", gridConnected)
            telemetry.put("stateCode", stateCode)
            telemetry.put("gridVoltage", gridVoltage)
            telemetry.put("batteryVoltage", batteryVoltage)
            telemetry.put("at", now)
            telemetry.put("updatedAt", now)

            runOnUiThread {
                if (!appReadySent && serial.isNotEmpty()) {
                    appReadySent = true
                    val info = JSONObject()
                    info.put("serial", serial)
                    info.put("host", base)
                    info.put("profile", "auto")
                    info.put("label", "")
                    web.evaluateJavascript("if(window.onAppReady)window.onAppReady($info);", null)
                }
                web.evaluateJavascript("if(window.onTelemetry)window.onTelemetry($telemetry);", null)

                val connKind = if (stale || !lastOk || transportError.isNotEmpty()) "error" else "connected"
                val connText = when {
                    transportError.isNotEmpty() -> transportError
                    stale -> "Дані устаріли"
                    !lastOk -> "Немає зв'язку з логером"
                    else -> "Підключено"
                }
                val connInfo = JSONObject()
                connInfo.put("kind", connKind)
                connInfo.put("text", connText)
                web.evaluateJavascript("if(window.onConnectionStatus)window.onConnectionStatus($connInfo);", null)
            }
        }.start()
    }

    private fun getBaseUrl(): String =
        prefs.getString("base_url", "http://192.168.25.136") ?: "http://192.168.25.136"

    private fun httpGet(path: String): String {
        val base = getBaseUrl()
        val url = if (path.startsWith("http")) path else base + path
        return try {
            val conn = (URL(url).openConnection() as HttpURLConnection).apply {
                connectTimeout = 4000
                readTimeout = 8000
                requestMethod = "GET"
            }
            val code = conn.responseCode
            val stream = if (code in 200..299) conn.inputStream else conn.errorStream
            val body = stream?.bufferedReader()?.use { it.readText() } ?: ""
            conn.disconnect()
            if (code in 200..299) body else JSONObject().put("error", "HTTP $code").put("body", body).toString()
        } catch (e: Exception) {
            JSONObject().put("error", e.javaClass.simpleName + ": " + (e.message ?: "")).toString()
        }
    }

    inner class Bridge {

        @JavascriptInterface
        fun getBaseUrl(): String = this@MainActivity.getBaseUrl()

        @JavascriptInterface
        fun setBaseUrl(value: String): String {
            var v = value.trim().trimEnd('/')
            if (v.isEmpty()) return getBaseUrl()
            if (!v.startsWith("http://") && !v.startsWith("https://")) v = "http://$v"
            prefs.edit().putString("base_url", v).apply()
            return v
        }

        @JavascriptInterface
        fun httpGet(path: String): String = this@MainActivity.httpGet(path)

        @JavascriptInterface
        fun httpPost(path: String): String {
            val base = getBaseUrl()
            val url = if (path.startsWith("http")) path else base + path
            return try {
                val conn = (URL(url).openConnection() as HttpURLConnection).apply {
                    connectTimeout = 4000
                    readTimeout = 8000
                    requestMethod = "POST"
                    doOutput = false
                }
                val code = conn.responseCode
                val stream = if (code in 200..299) conn.inputStream else conn.errorStream
                val body = stream?.bufferedReader()?.use { it.readText() } ?: ""
                conn.disconnect()
                if (code in 200..299) body else JSONObject().put("error", "HTTP $code").put("body", body).toString()
            } catch (e: Exception) {
                JSONObject().put("error", e.javaClass.simpleName + ": " + (e.message ?: "")).toString()
            }
        }

        @JavascriptInterface
        fun call(method: String, argsJson: String): String {
            val args = try { JSONArray(argsJson) } catch (e: Exception) { JSONArray() }
            return when (method) {
                "getBaseUrl" -> getBaseUrl()
                "setBaseUrl" -> setBaseUrl(if (args.length() > 0) args.optString(0) else "")
                "httpGet" -> httpGet(if (args.length() > 0) args.optString(0) else "")
                "httpPost" -> httpPost(if (args.length() > 0) args.optString(0) else "")
                "refresh" -> { this@MainActivity.refreshAsync(); "" }
                "openExternal" -> {
                    val url = if (args.length() > 0) args.optString(0) else ""
                    if (url.isNotEmpty()) {
                        try {
                            startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url)))
                        } catch (e: Exception) { }
                    }
                    ""
                }
                else -> ""
            }
        }
    }
}
