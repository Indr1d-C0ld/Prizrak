#!/usr/bin/env python3
"""Avvia Prizrak con un solo tablet MFD sulla LAN IPv4 privata."""

import argparse
import asyncio
from collections import deque
import fcntl
import hashlib
import ipaddress
import os
from pathlib import Path
import re
import secrets
import signal
import socket
import ssl
import struct
import subprocess
import sys
import tempfile
import time
import zlib

PORTA = 18512
GIOCO = Path(__file__).resolve().parents[2] / "engine/build/prizrak"
RETI = tuple(map(ipaddress.IPv4Network, (
    "10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16", "127.0.0.0/8")))
TESTATA = struct.Struct("!4I")
DIMENSIONE = TESTATA.size + 768 + 2 * 160 * 168
TOCCO = re.compile(rb"T ([0-9]{1,10}) ([0-9]{1,10}) ([0-9]{1,10}) [01] [0-9]\n")


def privato(ip):
    indirizzo = ipaddress.IPv4Address(ip)
    return any(indirizzo in rete for rete in RETI)


def indirizzi():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        for _, nome in socket.if_nameindex():
            try:
                # Linux SIOCGIFADDR, campo sin_addr di ifreq.
                dati = fcntl.ioctl(s, 0x8915, struct.pack("256s", os.fsencode(nome)))
            except OSError:
                continue
            ip = socket.inet_ntoa(dati[20:24])
            if privato(ip) and not ip.startswith("127."):
                yield ip


