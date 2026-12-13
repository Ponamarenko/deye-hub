package ua.deyehub.shell

import org.json.JSONObject
import java.io.ByteArrayOutputStream
import java.io.InputStream
import java.io.OutputStream
import java.net.InetSocketAddress
import java.net.Socket

/**
 * Read-only direct link from the phone to a Deye logger, for the TEXHIKA
 * connection dialog (SolarMan V5 and Modbus TCP).
 *
 * Register map comes from firmware/src/protocol/DeyeProtocol.cpp:
 *   0x003B status, 0x0096 grid block, 0x00A6 power block, 0x00B6 battery block.
 *
 * No inverter write is sent: only FC 0x03 (read holding registers).
 */
class DirectLink(private val emit: (String, JSONObject) -> Unit) {

    private interface RegReader {
        var lastError: String
        fun open()
        fun close()
        fun read(start: Int, count: Int): IntArray?
    }

    @Volatile private var running = false
    private var generation = 0L
    private var worker: Thread? = null
    @Volatile private var current: RegReader? = null
    private val lock = Object()

    // ------------------------------------------------------------ lifecycle ----

    fun start(form: JSONObject) {
        stop()
        val transport = if (form.optString("transport") == "modbus-tcp") "modbus-tcp" else "v5"
        val host = cleanHost(form.optString("host"))
        val port = form.optString("port").trim().toIntOrNull()
            ?: (if (transport == "modbus-tcp") 502 else 8899)
        val slave = form.optString("slave").trim().toIntOrNull() ?: 1
        val serial = form.optString("serial").trim()
        val label = form.optString("label").trim()
        if (host.isEmpty()) {
            emit("onConnectionStatus", status("error", "Введи IP-адресу логера"))
            return
        }
        running = true
        val gen = ++generation
        worker = Thread {
            loop(host, port, slave, transport, serial, label, gen)
        }.also {
            it.isDaemon = true
            it.start()
        }
    }

    fun stop() {
        running = false
        generation++
        try { current?.close() } catch (e: Exception) { }
        current = null
        synchronized(lock) { lock.notifyAll() }
        worker = null
    }

    fun refreshNow() {
        synchronized(lock) { lock.notifyAll() }
    }

    // ----------------------------------------------------------------- loop ----

    private fun loop(
        host: String,
        port: Int,
        slave: Int,
        transport: String,
        serial: String,
        label: String,
        gen: Long
    ) {
        var reader: RegReader? = null
        var announced = false
        var lastText = ""
        while (running && gen == generation) {
            try {
                if (reader == null) {
                    reader = if (transport == "v5") V5Reader(host, port, slave) else TcpReader(host, port, slave)
                    current = reader
                    reader.open()
                }
                val status = reader.read(0x003B, 1)
                val grid = reader.read(0x0096, 16)
                val power = reader.read(0x00A6, 16)
                val battery = reader.read(0x00B6, 16)
                if (status == null && grid == null && power == null && battery == null) {
                    throw IllegalStateException(reader.lastError.ifEmpty { "Логер не відповів" })
                }
                var loggerSn = 0L
                if (reader is V5Reader) loggerSn = reader.serial()
                var identity = serial
                if (identity.isEmpty() && loggerSn > 0L) identity = loggerSn.toString()

                if (!announced) {
                    announced = true
                    val info = JSONObject()
                    info.put("serial", identity)
                    info.put("host", host)
                    info.put("homeHost", host)
                    info.put("apHost", host)
                    info.put("mode", "home")
                    info.put("profile", "auto")
                    info.put("label", label)
                    info.put("transport", transport)
                    info.put("port", port)
                    info.put("slave", slave)
                    info.put("loggerSerial", identity)
                    emit("onActiveDevice", info)
                }
                emit("onTelemetry", telemetry(identity, status, grid, power, battery, System.currentTimeMillis()))
                val name = if (transport == "v5") "SolarMan V5" else "Modbus TCP"
                if (lastText != "Підключено · " + name) {
                    lastText = "Підключено · " + name
                    emit("onConnectionStatus", status("connected", lastText))
                }
            } catch (e: Exception) {
                try { reader?.close() } catch (ignore: Exception) { }
                reader = null
                current = null
                if (!running || gen != generation) break
                val text = e.message ?: e.javaClass.simpleName
                if (lastText != text) {
                    lastText = text
                    emit("onConnectionStatus", status("error", "Немає зв'язку: " + text))
                }
            }
            synchronized(lock) {
                try { lock.wait(5000) } catch (e: InterruptedException) { }
            }
        }
        try { reader?.close() } catch (e: Exception) { }
        if (current === reader) current = null
    }

