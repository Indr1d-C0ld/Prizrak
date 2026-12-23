#!/usr/bin/env python3
"""Il trailer (F17): il copione data/regia/trailer.toml tagliato sul brano dell'utente. Il motore gira le inquadrature (main --regia), le istantanee
prendono una lenta spinta in avanti, e ffmpeg monta tutto a tagli netti sulle battute, con le etichette in inglese e il brano sotto.

Uso: python3 -I tools/video/trailer.py [brano.mp3] [uscita.mp4] [--solo-griglia]
  --solo-griglia: gira e monta, poi scrive anche un mosaico di un fotogramma per inquadratura (per controllare), senza la copia a 720p.

Le battute: battiti seguiti per programmazione dinamica (Ellis 2007) sull'inviluppo degli attacchi pesato sui bassi, perché il brano accelera
piano (da 128 a 130 al minuto) e una griglia fissa scivolerebbe di un battito; le battute sono un battito ogni quattro, dall'attacco a 7,8 s.
Nessun file scaricato: ffmpeg del sistema, numpy e scipy."""
import json, os, subprocess, sys, tempfile, tomllib

import numpy as np
import scipy.io.wavfile as wavfile
import scipy.signal as sg

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FPS = 30
LARGO, ALTO = 1920, 1080         # la tela 960×540 del motore, due volte (dalla 1.8.0)
MARGINE = 0.6                    # la dissolvenza del motore all'inizio e alla fine di ogni inquadratura
CHIAVI_MOTORE = {"tipo", "da", "ora", "kmh", "a_terra", "visiera", "blocco", "guerra", "vista", "zona", "regola", "guasti", "comandi", "pagine",
                 "livello", "foglio", "radio", "carta_zoom", "celle", "missione", "fase", "nastro", "t", "velocita", "prima", "pagina", "scheda",
                 "tubo", "bordi_lisci", "titolo", "sottotitolo", "testo", "intestazione"}


def battute(brano_wav, origine=7.78, bpm=128.2):
    sr, x = wavfile.read(brano_wav)
    x = x.astype(np.float64) / 32768.0
    hop, n = 128, 1024
    f, t, Z = sg.stft(x, sr, nperseg=n, noverlap=n - hop, boundary=None, padded=False)
    M = np.log1p(100 * np.abs(Z))
    d = np.maximum(0, np.diff(M, axis=1)) * np.where(f < 200, 3.0, 1.0)[:, None]
    env = np.r_[0, d.sum(0)]
    env = np.maximum(env - sg.medfilt(env, 101), 0)
    env /= env.std()
    fps = sr / hop
    P = 60.0 / bpm * fps
    N = len(env)
    score, back = env.copy(), np.full(N, -1)
    lo, hi = int(P * 0.85), int(P * 1.15)
    for i in range(hi, N):
        prev = np.arange(i - hi, i - lo + 1)
        c = score[prev] - 100 * np.log((i - prev) / P) ** 2
        k = int(np.argmax(c))
        score[i], back[i] = env[i] + c[k], prev[k]
    i, b = int(np.argmax(score[-hi:])) + N - hi, []
    while i >= 0:
        b.append(i)
        i = back[i]
    b = np.array(b[::-1]) / fps + t[0]
    k0 = int(np.argmin(abs(b - origine)))
    return [float(v) for v in b[k0 % 4::4]], len(x) / sr


def toml_valore(v):
    if isinstance(v, bool):
        return "true" if v else "false"
    return json.dumps(v, ensure_ascii=False)


def tempo_ass(s):
    h, s = divmod(s, 3600)
    m, s = divmod(s, 60)
    return f"{int(h)}:{int(m):02d}:{s:05.2f}"


