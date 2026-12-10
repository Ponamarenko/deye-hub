package ua.deyehub.shell

import android.app.Activity
import android.content.SharedPreferences
import android.os.Bundle
import android.view.ViewGroup
import android.webkit.JavascriptInterface
import android.webkit.WebView
import android.webkit.WebViewClient
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL

/**
 * Minimal shell for the local Deye Hub board.
 *
 * The UI is HTML from assets. This class owns one thing the page cannot do on
 * its own: HTTP to the board. A page loaded from file:// cannot fetch
 * http://192.168.25.136, so every request goes through the bridge method
 * httpGet() and the page talks JSON only.
 */
class MainActivity : Activity() {

    private lateinit var web: WebView
    private lateinit var prefs: SharedPreferences

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        prefs = getSharedPreferences("shell", MODE_PRIVATE)

        web = WebView(this)
        web.settings.javaScriptEnabled = true
        web.settings.domStorageEnabled = true
        web.webViewClient = WebViewClient()
        web.addJavascriptInterface(Bridge(), "Shell")
        web.loadUrl("file:///android_asset/index.html")

        setContentView(web, ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT))
    }

    override fun onDestroy() {
        web.destroy()
        super.onDestroy()
    }

    inner class Bridge {

        /** Base address of the board, for example http://192.168.25.136 */
        @JavascriptInterface
        fun getBaseUrl(): String = prefs.getString("base_url", "http://192.168.25.136") ?: ""

        /** Saves a new base address. Returns the value that was stored. */
        @JavascriptInterface
        fun setBaseUrl(value: String): String {
            var v = value.trim().trimEnd('/')
            if (v.isEmpty()) return getBaseUrl()
            if (!v.startsWith("http://") && !v.startsWith("https://")) v = "http://$v"
            prefs.edit().putString("base_url", v).apply()
            return v
        }

        /**
         * One GET request. Returns the response body, or {"error": "..."}.
         * Runs on the WebView JavaScript thread, never on the UI thread.
         */
        @JavascriptInterface
        fun httpGet(path: String): String {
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
                if (code in 200..299) body
                else JSONObject().put("error", "HTTP $code").put("body", body).toString()
            } catch (e: Exception) {
                JSONObject().put("error", e.javaClass.simpleName + ": " + (e.message ?: "")).toString()
            }
        }
    }
}