    // ------------------------------------------------------------ telemetry ----

    private fun telemetry(
        serial: String,
        status: IntArray?,
        grid: IntArray?,
        power: IntArray?,
        battery: IntArray?,
        now: Long
    ): JSONObject {
        val tel = JSONObject()
        tel.put("serial", serial)
        tel.put("profile", "auto")
        if (battery != null && battery.size >= 13) {
            val pv1 = s16(battery[4])
            val pv2 = s16(battery[5])
            tel.put("pv", (if (pv1 > 0) pv1 else 0) + (if (pv2 > 0) pv2 else 0))
            tel.put("battery", s16(battery[8]))
            tel.put("soc", battery[2])
            tel.put("batteryVoltage", round1(battery[1] * 0.01))
            tel.put("gridConnected", battery[12] and 0x01 != 0)
        } else {
            tel.put("pv", JSONObject.NULL)
            tel.put("battery", JSONObject.NULL)
            tel.put("soc", JSONObject.NULL)
            tel.put("batteryVoltage", JSONObject.NULL)
            tel.put("gridConnected", JSONObject.NULL)
        }
        if (power != null && power.size >= 13) {
            tel.put("grid", s16(power[3]))
            tel.put("load", s16(power[12]))
        } else {
            tel.put("grid", JSONObject.NULL)
            tel.put("load", JSONObject.NULL)
        }
        if (grid != null && grid.isNotEmpty()) tel.put("gridVoltage", round1(grid[0] * 0.1))
        else tel.put("gridVoltage", JSONObject.NULL)
        if (status != null && status.isNotEmpty()) tel.put("stateCode", status[0])
        else tel.put("stateCode", JSONObject.NULL)
        tel.put("at", now)
        tel.put("updatedAt", now)
        return tel
    }

    private fun status(kind: String, text: String): JSONObject =
        JSONObject().put("kind", kind).put("text", text)

    // ----------------------------------------------------------- Modbus TCP ----

    private inner class TcpReader(
        private val host: String,
        private val port: Int,
        private val slave: Int
    ) : RegReader {
        override var lastError: String = ""
        private var socket: Socket? = null
        private var out: OutputStream? = null
        private var input: InputStream? = null
        private var transaction = 0

        override fun open() {
            val s = Socket()
            s.connect(InetSocketAddress(host, port), 4000)
            s.soTimeout = 4000
            socket = s
            out = s.getOutputStream()
            input = s.getInputStream()
        }

        override fun close() {
            try { socket?.close() } catch (e: Exception) { }
            socket = null
            out = null
            input = null
        }

        override fun read(start: Int, count: Int): IntArray? {
            if (socket == null || out == null || input == null) {
                try { open() } catch (e: Exception) {
                    lastError = "Помилка з'єднання: " + (e.message ?: e.javaClass.simpleName)
                    close()
                    return null
                }
            }
            val o = out ?: return null
            val inp = input ?: return null
            transaction = (transaction + 1) and 0xFFFF
            val request = ByteArray(12)
            request[0] = ((transaction shr 8) and 0xFF).toByte()
            request[1] = (transaction and 0xFF).toByte()
            request[2] = 0
            request[3] = 0
            request[4] = 0
            request[5] = 6
            request[6] = slave.toByte()
            request[7] = 0x03
            request[8] = ((start shr 8) and 0xFF).toByte()
            request[9] = (start and 0xFF).toByte()
            request[10] = ((count shr 8) and 0xFF).toByte()
            request[11] = (count and 0xFF).toByte()
            try {
                o.write(request)
                o.flush()
                val head = ByteArray(7)
                if (!readExact(inp, head, 7)) {
                    lastError = "Немає відповіді логера"
                    close()
                    return null
                }
                val len = ((head[4].toInt() and 0xFF) shl 8) or (head[5].toInt() and 0xFF)
                if (len < 3 || len > 260) {
                    lastError = "Хибна довжина кадру Modbus TCP"
                    return null
                }
                val pdu = ByteArray(len - 1)
                if (!readExact(inp, pdu, len - 1)) {
                    lastError = "Кадр Modbus TCP обірвано"
                    close()
                    return null
                }
                if (pdu[0].toInt() and 0x80 != 0) {
                    lastError = "Modbus exception " + (pdu.getOrElse(1) { 0 }.toInt() and 0xFF)
                    return null
                }
                if ((pdu[0].toInt() and 0xFF) != 0x03) {
                    lastError = "Інша функція Modbus"
                    return null
                }
                val bytes = pdu[1].toInt() and 0xFF
                if (bytes < count * 2 || pdu.size < 2 + count * 2) {
                    lastError = "Короткий блок Modbus"
                    return null
                }
                val values = IntArray(count)
                for (i in 0 until count) {
                    values[i] = ((pdu[2 + i * 2].toInt() and 0xFF) shl 8) or (pdu[3 + i * 2].toInt() and 0xFF)
                }
                lastError = ""
                return values
            } catch (e: Exception) {
                lastError = e.message ?: e.javaClass.simpleName
                close()
                return null
            }
        }
    }

