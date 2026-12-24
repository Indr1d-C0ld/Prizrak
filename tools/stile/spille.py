"""Il file delle spille per il motore, i suoi controlli e i fogli da guardare (docs/17_progetto_obiettivi_e_statistiche.md §4.3 e §5).

Uso, dalla radice del progetto:
  python3 -B tools/stile/spille.py .                     disegna, controlla, scrive data/stile/spille.bin, lo rilegge e fa i fogli
  python3 -B tools/stile/spille.py . --controlla         disegna e controlla soltanto; confronta anche il file che c'è, al byte
  --senza-fogli                                          non rifà le immagini
  --fogli-di-lavoro <cartella>                           scrive lì anche i fogli con tutti i soggetti, nascosti compresi: non vanno pubblicati
  --obiettivi <cartella>                                 legge i .toml degli obiettivi da un'altra cartella (di serie data/obiettivi)
Se un controllo non passa, lo dice, non scrive niente ed esce con 1.

data/stile/spille.bin, formato SPIL versione 1, little endian:
  testa, 16 byte
    char[4] "SPIL"
    u8  versione del formato (1)
    u8  lato in pixel (48)
    u8  indice che vuol dire «niente», trasparente (254)
    u8  zero
    u16 quante spille (184)
    u16 quante forme nascoste (11)
    u32 CRC-32 di tutto quello che segue la testa
  schede, 32 byte l'una: prima le spille nell'ordine del catalogo (i tre gradi di una serie di fila, bronzo, argento, oro), poi le forme
    char[24] identificativo in ASCII, riempito di zeri: la chiave dell'obiettivo; per una forma, il nome della categoria senza accenti
    u8  categoria: 0 ombra, 1 negabilità, 2 ricognizione, 3 volo, 4 rotta, 5 armi, 6 casa, 7 addestramento, 8 ordini, 9 mondo, 10 reparto
    u8  grado: 0 singolo, 1 bronzo, 2 argento, 3 oro; 255 per una forma nascosta
    u8  1 se l'obiettivo è nascosto, altrimenti 0
    u8  zero
    u32 posizione dei pixel dall'inizio del file
  pixel: lato × lato byte per immagine, per righe dall'alto, indici nella palette della carta (data/stile/palette_carta.pal)
"""
import argparse
import glob
import os
import re
import struct
import sys
import tomllib
import unicodedata
import zlib

import numpy as np
from scipy import ndimage as nd

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import palette as P  # noqa: E402
import smalti as S  # noqa: E402

VERSIONE, FORMA_NASCOSTA = 1, 255
TESTA, SCHEDA = struct.Struct("<4sBBBBHHI"), struct.Struct("<24sBBBBI")
CATEGORIE = list(S.FORMA)
N = S.N
# le soglie dei controlli
VICINE = 15.0            # distanza di colore (CIE Lab): una spilla e sé stessa spostata di un pixel distano 11 di mediana, 14 nel 90 % dei casi
SCARTO = 5.0             # quanto il centro del soggetto può stare lontano dal centro della spilla, in pixel
POCO = 0.15              # la parte della spilla che il soggetto deve almeno coprire


def ascii_(s):
    return unicodedata.normalize("NFD", s).encode("ascii", "ignore").decode()


# ---------------------------------------------------------------- il file

def disegna():
    """Tutte le immagini: [(identificativo, categoria, grado, nascosto, pixel)], spille e poi forme."""
    v = []
    for chiave, _, cat, gradi, nasc, soggetto in S.SPILLE:
        oggetti = soggetto()
        v += [(chiave, cat, g, nasc, S.monta(cat, g, oggetti)) for g in gradi]
    return v, [(ascii_(c), c, FORMA_NASCOSTA, True, S.nascosto(c)) for c in CATEGORIE]


def impacchetta(spille, forme):
    voci = spille + forme
    base = TESTA.size + SCHEDA.size * len(voci)
    schede = b"".join(SCHEDA.pack(c.encode("ascii"), CATEGORIE.index(cat), g, int(nasc), 0, base + i * N * N) for i, (c, cat, g, nasc, _) in enumerate(voci))
    corpo = schede + b"".join(p.astype(np.uint8).tobytes() for *_, p in voci)
    return TESTA.pack(b"SPIL", VERSIONE, N, S.TRASP, 0, len(spille), len(forme), zlib.crc32(corpo)) + corpo


