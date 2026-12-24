package ua.deyehub.shell

import android.app.Activity
import android.content.Intent
import android.content.SharedPreferences
import android.net.Uri
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.provider.Settings
import android.view.ViewGroup
import android.webkit.JavascriptInterface
import android.webkit.WebResourceRequest
import android.webkit.WebResourceResponse
import android.webkit.WebView
import android.webkit.WebViewClient
import androidx.webkit.WebViewAssetLoader
import androidx.webkit.WebViewCompat
import androidx.webkit.WebViewFeature
import org.json.JSONArray
import org.json.JSONObject

/** Shell around the TEXHIKA 5.0 web engine: ESP32 deye-hub over HTTP only. */
class MainActivity : Activity() {

    lateinit var web: WebView
        private set
    lateinit var prefs: SharedPreferences
        private set
    lateinit var store: SettingsStore
        private set
    val handler = Handler(Looper.getMainLooper())
    var polling = false
    var currentAttempt = ""
    var lastSerial = ""
    lateinit var link: Esp32Link
        private set

    private var injectFallback = false

    private val assetLoader: WebViewAssetLoader by lazy {
        WebViewAssetLoader.Builder()
            .addPathHandler("/assets/", WebViewAssetLoader.AssetsPathHandler(this))
            .build()
    }
    private val extrasJs: String by lazy {
        assets.open("deye-hub-extras.js").bufferedReader().use { it.readText() }
    }
    private val linkJs: String by lazy {
        assets.open("deye-hub-link.js").bufferedReader().use { it.readText() }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        store = SettingsStore(this)
        prefs = store.prefs
        link = Esp32Link(this)
        web = WebView(this)
        web.settings.javaScriptEnabled = true
        web.settings.domStorageEnabled = true
        web.settings.databaseEnabled = true
        web.settings.mediaPlaybackRequiresUserGesture = false
        web.webViewClient = object : WebViewClient() {
            override fun shouldInterceptRequest(
                view: WebView, request: WebResourceRequest
            ): WebResourceResponse? = assetLoader.shouldInterceptRequest(request.url)

            override fun onPageStarted(view: WebView?, url: String?, favicon: android.graphics.Bitmap?) {
                super.onPageStarted(view, url, favicon)
                if (injectFallback) injectScripts()
            }

            override fun onPageFinished(view: WebView?, url: String?) {
                super.onPageFinished(view, url)
                if (injectFallback) injectScripts()
                sendReady()
                if (str("board_host").isNotEmpty()) link.startPolling()
            }
        }
        web.addJavascriptInterface(Bridge(), "DeyeHubNative")
        if (WebViewFeature.isFeatureSupported(WebViewFeature.DOCUMENT_START_SCRIPT)) {
            try {
                WebViewCompat.addDocumentStartJavaScript(web, extrasJs, setOf("*"))
                WebViewCompat.addDocumentStartJavaScript(web, linkJs, setOf("*"))
            } catch (e: Exception) { injectFallback = true }
        } else injectFallback = true

        web.loadUrl("https://appassets.androidplatform.net/assets/index.html")
        setContentView(web, ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.MATCH_PARENT))
    }

    override fun onDestroy() {
        link.stopPolling()
        try { web.destroy() } catch (e: Exception) { }
        super.onDestroy()
    }

    private fun injectScripts() {
        try { web.evaluateJavascript(extrasJs, null) } catch (e: Exception) { }
        try { web.evaluateJavascript(linkJs, null) } catch (e: Exception) { }
    }

    fun str(key: String, def: String = ""): String = prefs.getString(key, def) ?: def

    fun js(fn: String, payload: JSONObject) {
        runOnUiThread {
            try { web.evaluateJavascript("if(window.$fn)window.$fn($payload);", null) } catch (e: Exception) { }
        }
    }

    fun appVersion(): Pair<String, Long> = try {
        val info = packageManager.getPackageInfo(packageName, 0)
        val code = if (android.os.Build.VERSION.SDK_INT >= 28) info.longVersionCode else info.versionCode.toLong()
        Pair(info.versionName ?: "", code)
    } catch (e: Exception) { Pair("", 0L) }

    fun sendReady() {
        val conn = link.connection()
        val info = JSONObject()
            .put("connection", conn ?: JSONObject.NULL)
            .put("connections", if (conn == null) JSONArray() else JSONArray().put(conn))
            .put("language", "uk")
            .put("quickSearch", false)
            .put("display", JSONObject())
        js("onReady", info)
    }

    private fun cleanHost(raw: String): String = raw.trim()
        .replace(Regex("^[a-zA-Z]+://"), "")
        .substringBefore("/")
        .substringBefore("?")
        .substringBefore(":")

    fun configJson(): JSONObject = JSONObject()
        .put("kind", "board")
        .put("host", str("board_host"))
        .put("port", str("board_port", "80"))
        .put("device", str("board_device"))
        .put("user", str("board_user"))
        .put("hasPassword", store.secrets.get("board_pass").isNotEmpty())

    fun saveConfig(o: JSONObject?): String {
        if (o == null) return configJson().toString()
        val host = cleanHost(o.optString("host"))
        val portValue = o.optString("port").trim().ifEmpty { "80" }.toIntOrNull()
        if (portValue == null || portValue !in 1..65535) {
            return configJson().put("error", "Порт має бути від 1 до 65535").toString()
        }
        prefs.edit()
            .putString("source_kind", "board")
            .putString("board_host", host)
            .putString("board_port", portValue.toString())
            .putString("board_device", o.optString("device").trim())
            .putString("board_user", o.optString("user").trim())
            .apply()
        val pass = o.optString("password")
        if (pass.isNotEmpty()) store.secrets.put("board_pass", pass)
        else if (o.optBoolean("clearPassword", false)) store.secrets.remove("board_pass")
        sendReady()
        return configJson().toString()
    }

    private fun openUrl(url: String) {
        if (url.isEmpty()) return
        try { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url))) } catch (e: Exception) { }
    }

    private fun openAppSettings() {
        try {
            startActivity(Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:$packageName")))
        } catch (e: Exception) { }
    }

    inner class Bridge {
        @JavascriptInterface
        fun call(method: String, argsJson: String): String {
            val args = try { JSONArray(argsJson) } catch (e: Exception) { JSONArray() }
            return try {
                when (method) {
                    "esp32Config" -> configJson().toString()
                    "esp32Save" -> saveConfig(args.optJSONObject(0))
                    "esp32Connect" -> {
                        currentAttempt = args.optJSONObject(0)?.optString("attempt", "") ?: ""
                        val conn = link.connection()
                        if (conn == null) JSONObject().put("error", "Не задано адресу плати ESP32").toString()
                        else { link.startPolling(); conn.toString() }
                    }
                    "confirmConnection" -> { "" }
                    "refresh" -> { link.refreshNow(); "" }
                    "resumeMonitoring" -> { link.startPolling(); "" }
                    "pauseMonitoring" -> { link.stopPolling(); "" }
                    "disconnect" -> { link.stopPolling(); LinkState.reset(); "" }
                    "openExternal" -> { openUrl(args.optString(0)); "" }
                    "openSettings" -> { openAppSettings(); "" }
                    "linkStatus" -> {
                        val v = appVersion()
                        LinkState.status(v.first, v.second, str("board_host").isNotEmpty()).toString()
                    }
                    "diagReport" -> { val v = appVersion(); LinkState.report(v.first, v.second) }
                    "exportSettings" -> store.exportText()
                    "importSettings" -> {
                        val res = store.importText(args.optString(0))
                        if (!res.has("error")) sendReady()
                        res.toString()
                    }
                    else -> ""
                }
            } catch (e: Exception) { "" }
        }
    }
}
