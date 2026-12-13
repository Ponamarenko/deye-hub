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
import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.HttpURLConnection
import java.net.Inet4Address
import java.net.InetAddress
import java.net.NetworkInterface
import java.net.Socket
import java.net.URL
import java.nio.charset.StandardCharsets
import java.util.Collections
import java.util.concurrent.Executors
import java.util.concurrent.atomic.AtomicLong
import javax.net.ssl.SSLSocket
import javax.net.ssl.SSLSocketFactory

/**
 * Shell around the TEXHIKA web app.
 *
 * The TEXHIKA files in assets/ are the ones from the published APK
 * (0.9.27-alpha build 58) and stay unchanged. This activity only:
 *  - serves assets over https for the WebView;
 *  - injects assets/deye-hub-extras.js, which adds the Deye Hub dialog
 *    and the window.Native methods the shell can answer;
 *  - reads data from the Deye Hub board over HTTP or from an MQTT broker
 *    and pushes it to the web app (onAppReady / onTelemetry /
 *    onConnectionStatus).
 * Modbus stays read-only: no inverter write is sent.
 */
class MainActivity : Activity() {

    private lateinit var web: WebView
    private lateinit var prefs: SharedPreferences
    private val handler = Handler(Looper.getMainLooper())
    private var polling = false
    private var appReadySent = false
    private var injectFallback = false
    private val discoveryGen = AtomicLong(0)
    private val executor = Executors.newFixedThreadPool(4)
    private var direct: DirectLink? = null
    private val qrRequest = 4711

    // One long-lived MQTT session instead of a new connection per poll.
    @Volatile private var mqttSessionRunning = false
    @Volatile private var mqttSocket: Socket? = null
    private val mqttSessionGen = AtomicLong(0)

    private val assetLoader: WebViewAssetLoader by lazy {
        WebViewAssetLoader.Builder()
            .addPathHandler("/assets/", WebViewAssetLoader.AssetsPathHandler(this))
            .build()
    }

    private val extrasJs: String by lazy {
        assets.open("deye-hub-extras.js").bufferedReader().use { it.readText() }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        prefs = getSharedPreferences("shell", MODE_PRIVATE)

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
                if (injectFallback) {
                    try { web.evaluateJavascript(extrasJs, null) } catch (e: Exception) { }
                }
            }