def etichette(scene, tagli):
    t = ["[Script Info]", "ScriptType: v4.00+", "PlayResX: 1920", "PlayResY: 1080", "WrapStyle: 0", "",
         "[V4+ Styles]",
         "Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding",
         # titolo ambra spaziato, riga bianca sotto; fondo nero al 70% stretto attorno alle lettere, in basso a sinistra dentro l'immagine
         "Style: Titolo,Liberation Sans Narrow,38,&H0030B4FF,&H000000FF,&H00000000,&H4C000000,1,0,0,0,100,100,4,0,3,10,0,1,42,42,112,1",
         "Style: Testo,Liberation Sans Narrow,29,&H00F0F0F0,&H000000FF,&H00000000,&H4C000000,0,0,0,0,100,100,0,0,3,10,0,1,42,42,62,1",
         "", "[Events]", "Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text"]
    for s, (a, b) in zip(scene, tagli):
        e = s.get("etichetta")
        if not e:
            continue
        titolo, _, corpo = e.partition("|")
        a1, b1 = a + 0.2, b - (0.12 if b - a < 2.5 else 0.3)
        fx = "{\\fad(150,150)}"
        t.append(f"Dialogue: 0,{tempo_ass(a1)},{tempo_ass(b1)},Titolo,,0,0,0,,{fx}{titolo}")
        if corpo:
            t.append(f"Dialogue: 0,{tempo_ass(a1)},{tempo_ass(b1)},Testo,,0,0,0,,{fx}{corpo}")
    return "\n".join(t) + "\n"


