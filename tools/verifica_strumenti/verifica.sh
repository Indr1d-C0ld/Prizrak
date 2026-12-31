#!/bin/bash
# Gli strumenti che scrivono in data/ si lanciano senza danno (nodo 123). Lavora tutto su una copia, senza rete: la data/ del progetto si legge e basta.
#
# Uso: tools/verifica_strumenti/verifica.sh CARTELLA_DI_LAVORO [CARTELLA_DI_BUILD]
#   CARTELLA_DI_LAVORO  vuota o nuova, circa 1 GB; alla fine resta: la si toglie a mano
#   CARTELLA_DI_BUILD   quella di engine/ (libgrafica.a, libnucleo.a): con questa il motore carica il modello di prova. Senza, quel pezzo si salta e lo si dice
#   PRIZRAK_GREZZI=…     dove stanno i dati grezzi, se non in data/grezzi. Senza, luoghi, carta e colonne dicono che mancano e non si confrontano
#
# 1. ogni strumento senza opzioni: uscita attesa, e data/ uguale al byte. Fra questi c'è il confronto completo dei modelli con le sorgenti, col suo tempo
# 2. un modello guastato (una quota, un corpo tolto, un file in più, uno in meno, una dichiarazione vecchia): il controllo se ne accorge ogni volta
# 3. i rifiuti: nome sconosciuto, modello congelato, mondo.bin, --uscita dentro data/: niente scritto
# 4. un modello nuovo: senza la massa non esce, con la massa esce col suo corpo, cambia solo quel file, e il motore lo carica
set -u
R=$(cd "$(dirname "$0")/../.." && pwd)
[ $# -ge 1 ] || { sed -n '2,8p' "$0"; exit 2; }
mkdir -p "$1" && L=$(cd "$1" && pwd) || exit 2
[ -z "$(ls -A "$L")" ] || { echo "$L non è vuota"; exit 2; }
B=${2:+$(cd "$2" && pwd)}
case "$L/" in "$R"/*) echo "la cartella di lavoro sta nel progetto: ne serve una fuori"; exit 2;; esac
C=$L/copia; mkdir "$C" "$L/tmp"; export TMPDIR=$L/tmp
echo "copio in $C"
mkdir "$C/data" "$C/engine"
find "$R/data" -mindepth 1 -maxdepth 1 ! -name grezzi -exec cp -a {} "$C/data/" \;
[ -d "$R/tavole/modelli" ] && mkdir "$C/tavole" && cp -a "$R/tavole/modelli" "$C/tavole/"
cp -a "$R/tools" "$R/docs" "$C/"; rm -rf "$C/tools/deps"; cp -a "$R/engine/app" "$R/engine/grafica" "$C/engine/"
# i dati grezzi non stanno nel repository: se ci sono si leggono da dove sono
G=${PRIZRAK_GREZZI:-$R/data/grezzi}; [ -d "$G" ] && ln -s "$(cd "$G" && pwd)" "$C/data/grezzi"
[ -d "$R/pre_assets" ] && ln -s "$R/pre_assets" "$C/pre_assets"
# verifica_fulda.py rilegge un file della versione 0.16.0 dalla storia: si legge quella del progetto
export GIT_DIR GIT_OPTIONAL_LOCKS=0; GIT_DIR=$(git -C "$R" rev-parse --absolute-git-dir)
cd "$C" || exit 2
RETE=""; unshare -rn true 2>/dev/null && RETE="unshare -rn" || echo "unshare non va: la rete non è tolta"
impronta() { find data -path data/grezzi -prune -o -type f -print | LC_ALL=C sort | xargs -d '\n' sha256sum; }
MALE=0
no() { echo "NO  $*"; MALE=$((MALE + 1)); }
# prova ATTESA NOME comando...: l'uscita è quella attesa (più d'una: «0|2»), e data/ non cambia
prova() {
    local attesa=$1 nome=$2 t0 u; shift 2
    t0=$(date +%s); nice $RETE python3 -I -B "$@" > "$L/$nome.log" 2>&1; u=$?
    impronta > "$L/dopo.sha"
    if [[ "|$attesa|" != *"|$u|"* ]]; then no "$nome: uscita $u, attesa $attesa ($L/$nome.log)"
    elif cmp -s "$L/prima.sha" "$L/dopo.sha"; then echo "ok  $nome: uscita $u, data/ uguale, $(($(date +%s) - t0)) s. $(tail -n 1 "$L/$nome.log" | cut -c1-130)"
    else no "$nome: data/ è cambiata"; diff "$L/prima.sha" "$L/dopo.sha" | head -5; fi
}
impronta > "$L/prima.sha"; INIZIO=$(sha256sum < "$L/prima.sha"); echo "data/: $(wc -l < "$L/prima.sha") file"

echo; echo "== 1. ogni strumento senza opzioni"
SG=0; [ -d data/grezzi ] || { SG=2; echo "data/grezzi non c'è: chi ne ha bisogno lo dice ed esce con 2"; }
prova 0 modelli tools/modelli/costruisci.py
prova 0 unita tools/modelli/unita/costruisci_unita.py
prova 0 corpi tools/modelli/corpi.py
prova 0 cisterna tools/modelli/unita/cisterna_upaz.py
prova $SG luoghi tools/luoghi/costruisci.py
prova 0 spianate tools/terreno/spianate.py
prova 0 verifica_fulda tools/terreno/verifica_fulda.py
prova 2 fulda tools/terreno/costruisci_fulda.py
prova 0 firma tools/radar/genera_firma.py
prova $SG rete tools/carta/rete.py
prova $SG rete_elettrica tools/carta/rete_elettrica.py
prova $SG colonne tools/mezzi/colonne.py
prova 0 mondo tools/mondo/genera.py
prova "0|2" scarica_osm tools/mondo/scarica_osm.py
prova 0 esporta tools/stile/esporta_motore.py
prova 0 spille tools/stile/spille.py
prova 0 tavole tools/stile/tavole.py . 1
prova 0 musica tools/musica/rendi.py
prova 0 suoni tools/suoni/prepara.py
prova 0 voci tools/voci/genera.py
[ -d tavole/modelli ] && sha256sum tavole/modelli/*.png > "$L/tavole.sha"
prova 0 anteprime tools/modelli/anteprime.py
[ ! -e "$L/tavole.sha" ] || sha256sum --quiet -c "$L/tavole.sha" || no "anteprime.py ha riscritto delle tavole che c'erano"
# chi usa la guardia e non è in questo elenco non è provato
for f in $(grep -rlE '(guardia|registro)\.esegui\(' tools --include='*.py' | grep -v '^tools/modelli/registro.py$'); do
    grep -qE "^prova .* $f( |\$)" "$R/tools/verifica_strumenti/verifica.sh" || no "$f usa la guardia ma questa verifica non lo lancia"
done

echo; echo "== 2. un modello guastato"
M=data/modelli/hangar.toml; cp -a data/modelli "$L/modelli_buoni"
# guasto NOME "che cosa deve dire il controllo" : dopo il guasto; poi rimette a posto
guasto() {
    nice python3 -I -B tools/modelli/costruisci.py > "$L/guasto_$1.log" 2>&1; local u=$?
    if [ $u = 1 ] && grep -q "^DIVERSO.*$2" "$L/guasto_$1.log"; then echo "ok  $1: $(grep "^DIVERSO.*$2" "$L/guasto_$1.log" | head -1 | cut -c1-150)"
    else no "$1: uscita $u, il controllo non se n'è accorto ($L/guasto_$1.log)"; fi
    rm -rf "$C/data/modelli"; cp -a "$L/modelli_buoni" "$C/data/modelli"
}
python3 -I - "$M" <<'P'
import re, sys
p = sys.argv[1]; s = open(p, encoding="utf-8").read(); i = s.index("vertici = [")
s = s[:i] + re.sub(r"(-?\d+\.\d+)\],", lambda m: f"{float(m[1]) + 1.5}],", s[i:], count=1); open(p, "w", encoding="utf-8").write(s)
P
guasto quota "hangar: .*quote"
python3 -I - "$M" <<'P'
import re, sys
p = sys.argv[1]; s = open(p, encoding="utf-8").read()
open(p, "w", encoding="utf-8").write(re.sub(r"\[corpo\]\n.*?(?=\[materiali\])", "", s, flags=re.S))
P
guasto corpo_tolto "hangar: corpo: il file non ha"
cp "$M" data/modelli/hangar_due.toml; guasto file_in_piu "hangar_due.toml: nessuna sorgente"
rm "$C/$M"; guasto file_in_meno "hangar: la sorgente c'è"
sed -i 's/^massa_kg = .*/massa_kg = 1.0/' data/modelli/detrito.toml; guasto a_mano_cambiato "detrito: è dichiarato"
impronta > "$L/dopo.sha"; cmp -s "$L/prima.sha" "$L/dopo.sha" || no "la copia non è tornata com'era"

echo; echo "== 3. i rifiuti"
prova 2 nome_sconosciuto tools/modelli/costruisci.py --scrivi hangar_che_non_esiste
prova 2 congelato tools/modelli/costruisci.py --scrivi hangar
grep -q "Lo usano" "$L/congelato.log" && grep -q "misure che cambierebbero" "$L/congelato.log" || no "congelato: non dice chi lo usa e che cosa cambierebbe"
prova 2 mondo_congelato tools/mondo/genera.py --scrivi mondo/mondo.bin
prova 2 uscita_in_data tools/modelli/costruisci.py --uscita data
prova 2 uscita_in_data_sotto tools/terreno/spianate.py --uscita data/terreno

echo; echo "== 4. un modello nuovo"
cat >> tools/modelli/luoghi_modelli.py <<'P'


def prova_123():
    m = _modello("Capanno di prova", "struttura", ["STIMA: serve solo alla verifica degli strumenti"])
    m.scatola(-3, 3, -2, 2, 0, 2.5, "edificio")
    return m


MODELLI["prova_123"] = prova_123
P
prova 2 nuovo_senza_massa tools/modelli/costruisci.py --scrivi prova_123
grep -q "manca la massa" "$L/nuovo_senza_massa.log" || no "senza la massa non lo dice"
echo '[{"modello": "prova_123", "massa_kg": 4200, "stima": "capanno leggero"}]' > tools/modelli/masse/prova_123.json
nice python3 -I -B tools/modelli/costruisci.py --scrivi prova_123 > "$L/nuovo.log" 2>&1 || no "--scrivi prova_123 non riesce ($L/nuovo.log)"
tail -n 1 "$L/nuovo.log"
impronta > "$L/dopo.sha"
[ "$(diff "$L/prima.sha" "$L/dopo.sha" | grep '^[<>]' | awk '{print $1, $3}')" = "> data/modelli/prova_123.toml" ] || no "non è cambiato solo quel file"
grep -q '^\[corpo\]' data/modelli/prova_123.toml && grep -q '^massa_kg = 4200.0' data/modelli/prova_123.toml || no "il modello nuovo è senza corpo"
if [ -n "$B" ]; then
    E=$R/engine
    if g++ -std=c++20 -O1 -ffp-contract=off -I"$E/grafica/include" -I"$E/nucleo/include" -I"$E/terzi/tomlplusplus" -I"$E/terzi" "$R/tools/verifica_strumenti/carica_modello.cpp" -L"$B" -lgrafica -lnucleo -lpthread -o "$L/carica_modello" 2> "$L/carica.log" \
        && "$L/carica_modello" "$C/data/modelli/prova_123.toml" 4200 60; then :; else no "il motore non lo carica ($L/carica.log)"; fi
else echo "--  il motore non l'ha caricato: manca la cartella di build"; fi
rm "$C/data/modelli/prova_123.toml"
impronta > "$L/dopo.sha"; [ "$INIZIO" = "$(sha256sum < "$L/dopo.sha")" ] || no "alla fine la copia non è quella dell'inizio"
echo; [ $MALE = 0 ] && echo "TUTTO BENE" || echo "$MALE cose non vanno"
[ $MALE = 0 ]