            override fun onPageFinished(view: WebView?, url: String?) {
                super.onPageFinished(view, url)
                if (injectFallback) {
                    try { web.evaluateJavascript(extrasJs, null) } catch (e: Exception) { }
                }
                appReadySent = false
                if (sourceKind() == "direct") {
                    resumeDirect()
                } else {
                    startPolling()
                    refreshAsync()
                }
            }
        }
        web.addJavascriptInterface(Bridge(), "DeyeHubNative")
        web.addJavascriptInterface(Bridge(), "DeyeHub")

        if (WebViewFeature.isFeatureSupported(WebViewFeature.DOCUMENT_START_SCRIPT)) {
            try {
                WebViewCompat.addDocumentStartJavaScript(web, extrasJs, setOf("*"))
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
        try { web.destroy() } catch (e: Exception) { }
        executor.shutdownNow()
        super.onDestroy()
    }

    // --------------------------------------------------------------- state ----

    private fun str(key: String, def: String = ""): String = prefs.getString(key, def) ?: def

    private fun sourceKind(): String = str("source_kind", "none")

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
        val c = JSONObject().put("kind", kind).put("text", text)
        js("onConnectionStatus", c)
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
            .put("hasPassword", str("mqtt_pass").isNotEmpty())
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
        val e = prefs.edit().putString("source_kind", kind)
        if (kind == "mqtt") {
            e.putString("mqtt_host", host)
            e.putString("mqtt_port", port.ifEmpty { "8883" })
            e.putString("mqtt_device", device)
            e.putString("mqtt_user", o.optString("user"))
            e.putString("mqtt_topic_prefix", o.optString("topicPrefix").ifEmpty { "deye" })
            e.putBoolean("mqtt_tls", o.optBoolean("tls", true))
            // An empty password field keeps the saved one.
            if (o.has("password")) e.putString("mqtt_pass", o.optString("password"))
        } else {
            e.putString("board_host", host)
            e.putString("board_port", port.ifEmpty { "80" })
            e.putString("board_device", device)
        }
        e.apply()
        return configJson().toString()
    }

    private fun connectHub() {
        stopDirect()
        stopMqttSession()
        appReadySent = false
        startPolling()
        refreshAsync()
    }

    private fun stopAll() {
        stopPolling()
        stopMqttSession()
        stopDirect()
        prefs.edit().putString("source_kind", "none").apply()
        postConn("idle", "Джерело даних не вибране")
    }

    // Direct link to the logger, for the TEXHIKA connection dialog.
    private fun stopDirect() {
        try { direct?.stop() } catch (e: Exception) { }
        direct = null
    }

    private fun startDirect(form: JSONObject?) {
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
        postConn("connecting", "Підключаюсь до логера…")
        val link = DirectLink { fn, payload -> js(fn, payload) }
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
        stopDirect()
        val link = DirectLink { fn, payload -> js(fn, payload) }
        direct = link
        link.start(form)
    }

    // ---------------------------------------------------------------- data ----

    private fun httpGet(url: String): String {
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

    private fun refreshAsync() {
        when (sourceKind()) {
            "direct" -> direct?.refreshNow()
            "mqtt" -> startMqttSession()
            "board" -> refreshBoardAsync()
            else -> { }
        }
    }

    private fun refreshBoardAsync() {
        val base = boardBase()
        if (base.isEmpty()) {
            postConn("idle", "Не задано адресу плати Deye Hub")
            return
        }
        Thread {
            val statusRaw = httpGet("$base/status")
            val liveRaw = httpGet("$base/api/live")
            val status = try { JSONObject(statusRaw) } catch (e: Exception) { JSONObject() }
            val live = try { JSONObject(liveRaw) } catch (e: Exception) { JSONObject() }

            if (live.has("error") || liveRaw.startsWith("{\"error\"")) {
                postConn("error", live.optString("error", "Немає зв'язку з платою"))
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

            if (!appReadySent) {
                appReadySent = true
                sendAppReady(serial, base, fields.optInt("board_port", 80))
            }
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

    private fun mqttSession(deviceId: String, topic: String, gen: Long): Boolean {
        val host = str("mqtt_host")
        val port = str("mqtt_port", "8883").toIntOrNull() ?: 8883
        val user = str("mqtt_user")
        val pass = str("mqtt_pass")
        if (host.isEmpty()) {
            postConn("error", "MQTT: не задано адресу брокера")
            return false
        }
        var socket: Socket? = null
        try {
            socket = if (prefs.getBoolean("mqtt_tls", true)) {
                val ssl = SSLSocketFactory.getDefault().createSocket(host, port) as SSLSocket
                val params = ssl.sslParameters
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

            fun send(bytes: ByteArray) {
                out.write(bytes)
                out.flush()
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

            val sub = ByteArrayOutputStream()
            sub.write(0)
            sub.write(1)
            sub.write(mqttLengthPrefixed(topic))
            sub.write(0)
            send(mqttPacket(8, 2, sub.toByteArray()))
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
                                handleMqttPayload(deviceId, text)
                            }
                        }
                    }
                    else -> { }
                }
            }
            return true
        } catch (e: Exception) {
            if (mqttSessionRunning && gen == mqttSessionGen.get()) {
                postConn("error", "MQTT: " + (e.message ?: e.javaClass.simpleName))
            }
            return false
        } finally {
            try { socket?.close() } catch (e: Exception) { }
            if (mqttSocket === socket) mqttSocket = null
        }
    }

    private fun startMqttSession() {
        if (mqttSessionRunning) return
        val deviceId = str("mqtt_device")
        if (deviceId.isEmpty()) {
            postConn("error", "MQTT: не задано Device ID")
            return
        }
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
                val ok = mqttSession(deviceId, "$prefix/$deviceId/telemetry", gen)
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

            if (!appReadySent) {
                appReadySent = true
                sendAppReady(deviceId, "mqtt://" + str("mqtt_host"), str("mqtt_port", "8883").toIntOrNull() ?: 8883)
            }
            js("onTelemetry", telemetry)
            postConn("connected", "Підключено · MQTT")
        } catch (e: Exception) {
            postConn("error", "MQTT: " + (e.message ?: ""))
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
        try {
            val cfg = JSONObject(raw)
            if (cfg.optInt("v", -1) != 1) throw IllegalArgumentException("Непідтримувана версія QR")
            val host = cfg.optString("h", "").trim()
            val port = cfg.optInt("p", 0)
            val device = cfg.optString("d", "").trim()
            val topicPrefix = cfg.optString("t", "deye").trim()
            val username = cfg.optString("u", "")
            val password = cfg.optString("pw", "")
            val tls = cfg.optBoolean("tls", true)
            if (host.isEmpty() || host.contains("/") || host.contains("://")) throw IllegalArgumentException("Некоректна адреса брокера")
            if (port !in 1..65535) throw IllegalArgumentException("Некоректний порт")
            if (device.isEmpty() || device.length > 128) throw IllegalArgumentException("Некоректний Device ID")
            if (!topicPrefix.matches(Regex("[A-Za-z0-9_/-]{1,64}"))) throw IllegalArgumentException("Некоректний префікс теми")
            prefs.edit()
                .putString("mqtt_host", host)
                .putString("mqtt_port", port.toString())
                .putString("mqtt_device", device)
                .putString("mqtt_topic_prefix", topicPrefix)
                .putString("mqtt_user", username)
                .putString("mqtt_pass", password)
                .putBoolean("mqtt_tls", tls)
                .putString("source_kind", "mqtt")
                .apply()
            val safe = JSONObject()
                .put("host", host)
                .put("port", port)
                .put("device", device)
                .put("user", username)
                .put("hasPassword", password.isNotEmpty())
                .put("topicPrefix", topicPrefix)
                .put("tls", tls)
            js("onDeyeQr", safe)
        } catch (e: Exception) {
            js("onDeyeQr", JSONObject().put("error", e.message ?: "Некоректний QR-код"))
        }
    }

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
                    "scanQr" -> { scanCloudQr(); "" }
                    else -> ""
                }
            } catch (e: Exception) {
                ""
            }
        }
    }
}
