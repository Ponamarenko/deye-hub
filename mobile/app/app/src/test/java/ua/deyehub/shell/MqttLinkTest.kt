package ua.deyehub.shell

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class MqttLinkTest {

    @Test
    fun topicsFollowTheFirmwareContract() {
        assertEquals("deye/deye-1A2B3C/telemetry", MqttLink.telemetryTopic("deye", "deye-1A2B3C"))
        assertEquals("deye/deye-1A2B3C/status", MqttLink.statusTopic("deye", "deye-1A2B3C"))
    }

    @Test
    fun boardIdIsReadFromTheTopic() {
        assertEquals("deye-1A2B3C", MqttLink.deviceOf("deye", "deye/deye-1A2B3C/telemetry", "telemetry"))
        assertEquals("deye-1A2B3C", MqttLink.deviceOf("deye", "deye/deye-1A2B3C/status", "status"))
        assertNull(MqttLink.deviceOf("deye", "deye/deye-1A2B3C/status", "telemetry"))
        assertNull(MqttLink.deviceOf("deye", "home/deye-1A2B3C/telemetry", "telemetry"))
        assertNull(MqttLink.deviceOf("deye", "deye//telemetry", "telemetry"))
        assertNull(MqttLink.deviceOf("deye", "deye/a/b/telemetry", "telemetry"))
    }

    @Test
    fun savedBoardAndWildcardsAreBothSubscribed() {
        val filters = MqttLink.filters("deye", "deye-1A2B3C")
        assertEquals(
            listOf(
                "deye/deye-1A2B3C/telemetry",
                "deye/deye-1A2B3C/status",
                "deye/deye-1A2B3C/cmd_ack",
                "deye/+/telemetry",
                "deye/+/status",
                "deye/+/cmd_ack"
            ),
            filters
        )
    }

    @Test
    fun emptySavedBoardStillGetsWildcards() {
        val filters = MqttLink.filters("deye", "")
        assertEquals(3, filters.size)
        assertTrue(filters.contains("deye/+/telemetry"))
        assertTrue(filters.contains("deye/+/status"))
        assertTrue(filters.contains("deye/+/cmd_ack"))
    }
}