def leggi(dati):
    """Il contrario di impacchetta, scritto leggendo solo il formato."""
    firma, versione, lato, niente, _, quante, forme, crc = TESTA.unpack_from(dati)
    if firma != b"SPIL" or versione != VERSIONE:
        raise ValueError("non è un file SPIL versione 1")
    if zlib.crc32(dati[TESTA.size:]) != crc:
        raise ValueError("CRC sbagliato")
    v = []
    for i in range(quante + forme):
        c, cat, g, nasc, _, dove = SCHEDA.unpack_from(dati, TESTA.size + i * SCHEDA.size)
        if dove + lato * lato > len(dati):
            raise ValueError("file troncato")
        v.append((c.rstrip(b"\0").decode("ascii"), cat, g, nasc, np.frombuffer(dati, np.uint8, lato * lato, dove).reshape(lato, lato)))
    return niente, v[:quante], v[quante:]


# ---------------------------------------------------------------- i controlli

def catalogo_scritto(radice):
    """Il catalogo di docs/17 §4.3: {chiave: (nome, categoria, serie, nascosto)}."""
    testo = open(os.path.join(radice, "docs", "17_progetto_obiettivi_e_statistiche.md"), encoding="utf-8").read()
    testo = testo[testo.index("### 4.3"):testo.index("### 4.4")]
    v, cat, serie = {}, None, False
    for r in testo.splitlines():
        if r.startswith("#### "):
            cat = r[5:].split("—")[0].strip().lower()
        elif r.startswith("| Serie |") or r.startswith("| Singolo |"):
            serie = r.startswith("| Serie")
        elif m := re.match(r"\| (?:● )?`(\w+)` ([^|]+?)( \(nascosto\))? \|", r):
            v[m[1]] = (m[2].strip(), cat, serie, bool(m[3]))
    return v


def dai_toml(cartella):
    """Il catalogo del gioco, un file per categoria: ({chiave: (nome, categoria, serie, nascosto)}, {categoria senza accenti: ordine}, file)."""
    v, ordine, file = {}, {}, sorted(glob.glob(os.path.join(cartella, "*.toml")))
    for p in file:
        with open(p, "rb") as f:
            t = tomllib.load(f)
        cat = t["categoria"]
        ordine[cat["id"]] = cat["ordine"]
        for tabella in ("serie", "singolo"):
            for o in t.get(tabella, []):
                v[o["id"]] = (o["nome"], cat["id"], tabella == "serie", bool(o.get("nascosto", False)))
    return v, ordine, file


def distanze(immagini, sagome):
    """La distanza fra ogni coppia di soggetti a parità di metallo: differenza media di colore dove c'è almeno uno dei due oggetti, su immagini
    appena sfocate, come a colpo d'occhio. Il fondo uguale non conta, se no due oggetti piccoli sembrerebbero sempre vicini."""
    tavola = P._lab(P.costruisci_carta())
    tavola[S.TRASP] = tavola[P.FOGLIO + 13]                 # intorno c'è la carta del libretto
    v = [nd.gaussian_filter(tavola[p], (0.7, 0.7, 0)) for p in immagini]
    return np.array([[np.sqrt(((a - b) ** 2).sum(-1))[m | n].mean() for b, n in zip(v, sagome)] for a, m in zip(v, sagome)])


