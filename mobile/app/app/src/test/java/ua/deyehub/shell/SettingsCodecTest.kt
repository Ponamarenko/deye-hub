package ua.deyehub.shell

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class SettingsCodecTest {

    @Test
    fun exportAndImportKeepsEsp32HttpFields() {
        val values = mapOf(
            "source_kind" to "board",
            "board_host" to "91.226.253.235",
            "board_port" to "65432",
            "board_user" to "admin",
            "board_pass" to "topsecret"
        )
        val text = SettingsCodec.export(values)
        assertFalse(text.contains("topsecret"))
        val imported = SettingsCodec.import(text)
        assertEquals("91.226.253.235", imported["board_host"])
        assertEquals("65432", imported["board_port"])
        assertEquals("admin", imported["board_user"])
        assertFalse(imported.containsKey("board_pass"))
    }

    @Test(expected = IllegalArgumentException::class)
    fun rejectsMqttSourceKind() {
        SettingsCodec.import(
            """{"format":"deye-hub-settings","v":1,"settings":{"source_kind":"mqtt"}}"""
        )
    }

    @Test(expected = IllegalArgumentException::class)
    fun rejectsInvalidPort() {
        SettingsCodec.import(
            """{"format":"deye-hub-settings","v":1,"settings":{"board_port":"70000"}}"""
        )
    }

    @Test
    fun noMqttOrPairKeysInExport() {
        val text = SettingsCodec.export(mapOf("mqtt_host" to "broker", "board_host" to "192.168.25.136"))
        assertFalse(text.contains("mqtt"))
        assertTrue(text.contains("192.168.25.136"))
    }
}
