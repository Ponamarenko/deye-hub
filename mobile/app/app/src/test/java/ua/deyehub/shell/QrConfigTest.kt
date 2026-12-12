package ua.deyehub.shell

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Assert.fail
import org.junit.Test

class QrConfigTest {

    private fun errorOf(raw: String): String {
        try {
            QrConfig.parse(raw)
            fail("Помилка очікувалась для: " + raw)
        } catch (e: IllegalArgumentException) {
            return e.message ?: ""
        }
        return ""
    }

    @Test
    fun parsesV1WithPassword() {
        val payload = QrConfig.parse(
            "{\"v\":1,\"h\":\"192.168.1.50\",\"p\":8883,\"d\":\"dev-1\",\"u\":\"user\",\"pw\":\"secret\",\"t\":\"deye\",\"tls\":true}"
        )
        assertEquals(1, payload.version)
        assertEquals("192.168.1.50", payload.host)
        assertEquals(8883, payload.port)
        assertEquals("dev-1", payload.deviceId)
        assertEquals("user", payload.legacyUser)
        assertEquals("secret", payload.legacyPassword)
        assertEquals("deye", payload.topicPrefix)
        assertTrue(payload.tls)
        assertTrue(payload.hasPassword())
    }

    @Test
    fun parsesV1WithoutPortAndTls() {
        val payload = QrConfig.parse("{\"v\":1,\"h\":\"deye-abc123.local\",\"d\":\"dev-1\"}")
        assertTrue(payload.tls)
        assertEquals(8883, payload.port)
        assertEquals("deye", payload.topicPrefix)
        assertFalse(payload.hasPassword())
    }

    @Test
    fun parsesV2WithoutPassword() {
        val payload = QrConfig.parse(
            "{\"v\":2,\"d\":\"dev-9\",\"h\":\"broker.example.com\",\"p\":8883,\"tls\":true,\"t\":\"deye\",\"c\":\"AbC-123_xy\"}"
        )
        assertEquals(2, payload.version)
        assertEquals("dev-9", payload.deviceId)
        assertEquals("broker.example.com", payload.host)
        assertEquals(8883, payload.port)
        assertEquals("AbC-123_xy", payload.code)
        assertEquals("", payload.legacyPassword)
        assertFalse(payload.hasPassword())
    }

    @Test
    fun v2KeepsNoPasswordEvenWhenTheFieldIsPresent() {
        val payload = QrConfig.parse(
            "{\"v\":2,\"d\":\"dev-9\",\"h\":\"h\",\"p\":1883,\"tls\":false,\"c\":\"code-1234\",\"pw\":\"leak\"}"
        )
        assertEquals("", payload.legacyPassword)
        assertEquals(1883, payload.port)
        assertFalse(payload.tls)
    }

    @Test
    fun rejectsUnsupportedVersion() {
        assertTrue(errorOf("{\"v\":3,\"d\":\"dev\",\"h\":\"h\",\"p\":8883}").contains("версія"))
        assertTrue(errorOf("{\"v\":0,\"d\":\"dev\",\"h\":\"h\",\"p\":8883}").contains("версія"))
        assertTrue(errorOf("{\"d\":\"dev\",\"h\":\"h\",\"p\":8883}").contains("версії"))
    }

    @Test
    fun rejectsEmptyHost() {
        assertTrue(errorOf("{\"v\":1,\"d\":\"dev\",\"h\":\"\",\"p\":8883}").contains("адреса"))
        assertTrue(errorOf("{\"v\":1,\"d\":\"dev\",\"h\":\"   \",\"p\":8883}").contains("адреса"))
        assertTrue(errorOf("{\"v\":2,\"d\":\"dev\",\"h\":\"\",\"p\":8883,\"c\":\"code-1234\"}").contains("адреса"))
    }

    @Test
    fun rejectsPortOutOfRange() {
        assertTrue(errorOf("{\"v\":1,\"d\":\"dev\",\"h\":\"h\",\"p\":0}").contains("Порт"))
        assertTrue(errorOf("{\"v\":1,\"d\":\"dev\",\"h\":\"h\",\"p\":70000}").contains("Порт"))
        assertTrue(errorOf("{\"v\":2,\"d\":\"dev\",\"h\":\"h\",\"p\":-1,\"c\":\"code-1234\"}").contains("Порт"))
    }

    @Test
    fun rejectsBrokenJson() {
        assertTrue(errorOf("не json").contains("JSON"))
        assertTrue(errorOf("").contains("Порожній"))
        assertTrue(errorOf("{").contains("JSON"))
    }

    @Test
    fun ignoresExtraFields() {
        val payload = QrConfig.parse(
            "{\"v\":2,\"d\":\"dev\",\"h\":\"h\",\"p\":8883,\"c\":\"code-1234\",\"x\":1,\"note\":\"extra\"}"
        )
        assertEquals("dev", payload.deviceId)
    }

    @Test
    fun rejectsLongStrings() {
        val longRaw = "{\"v\":1,\"d\":\"dev\",\"h\":\"h\",\"p\":8883,\"note\":\"" + "x".repeat(3000) + "\"}"
        assertTrue(errorOf(longRaw).contains("задовгий"))
        val longDevice = "{\"v\":1,\"d\":\"" + "d".repeat(129) + "\",\"h\":\"h\",\"p\":8883}"
        assertTrue(errorOf(longDevice).contains("Device ID"))
        val longHost = "{\"v\":1,\"d\":\"dev\",\"h\":\"" + "h".repeat(256) + "\",\"p\":8883}"
        assertTrue(errorOf(longHost).contains("задовга"))
    }

    @Test
    fun rejectsBadHostAndTopic() {
        assertTrue(errorOf("{\"v\":1,\"d\":\"dev\",\"h\":\"http://host\",\"p\":8883}").contains("адреса"))
        assertTrue(errorOf("{\"v\":1,\"d\":\"dev\",\"h\":\"host/path\",\"p\":8883}").contains("адреса"))
        assertTrue(errorOf("{\"v\":1,\"d\":\"dev\",\"h\":\"h\",\"p\":8883,\"t\":\"bad prefix\"}").contains("теми"))
    }

    @Test
    fun rejectsMissingCodeInV2() {
        assertTrue(errorOf("{\"v\":2,\"d\":\"dev\",\"h\":\"h\",\"p\":8883}").contains("код"))
        assertTrue(errorOf("{\"v\":2,\"d\":\"dev\",\"h\":\"h\",\"p\":8883,\"c\":\"ab\"}").contains("код"))
    }
}
