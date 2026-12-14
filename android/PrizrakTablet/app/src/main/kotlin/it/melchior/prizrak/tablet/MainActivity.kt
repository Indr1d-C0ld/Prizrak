package it.melchior.prizrak.tablet

import android.app.Activity
import android.app.AlertDialog
import android.content.res.Configuration
import android.graphics.Color
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.text.InputFilter
import android.text.InputType
import android.view.*
import android.widget.*
import java.util.concurrent.atomic.AtomicBoolean

class MainActivity : Activity() {
    private val pref by lazy { getSharedPreferences("prizrak", MODE_PRIVATE) }
    private val ui = Handler(Looper.getMainLooper())
    private var rete: Collegamento? = null
    private var pin: String? = null
    private var dialogo: AlertDialog? = null
    private lateinit var stato: TextView
    private lateinit var avviso: TextView
    private lateinit var mfd: MfdView
    private val riprova = Runnable { collega() }
    private val modi = arrayOf("Coppia", "Sinistro", "Destro")

    override fun onCreate(b: Bundle?) {
        super.onCreate(b)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        val d = resources.displayMetrics.density
        fun testo(t: String, colore: Int) = TextView(this).apply {
            text = t
            gravity = Gravity.CENTER
            setTextColor(colore)
            setPadding((10*d).toInt(), 0, (10*d).toInt(), 0)
        }
        mfd = MfdView(this) { q, lato, tasto -> rete?.tocco(q, lato, tasto) }
        mfd.modo = pref.getInt("modo", 0)
        stato = testo("", Color.WHITE)
        avviso = testo("", 0xffffbe3c.toInt()).apply { textSize = 19f }
        val barra = LinearLayout(this).apply {
            setBackgroundColor(0xff12281a.toInt())
            addView(stato, LinearLayout.LayoutParams(0, -1, 1f))
            addView(testo(modi[mfd.modo], 0xff78ff8c.toInt()).apply {
                setOnClickListener {
                    mfd.modo = (mfd.modo + 1) % 3
                    text = modi[mfd.modo]
                    pref.edit().putInt("modo", mfd.modo).apply()
                }
            }, -2, -1)
            addView(testo("Rete", 0xff5adcff.toInt()).apply {
                setOnClickListener { impostazioni() }
            }, -2, -1)
        }
        setContentView(LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            isMotionEventSplittingEnabled = false
            setBackgroundColor(Color.BLACK)
            addView(barra, -1, (48*d).toInt())
            addView(FrameLayout(context).apply {
                addView(mfd)
                addView(avviso)
            }, LinearLayout.LayoutParams(-1, 0, 1f))
            if (Build.VERSION.SDK_INT >= 30) setOnApplyWindowInsetsListener { v, w ->
                val i = w.getInsets(WindowInsets.Type.displayCutout())
                v.setPadding(i.left, i.top, i.right, i.bottom)
                w
            }
        })
    }

    override fun onWindowFocusChanged(focus: Boolean) {
        super.onWindowFocusChanged(focus)
        if (!focus) mfd.annulla()
        else if (Build.VERSION.SDK_INT >= 30) {
            window.insetsController?.apply {
                hide(WindowInsets.Type.systemBars())
                systemBarsBehavior = WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            }
        } else {
            @Suppress("DEPRECATION")
            window.decorView.systemUiVisibility = View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or
                View.SYSTEM_UI_FLAG_FULLSCREEN or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
        }
    }

    override fun onConfigurationChanged(c: Configuration) {
        super.onConfigurationChanged(c)
        mfd.annulla()
    }

    override fun onResume() {
        super.onResume()
        if (dialogo == null) collega()
    }

    override fun onPause() {
        ferma("Sospeso")
        super.onPause()
    }

    private fun ferma(messaggio: String) {
        ui.removeCallbacks(riprova)
        rete?.chiudi()
        rete = null
        mfd.mostra(null)
        stato.text = "Prizrak"
        avviso.text = messaggio
        avviso.visibility = View.VISIBLE
    }

    private fun collega() {
        val host = pref.getString("host", "").orEmpty()
        ferma(if (host.isEmpty()) "Ricerca del PC…" else "Connessione a $host…")
        val pendente = AtomicBoolean()
        lateinit var c: Collegamento
        fun pubblica(azione: () -> Unit) {
            ui.post { if (rete === c) azione() }
        }
        c = Collegamento(host, pref.getString("sha", null), pin,
            abbina = { pc, sha -> pubblica {
                ferma("Abbinamento")
                abbina(pc, sha)
            } },
            aggiorna = {
                if (pendente.compareAndSet(false, true)) pubblica {
                    pendente.set(false)
                    c.quadro?.let { q ->
                        mfd.mostra(q)
                        avviso.visibility = if (q.stato == 0) View.VISIBLE else View.GONE
                        if (q.stato == 0) avviso.text = "Strumenti fuori linea"
                        val modo = when (q.stato) {
                            0 -> "PC connesso"
                            1 -> "Sola lettura"
                            else -> "Interattivo"
                        }
                        val s = if (q.ultimo == 0L) modo else "$modo · ✓ ${q.ultimo}"
                        if (stato.text != s) stato.text = s
                    }
                }
            },
            fine = { motivo, ritenta -> pubblica {
                if (ritenta) {
                    ferma("$motivo · riprovo…")
                    ui.postDelayed(riprova, 2000)
                } else {
                    pin = null
                    ferma("$motivo\nApri Rete per riprovare")
                }
            } })
        rete = c
        c.avvia()
    }

    private fun apri(builder: AlertDialog.Builder) {
        dialogo = builder.setOnDismissListener { dialogo = null }.show()
    }

    private fun impostazioni() {
        ferma("Connessione sospesa")
        val indirizzo = EditText(this).apply {
            setSingleLine()
            hint = "Vuoto per ricerca automatica"
            setText(pref.getString("host", ""))
        }
        val sha = pref.getString("sha", null)?.take(16) ?: "nessuna"
        apri(AlertDialog.Builder(this).setTitle("Indirizzo PC")
            .setMessage("Impronta salvata · $sha").setView(indirizzo)
            .setPositiveButton("Connetti") { _, _ ->
                pref.edit().putString("host", indirizzo.text.toString().trim()).apply()
                collega()
            }
            .setNeutralButton("Dimentica PC") { _, _ ->
                pin = null
                pref.edit().remove("sha").putString("host", indirizzo.text.toString().trim()).apply()
                collega()
            }
            .setNegativeButton("Annulla") { _, _ -> collega() }
            .setOnCancelListener { collega() })
    }

    private fun abbina(pc: String, sha: String) {
        val codice = EditText(this).apply {
            inputType = InputType.TYPE_CLASS_NUMBER or InputType.TYPE_NUMBER_VARIATION_PASSWORD
            filters = arrayOf(InputFilter.LengthFilter(6))
            hint = "PIN di 6 cifre"
            isSaveEnabled = false
        }
        val conferma = CheckBox(this).apply { text = "L’impronta coincide con quella sul PC" }
        val campi = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            addView(conferma)
            addView(codice)
        }
        apri(AlertDialog.Builder(this).setTitle("Verifica $pc")
            .setMessage("SHA-256 · primi 16 caratteri\n${sha.take(16)}")
            .setView(ScrollView(this).apply { addView(campi) })
            .setNegativeButton("Annulla", null)
            .setPositiveButton("Abbina", null))
        val a = dialogo!!
        a.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener {
            val cifre = codice.text.toString()
            if (!conferma.isChecked || !cifre.matches(Regex("[0-9]{6}"))) {
                codice.error = "Conferma l’impronta e inserisci 6 cifre"
            } else {
                pref.edit().putString("sha", sha).apply()
                pin = cifre
                a.dismiss()
                collega()
            }
        }
    }
}
