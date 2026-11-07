"""La musica di Prizrak: spartiti nostri (nodo 63). Nessuna citazione: i temi sono scritti qui.
Una voce è una lista di battute; una battuta è una stringa di note «NOTA:battiti», con R per la pausa. I brani girano ad anello, tranne i due finali.
Tonalità minori, come la Guerra fredda di allora: il tema è in la minore armonico, l'azione in mi minore, il volo furtivo in re minore, il briefing in sol minore."""

# --- il tema: una marcia trattenuta, ottoni sopra archi
TEMA_A = ["E4:1.5 A4:.5 C5:2", "C5:1 B4:1 A4:2", "G4:1.5 C5:.5 E5:2", "D5:1 C5:1 B4:2",
          "E4:1.5 A4:.5 C5:2", "F5:1 E5:1 C5:2", "D5:1 E5:1 F5:1 A5:1", "G#5:1 E5:1 B4:2"]
TEMA_B = ["A5:2 G5:1 F5:1", "G5:2 E5:2", "B4:1 E5:1 G5:2", "A5:2 E5:2",
          "F5:1.5 E5:.5 D5:2", "E5:1 D5:1 B4:2", "G#4:1 B4:1 E5:2", "E5:4"]
ACCORDI_A = ["A3 C4 E4", "F3 A3 C4", "C3 G3 C4 E4", "G3 B3 D4", "A3 C4 E4", "F3 A3 C4", "D3 F3 A3", "E3 G#3 B3"]
ACCORDI_B = ["F3 A3 C4", "G3 B3 D4", "E3 G3 B3", "A3 C4 E4", "F3 A3 C4", "G3 B3 D4", "E3 G#3 B3", "E3 G#3 B3"]


def basso_marcia(radici):
    # il primo battito pieno, due crome di passo, la quinta
    return [f"{r}2:1.5 {r}2:.5 {r}2:1 {q}:1" for r, q in radici]


RADICI_A = [("A", "E2"), ("F", "C3"), ("C", "G2"), ("G", "D3"), ("A", "E2"), ("F", "C3"), ("D", "A2"), ("E", "B2")]
RADICI_B = [("F", "C3"), ("G", "D3"), ("E", "B2"), ("A", "E2"), ("F", "C3"), ("G", "D3"), ("E", "B2"), ("E", "B2")]
TAMBURO_MARCIA = ["S:1 S:.5 S:.5 S:1 S:.5 S:.5"]


# L'azione: un ostinato che non si ferma. Ogni accordo ha il suo giro di crome
OSTINATO = {"Em": "E2:.5 E2:.5 G2:.5 E2:.5 A2:.5 E2:.5 B2:.5 G2:.5", "C": "C2:.5 C2:.5 E2:.5 C2:.5 G2:.5 C2:.5 A2:.5 G2:.5", "D": "D2:.5 D2:.5 F#2:.5 D2:.5 A2:.5 D2:.5 B2:.5 A2:.5",
            "Am": "A2:.5 A2:.5 C3:.5 A2:.5 E3:.5 A2:.5 G2:.5 E2:.5", "B": "B1:.5 B1:.5 D#2:.5 B1:.5 F#2:.5 B1:.5 A2:.5 F#2:.5", "G": "G2:.5 G2:.5 B2:.5 G2:.5 D3:.5 G2:.5 E3:.5 D3:.5"}
ACCORDI_AZIONE = {"Em": "E3 G3 B3", "C": "C3 E3 G3", "D": "D3 F#3 A3", "Am": "A3 C4 E4", "B": "B2 D#3 F#3", "G": "G3 B3 D4"}
GIRO_AZIONE = ["Em", "Em", "C", "D", "Em", "Em", "C", "D", "Em", "Em", "Am", "B", "Em", "C", "C", "D", "G", "Em", "Am", "B"]


def ripeti(b, n):
    return list(b) * n


