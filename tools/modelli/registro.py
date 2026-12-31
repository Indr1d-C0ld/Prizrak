"""Il registro dei modelli (nodo 123): da dove viene ogni file di data/modelli e data/siti, in che cosa differisce, chi lo usa nel mondo, e chi può riscriverlo.

Lo usano costruisci.py, unita/costruisci_unita.py, unita/cisterna_upaz.py e corpi.py, che hanno le opzioni di tools/guardia.py più --anche-congelati. Le regole:
- ogni file è uguale alla sua sorgente, corpo compreso, o sta in a_mano.json col motivo; una differenza non dichiarata è un errore, e anche una dichiarata che non c'è più;
- un modello si scrive intero, col suo [corpo] dalle masse di masse/*.json; se la massa manca non si scrive niente;
- un modello usato nel mondo è congelato: volume e massa contano nella simulazione, ingombro e vertici negli urti e nel disegno. L'elenco si ricava dai dati (`usati`).
Il nome di un modello è quello che usa il gioco: il percorso sotto data/modelli senza .toml. Quello di un sito comincia con «siti/».
"""
import glob
import hashlib
import json
import os
import re
import struct
import sys
import tempfile
import tomllib

os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")   # prima di numpy: i processi sono già in parallelo

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [QUI, os.path.join(QUI, "unita"), os.path.join(QUI, "..", "stile")]
sys.path.append(os.path.dirname(QUI))

import corpi  # noqa: E402
import guardia  # noqa: E402

DATI = guardia.DATI
A_MANO = os.path.join(QUI, "a_mano.json")


# ---------------------------------------------------------------- nomi e file

def relativo(nome):
    return ("" if nome.startswith("siti/") else "modelli/") + nome + ".toml"


def leggi(nome):
    p = os.path.join(DATI, relativo(nome))
    if not os.path.exists(p):
        return None
    with open(p, encoding="utf-8") as f:
        return f.read()


def dichiarati():
    """a_mano.json: {nome: {"file", "campo", "motivo", "sha256"}}. `campo` è «tutto» (nessuna sorgente) o quello che differisce, come lo chiama `campi`."""
    with open(A_MANO, encoding="utf-8") as f:
        return {r["file"]: r for r in json.load(f)}


# ---------------------------------------------------------------- le sorgenti

def sorgenti_base():
    """{nome: funzione che dà il testo senza [corpo]}: i modelli di data/modelli fuori da unita/, e i siti."""
    import armi_modelli
    import catalogo
    import luoghi_modelli
    import siti
    import velivolo
    m = {**catalogo.MODELLI, **velivolo.MODELLI, **luoghi_modelli.MODELLI, **armi_modelli.MODELLI}
    fuori = {n: (lambda f=f: f().toml()[0]) for n, f in m.items()}
    fuori.update({"siti/" + n: (lambda f=f: siti.toml(f())) for n, f in siti.SITI.items()})
    return fuori


_sorgenti = {}


def _rifai(nome):
    try:
        testo = _sorgenti[nome]()
        return nome, testo if nome.startswith("siti/") else corpi.con_corpo(nome, testo, corpi.masse()), None
    except Exception as e:   # una voce sbagliata non ferma le altre: si dice
        return nome, None, f"{type(e).__name__}: {e}"


def rifai(sorgenti, nomi, processi):
    """({nome: testo intero}, {nome: errore}). I modelli si rifanno in memoria, in più processi."""
    global _sorgenti
    _sorgenti = sorgenti
    if processi > 1 and len(nomi) > 8:
        import multiprocessing
        with multiprocessing.get_context("fork").Pool(processi) as p:
            esiti = p.map(_rifai, nomi, chunksize=4)
    else:
        esiti = [_rifai(n) for n in nomi]
    return {n: t for n, t, e in esiti if e is None}, {n: e for n, _, e in esiti if e is not None}


# ---------------------------------------------------------------- le differenze

def _virgola(v):
    return f"{v:g}".replace(".", ",") if isinstance(v, float) else str(v)


