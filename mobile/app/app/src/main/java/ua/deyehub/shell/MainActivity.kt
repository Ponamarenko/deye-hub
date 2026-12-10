package ua.deyehub.shell

import android.app.Activity
import android.content.SharedPreferences
import android.os.Bundle
import android.view.ViewGroup
import android.webkit.JavascriptInterface
import android.webkit.WebResourceRequest
import android.webkit.WebResourceResponse
import android.webkit.WebView
import android.webkit.WebViewClient
import androidx.webkit.WebViewAssetLoader
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL

/**
 * Minimal shell for the local Deye Hub board.
 *
 * The page is served through WebViewAssetLoader, not file://. The card from
 * ТЕХНіКА is an ES module (it reads import.meta.url), and WebView blocks
 * module scripts on a file:// origin. With the asset loader the page has a
 * normal https://appassets.androidplatform.net origin and the module loads.
 *
 * The bridge owns the one thing the page cannot do: HTTP to the board. Every
 * request goes through httpGet() and the page talks JSON only.
 */
class MainActivity : Activity() {

    private lateinit var web: WebView
    private lateinit var prefs: SharedPreferences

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
        }
        web.addJavascriptInterface(Bridge(), "Shell")
        web.loadUrl("https://appassets.androidplatform.net/assets/index.html")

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

        /**
         * One POST request (no body). Returns the response body, or {"error": "..."}.
         */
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
                if (code in 200..299) body
                else JSONObject().put("error", "HTTP $code").put("body", body).toString()
            } catch (e: Exception) {
                JSONObject().put("error", e.javaClass.simpleName + ": " + (e.message ?: "")).toString()
            }
        }
    }
}