BRANI = {
    "tema": {
        "bpm": 100, "anello": True,
        "voci": [
            {"strumento": "ottoni", "pan": -0.1, "vel": 0.95, "battute": ["R:4"] * 4 + TEMA_A + TEMA_B + TEMA_A},
            {"strumento": "ottoni_bassi", "pan": 0.25, "vel": 0.6, "battute": ["R:4"] * 12 + ["R:4"] * 8 + ["E3:1.5 A3:.5 C4:2", "C4:1 B3:1 A3:2", "G3:1.5 C4:.5 E4:2", "D4:1 C4:1 B3:2", "E3:1.5 A3:.5 C4:2", "F4:1 E4:1 C4:2", "D4:1 E4:1 F4:1 A4:1", "G#4:1 E4:1 B3:2"]},
            {"strumento": "archi", "pan": -0.35, "vel": 0.55, "accordi": ACCORDI_A[:4] + ACCORDI_A + ACCORDI_B + ACCORDI_A},
            {"strumento": "basso", "pan": 0.0, "vel": 0.85, "battute": basso_marcia(RADICI_A[:4] + RADICI_A + RADICI_B + RADICI_A)},
            {"strumento": "rullante", "pan": 0.15, "vel": 0.5, "battute": ["R:4"] * 4 + ripeti(TAMBURO_MARCIA, 24)},
            {"strumento": "timpano", "pan": -0.2, "vel": 0.7, "battute": ["A2:2 E2:2", "F2:2 C3:2", "C3:2 G2:2", "G2:2 D3:2"] + ["R:4"] * 3 + ["E2:1 E2:1 E2:2"] + ["R:4"] * 7 + ["E2:1 E2:1 E2:2"] + ["A2:4"] + ["R:4"] * 6 + ["E2:1 E2:1 E2:2"] + ["R:4"]},
        ],
    },
    "briefing": {
        "bpm": 84, "anello": True,
        "voci": [
            {"strumento": "legno", "pan": -0.15, "vel": 0.75, "battute": ["R:4"] * 4 + ["G4:1.5 Bb4:.5 D5:2", "C5:1 Bb4:.5 A4:.5 G4:2", "F4:1.5 A4:.5 C5:2", "A4:1 F#4:1 D4:2", "G4:1.5 Bb4:.5 D5:2", "Eb5:1 C5:.5 Bb4:.5 G4:2", "A4:1 C5:1 F4:1 A4:1", "A4:2 F#4:2"] + ["R:4"] * 4 + ["D5:2 Eb5:1 D5:1", "C5:2 Bb4:2", "A4:1 Bb4:1 C5:2", "F#4:1 A4:1 D5:2"]},
            {"strumento": "archi", "pan": 0.25, "vel": 0.5, "accordi": ["G3 Bb3 D4", "Eb3 G3 Bb3", "F3 A3 C4", "D3 F#3 A3"] * 5},
            {"strumento": "basso_pizz", "pan": 0.05, "vel": 0.7, "battute": ["G2:1 R:1 D3:1 R:1", "Eb2:1 R:1 Bb2:1 R:1", "F2:1 R:1 C3:1 R:1", "D2:1 R:1 A2:1 R:1"] * 5},
            {"strumento": "piatto_chiuso", "pan": 0.3, "vel": 0.35, "battute": ["H:.5 H:.5 H:.5 H:.5 H:.5 H:.5 H:.5 H:.5"] * 20},
            {"strumento": "campana", "pan": -0.4, "vel": 0.3, "battute": ["R:4"] * 3 + ["D5:4"] + ["R:4"] * 3 + ["D5:4"] + ["R:4"] * 3 + ["G5:4"] + ["R:4"] * 3 + ["D5:4"] + ["R:4"] * 3 + ["F#5:4"]},
        ],
    },
    "furtivo": {
        "bpm": 76, "anello": True,
        "voci": [
            {"strumento": "campana", "pan": -0.3, "vel": 0.45, "battute": ["A4:1 D5:1 F5:2", "E5:2 R:2", "R:4", "A4:1 D5:1 G5:2", "F5:2 R:2", "R:4", "Bb4:1 D5:1 F5:1 A5:1", "G5:1 F5:1 D5:2", "R:4", "R:4", "Bb4:1 D5:1 F5:2", "R:4", "G4:1 Bb4:1 D5:2", "R:4", "A4:1 C#5:1 E5:2", "C#5:2 R:2"]},
            {"strumento": "tappeto", "pan": 0.2, "vel": 0.5, "accordi": ["D3 F3 A3", "D3 F3 A3", "Bb2 D3 F3", "Bb2 D3 F3", "G2 Bb2 D3", "G2 Bb2 D3", "A2 C#3 E3", "A2 C#3 E3"] * 2},
            {"strumento": "basso", "pan": 0.0, "vel": 0.6, "battute": (["D2:2.5 D2:.5 D2:1", "D2:2.5 D2:.5 D2:1", "Bb1:2.5 Bb1:.5 Bb1:1", "Bb1:2.5 Bb1:.5 F2:1", "G1:2.5 G1:.5 G1:1", "G1:2.5 G1:.5 D2:1", "A1:2.5 A1:.5 A1:1", "A1:2.5 A1:.5 E2:1"]) * 2},
            {"strumento": "piatto_chiuso", "pan": 0.35, "vel": 0.22, "battute": ["H:1 H:1 H:1 H:1"] * 16},
            {"strumento": "cassa", "pan": 0.0, "vel": 0.35, "battute": ["K:4", "K:2.5 K:1.5"] * 8},
        ],
    },
    "azione": {
        "bpm": 138, "anello": True,
        "voci": [
            {"strumento": "ottoni", "pan": -0.15, "vel": 0.95, "battute": ["R:4"] * 4 + ["B4:1 E5:1 G5:1.5 F#5:.5", "E5:1 D5:1 B4:2", "C5:1 E5:1 G5:1.5 A5:.5", "F#5:2 D5:2", "B4:1 E5:1 G5:1.5 F#5:.5", "E5:1 D5:1 E5:2", "A4:1 C5:1 E5:1.5 G5:.5", "F#5:1 D#5:1 B4:2"] + ["G5:1.5 A5:.5 B5:2", "A5:1 G5:1 E5:2", "C5:1.5 D5:.5 E5:2", "D5:1 C5:1 A4:2", "B4:1.5 C5:.5 D5:2", "E5:1 F#5:1 G5:2", "A5:1 G5:1 F#5:1 E5:1", "D#5:2 B4:2"]},
            {"strumento": "basso", "pan": 0.0, "vel": 0.95, "battute": [OSTINATO[a] for a in GIRO_AZIONE]},
            {"strumento": "archi", "pan": 0.3, "vel": 0.45, "accordi": [ACCORDI_AZIONE[a] for a in GIRO_AZIONE]},
            {"strumento": "cassa", "pan": 0.0, "vel": 0.85, "battute": ["K:1 K:1 K:1 K:1"] * 20},
            {"strumento": "rullante", "pan": 0.1, "vel": 0.7, "battute": (["R:1 S:1 R:1 S:1"] * 3 + ["R:1 S:1 S:.5 S:.5 S:.5 S:.5"]) * 5},
            {"strumento": "piatto_chiuso", "pan": 0.3, "vel": 0.35, "battute": ["H:.5 H:.5 H:.5 H:.5 H:.5 H:.5 H:.5 H:.5"] * 20},
            {"strumento": "stacco", "pan": -0.3, "vel": 0.7, "battute": ["R:4"] * 3 + ["E4:.5 R:.5 E4:.5 R:.5 F#4:1 R:1"] + ["R:4"] * 3 + ["D#4:.5 R:.5 D#4:.5 R:.5 F#4:1 R:1"] + ["R:4"] * 3 + ["E4:.5 R:.5 E4:.5 R:.5 G4:1 R:1"] + ["R:4"] * 3 + ["F#4:.5 R:.5 F#4:.5 R:.5 A4:1 R:1"] + ["R:4"] * 4},
        ],
    },
    # L'intro: il cuore che batte, gli archi che si stringono, il tema che arriva tutto insieme, e un accordo che resta. Sessanta secondi, una volta sola
    "intro": {
        "bpm": 92, "anello": False,
        "voci": [
            {"strumento": "timpano", "pan": 0.0, "vel": 0.75, "battute": ["A1:1.5 A1:2.5"] * 8 + ["A1:1 A1:1 A1:1 A1:1"] * 8 + ["A2:1 E2:1 A2:1 E2:1"] * 4 + ["A2:.5 A2:.5 A2:.5 A2:.5 A2:.5 A2:.5 A2:.5 A2:.5", "E2:4", "A2:4"]},
            {"strumento": "tappeto", "pan": -0.2, "vel": 0.55, "accordi": ["A2 E3 A3"] * 4 + ["F2 C3 A3", "F2 C3 A3", "E2 B2 G#3", "E2 B2 G#3"] + ["A2 E3 C4", "F2 C3 A3", "D3 F3 A3", "E3 G#3 B3"] * 2 + ["A3 C4 E4", "F3 A3 C4", "D3 F3 A3", "E3 G#3 B3", "E3 G#3 B3", "E3 G#3 B3", "A3 C4 E4"], "ultimo": 6},
            {"strumento": "basso_pizz", "pan": 0.2, "vel": 0.65, "battute": ["R:4"] * 8 + ["A2:.5 A2:.5 C3:.5 A2:.5 E3:.5 A2:.5 C3:.5 A2:.5", "F2:.5 F2:.5 A2:.5 F2:.5 C3:.5 F2:.5 A2:.5 F2:.5", "D2:.5 D2:.5 F2:.5 D2:.5 A2:.5 D2:.5 F2:.5 D2:.5", "E2:.5 E2:.5 G#2:.5 E2:.5 B2:.5 E2:.5 G#2:.5 E2:.5"] * 2 + ["R:4"] * 7},
            {"strumento": "ottoni_bassi", "pan": 0.25, "vel": 0.55, "battute": ["R:4"] * 8 + ["E3:1.5 A3:.5 C4:2", "C4:1 B3:1 A3:2", "D3:1 E3:1 F3:1 A3:1", "G#3:1 E3:1 B2:2"] * 2 + ["R:4"] * 7},
            {"strumento": "rullante", "pan": 0.1, "vel": 0.35, "battute": ["R:4"] * 12 + ["S:1 S:.5 S:.5 S:1 S:.5 S:.5"] * 4 + ["S:.5 S:.5 S:.5 S:.5 S:.5 S:.5 S:.5 S:.5"] * 3 + ["S:.25 S:.25 S:.25 S:.25 S:.25 S:.25 S:.25 S:.25 S:.25 S:.25 S:.25 S:.25 S:.25 S:.25 S:.25 S:.25", "R:4", "R:4", "R:4"]},
            {"strumento": "ottoni", "pan": -0.1, "vel": 1.0, "battute": ["R:4"] * 16 + ["E4:1.5 A4:.5 C5:2", "F5:1 E5:1 C5:2", "D5:1 E5:1 F5:1 A5:1", "G#5:1 E5:1 B4:2", "B4:2 E5:2", "G#5:4", "A5:6"]},
        ],
    },
    "vittoria": {
        "bpm": 92, "anello": False,
        "voci": [
            {"strumento": "ottoni", "pan": -0.1, "vel": 0.9, "battute": ["E4:1.5 A4:.5 C5:2", "D5:1 E5:1 A5:2", "F5:1 E5:1 D5:1 C5:1", "E5:4", "A5:6"]},
            {"strumento": "archi", "pan": 0.3, "vel": 0.55, "accordi": ["A3 C4 E4", "F3 A3 C4", "D3 F3 A3", "E3 G#3 B3", "A3 C#4 E4"], "ultimo": 6},
            {"strumento": "timpano", "pan": 0.0, "vel": 0.7, "battute": ["A2:2 E2:2", "F2:2 C3:2", "D3:2 A2:2", "E2:1 E2:1 E2:2", "A2:1"]},
        ],
    },
    "sconfitta": {
        "bpm": 58, "anello": False,
        "voci": [
            {"strumento": "legno", "pan": -0.1, "vel": 0.7, "battute": ["D4:2 F4:2", "E4:1 D4:1 C#4:2", "Bb3:2 A3:2", "D4:6"]},
            {"strumento": "archi", "pan": 0.3, "vel": 0.5, "accordi": ["D3 F3 A3", "A2 C#3 E3", "Bb2 D3 F3", "D3 F3 A3"], "ultimo": 6},
            {"strumento": "basso_pizz", "pan": 0.0, "vel": 0.6, "battute": ["D2:4", "A1:4", "Bb1:4", "D2:4"]},
        ],
    },
}