def campi(vecchio, nuovo):
    """{campo: che cosa cambia} fra il file che c'è e quello rifatto. Campi: testa, materiali, facce, quote, ordine, parti, corpo; «testo» se cambia solo la scrittura."""
    if vecchio == nuovo:
        return {}
    a, b, d = tomllib.loads(vecchio), tomllib.loads(nuovo), {}
    if "geometria" not in a or "geometria" not in b:   # un sito
        return {"testo": guardia.differenza(nuovo.encode(), vecchio.encode())}
    testa = [k for k in ("nome", "categoria", "fonti", "dimensioni_m") if a.get(k) != b.get(k)]
    if testa:
        d["testa"] = "cambia " + ", ".join(testa)
    if a.get("materiali") != b.get("materiali"):
        d["materiali"] = "vernici o gradini diversi"
    ga, gb = a["geometria"], b["geometria"]
    if ga != gb:
        va, vb = ga["vertici"], gb["vertici"]
        insieme = lambda g: sorted((sorted(tuple(g["vertici"][i]) for i in f), m) for f, m in zip(g["facce"], g["materiali_facce"]))
        if insieme(ga) == insieme(gb):
            d["ordine"] = "stesse facce, in un altro ordine o da un altro vertice"
        elif len(va) == len(vb) and ga["facce"] == gb["facce"] and ga["materiali_facce"] == gb["materiali_facce"]:
            s = [max((q[k] - p[k] for p, q in zip(va, vb)), key=abs) for k in range(3)]
            d["quote"] = "vertici spostati fino a " + ", ".join(f"{c} {v:+.3f} m".replace(".", ",") for c, v in zip("xyz", s) if v)
        else:
            d["facce"] = f"facce {len(ga['facce'])}, rifatte {len(gb['facce'])}; vertici {len(va)}, rifatti {len(vb)}"
    if a.get("parti") != b.get("parti"):
        d["parti"] = f"parti mobili {len(a.get('parti', []))}, rifatte {len(b.get('parti', []))}, o con altri perni"
    ca, cb = a.get("corpo"), b.get("corpo")
    if ca != cb:
        if not ca or not cb:
            d["corpo"] = "il file non ha [corpo]" if not ca else "rifatto senza [corpo]"
        else:
            d["corpo"] = "; ".join(f"{k} {_virgola(ca.get(k, '—'))}, rifatto {_virgola(cb.get(k, '—'))}" for k in dict.fromkeys([*ca, *cb]) if ca.get(k) != cb.get(k) and k != "volumi_m3") or "volumi per materiale diversi"
    return d or {"testo": "stessi dati, scritti in un altro modo"}


def confronta(sorgenti, nomi, processi, ambito=None, corpo_solo=False):
    """Il controllo, una riga per file che non torna. `ambito(relativo)` dice quali file di data/ spettano a questo strumento: uno senza sorgente e non dichiarato è
    un errore. Ritorna quante cose non vanno."""
    mano, male = dichiarati(), 0

    def no(testo):
        nonlocal male
        male += 1
        print("DIVERSO     " + testo)

    fatti, errori = rifai(sorgenti, nomi, processi)
    uguali = 0
    for n in nomi:
        c_e, r = leggi(n), mano.get(n)
        if n in errori:
            no(f"{n}: non si rifà: {errori[n]}")
            continue
        if c_e is None:
            no(f"{n}: la sorgente c'è, il file data/{relativo(n)} no. Si scrive con --scrivi {n}")
            continue
        d = campi(c_e, fatti[n])
        if r and _sha(c_e) != r["sha256"]:
            no(f"{n}: è dichiarato in a_mano.json, ma il file non è più quello di allora (SHA-256 {_sha(c_e)[:16]}…)")
        elif r and set(d) != {r["campo"]}:
            no(f"{n}: a_mano.json dichiara «{r['campo']}», " + (f"ma cambia {', '.join(d)}: {'; '.join(d.values())}" if d else "ma ora è uguale alla sorgente: la voce va tolta"))
        elif r:
            print(f"dichiarato  {n}, {r['campo']}: {d[r['campo']]}. {r['motivo']}")
        elif d:
            no(f"{n}: " + "; ".join(f"{k}: {v}" for k, v in d.items()))
        else:
            uguali += 1
    a_mano = 0
    if ambito:
        for n, r in mano.items():
            if not ambito(relativo(n)) or n in sorgenti:
                continue
            c_e = leggi(n)
            if c_e is None or _sha(c_e) != r["sha256"]:
                no(f"{n}: è dichiarato in a_mano.json, ma " + ("il file non c'è più" if c_e is None else "il file non è più quello di allora"))
            elif r["campo"] != "tutto":
                no(f"{n}: a_mano.json dichiara «{r['campo']}», ma nessuna sorgente lo fa: il campo è «tutto»")
            else:
                a_mano += 1
                print(f"a mano      {n}: {r['motivo']}")
        noti = {relativo(n) for n in sorgenti} | {relativo(n) for n in mano} | {"modelli/FORMATO.md"}
        for radice, _, file in sorted(os.walk(DATI)):
            for f in sorted(file):
                p = os.path.relpath(os.path.join(radice, f), DATI)
                if ambito(p) and p not in noti:
                    no(f"data/{p}: nessuna sorgente lo fa e a_mano.json non lo dichiara")
    print(f"{uguali} file uguali alla sorgente, {sum(n in mano for n in nomi if n in fatti)} con una differenza dichiarata, {a_mano} fatti a mano; {male} da sistemare. Niente scritto")
    return male


