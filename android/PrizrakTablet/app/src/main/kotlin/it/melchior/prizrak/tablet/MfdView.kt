package it.melchior.prizrak.tablet

import android.content.Context
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.RectF
import android.view.MotionEvent
import android.view.View

class MfdView(context: Context, private val invia: (Quadro, Int, Int) -> Unit) : View(context) {
    private val immagini = Array(2) { Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888) }
    private val pannelli = Array(2) { RectF() }
    private val pixel = Paint().apply { isFilterBitmap = false }
    private val luce = Paint().apply { color = 0x66ffffff }
    private var quadro: Quadro? = null
    private var contatto: Quadro? = null
    private var lato = 0
    private var tasto = 0
    var modo = 0 // 0 coppia, 1 sinistro, 2 destro
        set(value) {
            field = value
            disponi()
        }

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) = disponi()

    private fun disponi() {
        annulla()
        val dx = if (modo == 0 && width >= height) width / 2 else width
        val dy = if (modo == 0 && width < height) height / 2 else height
        val scala = minOf(dx.toFloat() / W, dy.toFloat() / H)
        for ((i, r) in pannelli.withIndex()) {
            val x = (dx - W * scala) / 2 + i * (width - dx)
            val y = (dy - H * scala) / 2 + i * (height - dy)
            if (modo == 0 || modo == i + 1) r.set(x, y, x + W * scala, y + H * scala)
            else r.setEmpty()
        }
        invalidate()
    }

    fun mostra(q: Quadro?) {
        if (contatto?.generazione != q?.generazione) annulla()
        quadro = q
        if (q != null && q.stato != 0) immagini.forEachIndexed { i, b ->
            b.setPixels(q.pixel, i * W * H, W, 0, 0, W, H)
        }
        invalidate()
    }

    private fun area(k: Int): RectF {
        val x = 17f + 25 * (k % 5)
        val y = if (k < 5) 8f else 129f
        return RectF(x, y, x + 24, y + 31)
    }
    private val aree = List(10, ::area)

    override fun onDraw(canvas: Canvas) {
        if (quadro == null || quadro?.stato == 0) return
        for ((i, r) in pannelli.withIndex()) {
            if (r.isEmpty) continue
            canvas.drawBitmap(immagini[i], null, r, pixel)
            if (contatto != null && lato == i) {
                canvas.save()
                canvas.translate(r.left, r.top)
                canvas.scale(r.width() / W, r.height() / H)
                canvas.drawRect(aree[tasto], luce)
                canvas.restore()
            }
        }
    }

    fun annulla() {
        if (contatto != null) {
            contatto = null
            invalidate()
        }
    }

    private fun cerca(x: Float, y: Float): Int {
        val r = pannelli[lato]
        if (!r.contains(x, y)) return -1
        return aree.indexOfFirst { it.contains((x-r.left)*W/r.width(), (y-r.top)*H/r.height()) }
    }

    override fun onTouchEvent(e: MotionEvent): Boolean {
        if (e.actionMasked == MotionEvent.ACTION_DOWN) {
            annulla()
            val q = quadro ?: return false
            if (q.stato != 2) return false
            lato = if (pannelli[0].contains(e.x, e.y)) 0 else 1
            tasto = cerca(e.x, e.y)
            if (tasto < 0) return false
            performHapticFeedback(android.view.HapticFeedbackConstants.VIRTUAL_KEY)
            contatto = q
            invalidate()
            return true
        }
        val q = contatto ?: return true
        if (e.pointerCount != 1 || e.actionMasked == MotionEvent.ACTION_CANCEL ||
            cerca(e.x, e.y) != tasto || (0 until e.historySize).any {
                cerca(e.getHistoricalX(it), e.getHistoricalY(it)) != tasto
            }) {
            annulla()
        } else if (e.actionMasked == MotionEvent.ACTION_UP) {
            annulla()
            // Il dito può restare fermo più di 400 ms. Usa l’ultima immagine
            // solo se ha mantenuto la stessa disposizione durante tutto il gesto.
            quadro?.takeIf { it.generazione == q.generazione }?.let { invia(it, lato, tasto) }
        }
        return true
    }
}