def controlla(radice, spille, forme, cartella):
    """Tutti i controlli; restituisce (righe del rapporto, errori)."""
    ok, no = [], []
    scritto = catalogo_scritto(radice)
    qui = {c: (nome, cat, gradi == S.SERIE, nasc) for c, nome, cat, gradi, nasc, _ in S.SPILLE}
    no += [f"manca la spilla di {c}" for c in scritto if c not in qui] + [f"{c} non è in docs/17" for c in qui if c not in scritto]
    no += [f"{c}: qui {qui[c]}, in docs/17 {scritto[c]}" for c in qui if c in scritto and qui[c] != scritto[c]]
    serie, nasc = sum(q[2] for q in qui.values()), sum(q[3] for q in qui.values())
    ok.append(f"catalogo di docs/17: {len(scritto)} soggetti; qui {len(qui)}, {serie} serie e {len(qui) - serie} singoli, {nasc} nascosti, {len(spille)} spille, {len(forme)} forme")
    gioco, ordine, file = dai_toml(cartella)
    if file:
        senza = {c: (nome, ascii_(cat), se, na) for c, (nome, cat, se, na) in qui.items()}
        no += [f"{c} è in {cartella} ma non ha una spilla" for c in gioco if c not in senza] + [f"{c} ha una spilla ma non è in {cartella}" for c in senza if c not in gioco]
        no += [f"{c}: qui {senza[c]}, negli obiettivi del gioco {gioco[c]}" for c in senza if c in gioco and senza[c] != gioco[c]]
        if ordine != {ascii_(c): i + 1 for i, c in enumerate(CATEGORIE)}:
            no.append(f"le categorie del gioco hanno un altro ordine: {ordine}")
        ok.append(f"obiettivi del gioco: {len(gioco)} in {len(file)} file, confrontati per chiave, nome, categoria, serie e nascosto")
    else:
        ok.append(f"obiettivi del gioco: nessun .toml in {cartella}, confronto non fatto")
    if len({(c, g) for c, _, g, _, _ in spille}) != len(spille):
        no.append("un identificativo con lo stesso grado compare due volte")
    no += [f"{c}: identificativo oltre 23 caratteri" for c, *_ in spille + forme if len(c) > 23]

    # nessuna uguale, nessuna troppo vicina
    viste = {}
    for c, _, g, _, p in spille + forme:
        q = viste.setdefault(p.tobytes(), (c, g))
        if q != (c, g):
            no.append(f"{c} grado {g} è uguale a {q[0]} grado {q[1]}")
    nomi = [v[0] for v in S.SPILLE]
    cat = [v[2] for v in S.SPILLE]
    soggetti = [v[5]() for v in S.SPILLE]
    sagome = [np.any([o.m & S.DENTRO for o in q], axis=0) for q in soggetti]
    d = distanze([S.monta(v[2], 0, q) for v, q in zip(S.SPILLE, soggetti)], sagome)
    coppie = sorted((d[i, j], nomi[i], nomi[j]) for i in range(len(nomi)) for j in range(i) if cat[i] == cat[j])
    fuori = sorted((d[i, j], nomi[i], nomi[j]) for i in range(len(nomi)) for j in range(i) if cat[i] != cat[j])
    no += [f"{a} e {b} si somigliano troppo: {q:.1f}, soglia {VICINE}" for q, a, b in coppie + fuori if q < VICINE]
    ok.append(f"immagini diverse: {len(viste)} su {len(spille) + len(forme)}; coppie misurate: {len(coppie) + len(fuori)}, distanza mediana {np.median([q[0] for q in coppie + fuori]):.1f}, soglia {VICINE}")
    ok.append("le più vicine nella stessa categoria: " + ", ".join(f"{a}/{b} {q:.1f}" for q, a, b in coppie[:6]))
    ok.append("le più vicine fra categorie diverse: " + ", ".join(f"{a}/{b} {q:.1f}" for q, a, b in fuori[:4]))

    # solo la palette, il margine, il centro
    lecite = set(range(P.COCKPIT, P.RISERVATI + 1)) | {S.TRASP}   # niente colori di sistema né riservati, salvo il bianco
    fuori_centro = []
    for c, k, g, _, p in spille + forme:
        strani = set(np.unique(p).tolist()) - lecite
        if p.shape != (N, N) or p.dtype != np.uint8 or strani:
            no.append(f"{c} grado {g}: indici fuori dalla palette della carta {sorted(strani)}")
        if (np.concatenate([p[0], p[-1], p[:, 0], p[:, -1]]) != S.TRASP).any():
            no.append(f"{c} grado {g}: tocca il bordo, manca il pixel di margine")
        if g == FORMA_NASCOSTA:
            continue
        if (S.FORMA[k] & (p == S.TRASP)).any():
            no.append(f"{c} grado {g}: un buco nella spilla")
    for (c, _, k, _, _, _), m in zip(S.SPILLE, sagome):
        ys, xs = np.nonzero(m)
        q = float(np.hypot(((xs.min() + xs.max()) - (N - 1)) / 2, ((ys.min() + ys.max()) - (N - 1)) / 2))
        fuori_centro.append((q, c))
        if q > SCARTO:
            no.append(f"{c}: il soggetto è a {q:.1f} pixel dal centro, soglia {SCARTO}")
        if m.sum() < POCO * S.FORMA[k].sum():
            no.append(f"{c}: il soggetto copre solo il {100 * m.sum() / S.FORMA[k].sum():.0f} % della spilla")
    fuori_centro.sort(reverse=True)
    ok.append("solo indici della palette, un pixel di margine, nessun buco: guardate " + str(len(spille) + len(forme)) + " immagini")
    ok.append("le meno centrate: " + ", ".join(f"{c} {q:.1f}" for q, c in fuori_centro[:5]) + f"; soglia {SCARTO} pixel")
    return ok, no


# ---------------------------------------------------------------- i fogli

