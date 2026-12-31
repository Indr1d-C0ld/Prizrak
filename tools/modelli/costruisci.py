"""I modelli 3D di data/modelli (fuori da unita/) e le piante di data/siti: li rifà dalle sorgenti e li confronta coi file, campo per campo.

Uso, dalla radice del progetto:
  python3 -I tools/modelli/costruisci.py                    controlla tutto, in pochi secondi; non scrive
  python3 -I tools/modelli/costruisci.py --scrivi NOME ...  scrive quei modelli, ognuno col suo [corpo]
  python3 -I tools/modelli/costruisci.py --uscita CARTELLA  li scrive tutti altrove
  python3 -I tools/modelli/costruisci.py --elenco-congelati le misure dei modelli usati nel mondo, per la prova del motore
I nomi sono quelli del gioco: «prizrak», «siti/batteria_ihawk». Le altre opzioni e le regole: tools/guardia.py e tools/modelli/registro.py.
Le unità del teatro stanno in unita/costruisci_unita.py. La verifica della forma (verifica.py) e le anteprime (anteprime.py) si lanciano a parte.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import registro  # noqa: E402


def main():
    o = registro.opzioni(__doc__, lambda p: p.add_argument("--elenco-congelati", action="store_true", help="stampa engine/test/modelli_congelati_123.txt"))
    if o.elenco_congelati:
        print(registro.elenco_congelati())
        return 0
    return registro.esegui(o, registro.sorgenti_base(), lambda p: p.startswith("siti/") or p.startswith("modelli/") and not p.startswith("modelli/unita/"))


if __name__ == "__main__":
    sys.exit(main())
