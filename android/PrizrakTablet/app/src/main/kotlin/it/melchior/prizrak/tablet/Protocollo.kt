package it.melchior.prizrak.tablet

import java.io.DataInputStream
import java.nio.ByteBuffer
import java.util.zip.Inflater

const val PORTA = 18512
const val W = 160
const val H = 168
private const val DIM = 16 + 768 + 2 * W * H

class Quadro(val id: Long, val revisione: Long, val ultimo: Long, val stato: Int,
             val pixel: IntArray, val generazione: Long)

class Lettore {
    private val compresso = ByteArray(65536)
    private val dati = ByteArray(DIM + 1)
    private val palette = IntArray(256)
    private var generazione = 0L
    private var precedente = -1L

    fun leggi(input: DataInputStream): Quadro {
        val n = input.readInt()
        require(n in 1..compresso.size)
        input.readFully(compresso, 0, n)
        val z = Inflater()
        try {
            z.setInput(compresso, 0, n)
            require(z.inflate(dati) == DIM && z.finished() && z.remaining == 0)
        } finally {
            z.end()
        }
        val b = ByteBuffer.wrap(dati)
        fun u32() = b.int.toLong() and 0xffffffffL
        fun u8() = b.get().toInt() and 255
        val id = u32()
        val rev = u32()
        val ultimo = u32()
        val stato = b.int
        require(stato in 0..2)
        // Anche una pausa saltata dal rendering invalida il gesto in corso.
        if (stato != 2 || precedente != rev) generazione++
        precedente = rev
        for (i in palette.indices)
            palette[i] = -0x1000000 or (u8() shl 16) or (u8() shl 8) or u8()
        return Quadro(id, rev, ultimo, stato, IntArray(2 * W * H) { palette[u8()] }, generazione)
    }
}
