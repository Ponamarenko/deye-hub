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
import java.io.ByteArrayOutputStream
import java.io.OutputStream
import java.net.Inet4Address
import java.net.InetAddress
import java.net.NetworkInterface
import java.net.Socket
import java.nio.charset.StandardCharsets
import java.util.Collections
import java.util.concurrent.Executors
import java.util.concurrent.atomic.AtomicLong
import java.util.UUID
import javax.net.ssl.SSLSocket
import javax.net.ssl.SSLSocketFactory

/**
 * Shell around the TEXHIKA web app.
 *
 * The TEXHIKA files in assets/ are the ones from the published APK
 * (0.9.27-alpha build 58) and stay unchanged. This activity only:
 *  - serves assets over https for the WebView;
 *  - injects assets/deye-hub-extras.js (Deye Hub dialog) and
 *    assets/deye-hub-link.js (source badge, "Зв'язок" screen, export/import);
 *  - picks the data source: local board first (saved address, then mDNS),
 *    then the MQTT server;
 *  - reads data from the board over HTTP or from an MQTT broker and pushes it
 *    to the web app (onAppReady / onTelemetry / onConnectionStatus /
 *    onLinkStatus).
 * Modbus stays read-only: no inverter write is sent.
 */
class MainActivity : Activity() {

    private lateinit var web: WebView
    private lateinit var prefs: SharedPreferences
    private lateinit var store: SettingsStore
    private val handler = Handler(Looper.getMainLooper())
    private var polling = false
    private var appReadySent = false
    private var injectFallback = false
    private val discoveryGen = AtomicLong(0)
    private val executor = Executors.newFixedThreadPool(4)
    private var direct: DirectLink? = null
    private val qrRequest = 4711

    /** Bumped on every source change, so an old probe cannot win. */
    private var linkGeneration = 0L

    // One long-lived MQTT session instead of a new connection per poll.
    @Volatile private var mqttSessionRunning = false
    @Volatile private var mqttSocket: Socket? = null
    @Volatile private var mqttOut: OutputStream? = null
    private val mqttWriteLock = Object()
    private val mqttSessionGen = AtomicLong(0)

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

        web = WebView(this)
        web.settings.javaScriptEnabled = true
        web.settings.domStorageEnabled = true
        web.settings.databaseEnabled = true
        web.settings.mediaPlaybackRequiresUserGesture = false
        web.webViewClient = object : WebViewClient() {
            override fun shouldInterceptRequest(
                view: WebView,
                request: WebResourceRequest
            ): WebResourceResponse? = assetLoader.shouldInterceptRequest(request.url)

            override fun onPageStarted(view: WebView?, url: String?, favicon: android.graphics.Bitmap?) {
                super.onPageStarted(view, url, favicon)
                if (injectFallback) injectScripts()
            }

            override fun onPageFinished(view: WebView?, url: String?) {
                super.onPageFinished(view, url)
                if (injectFallback) injectScripts()
                appReadySent = false
                beginLink()
            }
        }
        web.addJavascriptInterface(Bridge(), "DeyeHubNative")
        web.addJavascriptInterface(Bridge(), "DeyeHub")

        if (WebViewFeature.isFeatureSupported(WebViewFeature.DOCUMENT_START_SCRIPT)) {
            try {
                WebViewCompat.addDocumentStartJavaScript(web, extrasJs, setOf("*"))
                WebViewCompat.addDocumentStartJavaScript(web, linkJs, setOf("*"))
            } catch (e: Exception) {
                injectFallback = true
            }
        } else {
            injectFallback = true
        }

