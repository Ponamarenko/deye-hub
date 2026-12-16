package ua.deyehub.shell

/**
 * Topic rules of the firmware MQTT contract (docs/mqtt-and-server-api.md).
 *
 * The board publishes `deye/{device_id}/telemetry` and a retained
 * `deye/{device_id}/status`, where `device_id` is `deye-…` from the board MAC.
 * The app cannot know that id in advance, so it also subscribes to the wildcard
 * `deye/+/telemetry` and learns the id from the topic it receives.
 */
object MqttLink {

    fun telemetryTopic(prefix: String, device: String): String = "$prefix/$device/telemetry"

    fun statusTopic(prefix: String, device: String): String = "$prefix/$device/status"

    fun cmdTopic(prefix: String, device: String): String = "$prefix/$device/cmd"

    fun cmdAckTopic(prefix: String, device: String): String = "$prefix/$device/cmd_ack"

    /** Exact filters for the saved board plus wildcards for an unknown board. */
    fun filters(prefix: String, device: String): List<String> {
        val out = ArrayList<String>()
        if (device.isNotEmpty()) {
            out.add(telemetryTopic(prefix, device))
            out.add(statusTopic(prefix, device))
            out.add(cmdAckTopic(prefix, device))
        }
        out.add("$prefix/+/telemetry")
        out.add("$prefix/+/status")
        out.add("$prefix/+/cmd_ack")
        return out
    }

    /** `deye/deye-1A2B3C/telemetry` -> `deye-1A2B3C`; null for every other topic. */
    fun deviceOf(prefix: String, topic: String, leaf: String): String? {
        val head = "$prefix/"
        val tail = "/$leaf"
        if (topic.length <= head.length + tail.length) return null
        if (!topic.startsWith(head) || !topic.endsWith(tail)) return null
        val id = topic.substring(head.length, topic.length - tail.length)
        if (id.isEmpty() || id.contains("/") || id.contains("+") || id.contains("#")) return null
        return id
    }
}
