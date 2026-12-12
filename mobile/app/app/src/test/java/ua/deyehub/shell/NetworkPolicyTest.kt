package ua.deyehub.shell

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.net.UnknownHostException

class NetworkPolicyTest {

    @Test
    fun privateRangesAreAllowed() {
        assertTrue(NetworkPolicy.isPrivateHost("10.1.2.3"))
        assertTrue(NetworkPolicy.isPrivateHost("172.16.0.9"))
        assertTrue(NetworkPolicy.isPrivateHost("172.31.255.254"))
        assertTrue(NetworkPolicy.isPrivateHost("192.168.25.14"))
        assertTrue(NetworkPolicy.isPrivateHost("localhost"))
        assertTrue(NetworkPolicy.isPrivateHost("deye-abc123.local"))
        assertTrue(NetworkPolicy.isPrivateHost("127.0.0.1"))
    }

    @Test
    fun publicRangesAreRejected() {
        assertFalse(NetworkPolicy.isPrivateHost("172.32.0.1"))
        assertFalse(NetworkPolicy.isPrivateHost("8.8.8.8"))
        assertFalse(NetworkPolicy.isPrivateHost("broker.example.com"))
        assertFalse(NetworkPolicy.isPrivateHost(""))
        assertFalse(NetworkPolicy.isPrivateHost("192.168.1"))
        assertFalse(NetworkPolicy.isPrivateHost("192.168.1.300"))
    }

    @Test
    fun httpOnlyForPrivateHosts() {
        assertTrue(NetworkPolicy.allowed("http://192.168.0.5/status"))
        assertTrue(NetworkPolicy.allowed("http://deye-abc.local/api/live"))
        assertTrue(NetworkPolicy.allowed("http://10.0.0.2:8080/status"))
        assertFalse(NetworkPolicy.allowed("http://example.com/"))
        assertFalse(NetworkPolicy.allowed("http://8.8.8.8/"))
        assertFalse(NetworkPolicy.allowed("ftp://192.168.0.5/"))
        assertFalse(NetworkPolicy.allowed(""))
    }

    @Test
    fun httpsIsAllowedEverywhere() {
        assertTrue(NetworkPolicy.allowed("https://example.com/api/v1/pair"))
        assertTrue(NetworkPolicy.allowed("https://192.168.0.5/status"))
    }

    @Test
    fun hostOfExtractsName() {
        assertEquals("192.168.0.5", NetworkPolicy.hostOf("http://192.168.0.5/status"))
        assertEquals("host", NetworkPolicy.hostOf("https://host:8883/api"))
        assertEquals("broker.example.com", NetworkPolicy.hostOf("broker.example.com"))
    }

    @Test
    fun errorsGetAShortKind() {
        assertEquals(NetError.DNS, NetError.of(UnknownHostException("broker.example.com")))
        assertEquals(NetError.TIMEOUT, NetError.of(java.net.SocketTimeoutException("timeout")))
        assertEquals(NetError.AUTH, NetError.ofHttp(401))
        assertEquals(NetError.AUTH, NetError.ofHttp(403))
        assertEquals(NetError.HTTP, NetError.ofHttp(500))
        assertTrue(NetError.describe(UnknownHostException("x")).contains("DNS"))
        assertTrue(
            NetError.tlsReason(javax.net.ssl.SSLHandshakeException("No subject alternative names present"))
                .contains("ім'я")
        )
    }
}
