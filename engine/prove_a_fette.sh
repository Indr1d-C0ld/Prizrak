#!/bin/bash
# La suite a fette (correzione 0.88.1): i casi di doctest in tante fette piccole, `prove --first=A --last=B`, su più processi insieme.
# Di seguito tutta la suite dura più di un'ora; a fette quanto il caso più lungo, o il totale diviso per i processi.
#
#   engine/prove_a_fette.sh <eseguibile prove>        (lo chiama engine/costruisci.sh)
#   PROVE_PROCESSI=N   quanti processi insieme (di serie: i processori meno due)
#   PROVE_FETTA=K      quanti casi per fetta (di serie 3)
#
# Le fette coprono gli indici da 1 al numero che dà `prove --count`, ognuno una volta sola. Ogni fetta scrive la sua uscita
# (build/prove_fette/<A>.log, con la durata di ogni caso: `-d`) e il suo esito. Il riepilogo conta i casi eseguiti davvero (le righe
# «<secondi> s: <nome>», una per caso: devono essere tutti, una volta), i falliti per nome (il «TEST CASE» che precede un «ERROR») e le
# fette che si sono fermate (un crollo, un segnale). Il conto di doctest d'una fetta non basta: chiama «passati» anche i casi fuori dalla
# fetta. Esce con 1 se qualcosa non torna. Le durate restano in build/prove_fette_durate.txt: la prossima volta le fette più lunghe partono
# per prime, così la coda non aspetta l'ultima lunga.
set -uo pipefail
export LC_ALL=C   # i secondi col punto: con la virgola della lingua italiana `sort -g` sbaglia l'ordine delle durate
PROVE="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
BUILD="$(dirname "$PROVE")"
OUT="$BUILD/prove_fette"
DURATE="$BUILD/prove_fette_durate.txt"
K="${PROVE_FETTA:-3}"
NPROC="$(nproc)"
J="${PROVE_PROCESSI:-$(( NPROC > 2 ? NPROC - 2 : 1 ))}"

N="$("$PROVE" --count 2>/dev/null | sed -n 's/.*filters: *\([0-9][0-9]*\).*/\1/p' | tail -1)"
if [[ -z "$N" || "$N" -eq 0 ]]; then echo "PROVE: \`prove --count\` non dice quanti casi ci sono" >&2; exit 1; fi
rm -rf "$OUT"
mkdir -p "$OUT"

# le fette, in ordine; se la corsa di prima aveva gli stessi casi e la stessa fetta, prima le più lunghe
for (( a = 1; a <= N; a += K )); do
  b=$(( a + K - 1 )); (( b > N )) && b=$N
  echo "$a $b"
done > "$OUT/fette.txt"
if [[ -f "$DURATE" && "$(head -1 "$DURATE")" == "$N $K" ]]; then
  tail -n +2 "$DURATE" | sort -k3,3 -g -r | cut -d' ' -f1,2 > "$OUT/ordine.txt"
  [[ "$(wc -l < "$OUT/ordine.txt")" -eq "$(wc -l < "$OUT/fette.txt")" ]] || cp "$OUT/fette.txt" "$OUT/ordine.txt"
else
  cp "$OUT/fette.txt" "$OUT/ordine.txt"
fi
S="$(wc -l < "$OUT/fette.txt")"
echo "PROVE: $N casi in $S fette da $K, $J processi insieme"

export PROVE OUT
t0=$(date +%s)
xargs -P "$J" -L 1 bash -c '
  a=$0; b=$1
  # una cartella provvisoria per processo: più casi scrivono file con lo stesso nome, e insieme se li sovrascrivevano
  export TMPDIR="$OUT/tmp_$a"
  mkdir -p "$TMPDIR"
  s0=$(date +%s.%N)
  "$PROVE" --first="$a" --last="$b" --order-by=file -d > "$OUT/$a.log" 2>&1
  rc=$?
  s1=$(date +%s.%N)
  rm -rf "$OUT/tmp_$a"
  echo "$a $b $rc $(awk -v x="$s0" -v y="$s1" "BEGIN { printf \"%.1f\", y - x }")" > "$OUT/$a.esito"
' < "$OUT/ordine.txt"
t1=$(date +%s)

# il riepilogo
male=0
eseguiti=0
falliti=()
fermate=()
while read -r a b; do
  att=$(( b - a + 1 ))
  if [[ ! -f "$OUT/$a.esito" ]]; then fermate+=("$a-$b: nessun esito"); male=1; continue; fi
  read -r _ _ rc sec < "$OUT/$a.esito"
  n=$(grep -cE '^[0-9]+\.[0-9]+ s: ' "$OUT/$a.log")
  eseguiti=$(( eseguiti + n ))
  nf=0
  while IFS= read -r nome; do falliti+=("$nome  (fetta $a-$b)"); nf=$(( nf + 1 )); done < <(awk '
    /^TEST CASE:  / { caso = substr($0, 13) }
    / ERROR: |^ERROR: / { if (caso != "" && !(caso in visto)) { visto[caso] = 1; print caso } }' "$OUT/$a.log")
  if [[ "$n" -ne "$att" ]]; then fermate+=("$a-$b: eseguiti $n casi su $att, codice $rc (vedi build/prove_fette/$a.log)"); male=1
  elif [[ "$rc" -ne 0 && "$nf" -eq 0 ]]; then fermate+=("$a-$b: codice $rc senza un caso fallito (vedi build/prove_fette/$a.log)"); male=1
  fi
done < "$OUT/fette.txt"
[[ ${#falliti[@]} -gt 0 ]] && male=1
[[ "$eseguiti" -ne "$N" ]] && male=1

{ echo "$N $K"; cat "$OUT"/*.esito | awk '{ print $1, $2, $4 }'; } > "$DURATE"
lunga=$(cat "$OUT"/*.esito | sort -k4,4 -g -r | head -1 | awk '{ print $1 "-" $2 " in " $4 " s" }')
echo "PROVE: casi $N, eseguiti $eseguiti, falliti ${#falliti[@]}, fette fermate ${#fermate[@]}; $(( t1 - t0 )) s (la fetta più lunga: $lunga)"
for f in "${falliti[@]}"; do echo "  FALLITO: $f"; done
for f in "${fermate[@]}"; do echo "  FETTA: $f"; done
if [[ "$male" -ne 0 ]]; then
  echo "PROVE: NON VERDE" >&2
  exit 1
fi
echo "PROVE: VERDE"
