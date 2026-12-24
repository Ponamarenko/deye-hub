package ua.deyehub.shell

import android.content.Context
import android.content.SharedPreferences
import org.json.JSONObject

/**
 * Plain settings in SharedPreferences "shell" (backed up, survive an update)
 * plus secrets in EncryptedSharedPreferences (not backed up).
 */
class SettingsStore(context: Context) {

    val prefs: SharedPreferences = context.getSharedPreferences(FILE, Context.MODE_PRIVATE)
    val secrets: SecretStore = SecretStore(context)

    fun str(key: String, def: String = ""): String = prefs.getString(key, def) ?: def

    fun exportText(): String {
        val values = LinkedHashMap<String, String>()
        for (key in SettingsCodec.KEYS) {
            if (key in SettingsCodec.SECRET_KEYS) continue
            val value = prefs.getString(key, null)
            if (value != null) values[key] = value
        }
        return SettingsCodec.export(values)
    }

    fun importText(text: String): JSONObject {
        val values = try {
            SettingsCodec.import(text)
        } catch (e: Exception) {
            return JSONObject().put("error", e.message ?: "Некоректні налаштування")
        }
        val editor = prefs.edit()
        for ((key, value) in values) editor.putString(key, value)
        editor.apply()
        return JSONObject().put("ok", true).put("count", values.size)
    }

    private companion object {
        const val FILE = "shell"
    }
}