def _sha(testo):
    return hashlib.sha256(testo.encode("utf-8")).hexdigest()


# ---------------------------------------------------------------- chi li usa, e quanto misurano

CHIAVI = {"modello", "modelli", "mezzi", "voci", "vagone", "sagoma", "sagome_esche"}   # i campi dei dati che nominano un modello: come prove_strumenti_123.cpp
NEL_CODICE = re.compile(r'/modelli/([a-z0-9_/]+)\.toml"|\bmodello\("([a-z0-9_/]+)"\)|\bmetti\("([a-z0-9_/]+)"')


def usati():
    """{nome: [chi lo usa]}, dai dati: mondo.bin, ogni TOML fuori da data/modelli (lotti, luoghi, siti, colonne, scenari, ricette, traffico, voli, fascicoli) e i
    pochi che il motore nomina nel codice."""
    chi = {}

    def segna(nome, dove):
        if dove not in chi.setdefault(nome, []):
            chi[nome].append(dove)

    with open(os.path.join(DATI, "mondo", "mondo.bin"), "rb") as f:
        b = f.read()
    n, = struct.unpack_from("<I", b, 4)
    p, nomi = 8, []
    for _ in range(n):
        l, = struct.unpack_from("<H", b, p)
        nomi.append(b[p + 2:p + 2 + l].decode())
        p += 2 + l
    celle, = struct.unpack_from("<I", b, p)
    p += 4 + 4 * celle
    punti, = struct.unpack_from("<I", b, p)
    quanti = [0] * n
    for m, in struct.iter_unpack("<H10x", b[p + 4:p + 4 + 12 * punti]):
        quanti[m] += 1
    for m, q in zip(nomi, quanti):
        segna(m, f"mondo.bin ({q} posati)")

    def cerca(x, chiave, dove):
        if isinstance(x, dict):
            for k, v in x.items():
                cerca(v, k, dove)
        elif isinstance(x, list):
            for v in x:
                cerca(v, chiave, dove)
        elif isinstance(x, str) and (x.startswith("unita/") or chiave in CHIAVI and os.path.exists(os.path.join(DATI, relativo(x)))):
            segna(x, dove)

    for f in sorted(glob.glob(os.path.join(DATI, "**", "*.toml"), recursive=True)):
        r = os.path.relpath(f, DATI)
        if not r.startswith("modelli" + os.sep) and not r.startswith("grezzi" + os.sep):
            with open(f, "rb") as h:
                cerca(tomllib.load(h), "", r)
    motore = os.path.join(guardia.RADICE, "engine")
    for f in sorted(glob.glob(os.path.join(motore, "app", "*.cpp")) + glob.glob(os.path.join(motore, "grafica", "src", "*.cpp"))):
        with open(f, encoding="utf-8") as h:
            for t in NEL_CODICE.findall(h.read()):
                nome = next(filter(None, t))
                if os.path.exists(os.path.join(DATI, relativo(nome))):   # metti("…") lo usano anche altri, con altre parole
                    segna(nome, "engine/" + os.path.relpath(f, motore))
    for f in glob.glob(os.path.join(DATI, "siti", "*.toml")):
        segna("siti/" + os.path.basename(f)[:-5], "la difesa aerea, che lo dispone sul terreno")
    return chi


def misure(testo):
    """Le misure che contano per la simulazione: ingombro (dai vertici, come lo calcola il motore), volume, massa, numero dei solidi."""
    t = tomllib.loads(testo)
    v, c = t["geometria"]["vertici"], t.get("corpo", {})
    return dict(ingombro_m=" × ".join(f"{max(p[k] for p in v) - min(p[k] for p in v):.3f}" for k in range(3)),
                volume_m3=f"{c.get('volume_m3', 0.0):.3f}", massa_kg=f"{c.get('massa_kg', 0.0):.1f}", solidi=str(c.get("solidi", 0)))


def elenco_congelati():
    """Le righe di engine/test/modelli_congelati_123.txt: la prova del motore le confronta coi file."""
    r = ["# I modelli usati nel mondo e le loro misure: nome; ingombro x, y, z (m); volume (m³); massa (kg); solidi. La legge prove_strumenti_123.cpp.",
         "# Rifatto da: python3 -I tools/modelli/costruisci.py --elenco-congelati > engine/test/modelli_congelati_123.txt",
         "# Una riga nuova si aggiunge quando un modello nuovo entra nel mondo. Una riga che CAMBIA vuol dire simulazione diversa: prima si guarda l'impronta e i nastri."]
    for n in sorted(usati()):
        testo = None if n.startswith("siti/") else leggi(n)
        if testo:
            r.append("; ".join([n, *misure(testo)["ingombro_m"].split(" × "), *list(misure(testo).values())[1:]]))
    return "\n".join(r)


