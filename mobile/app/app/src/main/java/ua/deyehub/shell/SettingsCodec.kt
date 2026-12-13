package ua.deyehub.shell

import org.json.JSONObject

/**
 * Text export/import of the shell settings.
 *
 * The export never contains a password or a token: those keys are dropped here
 * and live only in EncryptedSharedPreferences on the phone.
 */
object SettingsCodec {

    const val FORMAT = "deye-hub-settings"
    const val VERSION = 1
    const val MAX_LENGTH = 8192

    val KEYS: List<String> = listOf(
        "source_kind", "source_forced",
        "board_host", "board_port", "board_device", "board_mdns_name",
        "mqtt_host", "mqtt_port", "mqtt_device", "mqtt_user", "mqtt_topic_prefix", "mqtt_tls",
        "direct_host", "direct_port", "direct_slave", "direct_serial", "direct_transport", "direct_label",
        "pair_base"
    )

    val BOOLS: Set<String> = setOf("mqtt_tls")

    val SECRET_KEYS: Set<String> = setOf("mqtt_pass", "pair_password", "pair_token")

    private val SOURCE_KINDS = setOf("board", "mqtt", "direct", "none")
    private val FORCED = setOf("", "local", "cloud")

    fun export(values: Map<String, String>): String {
        val target = JSONObject()
        for (key in KEYS) {
            if (key in SECRET_KEYS) continue
            val value = values[key] ?: continue
            target.put(key, value)
        }
        return JSONObject()
            .put("format", FORMAT)
            .put("v", VERSION)
            .put("settings", target)
            .toString()
    }

    fun import(text: String): Map<String, String> {
        val raw = text.trim()
        if (raw.isEmpty()) throw IllegalArgumentException("Порожній текст налаштувань")
        if (raw.length > MAX_LENGTH) throw IllegalArgumentException("Текст налаштувань задовгий")
        val root = try {
            JSONObject(raw)
        } catch (e: Exception) {
            throw IllegalArgumentException("Це не JSON налаштувань")
        }
        if (root.optString("format") != FORMAT) throw IllegalArgumentException("Невідомий формат налаштувань")
        if (root.optInt("v", 0) != VERSION) throw IllegalArgumentException("Непідтримувана версія налаштувань")
        val settings = root.optJSONObject("settings")
            ?: throw IllegalArgumentException("У тексті немає блока settings")
        val out = LinkedHashMap<String, String>()
        for (key in KEYS) {
            if (key in SECRET_KEYS) continue
            if (!settings.has(key)) continue
            val value = settings.optString(key, "")
            if (value.length > 255) throw IllegalArgumentException("Занадто довге значення: $key")
            validate(key, value)
            out[key] = value
        }
        if (out.isEmpty()) throw IllegalArgumentException("У тексті немає жодного налаштування")
        return out
    }

    private fun validate(key: String, value: String) {
        when (key) {
            "source_kind" -> if (value !in SOURCE_KINDS) throw IllegalArgumentException("Невідоме джерело: $value")
            "source_forced" -> if (value !in FORCED) throw IllegalArgumentException("Невідомий вибір джерела: $value")
            "board_port", "mqtt_port", "direct_port" -> {
                val port = value.toIntOrNull() ?: throw IllegalArgumentException("Порт не число: $value")
                if (port !in 1..65535) throw IllegalArgumentException("Порт поза діапазоном 1..65535")
            }
            "mqtt_tls" -> if (value != "true" && value != "false") {
                throw IllegalArgumentException("mqtt_tls має бути true або false")
            }
        }
    }
}
