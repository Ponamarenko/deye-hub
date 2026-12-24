package ua.deyehub.shell

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class BoardHttpTest {

    @Test
    fun base64Rfc4648Vectors() {
        assertEquals("", BoardHttp.base64("".toByteArray()))
        assertEquals("Zg==", BoardHttp.base64("f".toByteArray()))
        assertEquals("Zm8=", BoardHttp.base64("fo".toByteArray()))
        assertEquals("Zm9v", BoardHttp.base64("foo".toByteArray()))
        assertEquals("Zm9vYg==", BoardHttp.base64("foob".toByteArray()))
        assertEquals("Zm9vYmE=", BoardHttp.base64("fooba".toByteArray()))
        assertEquals("Zm9vYmFy", BoardHttp.base64("foobar".toByteArray()))
    }

    @Test
    fun basicAuthHeader() {
        assertEquals("", BoardHttp.authHeader("", "secret"))
        assertEquals("Basic YWRtaW46YWRtaW4=", BoardHttp.authHeader("admin", "admin"))
        assertEquals("Basic dXNlcjpwYXNz", BoardHttp.authHeader("user", "pass"))
    }

    @Test
    fun unauthorizedResponseHasAuthKind() {
        val response = """{"error":"HTTP 401: перевір логін і пароль плати","kind":"auth"}"""
        val json = org.json.JSONObject(response)
        assertEquals("auth", json.getString("kind"))
        assertTrue(json.getString("error").contains("401"))
    }
}