# ---------------------------------------------------------------- scrivere

def scrivi(sorgenti, nomi, anche_congelati, processi=1):
    """--scrivi: o tutti i nomi chiesti, o niente. Ritorna il codice d'uscita."""
    nomi = list(dict.fromkeys(nomi))
    mano, chi, ferma = dichiarati(), usati(), False
    fatti, errori = rifai(sorgenti, nomi, processi)
    for n in nomi:
        c_e = leggi(n)
        if n in errori:
            print(f"{n}: non si rifà: {errori[n]}")
            ferma = True
        elif n in mano:
            print(f"{n}: dichiarato in a_mano.json ({mano[n]['campo']}): {mano[n]['motivo']} Per riscriverlo si toglie prima quella voce")
            ferma = True
        elif c_e is not None and n in chi:
            print(f"{n}: congelato, è già nel gioco. Lo usano: " + ", ".join(chi[n][:8]) + (f" e altri {len(chi[n]) - 8}" if len(chi[n]) > 8 else ""))
            if not n.startswith("siti/"):
                a, b = misure(c_e), misure(fatti[n])
                diverse = [f"{k} {a[k]} → {b[k]}" for k in a if a[k] != b[k]]
                print("  misure che cambierebbero: " + ("; ".join(diverse) or "nessuna"))
            d = campi(c_e, fatti[n])
            print("  nel file cambierebbe: " + ("; ".join(f"{k}: {v}" for k, v in d.items()) or "niente"))
            if not anche_congelati:
                print("  per scriverlo lo stesso: --anche-congelati, poi impronta e nastri")
                ferma = True
        if n in fatti and not n.startswith("siti/"):
            for e in difetti(n, fatti[n]):
                print(f"{n}: verifica.py: {e}")
                ferma = ferma or c_e is None   # un modello nuovo nasce giusto; i vecchi hanno i difetti che hanno
    if ferma:
        print("niente scritto")
        return 2
    guardia.scrivi({relativo(n): fatti[n].encode("utf-8") for n in nomi})
    for n in nomi:
        print(f"scritto data/{relativo(n)}" + ("" if n.startswith("siti/") else ": " + ", ".join(f"{k} {v}" for k, v in misure(fatti[n]).items())))
    return 0


def difetti(nome, testo):
    """Gli errori di verifica.py sul testo, prima che diventi un file di data/."""
    import verifica
    with tempfile.TemporaryDirectory(prefix="prizrak-") as t:
        p = os.path.join(t, os.path.basename(nome) + ".toml")
        with open(p, "w", encoding="utf-8") as f:
            f.write(testo)
        return verifica.verifica_modello(p)[0].errori


def altrove(sorgenti, nomi, uscita, processi):
    """--uscita: i nomi chiesti, o tutti, in una cartella che fa da data/."""
    fatti, errori = rifai(sorgenti, nomi, processi)
    guardia.scrivi({relativo(n): t.encode("utf-8") for n, t in fatti.items()}, uscita)
    for n, e in errori.items():
        print(f"{n}: non si rifà: {e}")
    print(f"scritti {len(fatti)} file in {uscita}; data/ non è stata toccata")
    return 1 if errori else 0


# ---------------------------------------------------------------- lo strumento

def opzioni(doc, aggiungi=None):
    def tutte(p):
        p.add_argument("--anche-congelati", action="store_true", help="con --scrivi: anche un modello già usato nel mondo")
        p.add_argument("--processi", type=int, default=min(8, os.cpu_count() or 1), help="quanti insieme (di serie al più 8)")
        if aggiungi:
            aggiungi(p)
    return guardia.argomenti(doc, tutte)


def esegui(o, sorgenti, ambito):
    chiesti = o.scrivi or o.nomi
    if not guardia.conosciuti(chiesti, sorgenti):
        mano = [n for n in chiesti if n in dichiarati()]
        for n in mano:
            print(f"{n} è fatto a mano: {dichiarati()[n]['motivo']}")
        return 2
    if o.scrivi:
        return scrivi(sorgenti, o.scrivi, o.anche_congelati, o.processi)
    nomi = list(dict.fromkeys(chiesti)) or list(sorgenti)
    if o.uscita:
        return altrove(sorgenti, nomi, o.uscita, o.processi)
    return 1 if confronta(sorgenti, nomi, o.processi, None if o.nomi else ambito) else 0
