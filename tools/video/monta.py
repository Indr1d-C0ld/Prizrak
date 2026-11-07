#!/usr/bin/env python3
"""Il video promozionale: il motore gira la regia (main --regia), qui si monta. 4:3 in un 16:9 a 1920×1080, un riquadro in inglese per ogni inquadratura, la musica del tema.
Uso: python3 -I tools/video/monta.py [regia.toml] [uscita.mp4] [mt32|sb]
I riquadri sono sottotitoli ASS bruciati nell'immagine; la musica gira ad anello e sfuma alla fine. Nessun file scaricato: solo ffmpeg del sistema."""
import os, subprocess, sys, tempfile

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def tempo(s):
    h, s = divmod(s, 3600)
    m, s = divmod(s, 60)
    return f"{int(h)}:{int(m):02d}:{s:05.2f}"


def ass(righe, durata):
    t = ["[Script Info]", "ScriptType: v4.00+", "PlayResX: 1920", "PlayResY: 1080", "WrapStyle: 0", "",
         "[V4+ Styles]",
         "Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding",
         # il riquadro: fondo nero al 75%, a sinistra in basso dentro l'immagine 4:3
         "Style: Titolo,Liberation Sans Narrow,40,&H0000C8FF,&H000000FF,&H00000000,&H40000000,1,0,0,0,100,100,1,0,3,14,0,1,270,270,150,1",
         "Style: Testo,Liberation Sans Narrow,32,&H00FFFFFF,&H000000FF,&H00000000,&H40000000,0,0,0,0,100,100,0,0,3,14,0,1,270,270,70,1",
         "", "[Events]", "Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text"]
    for _, a, b, didascalia in righe:
        if not didascalia:
            continue
        titolo, _, corpo = didascalia.partition("|")
        a1, b1 = a + 0.5, min(b, durata) - 0.4
        fx = "{\\fad(300,300)}"
        t.append(f"Dialogue: 0,{tempo(a1)},{tempo(b1)},Titolo,,0,0,0,,{fx}{titolo}")
        t.append(f"Dialogue: 0,{tempo(a1)},{tempo(b1)},Testo,,0,0,0,,{fx}{corpo}")
    return "\n".join(t) + "\n"


def main():
    regia = sys.argv[1] if len(sys.argv) > 1 else os.path.join(R, "data", "regia", "promo.toml")
    uscita = sys.argv[2] if len(sys.argv) > 2 else os.path.join(R, "extra", "video", "prizrak_promo.mp4")
    scheda = sys.argv[3] if len(sys.argv) > 3 else "mt32"
    os.makedirs(os.path.dirname(uscita), exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        grezzo, tempi = os.path.join(d, "grezzo.mkv"), os.path.join(d, "tempi.tsv")
        subprocess.run([os.path.join(R, "engine", "build", "prizrak"), "--dati", os.path.join(R, "data"), "--regia", regia, grezzo, tempi, "2"], check=True)
        righe = []
        for r in open(tempi):
            i, a, b, did = r.rstrip("\n").split("\t")
            righe.append((int(i), float(a), float(b), did))
        durata = righe[-1][2]
        sotto = os.path.join(d, "riquadri.ass")
        open(sotto, "w").write(ass(righe, durata))
        musica = os.path.join(R, "data", "musica", scheda, "tema.wav")
        filtro = f"[0:v]scale=1440:1080:flags=lanczos,pad=1920:1080:240:0:black,subtitles={sotto}[v];[1:a]afade=t=in:d=1.5,afade=t=out:st={durata - 4:.2f}:d=4[a]"
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", grezzo, "-stream_loop", "-1", "-i", musica, "-filter_complex", filtro, "-map", "[v]", "-map", "[a]",
                        "-t", f"{durata:.2f}", "-c:v", "libx264", "-preset", "slow", "-crf", "21", "-tune", "animation", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "192k", "-movflags", "+faststart", uscita], check=True)
        # e una copia leggera, da mandare
        leggera = uscita.replace(".mp4", "_720p.mp4")
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", uscita, "-vf", "scale=1280:720", "-c:v", "libx264", "-preset", "slow", "-crf", "27", "-c:a", "aac", "-b:a", "128k", "-movflags", "+faststart", leggera], check=True)
    print(uscita, f"{durata:.1f} s", f"{os.path.getsize(uscita) / 1e6:.0f} MB", f"{os.path.getsize(leggera) / 1e6:.0f} MB la copia a 720p")


if __name__ == "__main__":
    main()