def fogli(radice, di_lavoro=None):
    """In docs/immagini/obiettivi i due fogli che si possono pubblicare; in `di_lavoro`, se c'è, quelli che svelano i nascosti."""
    import bozzetti_960x540 as Z
    import caratteri
    from bozzetti_obiettivi import GRADI, GRIGIO, NERO, RIGA, capo, testo
    from tela import Tela
    f, pal, scritti = caratteri.tutti(), P.costruisci_carta(), []
    uscita = os.path.join(radice, "docs", "immagini", "obiettivi")
    os.makedirs(uscita, exist_ok=True)
    if di_lavoro:
        os.makedirs(di_lavoro, exist_ok=True)
    LAVORO = "FOGLIO DI LAVORO: CI SONO ANCHE I NASCOSTI, NON VA PUBBLICATO"

    def tela(titolo, nota, seme):
        rng = np.random.default_rng(seme)
        t = Tela(960, 540, sfondo=P.LEGNO + 6)
        Z.legno(t, rng)
        Z.foglio(t, 12, 12, 934, 514, 13, rng)
        testo(t, f, 28, 20, titolo, NERO, car="gost_a14")
        testo(t, f, 930, 26, nota, P.MATITA_ROSSA + 1 if nota == LAVORO else GRIGIO, "destra")
        t.linea(28, 38, 930, 38, NERO)
        return t

    def salva(t, nome, lavoro=False):
        if lavoro and not di_lavoro:
            return
        t.salva(os.path.join(di_lavoro if lavoro else uscita, nome + ".png"), pal)
        scritti.append(nome + ".png")

    def nome_sotto(t, cx, y, v, largo):
        righe = capo(f, v[1].upper(), largo)
        for r in righe[:2]:
            testo(t, f, cx, y, r, NERO, "centro")
            y += 9
        if v[4]:
            testo(t, f, cx, y, "NASCOSTO", P.MATITA_ROSSA + 1, "centro")

    # 1. tutte le 184 a grandezza vera, per categoria
    per = {c: ([v for v in S.SPILLE if v[2] == c and v[3] == S.SERIE], [v for v in S.SPILLE if v[2] == c and v[3] != S.SERIE]) for c in CATEGORIE}
    pagine = [CATEGORIE[0:3], CATEGORIE[3:6], CATEGORIE[6:8], CATEGORIE[8:11]]
    for n, cats in enumerate(pagine, 1):
        t = tela(f"LE SPILLE, 48 × 48: FOGLIO {n} DI {len(pagine)}", LAVORO, 1190 + n)
        y = 44
        for c in cats:
            serie, singoli = per[c]
            quante = 3 * len(serie) + len(singoli)
            testo(t, f, 28, y, c.upper(), NERO, car="gost_b10")
            testo(t, f, 930, y + 2, f"{quante} SPILLE", GRIGIO, "destra")
            y += 13
            passo = 902 // 6
            for i, v in enumerate(serie):
                for g in (1, 2, 3):
                    S.posa(t, 28 + i * passo + (g - 1) * 49, y, S.icona(v[0], g), P.FOGLIO + 7)
                nome_sotto(t, 28 + i * passo + 73, y + 51, v, 148)
            y += 62
            for i, v in enumerate(singoli):
                cx = 28 + 75 + i * passo if len(singoli) <= 6 else 28 + 64 + i * 128
                S.posa(t, cx - 24, y, S.icona(v[0]), P.FOGLIO + 7)
                nome_sotto(t, cx, y + 51, v, 124)
            y += 82
            t.linea(28, y - 6, 930, y - 6, RIGA)
        salva(t, f"spille_48_{n}", lavoro=True)

    # 2. i cento soggetti a 96
    per_pagina = 36
    pagine = [S.SPILLE[i:i + per_pagina] for i in range(0, len(S.SPILLE), per_pagina)]
    for n, voci in enumerate(pagine, 1):
        t = tela(f"I CENTO SOGGETTI, A 96: FOGLIO {n} DI {len(pagine)}", LAVORO, 1290 + n)
        for i, v in enumerate(voci):
            x, y = 29 + (i % 9) * 100, 42 + (i // 9) * 119
            S.posa(t, x + 2, y, np.kron(S.icona(v[0]), np.ones((2, 2), np.uint8)), P.FOGLIO + 7)
            righe = capo(f, v[1].upper(), 98)
            testo(t, f, x + 50, y + 99, righe[0], NERO, "centro")
            testo(t, f, x + 50, y + 108, " ".join(righe[1:]) or ("NASCOSTO" if v[4] else ""), NERO if righe[1:] else P.MATITA_ROSSA + 1, "centro")
        salva(t, f"spille_96_{n}", lavoro=True)

    # 3. gli stati, uno per categoria
    t = tela("GLI STATI DI UNA SPILLA", "NEL LIBRETTO SI COLORA DAL BASSO, A RIGHE INTERE", 1390)
    scelte = ("a_un_passo", "mani_pulite", "strisce_buone", "mano_ferma", "carta_consumata", "nel_punto", "pieno_in_volo", "ore_di_scuola", "pronta_risposta", "ogni_cielo", "contro_i_migliori")
    for r, (nome, q) in enumerate((("PRESA", 1.0), ("A TRE QUARTI", 0.75), ("A METÀ", 0.5), ("A MATITA", 0.0), ("NASCOSTA", None))):
        y = 66 + r * 78
        testo(t, f, 28, y + 22, nome, NERO)
        for i, k in enumerate(scelte):
            pix = S.nascosto(CATEGORIE[i]) if q is None else S.icona(k) if q == 1.0 else S.a_matita(S.icona(k), q)
            S.posa(t, 112 + i * 75, y, pix, P.FOGLIO + (7 if q == 1.0 else 9))
    for i, c in enumerate(CATEGORIE):
        testo(t, f, 136 + i * 75, 48 + 9 * (i % 2), c.upper(), GRIGIO, "centro")
    for i, k in enumerate(scelte):
        for j, r in enumerate(capo(f, S.VOCI[k][1].upper(), 74)):
            testo(t, f, 136 + i * 75, 454 + 9 * j, r, NERO, "centro")
    testo(t, f, 28, 508, "DI UNA NASCOSTA NON PRESA SI VEDE SOLO LA FORMA DELLA CATEGORIA, UGUALE PER TUTTE", GRIGIO)
    salva(t, "spille_stati")

    # 4. quello che si può pubblicare: i nascosti restano nascosti
    t = tela("LE SPILLE DI PRIZRAK", "100 SOGGETTI, 184 SPILLE. I NASCOSTI SI SCOPRONO PRENDENDOLI", 1490)
    for i, v in enumerate(S.SPILLE):
        x, y = 32 + (i % 15) * 60, 48 + (i // 15) * 66
        S.posa(t, x, y, S.nascosto(v[2]) if v[4] else S.icona(v[0]), P.FOGLIO + 7)
    salva(t, "spille_pubblico")
    return scritti, GRADI


def main():
    a = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    a.add_argument("radice")
    a.add_argument("--controlla", action="store_true")
    a.add_argument("--senza-fogli", action="store_true")
    a.add_argument("--fogli-di-lavoro")
    a.add_argument("--obiettivi")
    o = a.parse_args()
    percorso = os.path.join(o.radice, "data", "stile", "spille.bin")
    spille, forme = disegna()
    ok, no = controlla(o.radice, spille, forme, o.obiettivi or os.path.join(o.radice, "data", "obiettivi"))
    dati = impacchetta(spille, forme)
    niente, s2, f2 = leggi(dati)
    prima = [(c, CATEGORIE.index(k), g, int(nasc)) for c, k, g, nasc, _ in spille + forme]
    if niente != S.TRASP or [tuple(v[:4]) for v in s2 + f2] != prima or any((a[4] != b[4]).any() for a, b in zip(spille + forme, s2 + f2)):
        no.append("il file riletto non è uguale a quello scritto")
    else:
        ok.append(f"riletto dal formato: {len(s2)} spille e {len(f2)} forme uguali, pixel compresi")
    if impacchetta(*disegna()) != dati:
        no.append("disegnate due volte, le spille non sono uguali al byte")
    else:
        ok.append("disegnate due volte: stesso file al byte")
    if o.controlla and (not os.path.exists(percorso) or open(percorso, "rb").read() != dati):
        no.append(f"{percorso} non è quello che esce da qui: va riscritto")
    for r in ok:
        print("  ", r)
    if no:
        for r in no:
            print("NO", r)
        print(f"{len(no)} controlli non passati, niente scritto")
        return 1
    if o.controlla:
        print(f"passano tutti; {percorso} è a posto")
        return 0
    with open(percorso, "wb") as f:
        f.write(dati)
    print(f"passano tutti; scritto {percorso}, {len(dati)} byte, CRC {TESTA.unpack_from(dati)[-1]:08X}")
    if not o.senza_fogli:
        print("fogli:", ", ".join(fogli(o.radice, o.fogli_di_lavoro)[0]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