def identita():
    base = Path(os.environ.get("XDG_CONFIG_HOME") or Path.home() / ".config")
    cartella = base / "prizrak" / "tablet"
    cartella.mkdir(mode=0o700, parents=True, exist_ok=True)
    cartella.chmod(0o700)
    pem = cartella / "identita.pem"
    if not pem.exists():
        with tempfile.TemporaryDirectory(dir=cartella) as tmp:
            chiave, cert = Path(tmp) / "key", Path(tmp) / "cert"
            subprocess.run([
                "openssl", "req", "-x509", "-newkey", "ec",
                "-pkeyopt", "ec_paramgen_curve:prime256v1", "-nodes",
                "-sha256", "-days", "3650", "-subj", "/CN=Prizrak MFD",
                "-keyout", chiave, "-out", cert,
            ], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
            insieme = Path(tmp) / "identita"
            insieme.write_bytes(cert.read_bytes() + chiave.read_bytes())
            insieme.chmod(0o600)
            insieme.replace(pem)
    contesto = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    contesto.minimum_version = ssl.TLSVersion.TLSv1_2
    contesto.load_cert_chain(pem)
    fine = "-----END CERTIFICATE-----"
    der = ssl.PEM_cert_to_DER_cert(pem.read_text().split(fine)[0] + fine)
    return contesto, hashlib.sha256(der).hexdigest()[:16].upper()


class Limite:
    """Finestra mobile globale, anche se cambia l'IP del mittente."""

    def __init__(self, massimo, secondi):
        self.massimo = massimo
        self.secondi = secondi
        self.tempi = deque()

    def consenti(self, registra=True):
        ora = time.monotonic()
        while self.tempi and self.tempi[0] <= ora - self.secondi:
            self.tempi.popleft()
        if len(self.tempi) >= self.massimo:
            return False
        if registra:
            self.tempi.append(ora)
        return True


class Ponte:
    def __init__(self, ipc, tls, pin, sola_lettura=False):
        self.sola_lettura = sola_lettura
        self.ipc = ipc
        self.tls = tls
        self.pin = b"PRZMFD1 " + pin.encode("ascii") + b"\n"
        self.scoperte = Limite(20, 1)
        self.connessioni = Limite(10, 1)
        self.tentativi = Limite(5, 60)
        self.attivo = False
        self.frame = None
        self.nuovo = asyncio.Event()
        self.client = set()

    def scopri(self, udp):
        try:
            dati, peer = udp.recvfrom(9)
            if dati == b"PRZMFD1?" and privato(peer[0]) and self.scoperte.consenti():
                udp.sendto(b"PRZMFD1!", peer)
        except OSError:
            pass  # UDP senza garanzia di consegna.

    def drena(self):
        # Lotto limitato per lasciare tempo a TLS anche sotto carico.
        for _ in range(64):
            try:
                dati = self.ipc.recv(DIMENSIONE + 1)
            except BlockingIOError:
                break
            if self.attivo and len(dati) == DIMENSIONE and TESTATA.unpack_from(dati)[3] <= 2:
                if self.sola_lettura and TESTATA.unpack_from(dati)[3] == 2:
                    dati = dati[:12] + struct.pack("!I", 1) + dati[16:]
                self.frame = dati
                self.nuovo.set()

    async def immagini(self, writer, inviati):
        while True:
            await self.nuovo.wait()
            self.nuovo.clear()
            dati = self.frame
            numero, revisione, _, stato = TESTATA.unpack_from(dati)
            corpo = zlib.compress(dati, 1)
            writer.write(struct.pack("!I", len(corpo)) + corpo)
            if stato == 2:
                inviati.append((numero, revisione))
            else:
                inviati.clear()
            await asyncio.wait_for(writer.drain(), 5)

    async def tocchi(self, reader, inviati):
        ultimo = 0
        limite = Limite(40, 1)
        while riga := await reader.readline():
            if not limite.consenti():
                return
            m = TOCCO.fullmatch(riga)
            if not m:
                continue
            progressivo, numero, revisione = map(int, m.groups())
            if not ultimo < progressivo <= 0xffffffff:
                continue
            ultimo = progressivo
            if (numero, revisione) not in inviati:
                continue
            _, corrente, _, stato = TESTATA.unpack_from(self.frame)
            if stato == 2 and corrente == revisione:
                try:
                    self.ipc.send(riga)
                except BlockingIOError:
                    pass  # Mai ripetere un tocco.

    async def sessione(self, reader, writer):
        riga = await asyncio.wait_for(reader.readline(), 60)
        if not riga:
            return
        valido = secrets.compare_digest(riga, self.pin)
        if self.attivo or not self.tentativi.consenti(registra=not valido) or not valido:
            writer.write(b"NO\n")
            await asyncio.wait_for(writer.drain(), 2)
            return
        self.drena()
        self.frame = None
        self.nuovo.clear()
        self.ipc.send(b"ON")
        self.attivo = True
        lavori = []
        try:
            writer.write(b"OK\n")
            inviati = deque(maxlen=64)
            lavori = [asyncio.create_task(self.immagini(writer, inviati)),
                      asyncio.create_task(self.tocchi(reader, inviati))]
            await asyncio.wait(lavori, return_when=asyncio.FIRST_COMPLETED)
        finally:
            for lavoro in lavori:
                lavoro.cancel()
            await asyncio.gather(*lavori, return_exceptions=True)
            try:
                await asyncio.wait_for(asyncio.get_running_loop().sock_sendall(
                    self.ipc, b"OFF"), 1)
            finally:
                self.attivo = False

    async def collega(self, s):
        trasporto = None
        try:
            reader = asyncio.StreamReader(limit=64)
            protocollo = asyncio.StreamReaderProtocol(reader)
            loop = asyncio.get_running_loop()
            trasporto, _ = await loop.connect_accepted_socket(
                lambda: protocollo, s, ssl=self.tls, ssl_handshake_timeout=5)
            trasporto.set_write_buffer_limits(high=1)
            writer = asyncio.StreamWriter(trasporto, protocollo, reader, loop)
            await self.sessione(reader, writer)
        except (OSError, ValueError, TimeoutError):
            pass  # Client caduto, handshake fallito o riga troppo lunga.
        finally:
            if trasporto:
                trasporto.close()
            else:
                s.close()

    def accetta(self, tcp):
        try:
            s, peer = tcp.accept()
        except OSError:
            return
        if (not privato(peer[0]) or not privato(s.getsockname()[0])
                or len(self.client) >= 4 or not self.connessioni.consenti()):
            s.close()
            return
        s.setblocking(False)
        s.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 65536)
        s.setsockopt(socket.IPPROTO_TCP, socket.TCP_USER_TIMEOUT, 15000)
        s.setsockopt(socket.SOL_SOCKET, socket.SO_KEEPALIVE, 1)
        s.setsockopt(socket.IPPROTO_TCP, socket.TCP_KEEPIDLE, 15)
        s.setsockopt(socket.IPPROTO_TCP, socket.TCP_KEEPINTVL, 5)
        s.setsockopt(socket.IPPROTO_TCP, socket.TCP_KEEPCNT, 3)
        lavoro = asyncio.create_task(self.collega(s))
        self.client.add(lavoro)
        lavoro.add_done_callback(self.client.discard)


