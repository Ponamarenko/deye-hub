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
import java.io.BufferedReader
import java.io.BufferedWriter
import java.io.InputStreamReader
import java.io.OutputStreamWriter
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
import com.google.mlkit.vision.barcode.common.Barcode
import com.google.mlkit.vision.codescanner.GmsBarcodeScannerOptions
import com.google.mlkit.vision.codescanner.GmsBarcodeScanning

class MainActivity : Activity() {

    private lateinit var web: WebView
    private lateinit var prefs: SharedPreferences
    private val handler = Handler(Looper.getMainLooper())
    private var polling = false
    private var appReadySent = false
    private val discoveryGen = AtomicLong(0)
    private val executor = Executors.newFixedThreadPool(4)
    // One long-lived MQTT session: a new connection every poll would hit the
    // broker connection limits and delay every update by a full handshake.
    @Volatile private var mqttSessionRunning = false
    @Volatile private var mqttSocket: Socket? = null
    private val mqttSessionGen = AtomicLong(0)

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
        stopMqttSession()
        discoveryGen.incrementAndGet()
        try { web.destroy() } catch (e: Exception) { }
        executor.shutdownNow()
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

    private fun js(fn: String, payload: JSONObject) {
        runOnUiThread {
            web.evaluateJavascript("if(window.$fn)window.$fn($payload);", null)
        }
    }

    private fun sourceKind(): String = prefs.getString("source_kind", "board") ?: "board"

    private fun saveSourceKind(kind: String) {
        prefs.edit().putString("source_kind", kind).apply()
    }

