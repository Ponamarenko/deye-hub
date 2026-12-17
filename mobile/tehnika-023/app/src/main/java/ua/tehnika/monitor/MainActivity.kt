package ua.tehnika.monitor

import android.app.Activity
import android.content.Intent
import android.content.SharedPreferences
import android.net.Uri
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.provider.OpenableColumns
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
import java.net.Socket
import java.nio.charset.StandardCharsets
import java.security.KeyStore
import java.security.cert.CertificateFactory
import java.security.cert.X509Certificate
import java.util.concurrent.Executors
import java.util.concurrent.atomic.AtomicLong
import java.util.UUID
import javax.net.ssl.SSLContext
import javax.net.ssl.SSLSocket
import javax.net.ssl.SSLSocketFactory
import javax.net.ssl.TrustManagerFactory

class MainActivity : Activity() {

    private lateinit var web: WebView
    private lateinit var prefs: SharedPreferences
    private val handler = Handler(Looper.getMainLooper())
    private val executor = Executors.newFixedThreadPool(4)
    private val assetLoader: WebViewAssetLoader by lazy {
        WebViewAssetLoader.Builder()
            .addPathHandler("/assets/", WebViewAssetLoader.AssetsPathHandler(this))
            .build()
    }

    private val nativeShimJs: String by lazy {
        assets.open("native-shim.js").bufferedReader().use { it.readText() }
    }
    private val mqttJs: String by lazy {
        assets.open("deye-hub-mqtt.js").bufferedReader().use { it.readText() }
    }

    @Volatile private var mqttSessionRunning = false
    @Volatile private var mqttSocket: Socket? = null
    @Volatile private var mqttOut: OutputStream? = null
    private val mqttWriteLock = Object()
    private val mqttSessionGen = AtomicLong(0)
    private val certPickRequest = 9001
    private val qrScanRequest = 9002
    private val discoveryGen = AtomicLong(0)

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        prefs = getSharedPreferences("tehnika", MODE_PRIVATE)

        web = WebView(this)
        web.settings.javaScriptEnabled = true
        web.settings.domStorageEnabled = true
        web.settings.databaseEnabled = true
        web.settings.mediaPlaybackRequiresUserGesture = false
        web.webViewClient = object : WebViewClient() {
            override fun shouldInterceptRequest(view: WebView, request: WebResourceRequest): WebResourceResponse? =
                assetLoader.shouldInterceptRequest(request.url)
            override fun onPageFinished(view: WebView?, url: String?) {
                super.onPageFinished(view, url)
                val device = str("mqtt_device")
                val info = JSONObject().put("serial", device).put("host", str("mqtt_host")).put("port", str("mqtt_port", "8883"))
                try { web.evaluateJavascript("window.__dh_emitReady && window.__dh_emitReady(" + info.toString() + ");", null) } catch (e: Exception) {}
                if (str("mqtt_host").isNotEmpty() && device.isNotEmpty()) startMqttSession()
            }
        }
        web.addJavascriptInterface(Bridge(), "DeyeHubNative")

        if (WebViewFeature.isFeatureSupported(WebViewFeature.DOCUMENT_START_SCRIPT)) {
            try {
                WebViewCompat.addDocumentStartJavaScript(web, nativeShimJs, setOf("*"))
                WebViewCompat.addDocumentStartJavaScript(web, mqttJs, setOf("*"))
            } catch (e: Exception) {}
        }

        web.loadUrl("https://appassets.androidplatform.net/assets/index.html")
        setContentView(web, ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
    }