async def avvia(comando, sola_lettura=False):
    loop = asyncio.get_running_loop()
    with (socket.socket() as tcp, socket.socket(type=socket.SOCK_DGRAM) as udp):
        tcp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        for s in (tcp, udp):
            s.bind(("", PORTA))
            s.setblocking(False)
        tcp.listen(8)
        tls, impronta = identita()
        pin = f"{secrets.randbelow(1000000):06d}"
        ipc, figlio = socket.socketpair(socket.AF_UNIX, socket.SOCK_DGRAM)
        with ipc, figlio:
            ipc.setblocking(False)
            figlio.setblocking(False)
            ponte = Ponte(ipc, tls, pin, sola_lettura)
            fd = figlio.fileno()
            gioco = subprocess.Popen(comando, pass_fds=(fd,),
                                     env=dict(os.environ, PRIZRAK_MFD_FD=str(fd)))
            figlio.close()
            try:
                loop.add_reader(tcp, ponte.accetta, tcp)
                loop.add_reader(udp, ponte.scopri, udp)
                loop.add_reader(ipc, ponte.drena)
                print(f"Prizrak MFD IP {', '.join(indirizzi()) or '127.0.0.1'} porta {PORTA}\n"
                      f"Impronta SHA256 {impronta}\n"
                      f"PIN {pin} (inseriscilo solo se l'impronta sull'app coincide)",
                      flush=True)
                while gioco.poll() is None:
                    await asyncio.sleep(.1)
                return gioco.returncode
            finally:
                for s in (tcp, udp, ipc):
                    loop.remove_reader(s)
                for lavoro in ponte.client:
                    lavoro.cancel()
                await asyncio.gather(*ponte.client, return_exceptions=True)
                if gioco.poll() is None:
                    gioco.terminate()
                    try:
                        gioco.wait(3)
                    except subprocess.TimeoutExpired:
                        gioco.kill()
                        gioco.wait()


def main():
    parser = argparse.ArgumentParser(description=__doc__, usage="%(prog)s [--sola-lettura] [--gioco FILE] [-- ARG ...]")
    parser.add_argument("--sola-lettura", action="store_true", help="Mostra gli strumenti e disabilita i tocchi sul PC")
    parser.add_argument("--gioco", default=str(GIOCO))
    arg = sys.argv[1:]
    fine = arg.index("--") if "--" in arg else len(arg)
    opzioni = parser.parse_args(arg[:fine])
    signal.signal(signal.SIGTERM, signal.default_int_handler)
    try:
        return asyncio.run(avvia([opzioni.gioco, *arg[fine + 1:]], opzioni.sola_lettura))
    except KeyboardInterrupt:
        return 130
    except subprocess.CalledProcessError as e:
        sys.exit(e.stderr.decode(errors="replace"))
    except OSError as e:
        sys.exit(f"Prizrak MFD: {e}")


if __name__ == "__main__":
    sys.exit(main())
