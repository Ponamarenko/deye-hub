package ua.deyehub.shell

import org.junit.Assert.assertEquals
import org.junit.Test

class LinkStateTest {

    @Test
    fun labelIsEsp32Http() {
        assertEquals("ESP32 HTTP", LinkState.labelOf("board"))
        assertEquals("джерело не вибране", LinkState.labelOf("mqtt"))
    }

    @Test
    fun statusDoesNotContainMqttOrPairBase() {
        LinkState.reset()
        LinkState.ok("board", "http://192.168.25.136", "2507245705")
        val status = LinkState.status("0.14.0", 60001L, true)
        assertEquals("ESP32 HTTP", status.optString("label", ""))
        assertEquals(false, status.has("pairBase"))
    }
}
