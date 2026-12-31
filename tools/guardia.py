"""La guardia degli strumenti che scrivono in data/ (nodo 123, D13): lanciarne uno senza opzioni non cambia un byte, e chi vuole scrivere dice che cosa.

Le opzioni, uguali per tutti:
  (niente)                    rifà i file altrove e li confronta con quelli di data/; ciò che costa troppo non lo rifà, lo dice
  NOME ...                    lo stesso, solo per quei file
  --controlla                 il confronto intero, anche dove è lungo
  --scrivi NOME ...           scrive in data/ quei file e nessun altro. «Tutti» non c'è, apposta
  --uscita CARTELLA [NOME ..] scrive in un'altra cartella, che fa da data/: tutto, o i soli nomi dati
  --scarica                   (dove serve la rete) prende i dati grezzi che mancano in data/grezzi: senza, lo strumento si ferma e lo dice
Un nome è il percorso del file sotto data/, per esteso. Uno sconosciuto è un errore, e non si scrive niente.
Uscita: 0 uguale o scritto; 1 c'è una differenza; 2 uso sbagliato, rifiuto, o niente da confrontare. In ogni caso diverso da --scrivi, data/ resta com'è.

Chi la usa le dà una funzione fai(cartella, nomi) che scrive i file sotto `cartella` come se fosse data/: i calcoli restano nello strumento, qui c'è solo dove
finiscono. I modelli (tools/modelli) hanno un confronto loro, campo per campo, e di qui prendono `scrivi` e `cartella_di_uscita`.
"""
import argparse
import os
import sys
import tempfile

RADICE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATI = os.path.join(RADICE, "data")


def cartella_di_uscita(percorso):
    """La cartella di --uscita, che non può stare dentro data/ di un progetto, questo o un altro."""
    c = d = os.path.realpath(percorso)
    while True:
        if d == os.path.realpath(DATI) or os.path.exists(os.path.join(d, "modelli", "FORMATO.md")):
            print(f"--uscita {percorso}: sta dentro {d}, che è una cartella dei dati del gioco. Lì si scrive solo con --scrivi e i nomi. Niente scritto")
            raise SystemExit(2)
        if os.path.dirname(d) == d:
            return c
        d = os.path.dirname(d)


def scrivi(contenuti, base=DATI):
    """{nome: byte} sotto base. Prima tutti i file provvisori, poi i cambi di nome: se qualcosa va storto a metà, i file che c'erano ci sono ancora. I provvisori
    stanno in cima a data/ e non accanto ai file, perché l'impronta dei dati nei nastri conta tutto ciò che trova nelle sottocartelle."""
    os.makedirs(base, exist_ok=True)
    pronti = []
    try:
        for i, (nome, dati) in enumerate(contenuti.items()):
            prov = os.path.join(base, f".provvisorio-{os.getpid()}-{i}")
            pronti.append((prov, os.path.join(base, nome)))
            with open(prov, "wb") as f:
                f.write(dati)
        for prov, vero in pronti:
            os.makedirs(os.path.dirname(vero), exist_ok=True)
            os.replace(prov, vero)
    finally:
        for prov, _ in pronti:
            if os.path.exists(prov):
                os.remove(prov)


def differenza(nuovo, vecchio):
    """In poche parole, che cosa cambierebbe fra il file che c'è e quello rifatto."""
    try:
        a, b = vecchio.decode("utf-8").splitlines(), nuovo.decode("utf-8").splitlines()
    except UnicodeDecodeError:
        if len(nuovo) != len(vecchio):
            return f"{len(vecchio)} byte, rifatto {len(nuovo)}"
        d = [i for i in range(len(nuovo)) if nuovo[i] != vecchio[i]]
        return f"{len(d)} byte diversi su {len(nuovo)}, il primo a {d[0]}"
    k = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
    riga = lambda v: f"«{v[k][:70]}»" if k < len(v) else "fine del file"
    return f"{len(a)} righe, rifatto {len(b)}; la prima diversa è la {k + 1}: {riga(a)}, rifatto {riga(b)}"


def argomenti(doc, aggiungi=None, argv=None):
    """Le opzioni comuni; `aggiungi(parser)` mette quelle proprie dello strumento."""
    p = argparse.ArgumentParser(description=doc, formatter_class=argparse.RawDescriptionHelpFormatter, epilog="Le opzioni comuni sono spiegate in tools/guardia.py.")
    p.add_argument("nomi", nargs="*", metavar="NOME", help="solo questi file (percorso sotto data/)")
    p.add_argument("--controlla", action="store_true", help="confronta anche ciò che costa")
    p.add_argument("--scrivi", nargs="+", metavar="NOME", help="scrive in data/ questi file")
    p.add_argument("--uscita", metavar="CARTELLA", help="scrive in un'altra cartella")
    if aggiungi:
        aggiungi(p)
    o = p.parse_args(argv)
    if o.scrivi and (o.nomi or o.uscita or o.controlla):
        p.error("--scrivi vuole i nomi dopo di sé, e sta da solo: niente --uscita, --controlla o altri nomi")
    if o.uscita:
        o.uscita = cartella_di_uscita(o.uscita)
    return o


