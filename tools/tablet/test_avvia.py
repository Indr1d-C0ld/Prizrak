"""Collaudo locale con gioco simulato e client TLS su loopback."""

import hashlib
import os
from pathlib import Path
import re
import select
import socket
import ssl
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
import zlib

import avvia

QUI = Path(__file__).resolve()
SERVER = ("127.0.0.1", 18512)


def frame(n, rev, ultimo, stato):
    return (struct.pack(">IIII", n, rev, ultimo, stato) + bytes(range(256)) * 3
            + bytes([n % 256]) * 26880 + b"\xfe" * 26880)


def gioco():
    assert sys.argv[1:] == ["--prova", "due parole", "--"]
    assert os.getcwd() == os.environ["XDG_CONFIG_HOME"]
    with socket.socket(fileno=int(os.environ["PRIZRAK_MFD_FD"])) as s:
        assert not os.get_blocking(s.fileno())
        assert (s.family, s.type) == (socket.AF_UNIX, socket.SOCK_DGRAM)
        while True:
            for canale in select.select([s, sys.stdin], [], [])[0]:
                if canale is s:
                    print(s.recv(128).hex(), flush=True)
                else:
                    riga = sys.stdin.readline()
                    if not riga:
                        return
                    s.send(frame(*map(int, riga.split())))


