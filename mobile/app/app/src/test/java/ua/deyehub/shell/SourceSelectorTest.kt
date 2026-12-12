package ua.deyehub.shell

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class SourceSelectorTest {

    private val local = LinkCandidate(SourceSelector.KIND_BOARD, "192.168.1.10", 80)
    private val mdns = LinkCandidate(SourceSelector.KIND_BOARD, "deye-abc123.local", 80)
    private val cloud = LinkCandidate(SourceSelector.KIND_MQTT, "broker.example.com", 8883)

    @Test
    fun autoOrderIsLocalThenMdnsThenCloud() {
        assertEquals(
            listOf(local, mdns, cloud),
            SourceSelector.order("", local, mdns, cloud)
        )
    }

    @Test
    fun forcedCloudSkipsLocal() {
        assertEquals(listOf(cloud), SourceSelector.order(SourceSelector.FORCE_CLOUD, local, mdns, cloud))
    }

    @Test
    fun forcedLocalHasNoCloud() {
        assertEquals(
            listOf(local, mdns),
            SourceSelector.order(SourceSelector.FORCE_LOCAL, local, mdns, cloud)
        )
    }

    @Test
    fun missingCandidatesAreDropped() {
        assertEquals(listOf(cloud), SourceSelector.order("", null, null, cloud))
        assertTrue(SourceSelector.order("", null, null, null).isEmpty())
        assertEquals(listOf(mdns), SourceSelector.order(SourceSelector.FORCE_LOCAL, null, mdns, cloud))
    }

    @Test
    fun firstReachableWins() {
        assertEquals(
            local,
            SourceSelector.firstReachable(listOf(Pair(local, true), Pair(mdns, true), Pair(cloud, true)))
        )
        assertEquals(
            mdns,
            SourceSelector.firstReachable(listOf(Pair(local, false), Pair(mdns, true), Pair(cloud, true)))
        )
        assertEquals(
            cloud,
            SourceSelector.firstReachable(listOf(Pair(local, false), Pair(mdns, false), Pair(cloud, true)))
        )
    }

    @Test
    fun noAnswerGivesNull() {
        assertNull(SourceSelector.firstReachable(listOf(Pair(local, false), Pair(cloud, false))))
        assertNull(SourceSelector.firstReachable(emptyList()))
    }

    @Test
    fun localTimeoutsAreShort() {
        assertEquals(2000, SourceSelector.LOCAL_TIMEOUT_MS)
        assertTrue(SourceSelector.MDNS_TIMEOUT_MS <= 3000)
    }
}
