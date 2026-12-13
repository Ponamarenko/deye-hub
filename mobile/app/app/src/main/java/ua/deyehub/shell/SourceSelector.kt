package ua.deyehub.shell

/** One possible data source: the local board, the mDNS name or the MQTT server. */
data class LinkCandidate(val kind: String, val host: String, val port: Int)

/**
 * Order of the sources: the saved local board first, then mDNS, then the cloud.
 * A saved user choice ("local" or "cloud") wins over the automatic order.
 */
object SourceSelector {

    const val LOCAL_TIMEOUT_MS = 2000
    const val MDNS_TIMEOUT_MS = 2500

    const val KIND_BOARD = "board"
    const val KIND_MQTT = "mqtt"

    const val FORCE_LOCAL = "local"
    const val FORCE_CLOUD = "cloud"

    fun order(
        forced: String,
        local: LinkCandidate?,
        mdns: LinkCandidate?,
        cloud: LinkCandidate?
    ): List<LinkCandidate> = when (forced) {
        FORCE_LOCAL -> listOfNotNull(local, mdns)
        FORCE_CLOUD -> listOfNotNull(cloud)
        else -> listOfNotNull(local, mdns, cloud)
    }

    /** First source that answered, or null when none did. */
    fun firstReachable(results: List<Pair<LinkCandidate, Boolean>>): LinkCandidate? =
        results.firstOrNull { it.second }?.first
}