    // ---------------------------------------------------------------- MQTT ----
    // Minimal MQTT 3.1.1 client over a plain socket (no extra library):
    // CONNECT, SUBSCRIBE deye/<device>/telemetry, PINGREQ keepalive.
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
        val out = java.io.ByteArrayOutputStream()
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
        val out = java.io.ByteArrayOutputStream()
        out.write((bytes.size shr 8) and 255)
        out.write(bytes.size and 255)
        out.write(bytes)
        return out.toByteArray()
    }

    private fun mqttSession(deviceId: String, topic: String, gen: Long): Boolean {
        val host = prefs.getString("mqtt_host", "") ?: ""
        val port = prefs.getString("mqtt_port", "8883")?.toIntOrNull() ?: 8883
        val user = prefs.getString("mqtt_user", "") ?: ""
        val pass = prefs.getString("mqtt_pass", "") ?: ""
        if (host.isEmpty()) { postConn("error", "MQTT: не задан адрес брокера"); return false }
        var socket: Socket? = null
        try {
            socket = if (prefs.getBoolean("mqtt_tls", true)) {
                val ssl = (SSLSocketFactory.getDefault() as SSLSocketFactory)
                    .createSocket(host, port) as SSLSocket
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
            val rawOut = socket.getOutputStream()
            val input = socket.getInputStream()
            fun send(bytes: ByteArray) {
                rawOut.write(bytes)
                rawOut.flush()
            }
            // CONNECT variable header + payload
            val vh = java.io.ByteArrayOutputStream()
            vh.write(mqttLengthPrefixed("MQTT"))
            vh.write(4) // protocol level 3.1.1
            var flags = 0x02 // clean session
            if (user.isNotEmpty()) flags = flags or 0x80
            if (pass.isNotEmpty()) flags = flags or 0x40
            vh.write(flags)
            vh.write(0); vh.write(60) // keepalive 60 s
            val payload = java.io.ByteArrayOutputStream()
            payload.write(mqttLengthPrefixed("deye-shell-" + deviceId))
            if (user.isNotEmpty()) payload.write(mqttLengthPrefixed(user))
            if (pass.isNotEmpty()) payload.write(mqttLengthPrefixed(pass))
            vh.write(payload.toByteArray())
            send(mqttPacket(1, 0, vh.toByteArray()))
            val connack = mqttReadPacket(input) ?: throw IllegalStateException("no CONNACK")
            if (connack.first shr 4 != 2) throw IllegalStateException("bad CONNACK type")
            if (connack.second.size < 2 || connack.second[1].toInt() != 0) {
                throw IllegalStateException("MQTT refused, code " + (connack.second.getOrElse(1) { -1 }))
            }
            // SUBSCRIBE topic QoS 0, packet id 1
            val sub = java.io.ByteArrayOutputStream()
            sub.write(0); sub.write(1)
            sub.write(mqttLengthPrefixed(topic))
            sub.write(0)
            send(mqttPacket(8, 2, sub.toByteArray()))
            postConn("connected", "Підключено (MQTT)")
            var lastPing = System.currentTimeMillis()
            while (mqttSessionRunning && gen == mqttSessionGen.get()) {
                if (System.currentTimeMillis() - lastPing > 30000) {
                    send(mqttPacket(12, 0, ByteArray(0)))
                    lastPing = System.currentTimeMillis()
                }
                val pkt = try { mqttReadPacket(input) } catch (e: java.net.SocketTimeoutException) { continue } ?: break
                val type = pkt.first shr 4 and 15
                when (type) {
                    9 -> { } // SUBACK
                    3 -> { // PUBLISH
                        val body = pkt.second
                        if (body.size >= 2) {
                            val topicLen = ((body[0].toInt() and 255) shl 8) or (body[1].toInt() and 255)
                            val start = 2 + topicLen
                            if (start < body.size) {
                                val text = String(body, start, body.size - start, StandardCharsets.UTF_8)
                                handleMqttPayload(deviceId, text)
                                continue
                            }
                        }
                    }
                    13 -> { } // PINGRESP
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

    // ------------------------------------------------------------ Discovery ----
    private fun localSubnet(): Pair<String, Int>? {
        try {
            val ifaces = Collections.list(NetworkInterface.getNetworkInterfaces())
            for (iface in ifaces) {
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
                        val b0 = (net shr 24) and 255; val b1 = (net shr 16) and 255
                        val b2 = (net shr 8) and 255; val b3 = net and 255
                        return Pair("$b0.$b1.$b2.$b3", bits)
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

    private fun httpGetStatusSafe(url: String, timeoutMs: Int = 3500): String {
        return try {
            val conn = (URL(url).openConnection() as HttpURLConnection).apply {
                connectTimeout = timeoutMs; readTimeout = timeoutMs; requestMethod = "GET"
            }
            val code = conn.responseCode
            val stream = if (code in 200..299) conn.inputStream else conn.errorStream
            val body = stream?.bufferedReader()?.use { it.readText() } ?: ""
            conn.disconnect()
            if (code in 200..299) body else ""
        } catch (e: Exception) { "" }
    }

    private fun parseSerial(text: String): String {
        val patterns = listOf(
            Regex("""cover_mid\s*[=:]\s*["']?(\d{1,10})"""),
            Regex("""webdata_sn\s*[=:]\s*["']?(\d{1,10})"""),
            Regex("""(?:logger|device|serial)[_ ]?(?:sn|serial)\s*[=:]\s*["']?(\d{1,10})""", RegexOption.IGNORE_CASE)
        )
        for (p in patterns) {
            val m = p.find(text) ?: continue
            val v = m.groupValues[1]
            val n = v.toLongOrNull() ?: continue
            if (n in 1..4294967295L) return v
        }
        return ""
    }

    private fun startDiscovery(requestId: String, port: Int) {
        val gen = discoveryGen.incrementAndGet()
        executor.execute {
            val items = JSONArray(); val seen = mutableSetOf<String>()
            fun emit(itemsArr: JSONArray, phase: String, text: String) {
                val info = JSONObject()
                info.put("requestId", requestId); info.put("phase", phase); info.put("text", text)
                info.put("items", itemsArr); info.put("timeLimited", phase != "done")
                js("onLanScan", info)
            }
            try {
                emit(items, "scanning", "Перевіряю поточну мережу…")
                val subnet = localSubnet()
                if (subnet == null) {
                    val info = JSONObject(); info.put("requestId", requestId); info.put("phase", "error")
                    info.put("text", "Не вдалося визначити локальну мережу"); info.put("items", items)
                    js("onLanScan", info); return@execute
                }
                val (base, bits) = subnet
                val parts = base.split(".").map { it.toInt() }
                val total = (1 shl (32 - bits)) - 2
                val count = if (total > 0) total else 254
                val startHost = if (bits >= 24) 1 else 1
                // UDP broadcast 48899 (Solarman discovery), best effort, short.
                try {
                    val ds = DatagramSocket()
                    ds.soTimeout = 700; ds.broadcast = true
                    val probe = "AT+YZVER".toByteArray(StandardCharsets.UTF_8)
                    val bcast = InetAddress.getByName("${parts[0]}.${parts[1]}.${parts[2]}.255")
                    ds.send(DatagramPacket(probe, probe.size, bcast, 48899))
                    val buf = ByteArray(256)
                    val pkt = DatagramPacket(buf, buf.size)
                    try {
                        ds.receive(pkt)
                        val host = pkt.address.hostAddress ?: ""
                        if (host.isNotEmpty() && seen.add(host)) {
                            val text = String(pkt.data, 0, pkt.length, StandardCharsets.UTF_8)
                            val item = JSONObject()
                            item.put("host", host); item.put("ip", host); item.put("kind", "possible")
                            item.put("name", text.trim()); item.put("source", "udp")
                            val serial = parseSerial(text); if (serial.isNotEmpty()) item.put("serial", serial)
                            items.put(item)
                        }
                    } catch (e: Exception) { }
                    ds.close()
                } catch (e: Exception) { }
                // TCP probe of the chosen port, sequential in small groups via threads.
                val found = Collections.synchronizedList(mutableListOf<String>())
                val workers = 16
                var i = startHost
                while (i <= count && i < startHost + 254) {
                    if (gen != discoveryGen.get()) return@execute
                    val batch = (i until minOf(i + workers, count + 1)).toList()
                    val threads = batch.map { h ->
                        val host = "${parts[0]}.${parts[1]}.${parts[2]}.$h"
                        Thread {
                            if (probeTcp(host, port, 450)) found.add(host)
                        }
                    }
                    threads.forEach { it.start() }
                    threads.forEach { it.join() }
                    i += workers
                }
                for (host in ArrayList(found)) {
                    if (!seen.add(host)) continue
                    var serial = ""; var kind = "possible"; var name = ""
                    for (path in listOf("/status", "/api/live", "/status.html", "/")) {
                        val body = httpGetStatusSafe("http://$host$path")
                        if (body.isEmpty()) continue
                        val fromStatus = try {
                            val o = JSONObject(body)
                            when {
                                o.has("logger_sn") && o.optLong("logger_sn", 0) > 0 -> o.optLong("logger_sn").toString()
                                o.has("fields") -> { val s = o.optJSONObject("fields")?.optString("serial_number", "") ?: ""; s }
                                else -> ""
                            }
                        } catch (e: Exception) { "" }
                        serial = if (fromStatus.isNotEmpty()) fromStatus else parseSerial(body)
                        if (serial.isNotEmpty()) break
                    }
                    if (serial.isNotEmpty()) { kind = "logger" }
                    val item = JSONObject()
                    item.put("host", host); item.put("ip", host); item.put("kind", kind)
                    item.put("name", name); item.put("source", "tcp")
                    if (serial.isNotEmpty()) item.put("serial", serial)
                    items.put(item)
                }
                emit(items, "done", "Пошук завершено")
            } catch (e: Exception) {
                val info = JSONObject(); info.put("requestId", requestId); info.put("phase", "error")
                info.put("text", e.message ?: "Discovery error"); info.put("items", items)
                js("onLanScan", info)
            }
        }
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
        val kind = sourceKind()
        if (kind == "mqtt") { startMqttSession(); return }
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
            var serial = ""
            try {
                val n = status.optLong("logger_sn", 0)
                if (n > 0) serial = n.toString() else serial = status.optString("logger_sn", "")
            } catch (e: Exception) { serial = status.optString("logger_sn", "") }
            if (serial.isEmpty() || serial == "0") serial = prefs.getString("serial", "") ?: ""
            if (serial.isNotEmpty() && serial != "0") prefs.edit().putString("serial", serial).apply()

            val stale = live.optBoolean("stale", false)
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
            val rawGc = fields.opt("grid_connected")
            val gridConnected: Boolean? = when (rawGc) {
                is Boolean -> rawGc
                is String -> rawGc == "on" || rawGc == "true"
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
            if (gridConnected == null) telemetry.put("gridConnected", JSONObject.NULL) else telemetry.put("gridConnected", gridConnected)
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

    private fun startMqttSession() {
        if (mqttSessionRunning) return
        mqttSessionRunning = true
        val gen = mqttSessionGen.incrementAndGet()
        Thread {
            var backoff = 2000L
            while (mqttSessionRunning && gen == mqttSessionGen.get()) {
                val deviceId = prefs.getString("mqtt_device", "") ?: ""
                if (deviceId.isEmpty()) { postConn("error", "MQTT: не задан Device ID"); break }
                val topicPrefix = prefs.getString("mqtt_topic_prefix", "deye") ?: "deye"
                val ok = mqttSession(deviceId, "$topicPrefix/$deviceId/telemetry", gen)
                if (!mqttSessionRunning || gen != mqttSessionGen.get()) break
                if (!ok) {
                    try { Thread.sleep(backoff) } catch (e: InterruptedException) { break }
                    backoff = minOf(backoff * 2, 30000L)
                } else backoff = 2000L
            }
        }.start()
    }

    private fun stopMqttSession() {
        mqttSessionRunning = false
        mqttSessionGen.incrementAndGet()
        try { mqttSocket?.close() } catch (e: Exception) { }
        mqttSocket = null
    }

    private fun postConn(kind: String, text: String) {
        val c = JSONObject(); c.put("kind", kind); c.put("text", text)
        runOnUiThread { web.evaluateJavascript("if(window.onConnectionStatus)window.onConnectionStatus($c);", null) }
    }

    private fun handleMqttPayload(deviceId: String, payload: String) {
                    try {
                        val root = JSONObject(payload)
                        val tele = root.optJSONObject("telemetry") ?: root
                        val pvObj = tele.optJSONObject("pv")
                        var pv: Any? = tele.opt("pv_power")
                        if (pv == null || pv === JSONObject.NULL) {
                            if (pvObj != null) {
                                var sum = 0.0; var has = false
                                for (k in listOf("pv1_w", "pv2_w", "pv3_w")) if (!pvObj.isNull(k)) { sum += pvObj.optDouble(k, 0.0); has = true }
                                pv = if (has) sum else JSONObject.NULL
                            } else pv = JSONObject.NULL
                        }
                        fun nestedNum(obj: JSONObject?, key: String): Any {
                            if (obj == null || obj.isNull(key)) return JSONObject.NULL
                            return obj.opt(key)
                        }
                        val gridObj = tele.optJSONObject("grid")
                        val batObj = tele.optJSONObject("battery")
                        val loadObj = tele.optJSONObject("load")
                        val gridVal: Any = when {
                            !tele.isNull("grid_power") -> tele.opt("grid_power")
                            gridObj != null && !gridObj.isNull("power_w") -> gridObj.opt("power_w")
                            else -> JSONObject.NULL
                        }
                        val loadVal: Any = when {
                            !tele.isNull("load_power") -> tele.opt("load_power")
                            loadObj != null && !loadObj.isNull("power_w") -> loadObj.opt("power_w")
                            else -> JSONObject.NULL
                        }
                        val batVal: Any = when {
                            !tele.isNull("battery_power") -> tele.opt("battery_power")
                            batObj != null && !batObj.isNull("power_w") -> batObj.opt("power_w")
                            else -> JSONObject.NULL
                        }
                        val socVal: Any = when {
                            !tele.isNull("battery_soc") -> tele.opt("battery_soc")
                            batObj != null && !batObj.isNull("soc") -> batObj.opt("soc")
                            else -> JSONObject.NULL
                        }
                        val now = System.currentTimeMillis()
                        val telemetry = JSONObject()
                        telemetry.put("serial", deviceId)
                        telemetry.put("profile", "auto")
                        telemetry.put("pv", pv)
                        telemetry.put("grid", gridVal)
                        telemetry.put("load", loadVal)
                        telemetry.put("battery", batVal)
                        telemetry.put("soc", socVal)
                        telemetry.put("gridConnected", JSONObject.NULL)
                        telemetry.put("stateCode", 2)
                        telemetry.put("gridVoltage", nestedNum(gridObj, "voltage_v"))
                        telemetry.put("batteryVoltage", nestedNum(batObj, "voltage_v"))
                        telemetry.put("at", now); telemetry.put("updatedAt", now)
                        runOnUiThread {
                            if (!appReadySent) { appReadySent = true; val info = JSONObject(); info.put("serial", deviceId); info.put("host", "mqtt://" + (prefs.getString("mqtt_host", "") ?: "")); info.put("profile", "auto"); info.put("label", ""); web.evaluateJavascript("if(window.onAppReady)window.onAppReady($info);", null) }
                            web.evaluateJavascript("if(window.onTelemetry)window.onTelemetry($telemetry);", null)
                            val c = JSONObject(); c.put("kind", "connected"); c.put("text", "Підключено (MQTT)")
                            web.evaluateJavascript("if(window.onConnectionStatus)window.onConnectionStatus($c);", null)
                        }
                    } catch (e: Exception) {
                        val c = JSONObject(); c.put("kind", "error"); c.put("text", "MQTT: " + (e.message ?: ""))
                        runOnUiThread { web.evaluateJavascript("if(window.onConnectionStatus)window.onConnectionStatus($c);", null) }
                    }
    }

    private fun getBaseUrl(): String {
        val kind = try { prefs.getString("source_kind", "board") ?: "board" } catch (e: Exception) { "board" }
        if (kind == "inverter-direct") {
            val h = prefs.getString("direct_host", "") ?: ""
            if (h.isNotEmpty()) return if (h.startsWith("http")) h else "http://$h"
        }
        return prefs.getString("base_url", "http://192.168.25.136") ?: "http://192.168.25.136"
    }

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

    private fun scanCloudQr() {
        runOnUiThread {
            val options = GmsBarcodeScannerOptions.Builder()
                .setBarcodeFormats(Barcode.FORMAT_QR_CODE)
                .enableAutoZoom()
                .build()
            GmsBarcodeScanning.getClient(this, options).startScan()
                .addOnSuccessListener { barcode ->
                    try {
                        val raw = barcode.rawValue ?: throw IllegalArgumentException("QR-код пуст")
                        val cfg = JSONObject(raw)
                        if (cfg.optInt("v", -1) != 1) throw IllegalArgumentException("Неподдерживаемая версия QR")
                        val host = cfg.optString("h", "").trim()
                        val port = cfg.optInt("p", 0)
                        val device = cfg.optString("d", "").trim()
                        val topicPrefix = cfg.optString("t", "deye").trim()
                        val username = cfg.optString("u", "")
                        val password = cfg.optString("pw", "")
                        val tls = cfg.optBoolean("tls", true)
                        if (host.isEmpty() || host.contains("/") || host.contains("://")) throw IllegalArgumentException("Некорректный адрес брокера")
                        if (port !in 1..65535) throw IllegalArgumentException("Некорректный порт")
                        if (device.isEmpty() || device.length > 128) throw IllegalArgumentException("Некорректный Client ID")
                        if (!topicPrefix.matches(Regex("[A-Za-z0-9_/-]{1,64}"))) throw IllegalArgumentException("Некорректный префикс MQTT-топика")
                        prefs.edit()
                            .putString("mqtt_host", host)
                            .putString("mqtt_port", port.toString())
                            .putString("mqtt_device", device)
                            .putString("mqtt_topic_prefix", topicPrefix)
                            .putString("mqtt_user", username)
                            .putString("mqtt_pass", password)
                            .putBoolean("mqtt_tls", tls)
                            .apply()
                        val safe = JSONObject()
                            .put("host", host)
                            .put("port", port)
                            .put("device", device)
                            .put("user", username)
                            .put("topicPrefix", topicPrefix)
                            .put("tls", tls)
                        js("onCloudQrImported", safe)
                    } catch (e: Exception) {
                        js("onCloudQrError", JSONObject().put("message", e.message ?: "Неверный QR-код"))
                    }
                }
                .addOnFailureListener { error ->
                    js("onCloudQrError", JSONObject().put("message", error.message ?: "Не удалось прочитать QR-код"))
                }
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
                "roleAccess" -> "{\"allowed\":true,\"role\":\"${if (args.length() > 0) args.optString(0) else "expert"}\"}"
                "unlockExpert" -> "{\"unlocked\":true,\"profile\":\"auto\",\"serial\":\"${prefs.getString("serial", "") ?: ""}\",\"epoch\":${System.currentTimeMillis()},\"text\":\"\"}"
                "discover" -> {
                    val portStr = if (args.length() > 0) args.optString(0) else "8899"
                    val reqId = if (args.length() > 1) args.optString(1) else ""
                    this@MainActivity.startDiscovery(reqId, portStr.toIntOrNull() ?: 8899)
                    ""
                }
                "stopDiscovery" -> { this@MainActivity.discoveryGen.incrementAndGet(); "" }
                "scanWifi" -> {
                    val reqId = if (args.length() > 0) args.optString(0) else ""
                    val info = JSONObject(); info.put("requestId", reqId); info.put("phase", "done")
                    info.put("text", "Wi-Fi scan unavailable in this build"); info.put("items", JSONArray()); info.put("updated", false)
                    js("onWifiScan", info)
                    ""
                }
                "connect" -> {
                    val formStr = if (args.length() > 0) args.optString(0) else ""
                    this@MainActivity.stopMqttSession()
                    try {
                        val form = JSONObject(formStr)
                        val transport = form.optString("transport", "")
                        val kind = when (transport) {
                            "mqtt" -> "mqtt"
                            "board", "deye-board" -> "board"
                            "inverter-direct", "modbus-tcp" -> "inverter-direct"
                            else -> "board"
                        }
                        saveSourceKind(kind)
                        val host = form.optString("host", "")
                        if (host.isNotEmpty()) {
                            var h = host.trim()
                            if (kind == "mqtt") {
                                val portPart = form.optString("port", "")
                                val mqttHost = h.removePrefix("mqtt://").removePrefix("mqtts://").removePrefix("tcp://").substringBefore(":")
                                val editor = prefs.edit()
                                    .putString("mqtt_host", mqttHost)
                                    .putString("mqtt_port", if (portPart.isNotEmpty()) portPart else "8883")
                                    .putString("mqtt_device", form.optString("deviceId", form.optString("serial", "")))
                                    .putString("mqtt_user", form.optString("mqttUsername", prefs.getString("mqtt_user", "") ?: ""))
                                    .putString("mqtt_topic_prefix", form.optString("mqttTopicPrefix", prefs.getString("mqtt_topic_prefix", "deye") ?: "deye"))
                                    .putBoolean("mqtt_tls", form.optBoolean("mqttTls", prefs.getBoolean("mqtt_tls", true)))
                                // An empty password field keeps the saved one.
                                if (form.has("mqttPassword")) editor.putString("mqtt_pass", form.optString("mqttPassword", ""))
                                editor.apply()
                            } else if (kind == "inverter-direct") {
                                prefs.edit().putString("direct_host", h).apply()
                                if (!h.startsWith("http")) h = "http://$h"
                                setBaseUrl(h)
                            } else {
                                if (!h.startsWith("http")) h = "http://$h"
                                setBaseUrl(h)
                            }
                        }
                        val portStr2 = form.optString("port", "")
                        if (kind != "mqtt" && portStr2.isNotEmpty() && host.isNotEmpty()) {
                            // keep base as host only; port is for direct modbus/inverter mode
                            prefs.edit().putString("direct_port", portStr2).apply()
                        }
                        val serial = form.optString("serial", "")
                        if (serial.isNotEmpty()) prefs.edit().putString("serial", serial).apply()
                        appReadySent = false
                    } catch (e: Exception) { }
                    this@MainActivity.refreshAsync()
                    ""
                }
                "scanCloudQr" -> { this@MainActivity.scanCloudQr(); "" }
                "getSourceKind" -> sourceKind()
                "getMqttConfig" -> {
                    JSONObject()
                        .put("host", prefs.getString("mqtt_host", "") ?: "")
                        .put("port", prefs.getString("mqtt_port", "8883") ?: "8883")
                        .put("device", prefs.getString("mqtt_device", "") ?: "")
                        .put("user", prefs.getString("mqtt_user", "") ?: "")
                        .put("topicPrefix", prefs.getString("mqtt_topic_prefix", "deye") ?: "deye")
                        .put("hasPassword", (prefs.getString("mqtt_pass", "") ?: "").isNotEmpty())
                        .put("tls", prefs.getBoolean("mqtt_tls", true))
                        .toString()
                }
                "resumeMonitoring" -> { this@MainActivity.refreshAsync(); "" }
                "pauseMonitoring" -> ""
                "disconnect" -> ""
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
