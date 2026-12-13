package ua.deyehub.shell

import android.content.Context
import android.content.SharedPreferences
import android.util.Log
import androidx.security.crypto.EncryptedSharedPreferences
import androidx.security.crypto.MasterKey

/**
 * Passwords and tokens in EncryptedSharedPreferences.
 *
 * That file is kept out of the backup (see res/xml/backup_rules.xml): the
 * Keystore key is per device, so a restored copy could not be decrypted.
 * When the Keystore entry is broken (restore, lock screen change) the file is
 * recreated empty, so the app starts instead of crashing.
 */
class SecretStore(private val context: Context) {

    /** False when the encrypted file could not be opened and plain prefs are used. */
    var encrypted: Boolean = true
        private set

    // Declared after "encrypted": open() may set the flag to false.
    private val prefs: SharedPreferences = open(context)

    private fun open(ctx: Context): SharedPreferences {
        try {
            return encryptedPrefs(ctx)
        } catch (first: Exception) {
            Log.w(TAG, "Зашифровані налаштування недоступні: " + first.message)
        }
        try {
            ctx.deleteSharedPreferences(FILE)
        } catch (ignored: Exception) { }
        try {
            return encryptedPrefs(ctx)
        } catch (second: Exception) {
            Log.e(TAG, "Не вдалося створити зашифрований файл: " + second.message)
        }
        encrypted = false
        return ctx.getSharedPreferences(FALLBACK_FILE, Context.MODE_PRIVATE)
    }

    private fun encryptedPrefs(ctx: Context): SharedPreferences {
        val key = MasterKey.Builder(ctx)
            .setKeyScheme(MasterKey.KeyScheme.AES256_GCM)
            .build()
        return EncryptedSharedPreferences.create(
            ctx,
            FILE,
            key,
            EncryptedSharedPreferences.PrefKeyEncryptionScheme.AES256_SIV,
            EncryptedSharedPreferences.PrefValueEncryptionScheme.AES256_GCM
        )
    }

    fun get(name: String, def: String = ""): String {
        return try {
            prefs.getString(name, def) ?: def
        } catch (e: Exception) {
            def
        }
    }

    fun has(name: String): Boolean = get(name).isNotEmpty()

    fun put(name: String, value: String) {
        try {
            prefs.edit().putString(name, value).apply()
        } catch (e: Exception) {
            Log.w(TAG, "Не вдалося записати секрет " + name)
        }
    }

    fun remove(name: String) {
        try {
            prefs.edit().remove(name).apply()
        } catch (e: Exception) { }
    }

    private companion object {
        const val TAG = "DeyeHubSecrets"
        const val FILE = "shell_secrets"
        const val FALLBACK_FILE = "shell_secrets_fallback"
    }
}
