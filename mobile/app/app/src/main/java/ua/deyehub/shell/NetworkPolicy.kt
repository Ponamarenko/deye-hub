package ua.deyehub.shell

/**
 * Where a plain HTTP request is allowed.
 *
 * network_security_config.xml cannot describe address ranges, so it forbids
 * cleartext everywhere and the app allows HTTP only for a private LAN address
 * or a .local name. Everything else must use HTTPS/TLS.
 */
object NetworkPolicy {

    fun isPrivateHost(host: String): Boolean {
        val h = host.trim().lowercase().removePrefix("[").removeSuffix("]")
        if (h.isEmpty()) return false
        if (h == "localhost" || h.endsWith(".local")) return true
        if (h.contains(":")) {
            return h == "::1" || h.startsWith("fe80:") || h.startsWith("fc") || h.startsWith("fd")
        }
        val parts = h.split(".")
        if (parts.size != 4) return false
        val octets = IntArray(4)
        for (i in 0 until 4) {
            val v = parts[i].toIntOrNull() ?: return false
            if (v !in 0..255) return false
            octets[i] = v
        }
        return when {
            octets[0] == 10 -> true
            octets[0] == 127 -> true
            octets[0] == 192 && octets[1] == 168 -> true
            octets[0] == 172 && octets[1] in 16..31 -> true
            octets[0] == 169 && octets[1] == 254 -> true
            else -> false
        }
    }

    fun hostOf(url: String): String {
        val withoutScheme = url.trim().substringAfter("://", url.trim())
        val hostPort = withoutScheme.substringBefore("/").substringBefore("?")
        return if (hostPort.startsWith("[")) {
            hostPort.substringAfter("[").substringBefore("]")
        } else {
            hostPort.substringBefore(":")
        }
    }

    fun allowed(url: String): Boolean {
        val u = url.trim()
        return when {
            u.startsWith("https://", ignoreCase = true) -> true
            u.startsWith("http://", ignoreCase = true) -> isPrivateHost(hostOf(u))
            else -> false
        }
    }
}