def main():
    argomenti = [a for a in sys.argv[1:] if not a.startswith("--")]
    griglia = "--solo-griglia" in sys.argv
    brano = argomenti[0] if argomenti else os.path.join(R, "pre_assets", "musica_video", "mopok_022_dark_slavic_cold_wave_soviet_post_punk_deep_doomer_music.mp3")
    uscita = argomenti[1] if len(argomenti) > 1 else os.path.join(R, "extra", "video", "prizrak_trailer.mp4")
    os.makedirs(os.path.dirname(uscita), exist_ok=True)
    copione = tomllib.load(open(os.path.join(R, "data", "regia", "trailer.toml"), "rb"))["scena"]
    with tempfile.TemporaryDirectory(dir=os.environ.get("TRAILER_TMP")) as d:
        wav = os.path.join(d, "brano.wav")
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", brano, "-ac", "1", "-ar", "22050", wav], check=True)
        bar, durata = battute(wav)
        print(f"brano {durata:.2f} s, {len(bar)} battute; la 4 a {bar[4]:.2f} s, la 116 a {bar[116]:.2f} s")

        # i tagli, al fotogramma: ogni inquadratura da una battuta all'altra
        def istante(k, inizio):
            if k == -1:
                return durata
            return 0.0 if (k == 0 and inizio) else bar[k]
        tagli, fotogrammi = [], []
        for s in copione:
            a, b = istante(s["battute"][0], True), istante(s["battute"][1], False)
            tagli.append((round(a * FPS) / FPS, round(b * FPS) / FPS))
        for (a, b), s in zip(tagli, copione):
            fotogrammi.append(round(b * FPS) - round(a * FPS))
        for i in range(1, len(tagli)):
            assert abs(tagli[i][0] - tagli[i - 1][1]) < 1e-9, f"buco o sovrapposizione all'inquadratura {i + 1}"

        # il motore: le inquadrature che non sono foto, ognuna più lunga di due margini (o giusta, se è intera)
        motore = [i for i, s in enumerate(copione) if s.get("tipo", "volo") != "foto"]
        righe = []
        for i in motore:
            s = copione[i]
            secondi = fotogrammi[i] / FPS + (0.0 if s.get("intera") else 2 * MARGINE + 0.1)
            righe.append("[[scena]]\n" + f"secondi = {secondi:.4f}\n" + "".join(f"{k} = {toml_valore(v)}\n" for k, v in s.items() if k in CHIAVI_MOTORE))
        regia = os.path.join(d, "regia.toml")
        open(regia, "w").write("\n".join(righe))
        grezzo, tempi = os.path.join(d, "grezzo.mkv"), os.path.join(d, "tempi.tsv")
        subprocess.run([os.path.join(R, "engine", "build", "prizrak"), "--dati", os.path.join(R, "data"), "--regia", regia, grezzo, tempi, "2"], check=True)
        inizi = [float(r.split("\t")[1]) for r in open(tempi)]

        # un pezzo per inquadratura, a 1920×1080 e 30 al secondo, di esattamente tanti fotogrammi
        pezzi = []
        for k, (s, n) in enumerate(zip(copione, fotogrammi)):
            p = os.path.join(d, f"pezzo{k:03d}.mkv")
            if s.get("tipo", "volo") == "foto":
                foto = os.path.join(R, s["foto"])
                # la spinta: dal 100 al 106%, su un'immagine ingrandita quattro volte a pixel pieni, poi riportata a 1920×1080; un'istantanea di prima della 1.8.0 è 4:3, e prende due bande nere
                filtro = (f"scale={LARGO * 2}:{ALTO * 2}:flags=neighbor:force_original_aspect_ratio=decrease,pad={LARGO * 2}:{ALTO * 2}:-1:-1:black,"
                          f"zoompan=z='1+0.06*on/{max(n - 1, 1)}':x='iw/2-(iw/zoom/2)':y='ih/2-(ih/zoom/2)':d={n}:s={LARGO}x{ALTO}:fps={FPS},format=yuv420p")
                subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-loop", "1", "-i", foto, "-vf", filtro, "-frames:v", str(n),
                                "-c:v", "libx264", "-crf", "12", "-preset", "fast", p], check=True)
            else:
                j = motore.index(k)
                da = inizi[j] + (0.0 if s.get("intera") else MARGINE)
                subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-ss", f"{da:.4f}", "-i", grezzo, "-frames:v", str(n), "-r", str(FPS),
                                "-vf", f"scale={LARGO}:{ALTO}:flags=neighbor,format=yuv420p", "-c:v", "libx264", "-crf", "12", "-preset", "fast", p], check=True)
            pezzi.append(p)
        elenco = os.path.join(d, "elenco.txt")
        open(elenco, "w").write("".join(f"file '{p}'\n" for p in pezzi))
        montato = os.path.join(d, "montato.mkv")
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-f", "concat", "-safe", "0", "-i", elenco, "-c", "copy", montato], check=True)

        sotto = os.path.join(d, "etichette.ass")
        open(sotto, "w").write(etichette(copione, tagli))
        filtro = f"[0:v]subtitles={sotto}[v];[1:a]afade=t=out:st={durata - 1.5:.2f}:d=1.5[a]"
        # senza i capitoli e i metadati del brano: il file scaricato ne ha, e diventerebbero una traccia di testo vuota
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", montato, "-i", brano, "-filter_complex", filtro, "-map", "[v]", "-map", "[a]",
                        "-map_chapters", "-1", "-map_metadata", "-1",
                        "-t", f"{durata:.3f}", "-c:v", "libx264", "-preset", "slow", "-crf", "20", "-tune", "animation", "-pix_fmt", "yuv420p",
                        "-c:a", "aac", "-b:a", "256k", "-movflags", "+faststart", uscita], check=True)
        if griglia:
            pics = []
            for k, (a, b) in enumerate(tagli):
                q = os.path.join(d, f"g{k:03d}.png")
                subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-ss", f"{(a + b) / 2:.3f}", "-i", uscita, "-frames:v", "1", "-vf", "scale=320:180", q], check=True)
                pics.append(q)
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-pattern_type", "glob", "-i", os.path.join(d, "g*.png"), "-filter_complex", "tile=10x7",
                            "-frames:v", "1", uscita.replace(".mp4", "_griglia.png")], check=True)
        else:
            leggera = uscita.replace(".mp4", "_720p.mp4")
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", uscita, "-vf", "scale=1280:720:flags=lanczos", "-c:v", "libx264", "-preset", "slow", "-crf", "24",
                            "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", leggera], check=True)
            print(leggera, f"{os.path.getsize(leggera) / 1e6:.0f} MB")
        json.dump({"battute": bar, "tagli": tagli}, open(uscita.replace(".mp4", "_tagli.json"), "w"), indent=1)
    print(uscita, f"{durata:.2f} s", f"{os.path.getsize(uscita) / 1e6:.0f} MB")


if __name__ == "__main__":
    main()