class TestAvvia(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.base = Path(tmp.name)

    def avvia(self, *opzioni):
        self.p = subprocess.Popen(
            [sys.executable, "-B", QUI.with_name("avvia.py"), *opzioni, "--gioco", sys.executable,
             "--", "-B", QUI, "--prova", "due parole", "--"],
            cwd=self.base, env=dict(os.environ, XDG_CONFIG_HOME=str(self.base)),
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)
        self.addCleanup(self.ferma, self.p)
        self.assertIn(b"18512", self.leggi())
        self.impronta = self.leggi().split()[-1].decode()
        self.pin = re.search(rb"PIN ([0-9]{6}) ", self.leggi())[1]

    def ferma(self, p):
        p.stdin.close()
        try:
            self.assertEqual(p.wait(5), 0)
        finally:
            if p.poll() is None:
                p.kill()
                p.wait()
            p.stdout.close()

    def leggi(self):
        self.assertTrue(select.select([self.p.stdout], [], [], 5)[0], "timeout gioco")
        riga = self.p.stdout.readline()
        self.assertTrue(riga, "gioco terminato")
        return riga

    def ipc(self, dati):
        self.assertEqual(bytes.fromhex(self.leggi().decode()), dati)

    def collega(self, pin=None, risposta=b"OK\n"):
        ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
        ctx.check_hostname = False
        ctx.verify_mode = ssl.CERT_NONE
        s = ctx.wrap_socket(socket.create_connection(SERVER, timeout=4))
        self.addCleanup(s.close)
        self.assertEqual(hashlib.sha256(s.getpeercert(True)).hexdigest()[:16].upper(), self.impronta)
        s.sendall(b"PRZMFD1 " + (pin or self.pin) + b"\n")
        self.assertEqual(self.ricevi(s, 3), risposta)
        if risposta == b"OK\n":
            self.ipc(b"ON")
        return s

    def ricevi(self, s, n):
        dati = bytearray()
        while len(dati) < n:
            blocco = s.recv(n - len(dati))
            self.assertTrue(blocco)
            dati.extend(blocco)
        return dati

    def invia(self, s, *valori):
        self.p.stdin.write(("%d %d %d %d\n" % valori).encode())
        n, = struct.unpack(">I", self.ricevi(s, 4))
        self.assertEqual(zlib.decompress(self.ricevi(s, n)), frame(*valori))

    def test_protocollo(self):
        self.avvia()
        with socket.socket(type=socket.SOCK_DGRAM) as udp:
            udp.settimeout(1)
            udp.sendto(b"PRZMFD1?", SERVER)
            self.assertEqual(udp.recvfrom(64), (b"PRZMFD1!", SERVER))
            udp.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
            udp.sendto(b"PRZMFD1?", ("127.255.255.255", 18512))
            self.assertEqual(udp.recvfrom(64), (b"PRZMFD1!", SERVER))
            udp.sendto(b"PRZMFD1?\n", SERVER)
            self.assertFalse(select.select([udp], [], [], .15)[0])

        self.collega(b"000000" if self.pin != b"000000" else b"111111", b"NO\n").close()
        s = self.collega()
        self.collega(risposta=b"NO\n").close()
        for stato in (0, 1, 2):
            self.invia(s, stato + 1, 42, 0, stato)
            if stato < 2:
                s.sendall(b"T %d %d 42 0 1\n" % (stato + 1, stato + 1))
        s.sendall(b"T 3 3 42 2 0\nT 3 3 42 0 10\nT 3 3 41 1 1\nT 4 3 ")
        s.sendall(b"42 1 9\nT 4 3 42 1 9\n")
        self.ipc(b"T 4 3 42 1 9\n")
        self.invia(s, 4294967295, 43, 4, 2)
        s.sendall(b"T 5 3 42 1 9\nT 6 4294967295 43 0 0\n")
        self.ipc(b"T 6 4294967295 43 0 0\n")
        s.close()
        self.ipc(b"OFF")
        s = self.collega()
        self.invia(s, 1, 1, 0, 2)
        s.sendall(b"T 1 1 1 0 2\n")
        self.ipc(b"T 1 1 1 0 2\n")
        s.close()
        self.ipc(b"OFF")

    def test_sola_lettura(self):
        self.avvia("--sola-lettura")
        s = self.collega()
        self.p.stdin.write(b"1 5 0 2\n")
        n, = struct.unpack(">I", self.ricevi(s, 4))
        self.assertEqual(zlib.decompress(self.ricevi(s, n)), frame(1, 5, 0, 1))
        s.sendall(b"T 1 1 5 0 1\n")
        s.close()
        self.ipc(b"OFF")

    def test_identita_e_limite(self):
        self.avvia()
        prima = self.impronta
        for _ in range(5):
            self.collega(b"abcdef", b"NO\n").close()
        self.collega(risposta=b"NO\n").close()
        self.ferma(self.p)
        self.avvia()
        self.assertEqual(prima, self.impronta)
        self.assertEqual((self.base / "prizrak/tablet/identita.pem").stat().st_mode & 0o777, 0o600)
        for _ in range(6):
            self.collega().close()
            self.ipc(b"OFF")

    def test_reti_e_scadenza(self):
        for ip in ("127.0.0.1", "10.1.1.1", "172.31.0.1", "192.168.3.4"):
            self.assertTrue(avvia.privato(ip))
        for ip in ("172.32.0.1", "169.254.1.2", "8.8.8.8", "0.0.0.0"):
            self.assertFalse(avvia.privato(ip))
        limite = avvia.Limite(1, 60)
        with patch("time.monotonic", side_effect=[0, 59, 60]):
            self.assertTrue(limite.consenti())
            self.assertFalse(limite.consenti())
            self.assertTrue(limite.consenti())

    def test_drenaggio(self):
        a, b = socket.socketpair(socket.AF_UNIX, socket.SOCK_DGRAM)
        with a, b:
            a.setblocking(False)
            ponte = avvia.Ponte(a, None, "123456")
            ponte.attivo = True
            b.send(frame(1, 1, 0, 2))
            b.send(frame(2, 1, 0, 0))
            b.send(b"corto")
            b.send(frame(3, 1, 0, 2) + b"x")
            ponte.drena()
            self.assertEqual(ponte.frame, frame(2, 1, 0, 0))


if __name__ == "__main__":
    if sys.argv[1:2] == ["--prova"]:
        gioco()
    else:
        unittest.main()
