package ua.deyehub.shell

import android.os.Handler
import org.json.JSONObject

/** Polls the ESP32 deye-hub board and feeds the TEXHIKA 5.0 engine. */
class Esp32Link(private val activity: MainActivity) {

    private val prefs get() = activity.prefs
    private val handler: Handler get() = activity.handler
    private val store get() = activity.store

    fun base(): String {
        val host = activity.str("board_host")
        if (host.isEmpty()) return ""
        val port = activity.str("board_port", "80")
        return if (port.isEmpty() || port == "80") "http://$host" else "http://$host:$port"
    }

    fun connection(): JSONObject? {
        val host = activity.str("board_host")
        if (host.isEmpty()) return null
        // Stable identifier: must match across onReady and onTelemetry in the 5.0 engine.
        return JSONObject()
            .put("serial", activity.str("board_device").ifEmpty { host })
            .put("unit", 1)
            .put("host", host)
            .put("port", activity.str("board_port", "80").toIntOrNull() ?: 80)
            .put("profile", "auto")
            .put("transport", "esp32-http")
            .put("label", "ESP32 HTTP")
    }

    fun startPolling() {
        if (activity.polling) return
        activity.js("onConnectionStatus",
            JSONObject().put("kind", "connecting").put("text", "Підключаюсь до ESP32 HTTP…"))
        schedule()
    }

    fun stopPolling() {
        handler.removeCallbacksAndMessages(null)
        activity.polling = false
    }

    fun refreshNow() {
        if (activity.str("board_host").isEmpty()) return
        poll()
    }

    private fun schedule() {
        activity.polling = true
        poll()
        handler.postDelayed({ if (activity.polling) schedule() }, 5000)
    }

    fun postConn(kind: String, text: String) {
        if (kind == "error") LinkState.fail(text)
        val payload = JSONObject().put("kind", kind).put("text", text)
        connection()?.let { payload.put("connection", it) }
        activity.js("onConnectionStatus", payload)
        val v = activity.appVersion()
        activity.js("onLinkStatus", LinkState.status(v.first, v.second, activity.str("board_host").isNotEmpty()))
    }

    private fun poll() {
        val base = base()
        if (base.isEmpty()) return
        val user = activity.str("board_user")
        val pass = store.secrets.get("board_pass")
        LinkState.source("board", base, activity.str("board_device"))
        Thread {
            val liveRaw = BoardHttp.get("$base/api/live", user = user, pass = pass)
            val live = try { JSONObject(liveRaw) } catch (e: Exception) { JSONObject() }
            if (live.has("error") || !live.has("fields")) {
                val text = live.optString("error", "Немає зв'язку з платою ESP32")
                LinkState.fail(text, live.optString("kind", NetError.OTHER))
                postConn("error", text)
                return@Thread
            }
            val statusRaw = BoardHttp.get("$base/status", user = user, pass = pass)
            val status = try { JSONObject(statusRaw) } catch (e: Exception) { JSONObject() }
            val fields = live.optJSONObject("fields") ?: JSONObject()
            val tele = live.optJSONObject("telemetry") ?: JSONObject()

            var serial = tele.optString("inverter_sn", "")
            if (serial.isEmpty() || serial == "0" || serial == "null") serial = tele.optString("serial", "")
            if (serial.isEmpty() || serial == "0" || serial == "null") serial = status.optString("logger_sn", "")
            if (serial.isEmpty() || serial == "0" || serial == "null") serial = activity.str("board_device")
            if (serial.isEmpty()) serial = activity.str("board_host")
            activity.lastSerial = serial

            emit(live, status, fields, tele, serial)
        }.start()
    }

    private fun emit(
        live: JSONObject, status: JSONObject, fields: JSONObject,
        tele: JSONObject, serial: String
    ) {
        val values = JSONObject()
        for (key in fields.keys()) values.put(key, fields.opt(key))
        fun fromTele(group: String, name: String): Any? {
            val obj = tele.optJSONObject(group) ?: return null
            return if (obj.isNull(name)) null else obj.opt(name)
        }
        fun fill(key: String, value: Any?) {
            if (value != null && values.isNull(key)) values.put(key, value)
        }
        fill("grid_power", fromTele("grid", "power_w"))
        fill("load_power", fromTele("load", "power_w"))
        fill("battery_power", fromTele("battery", "power_w"))
        fill("battery_soc", fromTele("battery", "soc"))
        fill("grid_voltage", fromTele("grid", "voltage_v"))
        fill("battery_voltage", fromTele("battery", "voltage_v"))
        fill("pv_energy_today", fromTele("pv", "today_kwh"))
        fill("pv_energy_total", fromTele("pv", "total_kwh"))
        fill("load_energy_today", fromTele("load", "today_kwh"))
        fill("generator_power", fromTele("load", "gen_w"))
        fill("battery_temperature", fromTele("battery", "temperature_c"))
        fill("battery_state", fromTele("battery", "status"))
        fill("grid_connected", fromTele("grid", "relay"))

        val rawGc = values.opt("grid_connected")
        val connected: Any = when (rawGc) {
            is Boolean -> if (rawGc) 1 else 0
            is String -> if (rawGc == "on" || rawGc == "true") 1 else 0
            else -> JSONObject.NULL
        }
        values.put("gridConnected", connected)
        val st = fields.optString("inverter_status", "")
        values.put("stateCode", when {
            st.contains("Wait", true) -> 0
            st.contains("Check", true) -> 1
            st.contains("Alarm", true) -> 3
            st.contains("Fault", true) -> 4
            else -> 2
        })
        values.put("soc", values.opt("battery_soc") ?: JSONObject.NULL)
        // Real /api/live fields.battery holds SOC (0..100). LCD gauge needs power.
        values.put("battery", values.opt("battery_power"))
        fun alias(out: String, vararg keys: String) {
            for (k in keys) { val v = values.opt(k); if (v != null && !values.isNull(k)) { values.put(out, v); return } }
        }
        alias("pv", "pv_power")
        alias("grid", "grid_power")
        alias("load", "load_power")
        alias("batteryVoltage", "battery_voltage")
        alias("gridVoltage", "grid_voltage")

        val now = System.currentTimeMillis()
        val conn = connection()!!
        val sample = JSONObject()
            .put("connection", conn)
            .put("attempt", activity.currentAttempt)
            .put("at", now)
            .put("profile", "auto")
            .put("profileLabel", "ESP32 HTTP")
            .put("inverterSerial", serial)
            .put("serial", serial)
            .put("values", values)
        LinkState.ok("board", base(), serial)
        LinkState.remember(values)
        activity.js("onTelemetry", sample)

        val stale = live.optBoolean("stale", false)
        val transportError = status.optString("transport_error", "")
        val lastOk = status.optJSONObject("poll")?.optBoolean("last_ok", true) ?: true
        when {
            transportError.isNotEmpty() -> postConn("error", transportError)
            stale -> postConn("error", "Дані плати устаріли")
            !lastOk -> postConn("error", "Немає зв'язку з логером")
            else -> postConn("connected", "Підключено · ESP32 HTTP")
        }
    }
}