        web.loadUrl("https://appassets.androidplatform.net/assets/index.html")
        setContentView(
            web,
            ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT)
        )
    }

    override fun onDestroy() {
        stopPolling()
        stopMqttSession()
        stopDirect()
        discoveryGen.incrementAndGet()
        linkGeneration++
        try { web.destroy() } catch (e: Exception) { }
        executor.shutdownNow()
        super.onDestroy()
    }

    // --------------------------------------------------------------- state ----

    private fun str(key: String, def: String = ""): String = prefs.getString(key, def) ?: def

    private fun sourceKind(): String = str("source_kind", "none")

    private fun injectScripts() {
        try { web.evaluateJavascript(extrasJs, null) } catch (e: Exception) { }
        try { web.evaluateJavascript(linkJs, null) } catch (e: Exception) { }
    }

    private fun appVersion(): Pair<String, Long> {
        return try {
            val info = packageManager.getPackageInfo(packageName, 0)
            val code = if (android.os.Build.VERSION.SDK_INT >= 28) info.longVersionCode else info.versionCode.toLong()
            Pair(info.versionName ?: "", code)
        } catch (e: Exception) {
            Pair("", 0L)
        }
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

    private fun js(fn: String, payload: JSONObject) {
        runOnUiThread {
            try { web.evaluateJavascript("if(window.$fn)window.$fn($payload);", null) } catch (e: Exception) { }
        }
    }

    private fun postConn(kind: String, text: String) {
        if (kind == "error") LinkState.fail(text)
        val c = JSONObject().put("kind", kind).put("text", text)
        js("onConnectionStatus", c)
        publishStatus()
    }

    private fun publishStatus() {
        val version = appVersion()
        val hasSettings = str("board_host").isNotEmpty() || str("mqtt_host").isNotEmpty() ||
            str("direct_host").isNotEmpty()
        js("onLinkStatus", LinkState.status(version.first, version.second, str("pair_base"), hasSettings))
    }

    private fun boardBase(): String {
        val host = str("board_host")
        if (host.isEmpty()) return ""
        val port = str("board_port", "80")
        return if (port.isEmpty() || port == "80") "http://$host" else "http://$host:$port"
    }

    private fun configJson(): JSONObject {
        val kind = sourceKind()
        val mqtt = kind == "mqtt"
        return JSONObject()
            .put("kind", if (mqtt) "mqtt" else "board")
            .put("host", if (mqtt) str("mqtt_host") else str("board_host"))
            .put("port", if (mqtt) str("mqtt_port", "8883") else str("board_port", "80"))
            .put("device", if (mqtt) str("mqtt_device") else str("board_device"))
            .put("user", str("mqtt_user"))
            .put("topicPrefix", str("mqtt_topic_prefix", "deye"))
            .put("hasPassword", store.secrets.get("mqtt_pass").isNotEmpty())
            .put("tls", prefs.getBoolean("mqtt_tls", true))
    }

    private fun saveConfig(o: JSONObject?): String {
        if (o == null) return configJson().toString()
        val kind = if (o.optString("kind") == "mqtt") "mqtt" else "board"
        val host = o.optString("host").trim()
            .replace(Regex("^[a-zA-Z]+://"), "")
            .substringBefore("/")
            .substringBefore(":")
        val port = o.optString("port").trim()
        val device = o.optString("device").trim()
        val editor = prefs.edit()
            .putString("source_kind", kind)
            .putString(
                "source_forced",
                if (kind == "mqtt") SourceSelector.FORCE_CLOUD else SourceSelector.FORCE_LOCAL
            )
        if (kind == "mqtt") {
            editor.putString("mqtt_host", host)
            editor.putString("mqtt_port", port.ifEmpty { "8883" })
            editor.putString("mqtt_device", device)
            editor.putString("mqtt_user", o.optString("user"))
            editor.putString("mqtt_topic_prefix", o.optString("topicPrefix").ifEmpty { "deye" })
            editor.putBoolean("mqtt_tls", o.optBoolean("tls", true))
        } else {
            editor.putString("board_host", host)
            editor.putString("board_port", port.ifEmpty { "80" })
            editor.putString("board_device", device)
        }
        editor.apply()
        // An empty password field keeps the saved one.
        val password = o.optString("password")
        if (password.isNotEmpty()) store.secrets.put("mqtt_pass", password)
        return configJson().toString()
    }

    private fun stopAll() {
        linkGeneration++
        stopPolling()
        stopMqttSession()
        stopDirect()
        prefs.edit().putString("source_kind", "none").putString("source_forced", "").apply()
        LinkState.reset()
        postConn("idle", "Джерело даних не вибране")
    }

    // ---------------------------------------------------------------- link ----

    private fun connectHub() {
        beginLink()
    }

    /**
     * Local first: the saved board address with a two second timeout, then the
     * mDNS name "deye-…", then the cloud MQTT server.
     */
    private fun beginLink() {
        val gen = ++linkGeneration
        stopPolling()
        stopMqttSession()
        stopDirect()
        if (sourceKind() == "direct" && str("direct_host").isNotEmpty()) {
            resumeDirect()
            return
        }
        val forced = str("source_forced")
        val savedHost = str("board_host")
        val savedPort = str("board_port", "80").toIntOrNull() ?: 80
        if (forced == SourceSelector.FORCE_CLOUD) {
            useCloud(gen)
            return
        }
        val local = if (savedHost.isEmpty()) {
            null
        } else {
            LinkCandidate(SourceSelector.KIND_BOARD, savedHost, savedPort)
        }
        if (local == null) {
            if (str("mqtt_host").isEmpty()) {
                LinkState.reset()
                postConn("idle", "Немає джерела даних. Скануй QR плати або введи адресу.")
                return
            }
            useCloud(gen)
            return
        }
        LinkState.source("board", boardBase(), str("board_device"))
        publishStatus()
        executor.execute {
            val reachable = LocalProbe.reachable(local.host, local.port, SourceSelector.LOCAL_TIMEOUT_MS)
            if (gen != linkGeneration) return@execute
            if (reachable) {
                runOnUiThread { useBoard(local.host, gen) }
                return@execute
            }
            runOnUiThread {
                if (gen != linkGeneration) return@runOnUiThread
                LocalProbe.findBoard(this, SourceSelector.MDNS_TIMEOUT_MS) { found ->
                    if (gen != linkGeneration) return@findBoard
                    if (found != null) useBoard(found, gen) else useCloud(gen)
                }
            }
        }
    }

    private fun useBoard(host: String, gen: Long) {
        if (gen != linkGeneration) return
        stopMqttSession()
        prefs.edit().putString("board_host", host).putString("source_kind", "board").apply()
        LinkState.source("board", boardBase(), str("board_device"))
        appReadySent = false
        startPolling()
        refreshAsync()
        publishStatus()
    }

    private fun useCloud(gen: Long) {
        if (gen != linkGeneration) return
        val mqttHost = str("mqtt_host")
        if (mqttHost.isEmpty() || str("mqtt_device").isEmpty()) {
            val text = if (str("board_host").isEmpty()) {
                "Немає локальної плати. Скануй QR плати або введи адресу."
            } else {
                "Локальна плата не відповідає, MQTT не налаштований."
            }
            LinkState.fail(text, NetError.TCP)
            js("onConnectionStatus", JSONObject().put("kind", "error").put("text", text))
            publishStatus()
            return
        }
        stopPolling()
        stopDirect()
        prefs.edit().putString("source_kind", "mqtt").apply()
        LinkState.source("mqtt", "mqtt://$mqttHost:" + str("mqtt_port", "8883"), str("mqtt_device"))
        appReadySent = false
        startMqttSession()
        publishStatus()
    }

    /** Last known values with a mark, not zeros, while the link is down. */
    private fun repostStale() {
        val last = LinkState.lastTelemetry() ?: return
        try {
            last.put("stale", true)
            last.put("ageSeconds", LinkState.ageSeconds())
            js("onTelemetry", last)
        } catch (e: Exception) { }
    }

    private fun onLinkEvent(fn: String, payload: JSONObject) {
        try {
            when (fn) {
                "onTelemetry" -> LinkState.remember(payload)
                "onActiveDevice" -> LinkState.ok(
                    "direct",
                    payload.optString("host"),
                    payload.optString("loggerSerial")
                )
                "onConnectionStatus" -> if (payload.optString("kind") == "error") {
                    LinkState.fail(payload.optString("text"), NetError.TCP)
                }
            }
        } catch (e: Exception) { }
        js(fn, payload)
        if (fn != "onTelemetry") publishStatus()
    }

    // Direct link to the logger, for the TEXHIKA connection dialog.
    private fun stopDirect() {
        try { direct?.stop() } catch (e: Exception) { }
        direct = null
    }

    private fun startDirect(form: JSONObject?) {
        linkGeneration++
        stopPolling()
        stopMqttSession()
        stopDirect()
        if (form == null) {
            postConn("error", "Немає параметрів підключення")
            return
        }
        val host = form.optString("host").trim()
        if (host.isEmpty()) {
            postConn("error", "Введи IP-адресу логера")
            return
        }
        val transport = if (form.optString("transport") == "modbus-tcp") "modbus-tcp" else "v5"
        val port = form.optString("port").trim().ifEmpty {
            if (transport == "modbus-tcp") "502" else "8899"
        }
        prefs.edit()
            .putString("source_kind", "direct")
            .putString("direct_host", host)
            .putString("direct_port", port)
            .putString("direct_slave", form.optString("slave").trim().ifEmpty { "1" })
            .putString("direct_serial", form.optString("serial").trim())
            .putString("direct_transport", transport)
            .putString("direct_label", form.optString("label").trim())
            .apply()
        LinkState.source("direct", host + ":" + port, form.optString("serial").trim())
        postConn("connecting", "Підключаюсь до логера…")
        val link = DirectLink { fn, payload -> onLinkEvent(fn, payload) }
        direct = link
        link.start(form)
    }

    private fun resumeDirect() {
        val host = str("direct_host")
        if (host.isEmpty()) return
        val form = JSONObject()
            .put("host", host)
            .put("port", str("direct_port", "8899"))
            .put("slave", str("direct_slave", "1"))
            .put("serial", str("direct_serial"))
            .put("transport", str("direct_transport", "v5"))
            .put("label", str("direct_label"))
        LinkState.source("direct", host + ":" + str("direct_port", "8899"), str("direct_serial"))
        stopDirect()
        val link = DirectLink { fn, payload -> onLinkEvent(fn, payload) }
        direct = link
        link.start(form)
    }

    // ---------------------------------------------------------------- data ----

    private fun refreshAsync() {
        when (sourceKind()) {
            "direct" -> direct?.refreshNow()
            "mqtt" -> startMqttSession()
            "board" -> refreshBoardAsync()
            else -> publishStatus()
        }
    }

    private fun refreshBoardAsync() {
        val base = boardBase()
        if (base.isEmpty()) {
            postConn("idle", "Не задано адресу плати Deye Hub")
            return
        }
        LinkState.source("board", base, str("board_device"))
        Thread {
            val statusRaw = BoardHttp.get("$base/status")
            val liveRaw = BoardHttp.get("$base/api/live")
            val status = try { JSONObject(statusRaw) } catch (e: Exception) { JSONObject() }
            val live = try { JSONObject(liveRaw) } catch (e: Exception) { JSONObject() }

            if (live.has("error")) {
                val text = live.optString("error", "Немає зв'язку з платою")
                LinkState.fail(text, live.optString("kind", NetError.OTHER))
                postConn("error", text)
                repostStale()
                return@Thread
            }

            val fields = live.optJSONObject("fields") ?: JSONObject()
            var serial = status.optString("logger_sn", "")
            if (serial.isEmpty() || serial == "0" || serial == "null") serial = str("board_device")
            if (serial.isEmpty()) serial = str("board_host")

            val stale = live.optBoolean("stale", false)
            val transportError = status.optString("transport_error", "")
            val lastOk = status.optJSONObject("poll")?.optBoolean("last_ok", true) ?: true

            val rawGc = fields.opt("grid_connected")
            val gridConnected: Boolean? = when (rawGc) {
                is Boolean -> rawGc
                is String -> rawGc == "on" || rawGc == "true"
                else -> null
            }
            val inverterStatus = fields.optString("inverter_status", "")
            val stateCode = when {
                inverterStatus.contains("ON", true) -> 2
                inverterStatus.contains("Wait", true) -> 0
                inverterStatus.contains("Check", true) -> 1
                inverterStatus.contains("Alarm", true) -> 3
                inverterStatus.contains("Fault", true) -> 4
                else -> 2
            }

            val now = System.currentTimeMillis()
            val telemetry = JSONObject()
            telemetry.put("serial", serial)
            telemetry.put("profile", "auto")
            telemetry.put("pv", fields.opt("pv_power"))
            telemetry.put("grid", fields.opt("grid_power"))
            telemetry.put("load", fields.opt("load_power"))
            telemetry.put("battery", fields.opt("battery_power"))
            telemetry.put("soc", fields.opt("battery_soc"))
            if (gridConnected == null) telemetry.put("gridConnected", JSONObject.NULL)
            else telemetry.put("gridConnected", gridConnected)
            telemetry.put("stateCode", stateCode)
            telemetry.put("gridVoltage", fields.opt("grid_voltage"))
            telemetry.put("batteryVoltage", fields.opt("battery_voltage"))
            telemetry.put("at", now)
            telemetry.put("updatedAt", now)
            telemetry.put("stale", false)

            if (!appReadySent) {
                appReadySent = true
                sendAppReady(serial, base, str("board_port", "80").toIntOrNull() ?: 80)
            }
            LinkState.ok("board", base, serial)
            LinkState.remember(telemetry)
            js("onTelemetry", telemetry)

            when {
                transportError.isNotEmpty() -> postConn("error", transportError)
                stale -> postConn("error", "Дані устаріли")
                !lastOk -> postConn("error", "Немає зв'язку з логером")
                else -> postConn("connected", "Підключено · Deye Hub")
            }
        }.start()
    }

    private fun sendAppReady(serial: String, host: String, port: Int) {
        val info = JSONObject()
            .put("serial", serial)
            .put("host", host)
            .put("profile", "auto")
            .put("label", "")
            .put("transport", "v5")
            .put("port", port)
            .put("mode", "home")
        js("onAppReady", info)
    }

    // ---------------------------------------------------------------- MQTT ----

    private fun mqttReadPacket(input: java.io.InputStream): Pair<Int, ByteArray>? {
        val first = input.read()
        if (first < 0) return null
        var multiplier = 1
        var length = 0
        while (true) {
            val b = input.read()
            if (b < 0) return null
            length += (b and 127) * multiplier
            multiplier *= 128
            if ((b and 128) == 0) break
            if (multiplier > 128 * 128 * 128) return null
        }
        val body = ByteArray(length)
        var read = 0
        while (read < length) {
            val n = input.read(body, read, length - read)
            if (n < 0) return null
            read += n
        }
        return Pair(first, body)
    }

    private fun mqttPacket(type: Int, flags: Int, body: ByteArray): ByteArray {
        val out = ByteArrayOutputStream()
        out.write((type shl 4) or flags)
        var len = body.size
        while (true) {
            var digit = len % 128
            len /= 128
            if (len > 0) digit = digit or 128
            out.write(digit)
            if (len == 0) break
        }
        out.write(body)
        return out.toByteArray()
    }

    private fun mqttLengthPrefixed(s: String): ByteArray {
        val bytes = s.toByteArray(StandardCharsets.UTF_8)
        val out = ByteArrayOutputStream()
        out.write((bytes.size shr 8) and 255)
        out.write(bytes.size and 255)
        out.write(bytes)
        return out.toByteArray()
    }

    private fun mqttSession(prefix: String, deviceId: String, topics: List<String>, gen: Long): Boolean {
        val host = str("mqtt_host")
        val port = str("mqtt_port", "8883").toIntOrNull() ?: 8883
        val user = str("mqtt_user")
        val pass = store.secrets.get("mqtt_pass")
        if (host.isEmpty()) {
            postConn("error", "MQTT: не задано адресу брокера")
            return false
        }
        var socket: Socket? = null
        try {
            socket = if (prefs.getBoolean("mqtt_tls", true)) {
                val ssl = SSLSocketFactory.getDefault().createSocket(host, port) as SSLSocket
                val params = ssl.sslParameters
                // Host name check is on: a wrong name in the certificate is an error.
                params.endpointIdentificationAlgorithm = "HTTPS"
                ssl.sslParameters = params
                ssl.startHandshake()
                ssl
            } else {
                Socket(host, port)
            }
            socket.soTimeout = 5000
            mqttSocket = socket
            val out = socket.getOutputStream()
            val input = socket.getInputStream()
            mqttOut = out

            fun send(bytes: ByteArray) {
                synchronized(mqttWriteLock) {
                    out.write(bytes)
                    out.flush()
                }
            }

            val vh = ByteArrayOutputStream()
            vh.write(mqttLengthPrefixed("MQTT"))
            vh.write(4) // protocol level 3.1.1
            var flags = 0x02 // clean session
            if (user.isNotEmpty()) flags = flags or 0x80
            if (pass.isNotEmpty()) flags = flags or 0x40
            vh.write(flags)
            vh.write(0)
            vh.write(60) // keepalive 60 s
            val payload = ByteArrayOutputStream()
            payload.write(mqttLengthPrefixed("deye-hub-" + deviceId))
            if (user.isNotEmpty()) payload.write(mqttLengthPrefixed(user))
            if (pass.isNotEmpty()) payload.write(mqttLengthPrefixed(pass))
            vh.write(payload.toByteArray())
            send(mqttPacket(1, 0, vh.toByteArray()))

            val connack = mqttReadPacket(input) ?: throw IllegalStateException("немає відповіді CONNACK")
            if (connack.first shr 4 != 2) throw IllegalStateException("некоректна відповідь CONNACK")
            if (connack.second.size < 2 || connack.second[1].toInt() != 0) {
                throw IllegalStateException("брокер відхилив підключення, код " + connack.second.getOrElse(1) { -1 })
            }

            var granted = 0
            for ((i, filter) in topics.withIndex()) {
                val sub = ByteArrayOutputStream()
                sub.write(0)
                sub.write(i + 1)
                sub.write(mqttLengthPrefixed(filter))
                sub.write(0)
                send(mqttPacket(8, 2, sub.toByteArray()))
                val suback = mqttReadPacket(input) ?: throw IllegalStateException("немає відповіді SUBACK")
                val code = if (suback.second.isEmpty()) 0x80 else suback.second.last().toInt() and 255
                if (suback.first shr 4 == 9 && code != 0x80) granted++
            }
            if (granted == 0) throw IllegalStateException("брокер відхилив підписку (ACL)")
            LinkState.ok("mqtt", "mqtt://$host:$port", deviceId)
            postConn("connected", "Підключено · MQTT")

            var lastPing = System.currentTimeMillis()
            while (mqttSessionRunning && gen == mqttSessionGen.get()) {
                if (System.currentTimeMillis() - lastPing > 30000) {
                    send(mqttPacket(12, 0, ByteArray(0)))
                    lastPing = System.currentTimeMillis()
                }
                val pkt = try { mqttReadPacket(input) } catch (e: java.net.SocketTimeoutException) { continue } ?: break
                when (pkt.first shr 4 and 15) {
                    3 -> {
                        val body = pkt.second
                        if (body.size >= 2) {
                            val topicLen = ((body[0].toInt() and 255) shl 8) or (body[1].toInt() and 255)
                            val start = 2 + topicLen
                            if (start < body.size) {
                                val text = String(body, start, body.size - start, StandardCharsets.UTF_8)
                                val topic = String(body, 2, topicLen, StandardCharsets.UTF_8)
                                val id = MqttLink.deviceOf(prefix, topic, "telemetry")
                                if (id != null) {
                                    learnMqttDevice(id)
                                    handleMqttPayload(id, text)
                                } else {
                                    val statusId = MqttLink.deviceOf(prefix, topic, "status")
                                    if (statusId != null) {
                                        handleMqttStatus(statusId, text)
                                    } else {
                                        val ackId = MqttLink.deviceOf(prefix, topic, "cmd_ack")
                                        if (ackId != null) handleMqttCmdAck(ackId, text)
                                    }
                                }
                            }
                        }
                    }
                    else -> { }
                }
            }
            return true
        } catch (e: Exception) {
            if (mqttSessionRunning && gen == mqttSessionGen.get()) {
                val kind = NetError.of(e)
                val text = NetError.describe(e)
                LinkState.fail(text, kind)
                postConn("error", if (kind == NetError.TLS) text else "MQTT: " + text)
            }
            return false
        } finally {
            try { socket?.close() } catch (e: Exception) { }
            if (mqttSocket === socket) mqttSocket = null
            if (mqttSocket === socket) mqttOut = null
        }
    }

    private fun startMqttSession() {
        if (mqttSessionRunning) return
        val deviceId = str("mqtt_device")
        if (str("mqtt_host").isEmpty()) {
            postConn("error", "MQTT: не задано адресу брокера")
            return
        }
        mqttSessionRunning = true
        val gen = mqttSessionGen.incrementAndGet()
        val prefix = str("mqtt_topic_prefix", "deye")
        Thread {
            var backoff = 2000L
            while (mqttSessionRunning && gen == mqttSessionGen.get()) {
                val ok = mqttSession(prefix, deviceId, MqttLink.filters(prefix, deviceId), gen)
                if (!mqttSessionRunning || gen != mqttSessionGen.get()) break
                if (!ok) {
                    try { Thread.sleep(backoff) } catch (e: InterruptedException) { break }
                    backoff = minOf(backoff * 2, 30000L)
                } else {
                    backoff = 2000L
                }
            }
        }.start()
    }

    private fun stopMqttSession() {
        mqttSessionRunning = false
        mqttSessionGen.incrementAndGet()
        try { mqttSocket?.close() } catch (e: Exception) { }
        mqttSocket = null
    }

    private fun handleMqttPayload(deviceId: String, payload: String) {
        try {
            val root = JSONObject(payload)
            val tele = root.optJSONObject("telemetry") ?: root
            val pvObj = tele.optJSONObject("pv")
            val directPv = tele.opt("pv_power")
            var pv: Any = if (directPv != null) directPv else JSONObject.NULL
            if (directPv == null && pvObj != null) {
                var sum = 0.0
                var has = false
                for (k in listOf("pv1_w", "pv2_w", "pv3_w")) {
                    if (!pvObj.isNull(k)) { sum += pvObj.optDouble(k, 0.0); has = true }
                }
                if (has) pv = sum
            }
            val gridObj = tele.optJSONObject("grid")
            val batObj = tele.optJSONObject("battery")
            val loadObj = tele.optJSONObject("load")
            val grid = if (!tele.isNull("grid_power")) tele.opt("grid_power") else if (gridObj != null) gridObj.opt("power_w") else JSONObject.NULL
            val load = if (!tele.isNull("load_power")) tele.opt("load_power") else if (loadObj != null) loadObj.opt("power_w") else JSONObject.NULL
            val battery = if (!tele.isNull("battery_power")) tele.opt("battery_power") else if (batObj != null) batObj.opt("power_w") else JSONObject.NULL
            val soc = if (!tele.isNull("battery_soc")) tele.opt("battery_soc") else if (batObj != null) batObj.opt("soc") else JSONObject.NULL
            val gridVoltage = if (gridObj != null && !gridObj.isNull("voltage_v")) gridObj.opt("voltage_v") else tele.opt("grid_voltage")
            val batteryVoltage = if (batObj != null && !batObj.isNull("voltage_v")) batObj.opt("voltage_v") else tele.opt("battery_voltage")

            val now = System.currentTimeMillis()
            val telemetry = JSONObject()
            telemetry.put("serial", deviceId)
            telemetry.put("profile", "auto")
            telemetry.put("pv", pv)
            telemetry.put("grid", grid)
            telemetry.put("load", load)
            telemetry.put("battery", battery)
            telemetry.put("soc", soc)
            telemetry.put("gridConnected", JSONObject.NULL)
            telemetry.put("stateCode", 2)
            telemetry.put("gridVoltage", gridVoltage ?: JSONObject.NULL)
            telemetry.put("batteryVoltage", batteryVoltage ?: JSONObject.NULL)
            telemetry.put("at", now)
            telemetry.put("updatedAt", now)
            telemetry.put("stale", false)

            if (!appReadySent) {
                appReadySent = true
                sendAppReady(deviceId, "mqtt://" + str("mqtt_host"), str("mqtt_port", "8883").toIntOrNull() ?: 8883)
            }
            LinkState.ok("mqtt", "mqtt://" + str("mqtt_host") + ":" + str("mqtt_port", "8883"), deviceId)
            LinkState.remember(telemetry)
            js("onTelemetry", telemetry)
            postConn("connected", "Підключено · MQTT")
        } catch (e: Exception) {
            postConn("error", "MQTT: " + (e.message ?: ""))
        }
    }

    /** The board id comes from the topic, so a wrong saved id does not stop the link. */
    private fun learnMqttDevice(deviceId: String) {
        if (deviceId.isEmpty() || deviceId == str("mqtt_device")) return
        prefs.edit().putString("mqtt_device", deviceId).apply()
        LinkState.source(
            "mqtt",
            "mqtt://" + str("mqtt_host") + ":" + str("mqtt_port", "8883"),
            deviceId
        )
        publishStatus()
    }

    /** Retained `…/status` topic: the board itself says whether the cloud sees it. */
    private fun handleMqttStatus(deviceId: String, payload: String) {
        val online = try { JSONObject(payload).optBoolean("online", true) } catch (e: Exception) { true }
        if (!online) {
            LinkState.fail("Плата Deye Hub офлайн у хмарі", NetError.TCP)
            postConn("error", "Плата офлайн: хмара не бачить Deye Hub")
            return
        }
        learnMqttDevice(deviceId)
        if (LinkState.ageSeconds() < 0L) postConn("connecting", "Хмара: плата онлайн, чекаю дані")
    }

    /** Publish a QoS 0 message on the current MQTT session. */
    private fun publishMqtt(topic: String, payload: String): Boolean {
        val out = mqttOut ?: return false
        val socket = mqttSocket ?: return false
        return try {
            val body = ByteArrayOutputStream()
            body.write(mqttLengthPrefixed(topic))
            body.write(payload.toByteArray(StandardCharsets.UTF_8))
            val packet = mqttPacket(3, 0, body.toByteArray())
            synchronized(mqttWriteLock) {
                out.write(packet)
                out.flush()
            }
            true
        } catch (e: Exception) {
            false
        }
    }

    /** Send a command to the board over MQTT. Returns JSON with cmd_id. */
    private fun sendMqttCommand(command: String, paramsJson: String): String {
        val deviceId = str("mqtt_device")
        val prefix = str("mqtt_topic_prefix", "deye")
        if (command.isEmpty()) return JSONObject().put("error", "Порожня команда").toString()
        if (deviceId.isEmpty()) return JSONObject().put("error", "Device ID не задано").toString()
        if (str("mqtt_host").isEmpty()) return JSONObject().put("error", "MQTT не налаштований").toString()
        if (sourceKind() != "mqtt") return JSONObject().put("error", "Джерело не MQTT").toString()
        val cmdId = UUID.randomUUID().toString().replace("-", "").take(12)
        val params = try { JSONObject(paramsJson.ifEmpty { "{}" }) } catch (e: Exception) { JSONObject() }
        val cmd = JSONObject()
            .put("cmd_id", cmdId)
            .put("command", command)
            .put("params", params)
        val topic = MqttLink.cmdTopic(prefix, deviceId)
        if (!publishMqtt(topic, cmd.toString())) {
            return JSONObject().put("error", "Не вдалося відправити команду").toString()
        }
        return JSONObject().put("cmd_id", cmdId).toString()
    }

    /** Handle a retained/async cmd_ack from the board. */
    private fun handleMqttCmdAck(deviceId: String, payload: String) {
        try {
            val root = JSONObject(payload)
            val cmdId = root.optString("cmd_id", "")
            val status = root.optString("status", "")
            val error = root.optString("error", "")
            val ack = JSONObject()
                .put("cmd_id", cmdId)
                .put("status", status)
                .put("error", if (error.isEmpty() || error == "null") JSONObject.NULL else error)
            if (root.has("addr")) ack.put("addr", root.opt("addr"))
            if (root.has("value")) ack.put("value", root.opt("value"))
            js("onMqttCmdAck", ack)
        } catch (e: Exception) {
            js("onMqttCmdAck", JSONObject().put("error", e.message ?: ""))
        }
    }

    // ----------------------------------------------------------- discovery ----

    private fun localSubnet(): Pair<String, Int>? {
        try {
            for (iface in Collections.list(NetworkInterface.getNetworkInterfaces())) {
                if (!iface.isUp || iface.isLoopback || iface.isVirtual) continue
                for (addr in iface.interfaceAddresses) {
                    val a = addr.address
                    if (a is Inet4Address && !a.isLoopbackAddress) {
                        val prefix = addr.networkPrefixLength.toInt()
                        val ip = a.hostAddress ?: continue
                        val bits = if (prefix in 1..30) prefix else 24
                        val base = ip.split(".").map { it.toInt() }.toIntArray()
                        val hostBits = 32 - bits
                        val mask = if (hostBits >= 32) 0 else (-1 shl hostBits)
                        val ipInt = (base[0] shl 24) or (base[1] shl 16) or (base[2] shl 8) or base[3]
                        val net = ipInt and mask
                        return Pair(
                            "${(net shr 24) and 255}.${(net shr 16) and 255}.${(net shr 8) and 255}.${net and 255}",
                            bits
                        )
                    }
                }
            }
        } catch (e: Exception) { }
        return null
    }

    private fun probeTcp(host: String, port: Int, timeoutMs: Int): Boolean {
        var s: Socket? = null
        return try {
            s = Socket()
            s.connect(java.net.InetSocketAddress(InetAddress.getByName(host), port), timeoutMs)
            true
        } catch (e: Exception) { false } finally { try { s?.close() } catch (e: Exception) { } }
    }

    private fun startDiscovery(requestId: String, port: Int) {
        val gen = discoveryGen.incrementAndGet()
        executor.execute {
            val items = JSONArray()
            val seen = mutableSetOf<String>()
            fun emit(phase: String, text: String) {
                val info = JSONObject()
                info.put("requestId", requestId)
                info.put("phase", phase)
                info.put("text", text)
                info.put("items", items)
                info.put("timeLimited", phase != "done")
                js("onLanScan", info)
            }
            try {
                emit("scanning", "Перевіряю поточну мережу…")
                val subnet = localSubnet()
                if (subnet == null) {
                    emit("error", "Не вдалося визначити локальну мережу")
                    return@execute
                }
                val (base, bits) = subnet
                val parts = base.split(".").map { it.toInt() }
                val total = (1 shl (32 - bits)) - 2
                val count = if (total > 0) total else 254
                val found = Collections.synchronizedList(mutableListOf<String>())
                val workers = 16
                var i = 1
                while (i <= count && i < 255) {
                    if (gen != discoveryGen.get()) return@execute
                    val batch = (i until minOf(i + workers, count + 1)).toList()
                    val threads = batch.map { h ->
                        val host = "${parts[0]}.${parts[1]}.${parts[2]}.$h"
                        Thread { if (probeTcp(host, port, 450)) found.add(host) }
                    }
                    threads.forEach { it.start() }
                    threads.forEach { it.join() }
                    i += workers
                }
                for (host in ArrayList(found)) {
                    if (!seen.add(host)) continue
                    val item = JSONObject()
                    item.put("host", host)
                    item.put("ip", host)
                    item.put("kind", "possible")
                    item.put("name", "")
                    item.put("source", "tcp")
                    items.put(item)
                }
                emit("done", "Пошук завершено")
            } catch (e: Exception) {
                emit("error", e.message ?: "Помилка пошуку")
            }
        }
    }

    // ----------------------------------------------------------------- QR ----

    private fun scanCloudQr() {
        try {
            startActivityForResult(Intent(this, QrScanActivity::class.java), qrRequest)
        } catch (e: Exception) {
            js("onDeyeQr", JSONObject().put("error", "Не вдалося відкрити камеру"))
        }
    }

    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode != qrRequest) return
        if (resultCode != RESULT_OK) {
            val text = data?.getStringExtra(QrScanActivity.EXTRA_ERROR) ?: ""
            if (text.isEmpty()) js("onDeyeQr", JSONObject().put("cancelled", true))
            else js("onDeyeQr", JSONObject().put("error", text))
            return
        }
        applyQr(data?.getStringExtra(QrScanActivity.EXTRA_RESULT) ?: "")
    }

    private fun applyQr(raw: String) {
        val payload = try {
            QrConfig.parse(raw)
        } catch (e: Exception) {
            js("onDeyeQr", JSONObject().put("error", e.message ?: "Некоректний QR-код"))
            return
        }
        if (payload.version == 2) {
            pairWithCode(payload)
            return
        }
        // v1 keeps a password inside the QR code: accepted, but with a warning.
        prefs.edit()
            .putString("mqtt_host", payload.host)
            .putString("mqtt_port", payload.port.toString())
            .putString("mqtt_device", payload.deviceId)
            .putString("mqtt_topic_prefix", payload.topicPrefix)
            .putString("mqtt_user", payload.legacyUser)
            .putBoolean("mqtt_tls", payload.tls)
            .putString("source_kind", "mqtt")
            .putString("source_forced", SourceSelector.FORCE_CLOUD)
            .apply()
        store.secrets.put("mqtt_pass", payload.legacyPassword)
        js("onDeyeQr", qrSummary(payload, payload.legacyUser, payload.hasPassword()))
        js("onQrWarning", JSONObject().put("text", "QR містить пароль плати. Згенеруй QR v2 без пароля."))
        postConn("connecting", "Підключаюсь до брокера MQTT…")
        beginLink()
    }

    private fun pairWithCode(payload: QrPayload) {
        val base = str("pair_base")
        if (base.isEmpty()) {
            js(
                "onDeyeQr",
                JSONObject().put("error", "QR v2: не задано адресу сервера. Введи її в екрані «Зв'язок».")
            )
            return
        }
        postConn("connecting", "Спарюю з платою…")
        Thread {
            val answer = PairingClient.pair(base, payload.code, payload.deviceId, packageName)
            if (answer.has("error")) {
                val text = answer.optString("error")
                LinkState.fail(text, answer.optString("kind", NetError.OTHER))
                js("onDeyeQr", JSONObject().put("error", text))
                postConn("error", text)
                return@Thread
            }
            store.secrets.put("mqtt_pass", answer.optString("password"))
            store.secrets.put("pair_token", payload.code)
            prefs.edit()
                .putString("mqtt_host", payload.host)
                .putString("mqtt_port", payload.port.toString())
                .putString("mqtt_device", payload.deviceId)
                .putString("mqtt_topic_prefix", payload.topicPrefix)
                .putString("mqtt_user", answer.optString("user"))
                .putBoolean("mqtt_tls", payload.tls)
                .putString("source_kind", "mqtt")
                .putString("source_forced", SourceSelector.FORCE_CLOUD)
                .putString("pair_expires_at", answer.optString("expires_at"))
                .apply()
            js("onDeyeQr", qrSummary(payload, answer.optString("user"), true))
            postConn("connecting", "Права отримано (тільки читання). Підключаюсь…")
            runOnUiThread { beginLink() }
        }.start()
    }

    private fun qrSummary(payload: QrPayload, user: String, hasPassword: Boolean): JSONObject =
        JSONObject()
            .put("host", payload.host)
            .put("port", payload.port)
            .put("device", payload.deviceId)
            .put("user", user)
            .put("hasPassword", hasPassword)
            .put("topicPrefix", payload.topicPrefix)
            .put("tls", payload.tls)
            .put("version", payload.version)

    // ------------------------------------------------------------- bridge ----

    private fun openUrl(url: String) {
        if (url.isEmpty()) return
        try {
            startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url)))
        } catch (e: Exception) { }
    }

    private fun openAppSettings() {
        try {
            val intent = Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:$packageName"))
            startActivity(intent)
        } catch (e: Exception) { }
    }

    private fun setBoardHost(o: JSONObject?): String {
        val host = (o?.optString("host", "") ?: "").trim()
            .replace(Regex("^[a-zA-Z]+://"), "")
            .substringBefore("/")
            .substringBefore(":")
        if (host.isEmpty()) return JSONObject().put("error", "Порожня адреса").toString()
        val port = (o?.optString("port", "80") ?: "80").trim().ifEmpty { "80" }
        val portValue = port.toIntOrNull() ?: 0
        if (portValue !in 1..65535) return JSONObject().put("error", "Порт поза діапазоном 1..65535").toString()
        prefs.edit()
            .putString("board_host", host)
            .putString("board_port", portValue.toString())
            .putString("source_kind", "board")
            .putString("source_forced", SourceSelector.FORCE_LOCAL)
            .apply()
        beginLink()
        return JSONObject().put("ok", true).toString()
    }

    inner class Bridge {
        @JavascriptInterface
        fun call(method: String, argsJson: String): String {
            val args = try { JSONArray(argsJson) } catch (e: Exception) { JSONArray() }
            return try {
                when (method) {
                    "connect" -> { startDirect(args.optJSONObject(0)); "" }
                    "disconnect" -> { stopAll(); "" }
                    "hubConfig" -> configJson().toString()
                    "hubSave" -> saveConfig(args.optJSONObject(0))
                    "hubConnect" -> { connectHub(); "" }
                    "refresh" -> { refreshAsync(); "" }
                    "resumeMonitoring" -> { startPolling(); "" }
                    "pauseMonitoring" -> { stopPolling(); "" }
                    "openExternal" -> { openUrl(args.optString(0)); "" }
                    "openSettings" -> { openAppSettings(); "" }
                    "linkStatus" -> {
                        val version = appVersion()
                        val hasSettings = str("board_host").isNotEmpty() || str("mqtt_host").isNotEmpty() ||
                            str("direct_host").isNotEmpty()
                        LinkState.status(version.first, version.second, str("pair_base"), hasSettings).toString()
                    }
                    "diagReport" -> {
                        val version = appVersion()
                        LinkState.report(version.first, version.second)
                    }
                    "exportSettings" -> store.exportText()
                    "importSettings" -> store.importText(args.optString(0)).toString()
                    "setPairBase" -> {
                        prefs.edit().putString("pair_base", args.optString(0).trim()).apply()
                        publishStatus()
                        ""
                    }
                    "setBoardHost" -> setBoardHost(args.optJSONObject(0))
                    "discover" -> {
                        val o = args.optJSONObject(0)
                        val port = o?.optString("port", "80")?.toIntOrNull() ?: 80
                        startDiscovery(o?.optString("requestId", "") ?: "", port)
                        ""
                    }
                    "stopDiscovery" -> { discoveryGen.incrementAndGet(); "" }
                    "scanWifi" -> {
                        val o = args.optJSONObject(0)
                        val info = JSONObject()
                            .put("requestId", o?.optString("requestId", "") ?: "")
                            .put("phase", "done")
                            .put("text", "Пошук Wi-Fi недоступний у цій збірці")
                            .put("items", JSONArray())
                            .put("updated", false)
                        js("onWifiScan", info)
                        ""
                    }
                    "mqttCmd" -> {
                        val o = args.optJSONObject(0)
                        val command = o?.optString("command", "") ?: ""
                        val params = if (o != null && o.has("params")) o.opt("params").toString() else "{}"
                        sendMqttCommand(command, params)
                    }
                    "scanQr" -> { scanCloudQr(); "" }
                    else -> ""
                }
            } catch (e: Exception) {
                ""
            }
        }
    }
}