    // -------------------------------------------------------- SolarMan V5 ----

    private inner class V5Reader(
        private val host: String,
        private val port: Int,
        private val slave: Int
    ) : RegReader {
        override var lastError: String = ""
        private var socket: Socket? = null
        private var out: OutputStream? = null
        private var input: InputStream? = null
        private var sequence = 0
        private var sn = 0L

        fun serial(): Long = sn

        override fun open() {
            val s = Socket()
            s.connect(InetSocketAddress(host, port), 4000)
            s.soTimeout = 4000
            socket = s
            out = s.getOutputStream()
            input = s.getInputStream()
        }

        override fun close() {
            try { socket?.close() } catch (e: Exception) { }
            socket = null
            out = null
            input = null
        }

        override fun read(start: Int, count: Int): IntArray? {
            if (socket == null || out == null || input == null) {
                try { open() } catch (e: Exception) {
                    lastError = "Помилка з'єднання: " + (e.message ?: e.javaClass.simpleName)
                    close()
                    return null
                }
            }
            val rtu = ByteArray(8)
            rtu[0] = slave.toByte()
            rtu[1] = 0x03
            rtu[2] = ((start shr 8) and 0xFF).toByte()
            rtu[3] = (start and 0xFF).toByte()
            rtu[4] = ((count shr 8) and 0xFF).toByte()
            rtu[5] = (count and 0xFF).toByte()
            val crc = crc16(rtu, 6)
            rtu[6] = (crc and 0xFF).toByte()
            rtu[7] = ((crc shr 8) and 0xFF).toByte()
            try {
                // The logger answers the first request of a new connection, and
                // some cached blocks, with a stale frame: retry on the same socket.
                for (attempt in 0 until 3) {
                    val mb = frame(rtu) ?: continue
                    if (mb.size < 4) {
                        lastError = "Коротка відповідь Modbus"
                        continue
                    }
                    if ((mb[0].toInt() and 0xFF) != slave) {
                        lastError = "Інша адреса Modbus"
                        continue
                    }
                    if (mb[1].toInt() and 0x80 != 0) {
                        lastError = "Modbus exception " + (mb.getOrElse(2) { 0 }.toInt() and 0xFF)
                        return null
                    }
                    if ((mb[1].toInt() and 0xFF) != 0x03) {
                        lastError = "Інша функція Modbus"
                        continue
                    }
                    val bytes = mb[2].toInt() and 0xFF
                    if (bytes < count * 2 || mb.size < 3 + count * 2) {
                        lastError = "Короткий блок Modbus"
                        continue
                    }
                    val values = IntArray(count)
                    for (i in 0 until count) {
                        values[i] = ((mb[3 + i * 2].toInt() and 0xFF) shl 8) or (mb[4 + i * 2].toInt() and 0xFF)
                    }
                    lastError = ""
                    return values
                }
                return null
            } catch (e: Exception) {
                lastError = e.message ?: e.javaClass.simpleName
                close()
                return null
            }
        }

        private fun frame(rtu: ByteArray): ByteArray? {
            val o = out ?: return null
            val payloadLen = 15 + rtu.size
            val seq = sequence++
            val body = ByteArrayOutputStream()
            body.write(0xA5)
            body.write(payloadLen and 0xFF)
            body.write((payloadLen shr 8) and 0xFF)
            body.write(0x10)
            body.write(0x45)
            body.write(seq and 0xFF)
            body.write((seq shr 8) and 0xFF)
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
            packet[bytes.size + 1] = 0x15
            o.write(packet)
            o.flush()
            return reply()
        }

        private fun reply(): ByteArray? {
            val inp = input ?: return null
            var found = false
            for (i in 0 until 256) {
                val one = ByteArray(1)
                if (!readExact(inp, one, 1)) {
                    lastError = "Немає відповіді логера"
                    return null
                }
                if ((one[0].toInt() and 0xFF) == 0xA5) {
                    found = true
                    break
                }
            }
            if (!found) {
                lastError = "Немає кадру V5"
                return null
            }
            val head = ByteArray(10)
            if (!readExact(inp, head, 10)) {
                lastError = "Кадр V5 обірвано"
                return null
            }
            val plen = (head[0].toInt() and 0xFF) or ((head[1].toInt() and 0xFF) shl 8)
            val ctrl = (head[2].toInt() and 0xFF) or ((head[3].toInt() and 0xFF) shl 8)
            if (plen < 14 || plen > 260) {
                lastError = "Хибна довжина кадру V5"
                return null
            }
            val tail = ByteArray(plen + 2)
            if (!readExact(inp, tail, plen + 2)) {
                lastError = "Кадр V5 обірвано"
                return null
            }
            var sum = 0
            for (i in 0 until 10) sum += head[i].toInt() and 0xFF
            for (i in 0 until plen) sum += tail[i].toInt() and 0xFF
            if ((sum and 0xFF) != (tail[plen].toInt() and 0xFF) ||
                (tail[plen + 1].toInt() and 0xFF) != 0x15
            ) {
                lastError = "Хибна контрольна сума V5"
                return null
            }
            if (ctrl != 0x1510) {
                lastError = "Некоректна відповідь V5"
                return null
            }
            val frameSn = (head[6].toLong() and 0xFF) or
                ((head[7].toLong() and 0xFF) shl 8) or
                ((head[8].toLong() and 0xFF) shl 16) or
                ((head[9].toLong() and 0xFF) shl 24)
            if (sn == 0L && frameSn != 0L) sn = frameSn
            else if (frameSn != 0L && sn != 0L && frameSn != sn) {
                lastError = "Інший серійний номер у відповіді"
                return null
            }
            val mbLen = plen - 14
            if (mbLen < 5) {
                lastError = "Короткий Modbus-кадр"
                return null
            }
            val mb = ByteArray(mbLen)
            System.arraycopy(tail, 14, mb, 0, mbLen)
            val crc = crc16(mb, mbLen - 2)
            val rx = (mb[mbLen - 2].toInt() and 0xFF) or ((mb[mbLen - 1].toInt() and 0xFF) shl 8)
            if (crc != rx) {
                lastError = "Хибна CRC Modbus"
                return null
            }
            return mb
        }
    }

    // -------------------------------------------------------------- helpers ----

    private fun readExact(inp: InputStream, dst: ByteArray, n: Int): Boolean {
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

    private fun cleanHost(value: String): String = value.trim()
        .replace(Regex("^[a-zA-Z]+://"), "")
        .substringBefore("/")
        .substringBefore(":")

    private fun s16(value: Int): Int = if (value >= 32768) value - 65536 else value

    private fun round1(value: Double): Double = Math.round(value * 10.0) / 10.0
}
