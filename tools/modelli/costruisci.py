"""Rigenera da zero i modelli 3D della slice, le piante dei siti e le anteprime, poi li verifica.

Uso, dalla radice del progetto:  python3 -I tools/modelli/costruisci.py [radice] [--senza-anteprime]

Scrive data/modelli/<nome>.toml (FORMATO.md resta com'è), data/siti/<nome>.toml e tavole/modelli/*.png.
"""
import os
import subprocess
import sys

QUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, QUI)

import armi_modelli  # noqa: E402
import catalogo  # noqa: E402
import luoghi_modelli  # noqa: E402
import siti  # noqa: E402
import velivolo  # noqa: E402


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    radice = os.path.abspath(args[0] if args else ".")
    cm, cs = os.path.join(radice, "data", "modelli"), os.path.join(radice, "data", "siti")
    os.makedirs(cm, exist_ok=True)
    os.makedirs(cs, exist_ok=True)
    for nome, f in {**catalogo.MODELLI, **velivolo.MODELLI, **luoghi_modelli.MODELLI, **armi_modelli.MODELLI}.items():
        testo, d = f().toml()
        with open(os.path.join(cm, nome + ".toml"), "w", encoding="utf-8") as fh:
            fh.write(testo)
        print(f"scritto data/modelli/{nome}.toml: {len(d['facce'])} facce")
    for nome, f in siti.SITI.items():
        with open(os.path.join(cs, nome + ".toml"), "w", encoding="utf-8") as fh:
            fh.write(siti.toml(f()))
        print(f"scritto data/siti/{nome}.toml")
    esito = subprocess.run([sys.executable, "-I", os.path.join(QUI, "verifica.py"), radice])
    if esito.returncode:
        sys.exit(esito.returncode)
    if "--senza-anteprime" not in sys.argv:
        import anteprime
        anteprime.genera(radice)


if __name__ == "__main__":
    main()
