import hashlib
import os
from pathlib import Path
import ssl
import subprocess
import sys

temp, classi = sys.argv[1:]
radice = Path.cwd()
with subprocess.Popen(
    [sys.executable, "-B", radice/"tools/tablet/avvia.py", "--gioco", "./volo", "--", radice/"data"],
    cwd=temp, env=dict(os.environ, XDG_CONFIG_HOME=temp), stdout=subprocess.PIPE, text=True
) as ponte:
    try:
        if "porta 18512" not in ponte.stdout.readline():
            raise RuntimeError("Servizio non avviato")
        breve = ponte.stdout.readline().split()[-1]
        pin = ponte.stdout.readline().split()[1]
        pem = (Path(temp)/"prizrak/tablet/identita.pem").read_text()
        fine = "-----END CERTIFICATE-----"
        sha = hashlib.sha256(ssl.PEM_cert_to_DER_cert(pem.split(fine)[0]+fine)).hexdigest().upper()
        if sha[:16] != breve:
            raise RuntimeError("Certificato inatteso")
        subprocess.run(["java", "-cp", classi, "Pannelli"], text=True,
                       input=f"{sha}\n{pin}\n", check=True, timeout=50)
        if ponte.wait(timeout=45):
            raise RuntimeError("Verifica del volo fallita")
    finally:
        if ponte.poll() is None:
            ponte.terminate()