def conosciuti(nomi, file):
    no = [n for n in nomi if n not in file]
    if no:
        print("nome sconosciuto: " + ", ".join(no) + ". Niente scritto. I nomi di questo strumento:")
        for n in list(file)[:40]:
            print("  " + n)
        if len(file) > 40:
            print(f"  … e altri {len(file) - 40}")
    return not no


def esegui(doc, file, fai, lenti=None, irripetibili=None, mai=None, grezzi=(), rete=False, aggiungi=None, argv=None):
    """Lo strumento intero. `file`: i nomi che sa fare; `lenti` {nome: quanto costa}: si confrontano solo con --controlla o per nome; `irripetibili` {nome: perché
    rifatti non tornano uguali}: non si confrontano mai; `mai` {nome: perché in data/ non si scrivono};
    `grezzi`: che cosa deve esserci sotto data/ (o una funzione dei nomi); `rete`: mette --scarica. `fai(cartella, nomi, opzioni)` li scrive. Ritorna il codice d'uscita."""
    lenti, irripetibili, mai = lenti or {}, irripetibili or {}, mai or {}

    def tutte(p):
        if rete:
            p.add_argument("--scarica", action="store_true", help="prende dalla rete i dati grezzi che mancano")
        if aggiungi:
            aggiungi(p)
    o = argomenti(doc, tutte, argv)
    chiesti = o.scrivi or o.nomi
    if not conosciuti(chiesti, file):
        return 2
    no = [n for n in o.scrivi or () if n in mai]
    if no:
        for n in no:
            print(f"data/{n} non si scrive: {mai[n]}")
        print("niente scritto")
        return 2
    if chiesti:
        nomi = list(dict.fromkeys(chiesti))
    else:
        nomi = [n for n in file if o.uscita or o.controlla or n not in lenti]
    saltati = []
    if not (o.uscita or o.scrivi):
        nomi = [n for n in nomi if n not in irripetibili]
        saltati = [n for n in chiesti or file if n not in nomi]
    for n in saltati:
        print(f"non confrontato  data/{n}: {irripetibili.get(n) or lenti[n]}")
    if saltati:
        nome = os.path.relpath(sys.argv[0], RADICE) if argv is None else "lo strumento"
        if any(n not in irripetibili for n in saltati):
            print(f"  per confrontarli: {nome} --controlla")
        if any(n not in mai for n in saltati):
            print(f"  per scriverne uno: {nome} --scrivi NOME")
        print(f"  per rifarli altrove: {nome} --uscita CARTELLA")
    if not nomi:
        print("niente confrontato, niente scritto")
        return 2
    mancano = [g for g in (grezzi(nomi) if callable(grezzi) else grezzi) if not os.path.exists(os.path.join(DATI, g))]
    if mancano and not (rete and o.scarica):
        print("mancano i dati di partenza: " + ", ".join("data/" + g for g in mancano) + (". Con --scarica si prendono dalla rete" if rete else "") + ". Niente confrontato, niente scritto")
        return 2
    if o.uscita:
        os.makedirs(o.uscita, exist_ok=True)
        fai(o.uscita, nomi, o)
        print(f"scritti {len(nomi)} file in {o.uscita}; data/ non è stata toccata")
        return 0
    with tempfile.TemporaryDirectory(prefix="prizrak-") as t:
        fai(t, nomi, o)
        nuovi = {}
        for n in nomi:
            with open(os.path.join(t, n), "rb") as f:
                nuovi[n] = f.read()
    diversi = 0
    for n, dati in nuovi.items():
        vero = os.path.join(DATI, n)
        vecchio = open(vero, "rb").read() if os.path.exists(vero) else None
        if vecchio == dati:
            continue
        diversi += 1
        print(f"{'cambia' if o.scrivi else 'DIVERSO'}  data/{n}: " + ("non c'è ancora" if vecchio is None else differenza(dati, vecchio)))
    if o.scrivi:
        scrivi(nuovi)
        print(f"scritti {len(nuovi)} file in data/, {diversi} diversi da prima")
        return 0
    print(f"confrontati {len(nuovi)} file, {diversi} diversi; niente scritto")
    return 1 if diversi else 0
