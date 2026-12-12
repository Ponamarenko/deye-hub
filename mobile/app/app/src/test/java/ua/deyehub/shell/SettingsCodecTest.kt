package ua.deyehub.shell

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Assert.fail
import org.junit.Test

class SettingsCodecTest {

    private val settings = linkedMapOf(
        "source_kind" to "mqtt",
        "source_forced" to "cloud",
        "board_host" to "192.168.25.14",
        "board_port" to "80",
        "mqtt_host" to "broker.example.com",
        "mqtt_port" to "8883",
        "mqtt_device" to "dev-1",
        "mqtt_user" to "user",
        "mqtt_tls" to "true",
        "pair_base" to "https://hub.example.com",
        "mqtt_pass" to "top-secret"
    )

    @Test
    fun exportKeepsSettingsAndDropsSecrets() {
        val text = SettingsCodec.export(settings)
        assertTrue(text.contains("broker.example.com"))
        assertTrue(text.contains(SettingsCodec.FORMAT))
        assertFalse(text.contains("top-secret"))
        assertFalse(text.contains("mqtt_pass"))
    }

    @Test
    fun roundTrip() {
        val text = SettingsCodec.export(settings)
        val back = SettingsCodec.import(text)
        assertEquals("mqtt", back["source_kind"])
        assertEquals("192.168.25.14", back["board_host"])
        assertEquals("https://hub.example.com", back["pair_base"])
        assertFalse(back.containsKey("mqtt_pass"))
    }

    @Test
    fun importRejectsOtherFormat() {
        val text = SettingsCodec.export(settings).replace(SettingsCodec.FORMAT, "other")
        assertTrue(errorOf(text).contains("формат"))
    }

    @Test
    fun importRejectsUnknownVersion() {
        val text = "{\"format\":\"" + SettingsCodec.FORMAT + "\",\"v\":9,\"settings\":{\"board_host\":\"h\"}}"
        assertTrue(errorOf(text).contains("версія"))
    }

    @Test
    fun importRejectsBadPort() {
        val text = "{\"format\":\"" + SettingsCodec.FORMAT + "\",\"v\":1,\"settings\":{\"mqtt_port\":\"0\"}}"
        assertTrue(errorOf(text).contains("Порт"))
        val notNumber = "{\"format\":\"" + SettingsCodec.FORMAT + "\",\"v\":1,\"settings\":{\"board_port\":\"abc\"}}"
        assertTrue(errorOf(notNumber).contains("Порт"))
    }

    @Test
    fun importRejectsUnknownSource() {
        val text = "{\"format\":\"" + SettingsCodec.FORMAT + "\",\"v\":1,\"settings\":{\"source_kind\":\"ftp\"}}"
        assertTrue(errorOf(text).contains("джерело"))
    }

    @Test
    fun importRejectsEmptyAndBrokenText() {
        assertTrue(errorOf("").contains("Порожній"))
        assertTrue(errorOf("{}").contains("формат"))
        assertTrue(errorOf("x".repeat(SettingsCodec.MAX_LENGTH + 1)).contains("задовгий"))
    }

    private fun errorOf(text: String): String {
        try {
            SettingsCodec.import(text)
            fail("Помилка очікувалась")
        } catch (e: IllegalArgumentException) {
            return e.message ?: ""
        }
        return ""
    }
}
