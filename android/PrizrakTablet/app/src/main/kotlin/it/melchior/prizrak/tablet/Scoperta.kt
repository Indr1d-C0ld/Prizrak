package it.melchior.prizrak.tablet

import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress
import java.net.NetworkInterface

object Scoperta {
    fun cerca(porta: Int, attesaMs: Int = 1200): String? {
        try {
            DatagramSocket().use { s ->
                s.broadcast = true
                s.soTimeout = 300
                val sonda = "PRZMFD1?".toByteArray(Charsets.US_ASCII)
                val mete = LinkedHashSet<InetAddress>()
                mete.add(InetAddress.getByName("255.255.255.255"))
                try {
                    for (rete in NetworkInterface.getNetworkInterfaces())
                        if (rete.isUp && !rete.isLoopback) for (a in rete.interfaceAddresses) a.broadcast?.let { mete.add(it) }
                } catch (_: Exception) {}
                for (m in mete) try { s.send(DatagramPacket(sonda, sonda.size, m, porta)) } catch (_: Exception) {}
                val fine = System.currentTimeMillis() + attesaMs
                val b = ByteArray(64)
                while (System.currentTimeMillis() < fine) {
                    val p = DatagramPacket(b, b.size)
                    try { s.receive(p) } catch (_: Exception) { continue }
                    if (String(b, 0, p.length, Charsets.US_ASCII) == "PRZMFD1!") return p.address.hostAddress
                }
            }
        } catch (_: Exception) {}
        return null
    }
}