    override fun onDestroy() {
        stopMqttSession()
        try { web.destroy() } catch (e: Exception) {}
        executor.shutdownNow()
        super.onDestroy()
    }

    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode == qrScanRequest) {
            if (resultCode == RESULT_OK) {
                val text = data?.getStringExtra("qr") ?: ""
                if (text.isNotEmpty()) {
                    runOnUiThread {
                        try { web.evaluateJavascript("if(window.onMqttQrScanned)window.onMqttQrScanned(" + JSONObject.quote(text) + ");", null) } catch (e: Exception) {}
                    }
                }
            }
            return
        }
        if (requestCode != certPickRequest) return
        if (resultCode != RESULT_OK || data?.data == null) return
        try {
            val uri = data.data!!
            val text = contentResolver.openInputStream(uri)?.use { it.readBytes().toString(Charsets.UTF_8) } ?: ""
            if (text.isNotEmpty()) {
                prefs.edit().putString("mqtt_ca", text).apply()
                runOnUiThread {
                    try { web.evaluateJavascript("if(window.onMqttCertLoaded)window.onMqttCertLoaded(" + JSONObject.quote(text) + ");", null) } catch (e: Exception) {}
                }
            }
        } catch (e: Exception) {}
    }

    private fun str(key: String, def: String = ""): String = prefs.getString(key, def) ?: def

    private fun js(fn: String, payload: JSONObject) {
        runOnUiThread {
            try { web.evaluateJavascript("if(window.$fn)window.$fn($payload);", null) } catch (e: Exception) {}
        }
    }

    private fun emitReady(serial: String) {
        val info = JSONObject().put("serial", serial).put("host", str("mqtt_host")).put("port", str("mqtt_port", "8883"))
        runOnUiThread {
            try { web.evaluateJavascript("if(window.__dh_emitReady)window.__dh_emitReady(" + info.toString() + ");", null) } catch (e: Exception) {}
        }
    }

    private fun emitTelemetry(t: JSONObject) {
        runOnUiThread {
            try { web.evaluateJavascript("if(window.__dh_emitTelemetry)window.__dh_emitTelemetry(" + t.toString() + ");", null) } catch (e: Exception) {}
        }
    }

    private fun emitStatus(kind: String, message: String) {
        val info = JSONObject().put("kind", kind).put("message", message)
        runOnUiThread {
            try { web.evaluateJavascript("if(window.__dh_emitStatus)window.__dh_emitStatus(" + info.toString() + ");", null) } catch (e: Exception) {}
        }
    }

    // ---------------- MQTT ----------------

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

    private fun buildSslSocketFactory(): SSLSocketFactory {
        val pem = str("mqtt_ca")
        return try {
            if (pem.isBlank()) {
                SSLSocketFactory.getDefault() as SSLSocketFactory
            } else {
                val cf = CertificateFactory.getInstance("X.509")
                val certs = cf.generateCertificates(pem.byteInputStream())
                val ks = KeyStore.getInstance(KeyStore.getDefaultType())
                ks.load(null, null)
                var i = 0
                for (c in certs) {
                    ks.setCertificateEntry("ca$i", c as X509Certificate)
                    i++
                }
                val tmf = TrustManagerFactory.getInstance(TrustManagerFactory.getDefaultAlgorithm())
                tmf.init(ks)
                val ctx = SSLContext.getInstance("TLS")
                ctx.init(null, tmf.trustManagers, null)
                ctx.socketFactory
            }
        } catch (e: Exception) {
            SSLSocketFactory.getDefault() as SSLSocketFactory
        }
    }

    private fun mqttSession(prefix: String, deviceId: String, gen: Long): Boolean {
        val host = str("mqtt_host")
        val port = str("mqtt_port", "8883").toIntOrNull() ?: 8883
        val user = str("mqtt_user")
        val pass = str("mqtt_pass")
        if (host.isEmpty()) return false
        var socket: Socket? = null
        try {
            socket = if (prefs.getBoolean("mqtt_tls", true)) {
                val ssl = buildSslSocketFactory().createSocket(host, port) as SSLSocket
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
            mqttOut = out

            fun send(bytes: ByteArray) {
                synchronized(mqttWriteLock) {
                    out.write(bytes)
                    out.flush()
                }
            }

            val vh = ByteArrayOutputStream()
            vh.write(mqttLengthPrefixed("MQTT"))
            vh.write(4)
            var flags = 0x02
            if (user.isNotEmpty()) flags = flags or 0x80
            if (pass.isNotEmpty()) flags = flags or 0x40
            vh.write(flags)
            vh.write(0)
            vh.write(60)
            val payload = ByteArrayOutputStream()
            payload.write(mqttLengthPrefixed("deye-hub-" + deviceId))
            if (user.isNotEmpty()) payload.write(mqttLengthPrefixed(user))
            if (pass.isNotEmpty()) payload.write(mqttLengthPrefixed(pass))
            vh.write(payload.toByteArray())
            send(mqttPacket(1, 0, vh.toByteArray()))

            val connack = mqttReadPacket(input) ?: throw IllegalStateException("no CONNACK")
            if (connack.first shr 4 != 2) throw IllegalStateException("bad CONNACK")
            if (connack.second.size < 2 || connack.second[1].toInt() != 0) {
                throw IllegalStateException("broker rejected, code " + connack.second.getOrElse(1) { -1 })
            }

            val topics = listOf("$prefix/$deviceId/telemetry", "$prefix/$deviceId/status", "$prefix/$deviceId/cmd_ack")
            var granted = 0
            for ((i, filter) in topics.withIndex()) {
                val sub = ByteArrayOutputStream()
                sub.write(0)
                sub.write(i + 1)
                sub.write(mqttLengthPrefixed(filter))
                sub.write(0)
                send(mqttPacket(8, 2, sub.toByteArray()))
                val suback = mqttReadPacket(input) ?: throw IllegalStateException("no SUBACK")
                val code = if (suback.second.isEmpty()) 0x80 else suback.second.last().toInt() and 255
                if (suback.first shr 4 == 9 && code != 0x80) granted++
            }
            if (granted == 0) throw IllegalStateException("subscription rejected (ACL)")

            emitReady(deviceId)
            emitStatus("connected", "Підключено · MQTT")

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
                                val suffix = topic.substringAfterLast("/")
                                if (suffix == "telemetry") handleTelemetry(deviceId, text)
                                else if (suffix == "status") handleStatus(deviceId, text)
                                else if (suffix == "cmd_ack") handleCmdAck(text)
                            }
                        }
                    }
                    else -> {}
                }
            }
            return true
        } catch (e: Exception) {
            emitStatus("error", e.message ?: "Помилка MQTT")
            return false
        } finally {
            try { socket?.close() } catch (e: Exception) {}
            if (mqttSocket === socket) { mqttSocket = null; mqttOut = null }
        }
    }

    private fun handleTelemetry(deviceId: String, payload: String) {
        try {
            val root = JSONObject(payload)
            val t = JSONObject()
            t.put("serial", deviceId)
            t.put("device", deviceId)
            t.put("host", str("mqtt_host"))
            t.put("port", str("mqtt_port", "8883"))
            t.put("transport", "mqtt")
            t.put("profile", "auto")
            t.put("at", System.currentTimeMillis())
            t.put("raw", root)
            emitTelemetry(t)
            emitStatus("connected", "Підключено · MQTT")
        } catch (e: Exception) {}
    }

    private fun handleStatus(deviceId: String, payload: String) {
        try {
            val online = JSONObject(payload).optBoolean("online", true)
            if (!online) emitStatus("error", "Плата офлайн")
        } catch (e: Exception) {}
    }

    private fun handleCmdAck(payload: String) {
        try {
            val root = JSONObject(payload)
            val ack = JSONObject()
            ack.put("cmd_id", root.optString("cmd_id", ""))
            ack.put("status", root.optString("status", ""))
            val err = root.optString("error", "")
            ack.put("error", if (err.isEmpty() || err == "null") JSONObject.NULL else err)
            if (root.has("addr")) ack.put("addr", root.opt("addr"))
            if (root.has("value")) ack.put("value", root.opt("value"))
            runOnUiThread {
                try { web.evaluateJavascript("if(window.onMqttCmdAck)window.onMqttCmdAck(" + ack.toString() + ");", null) } catch (e: Exception) {}
            }
        } catch (e: Exception) {}
    }

    // ---------------- Discovery ----------------

    private fun localSubnet(): Pair<String, Int>? {
        try {
            for (iface in java.util.Collections.list(java.net.NetworkInterface.getNetworkInterfaces())) {
                if (!iface.isUp || iface.isLoopback || iface.isVirtual) continue
                for (addr in iface.interfaceAddresses) {
                    val a = addr.address
                    if (a is java.net.Inet4Address && !a.isLoopbackAddress) {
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
        var s: java.net.Socket? = null
        return try {
            s = java.net.Socket()
            s.connect(java.net.InetSocketAddress(java.net.InetAddress.getByName(host), port), timeoutMs)
            true
        } catch (e: Exception) { false } finally { try { s?.close() } catch (e: Exception) { } }
    }

    private fun readExact(inp: java.io.InputStream, dst: ByteArray, n: Int): Boolean {
        var got = 0
        while (got < n) {
            val r = inp.read(dst, got, n - got)
            if (r < 0) return false
            got += r
        }
        return true
    }

    private fun crc16(data: ByteArray, len: Int): Int {
        var crc = 0xFFFF
        for (i in 0 until len) {
            crc = crc xor (data[i].toInt() and 0xFF)
            for (j in 0 until 8) {
                crc = if (crc and 1 != 0) (crc shr 1) xor 0xA001 else crc shr 1
            }
        }
        return crc and 0xFFFF
    }

    private fun probeV5Serial(host: String, port: Int, timeoutMs: Int): Long {
        var socket: java.net.Socket? = null
        return try {
            socket = java.net.Socket()
            socket.connect(java.net.InetSocketAddress(java.net.InetAddress.getByName(host), port), timeoutMs)
            socket.soTimeout = timeoutMs
            val out = socket.getOutputStream()
            val inp = socket.getInputStream()
            val slave = 1
            val start = 0x003B
            val count = 1
            val rtu = ByteArray(8)
            rtu[0] = slave.toByte()
            rtu[1] = 0x03.toByte()
            rtu[2] = ((start shr 8) and 0xFF).toByte()
            rtu[3] = (start and 0xFF).toByte()
            rtu[4] = ((count shr 8) and 0xFF).toByte()
            rtu[5] = (count and 0xFF).toByte()
            val crc = crc16(rtu, 6)
            rtu[6] = (crc and 0xFF).toByte()
            rtu[7] = ((crc shr 8) and 0xFF).toByte()
            val sn = 0L
            val body = java.io.ByteArrayOutputStream()
            body.write(0xA5)
            val payloadLen = 15 + rtu.size
            body.write(payloadLen and 0xFF)
            body.write((payloadLen shr 8) and 0xFF)
            body.write(0x10)
            body.write(0x45)
            body.write(0)
            body.write(0)
            body.write((sn and 0xFF).toInt())
            body.write(((sn shr 8) and 0xFF).toInt())
            body.write(((sn shr 16) and 0xFF).toInt())
            body.write(((sn shr 24) and 0xFF).toInt())
            body.write(0x02)
            body.write(0x00)
            body.write(0x00)
            for (i in 0 until 12) body.write(0)
            body.write(rtu)
            val bytes = body.toByteArray()
            var sum = 0
            for (i in 1 until bytes.size) sum += bytes[i].toInt() and 0xFF
            val packet = ByteArray(bytes.size + 2)
            System.arraycopy(bytes, 0, packet, 0, bytes.size)
            packet[bytes.size] = (sum and 0xFF).toByte()
            packet[bytes.size + 1] = 0x15.toByte()
            out.write(packet)
            out.flush()
            // read reply
            var found = false
            for (i in 0 until 256) {
                val one = ByteArray(1)
                if (inp.read(one, 0, 1) <= 0) break
                if ((one[0].toInt() and 0xFF) == 0xA5) { found = true; break }
            }
            if (!found) return 0L
            val head = ByteArray(10)
            if (!readExact(inp, head, 10)) return 0L
            val plen = (head[0].toInt() and 0xFF) or ((head[1].toInt() and 0xFF) shl 8)
            if (plen < 14 || plen > 260) return 0L
            val tail = ByteArray(plen + 2)
            if (!readExact(inp, tail, plen + 2)) return 0L
            val frameSn = (head[6].toLong() and 0xFF) or
                ((head[7].toLong() and 0xFF) shl 8) or
                ((head[8].toLong() and 0xFF) shl 16) or
                ((head[9].toLong() and 0xFF) shl 24)
            if (frameSn > 0) frameSn else 0L
        } catch (e: Exception) { 0L } finally { try { socket?.close() } catch (e: Exception) { } }
    }

    private fun emitLanScan(requestId: String, transport: String, phase: String, text: String, items: org.json.JSONArray, checked: Int, total: Int, timeLimited: Boolean) {
        val info = org.json.JSONObject()
        info.put("requestId", requestId)
        info.put("transport", transport)
        info.put("phase", phase)
        info.put("text", text)
        info.put("items", items)
        info.put("checked", checked)
        info.put("total", total)
        info.put("timeLimited", timeLimited)
        val subnet = localSubnet()
        if (subnet != null) info.put("network", "${subnet.first}/${subnet.second}")
        runOnUiThread {
            try { web.evaluateJavascript("if(window.onLanScan)window.onLanScan(" + info.toString() + ");", null) } catch (e: Exception) {}
        }
    }

    private fun startDiscovery(requestId: String, port: Int) {
        val gen = discoveryGen.incrementAndGet()
        executor.execute {
            val items = org.json.JSONArray()
            val seen = mutableSetOf<String>()
            try {
                emitLanScan(requestId, "v5", "scanning", "Перевіряю поточну мережу…", items, 0, 0, true)
                val subnet = localSubnet()
                if (subnet == null) {
                    emitLanScan(requestId, "v5", "error", "Не вдалося визначити локальну мережу", items, 0, 0, false)
                    return@execute
                }
                val (base, bits) = subnet
                val parts = base.split(".").map { it.toInt() }
                val total = (1 shl (32 - bits)) - 2
                val count = if (total > 0) total else 254
                val found = java.util.Collections.synchronizedList(mutableListOf<String>())
                val workers = 16
                var checked = 0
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
                    checked += batch.size
                    emitLanScan(requestId, "v5", "scanning", "Сканування…", items, checked, count, true)
                    i += workers
                }
                for (host in ArrayList(found)) {
                    if (!seen.add(host)) continue
                    val item = org.json.JSONObject()
                    item.put("host", host)
                    item.put("ip", host)
                    item.put("kind", "possible")
                    item.put("name", "")
                    item.put("source", "tcp")
                    item.put("port", port)
                    val serial = if (port == 8899) probeV5Serial(host, port, 1200) else 0L
                    item.put("serial", if (serial > 0) serial.toString() else "")
                    items.put(item)
                }
                emitLanScan(requestId, "v5", "done", "Пошук завершено", items, checked, count, false)
            } catch (e: Exception) {
                emitLanScan(requestId, "v5", "error", e.message ?: "Помилка пошуку", items, 0, 0, false)
            }
        }
    }

    private fun startModbusDiscovery(requestId: String) {
        val gen = discoveryGen.incrementAndGet()
        executor.execute {
            val items = org.json.JSONArray()
            val seen = mutableSetOf<String>()
            try {
                emitLanScan(requestId, "tcp", "scanning", "Перевіряю поточну мережу…", items, 0, 0, true)
                val subnet = localSubnet()
                if (subnet == null) {
                    emitLanScan(requestId, "tcp", "error", "Не вдалося визначити локальну мережу", items, 0, 0, false)
                    return@execute
                }
                val (base, bits) = subnet
                val parts = base.split(".").map { it.toInt() }
                val total = (1 shl (32 - bits)) - 2
                val count = if (total > 0) total else 254
                val ports = listOf(8899, 502)
                val workers = 16
                var checked = 0
                var i = 1
                while (i <= count && i < 255) {
                    if (gen != discoveryGen.get()) return@execute
                    val batch = (i until minOf(i + workers, count + 1)).toList()
                    val threads = batch.flatMap { h ->
                        val host = "${parts[0]}.${parts[1]}.${parts[2]}.$h"
                        ports.map { p ->
                            Thread {
                                if (probeTcp(host, p, 400)) {
                                    synchronized(items) {
                                        val key = "$host:$p"
                                        if (seen.add(key)) {
                                            val item = org.json.JSONObject()
                                            item.put("host", host)
                                            item.put("ip", host)
                                            item.put("port", p)
                                            item.put("kind", "possible")
                                            item.put("name", "")
                                            item.put("source", "port")
                                            val serial = if (p == 8899) probeV5Serial(host, p, 1200) else 0L
                                            item.put("serial", if (serial > 0) serial.toString() else "")
                                            items.put(item)
                                        }
                                    }
                                }
                            }
                        }
                    }
                    threads.forEach { it.start() }
                    threads.forEach { it.join() }
                    checked += batch.size
                    emitLanScan(requestId, "tcp", "scanning", "Сканування…", items, checked, count, true)
                    i += workers
                }
                emitLanScan(requestId, "tcp", "done", "Пошук завершено", items, checked, count, false)
            } catch (e: Exception) {
                emitLanScan(requestId, "tcp", "error", e.message ?: "Помилка пошуку", items, 0, 0, false)
            }
        }
    }

    private fun startMqttSession() {
        if (mqttSessionRunning) return
        val deviceId = str("mqtt_device")
        if (str("mqtt_host").isEmpty()) return
        mqttSessionRunning = true
        val gen = mqttSessionGen.incrementAndGet()
        val prefix = str("mqtt_topic_prefix", "deye")
        Thread {
            var backoff = 2000L
            while (mqttSessionRunning && gen == mqttSessionGen.get()) {
                val ok = mqttSession(prefix, deviceId, gen)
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
        try { mqttSocket?.close() } catch (e: Exception) {}
        mqttSocket = null
        mqttOut = null
    }

    private fun publishMqtt(topic: String, payload: String): Boolean {
        val out = mqttOut ?: return false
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
        } catch (e: Exception) { false }
    }

    private fun saveConfig(o: JSONObject?): String {
        if (o == null) {
            val c = JSONObject()
            c.put("host", str("mqtt_host")).put("port", str("mqtt_port", "8883")).put("device", str("mqtt_device"))
            c.put("user", str("mqtt_user")).put("topicPrefix", str("mqtt_topic_prefix", "deye"))
            c.put("tls", prefs.getBoolean("mqtt_tls", true)).put("hasCert", str("mqtt_ca").isNotEmpty()).put("hasPassword", str("mqtt_pass").isNotEmpty())
            return c.toString()
        }
        val host = o.optString("host").trim().replace(Regex("^[a-zA-Z]+://"), "").substringBefore("/").substringBefore(":")
        val port = o.optString("port").trim().ifEmpty { "8883" }
        val device = o.optString("device").trim()
        val editor = prefs.edit()
        editor.putString("mqtt_host", host)
        editor.putString("mqtt_port", port)
        editor.putString("mqtt_device", device)
        editor.putString("mqtt_user", o.optString("user"))
        editor.putString("mqtt_topic_prefix", o.optString("topicPrefix").ifEmpty { "deye" })
        editor.putBoolean("mqtt_tls", o.optBoolean("tls", true))
        editor.putString("source_kind", "mqtt")
        editor.apply()
        val password = o.optString("password")
        if (password.isNotEmpty()) prefs.edit().putString("mqtt_pass", password).apply()
        val cert = o.optString("cert")
        if (cert.isNotEmpty()) prefs.edit().putString("mqtt_ca", cert).apply()
        val c = JSONObject()
        c.put("host", host).put("port", port).put("device", device)
        c.put("user", o.optString("user")).put("topicPrefix", o.optString("topicPrefix").ifEmpty { "deye" })
        c.put("tls", o.optBoolean("tls", true)).put("hasCert", str("mqtt_ca").isNotEmpty()).put("hasPassword", str("mqtt_pass").isNotEmpty())
        return c.toString()
    }

    // ---------------- Bridge ----------------

    inner class Bridge {
        @JavascriptInterface
        fun call(method: String, argsJson: String): String {
            val args = try { JSONArray(argsJson) } catch (e: Exception) { JSONArray() }
            return try {
                when (method) {
                    "ready" -> { emitReady(str("mqtt_device")); "" }
                    "connect", "connectDirect" -> {
                        val form = args.optJSONObject(0)
                        if (form != null) {
                            val host = form.optString("host").trim()
                            if (host.isNotEmpty()) {
                                prefs.edit().putString("direct_host", host).putString("direct_port", form.optString("port", "8899")).apply()
                            }
                        }
                        ""
                    }
                    "resumeMonitoring" -> { startMqttSession(); "" }
                    "pauseMonitoring" -> { stopMqttSession(); "" }
                    "refresh", "refreshReadings" -> { startMqttSession(); "" }
                    "setDemo" -> { "" }
                    "setAppFontSize" -> { "" }
                    "openSettings", "grantLocalNetwork", "openWifiSettings" -> { "" }
                    "discover" -> {
                        val o = args.optJSONObject(0)
                        val port = o?.optString("port", "8899")?.toIntOrNull() ?: 8899
                        startDiscovery(o?.optString("requestId", "") ?: "", port)
                        ""
                    }
                    "discoverModbus" -> {
                        val o = args.optJSONObject(0)
                        startModbusDiscovery(o?.optString("requestId", "") ?: "")
                        ""
                    }
                    "stopDiscovery" -> { discoveryGen.incrementAndGet(); "" }
                    "deleteSavedConnection", "confirmConnection", "cancelPermission" -> { "" }
                    "startGroup", "stopGroup", "startIndicatorPreview", "stopIndicatorPreview", "startSettingsPreview", "setIndicatorTile" -> { "" }
                    "openExternal" -> { val u = args.optString(0); if (u.isNotEmpty()) try { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(u))) } catch (e: Exception) {}; "" }

                    "mqttConfig" -> saveConfig(null)
                    "mqttSaveConfig" -> saveConfig(args.optJSONObject(0))
                    "mqttConnect" -> { startMqttSession(); "" }
                    "mqttDisconnect" -> { stopMqttSession(); "" }
                    "mqttSendCommand" -> {
                        val cmd = args.optString(0)
                        val params = args.optString(1).ifEmpty { "{}" }
                        val deviceId = str("mqtt_device")
                        val prefix = str("mqtt_topic_prefix", "deye")
                        if (cmd.isEmpty() || deviceId.isEmpty() || str("mqtt_host").isEmpty()) {
                            return JSONObject().put("error", "MQTT не налаштований").toString()
                        }
                        val cmdId = UUID.randomUUID().toString().replace("-", "").take(12)
                        val paramsObj = try { JSONObject(params) } catch (e: Exception) { JSONObject() }
                        val cmdObj = JSONObject().put("cmd_id", cmdId).put("command", cmd).put("params", paramsObj)
                        val topic = "$prefix/$deviceId/cmd"
                        if (!publishMqtt(topic, cmdObj.toString())) {
                            return JSONObject().put("error", "Не вдалося відправити").toString()
                        }
                        JSONObject().put("cmd_id", cmdId).toString()
                    }
                    "mqttScanQr" -> {
                        runOnUiThread {
                            try { startActivityForResult(Intent(this@MainActivity, QrScanActivity::class.java), qrScanRequest) } catch (e: Exception) {}
                        }
                        ""
                    }
                    "mqttPickCert" -> {
                        runOnUiThread {
                            try {
                                val intent = Intent(Intent.ACTION_OPEN_DOCUMENT)
                                intent.addCategory(Intent.CATEGORY_OPENABLE)
                                intent.type = "*/*"
                                startActivityForResult(intent, certPickRequest)
                            } catch (e: Exception) {}
                        }
                        ""
                    }
                    else -> ""
                }
            } catch (e: Exception) { "" }
        }
    }
}