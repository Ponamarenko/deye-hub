package ua.deyehub.shell

import android.content.Context
import android.net.nsd.NsdManager
import android.net.nsd.NsdServiceInfo
import android.os.Handler
import android.os.Looper
import java.net.InetAddress
import java.net.InetSocketAddress
import java.net.Socket
import java.util.concurrent.atomic.AtomicBoolean

/**
 * Local search for the board: one TCP probe of the saved address with a short
 * timeout, then one mDNS lookup of "_http._tcp." for a name that starts with
 * "deye-". No subnet sweep.
 */
object LocalProbe {

    fun reachable(host: String, port: Int, timeoutMs: Int): Boolean {
        val socket = Socket()
        return try {
            socket.connect(InetSocketAddress(InetAddress.getByName(host), port), timeoutMs)
            true
        } catch (e: Exception) {
            false
        } finally {
            try { socket.close() } catch (e: Exception) { }
        }
    }

    /**
     * Call on the main thread. [done] gets the board address, or null when
     * nothing answered within [timeoutMs].
     */
    fun findBoard(context: Context, timeoutMs: Int, done: (String?) -> Unit) {
        val nsd = try {
            context.getSystemService(Context.NSD_SERVICE) as? NsdManager
        } catch (e: Exception) {
            null
        }
        if (nsd == null) {
            done(null)
            return
        }
        val main = Handler(Looper.getMainLooper())
        val finished = AtomicBoolean(false)
        lateinit var listener: NsdManager.DiscoveryListener

        fun finish(host: String?) {
            if (!finished.compareAndSet(false, true)) return
            try { nsd.stopServiceDiscovery(listener) } catch (e: Exception) { }
            main.removeCallbacksAndMessages(null)
            done(host)
        }

        listener = object : NsdManager.DiscoveryListener {
            override fun onStartDiscoveryFailed(serviceType: String?, errorCode: Int) {
                finish(null)
            }

            override fun onStopDiscoveryFailed(serviceType: String?, errorCode: Int) { }

            override fun onDiscoveryStarted(serviceType: String?) { }

            override fun onDiscoveryStopped(serviceType: String?) { }

            override fun onServiceFound(service: NsdServiceInfo?) {
                val info = service ?: return
                val name = info.serviceName ?: return
                if (!name.startsWith("deye-", ignoreCase = true)) return
                try {
                    nsd.resolveService(info, object : NsdManager.ResolveListener {
                        override fun onServiceResolved(resolved: NsdServiceInfo?) {
                            val host = resolved?.host?.hostAddress ?: return
                            if (host.isNotEmpty()) finish(host)
                        }

                        override fun onResolveFailed(serviceInfo: NsdServiceInfo?, errorCode: Int) { }
                    })
                } catch (e: Exception) { }
            }

            override fun onServiceLost(service: NsdServiceInfo?) { }
        }

        try {
            nsd.discoverServices("_http._tcp.", NsdManager.PROTOCOL_DNS_SD, listener)
        } catch (e: Exception) {
            finish(null)
            return
        }
        main.postDelayed({ finish(null) }, timeoutMs.toLong())
    }
}
