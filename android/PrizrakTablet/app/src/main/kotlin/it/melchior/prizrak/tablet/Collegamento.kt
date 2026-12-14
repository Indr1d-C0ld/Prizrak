package it.melchior.prizrak.tablet

import java.io.DataInputStream
import java.net.InetSocketAddress
import java.net.Socket
import java.security.MessageDigest
import java.security.cert.CertificateException
import java.security.cert.X509Certificate
import java.util.concurrent.Executors
import javax.net.ssl.SSLContext
import javax.net.ssl.SSLSocket
import javax.net.ssl.X509TrustManager

private class Verifica(val attesa: String?) : X509TrustManager {
    var vista: String? = null
    override fun getAcceptedIssuers() = emptyArray<X509Certificate>()
    override fun checkClientTrusted(chain: Array<X509Certificate>, auth: String) {
        throw CertificateException()
    }

    override fun checkServerTrusted(chain: Array<X509Certificate>, auth: String) {
        val hash = MessageDigest.getInstance("SHA-256").digest(chain.first().encoded)
        vista = hash.joinToString("") { "%02X".format(it.toInt() and 255) }
        if (vista != attesa) throw CertificateException("Impronta da verificare")
    }
}

// Un'istanza per connessione. Nessuna coda o numerazione sopravvive al socket.
class Collegamento(
    private val manuale: String,
    private val impronta: String?,
    private val pin: String?,
    private val abbina: (String, String) -> Unit,
    private val aggiorna: () -> Unit,
    private val fine: (String, Boolean) -> Unit
) {
    @Volatile private var attivo = true
    @Volatile private var socket: Socket? = null
    @Volatile var quadro: Quadro? = null
        private set
    private val scrittore = Executors.newSingleThreadExecutor()
    private var progressivo = 0L
    private lateinit var tls: SSLSocket

    fun avvia() = Thread(::gira, "Prizrak").start()

    fun chiudi() {
        attivo = false
        quadro = null
        scrittore.shutdownNow()
        val s = socket ?: return
        Thread { runCatching { s.close() } }.start()
    }

    fun tocco(q: Quadro, lato: Int, tasto: Int) {
        if (q.stato != 2 || lato !in 0..1 || tasto !in 0..9) return
        scrittore.execute {
            if (!attivo || quadro?.generazione != q.generazione) return@execute
            try {
                scrivi("T ${++progressivo} ${q.id} ${q.revisione} $lato $tasto")
            } catch (_: Exception) {
                quadro = null
                socket?.close()
            }
        }
    }

    private fun scrivi(riga: String) {
        tls.outputStream.apply {
            write((riga + "\n").toByteArray(Charsets.US_ASCII))
            flush()
        }
    }

    private fun gira() {
        var inAutenticazione = false
        try {
            val host = manuale.ifEmpty { Scoperta.cerca(PORTA) ?: return fine("PC non trovato", true) }
            Socket().use { s ->
                socket = s
                if (!attivo) return
                s.tcpNoDelay = true
                s.soTimeout = 4000
                s.connect(InetSocketAddress(host, PORTA), 3000)
                val verifica = Verifica(impronta)
                val ctx = SSLContext.getInstance("TLS")
                ctx.init(null, arrayOf(verifica), null)
                tls = ctx.socketFactory.createSocket(s, host, PORTA, true) as SSLSocket
                tls.use {
                    try {
                        tls.startHandshake()
                    } catch (e: Exception) {
                        val vista = verifica.vista ?: throw e
                        if (impronta == null) return abbina(host, vista)
                        if (vista != impronta) return fine("Certificato cambiato · PIN bloccato", false)
                        throw e
                    }
                    check(impronta != null && verifica.vista == impronta)
                    if (pin == null) return abbina(host, impronta)
                    require(pin.matches(Regex("[0-9]{6}")))
                    if (!attivo) return
                    val input = DataInputStream(tls.inputStream.buffered())
                    inAutenticazione = true
                    scrivi("PRZMFD1 $pin")
                    val risposta = ByteArray(3)
                    input.readFully(risposta)
                    when (String(risposta, Charsets.US_ASCII)) {
                        "NO\n" -> return fine("Accesso negato · verifica il PIN", false)
                        "OK\n" -> inAutenticazione = false
                        else -> return fine("Risposta inattesa", false)
                    }
                    val lettore = Lettore()
                    while (attivo) {
                        quadro = lettore.leggi(input)
                        aggiorna()
                    }
                }
            }
        } catch (_: Exception) {
            if (attivo) fine(if (inAutenticazione) "Accesso non confermato" else "Connessione persa", !inAutenticazione)
        } finally {
            quadro = null
        }
    }
}
