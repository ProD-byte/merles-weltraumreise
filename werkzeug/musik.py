# Merles Weltraumreise – eigene Musik (Chiptune mit Flaechen) und Geraeusche.
# daten/MUSIK.RAW, daten/MUSIK1.RAW .. MUSIK10.RAW  (8 Bit signed, mono, 22222 Hz, Endlosschleife)
# src/gen_sfx.h  (Geraeusche als signed 8 Bit, aus daten/sfx/*.wav, alle CC0 – siehe daten/sfx/QUELLEN.txt)
# shots/musikN.wav zum Anhoeren
import os, sys, wave
import numpy as np

HIER = os.path.dirname(os.path.abspath(__file__))
WURZEL = os.path.dirname(HIER)
RATE = 22222
NOTEN = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'H': 11, 'B': 10}


def halbton(n):
    """'C5', 'F#4', 'B4' (= b), 'Eb4' -> MIDI-Nummer"""
    name, rest = n[0], n[1:]
    h = NOTEN[name]
    while rest and rest[0] in '#b':
        h += 1 if rest[0] == '#' else -1
        rest = rest[1:]
    return 12 * (int(rest) + 1) + h


def freq(n):
    return 440.0 * 2 ** ((halbton(n) - 69) / 12)


def huelle(n, a=0.005, d=0.6, s=0.55, r=0.03):
    t = np.arange(n) / RATE
    e = np.minimum(1, t / a) * (s + (1 - s) * np.exp(-t / max(d * n / RATE, 1e-3) * 3))
    rn = min(n, int(r * RATE))
    if rn > 0:
        e[-rn:] *= np.linspace(1, 0, rn)
    return e


def welle(art, f, n):
    t = np.arange(n) / RATE
    if art == 'lead':
        vib = 1 + 0.005 * np.sin(t * 2 * np.pi * 5.5) * np.minimum(1, t / 0.2)
        ph = np.cumsum(f * vib / RATE)
        return np.where((ph % 1.0) < 0.25, 1.0, -1.0) * huelle(n, d=0.5, s=0.6)
    if art == 'weich':      # Dreieck-Melodie (ruhige Stuecke)
        vib = 1 + 0.004 * np.sin(t * 2 * np.pi * 5) * np.minimum(1, t / 0.3)
        ph = np.cumsum(f * vib / RATE)
        return (4 * np.abs((ph % 1.0) - 0.5) - 1) * huelle(n, a=0.02, d=0.7, s=0.7, r=0.08)
    if art == 'glocke':     # Spieluhr
        return (np.sin(2 * np.pi * f * t) + 0.3 * np.sin(2 * np.pi * f * 2.76 * t)) * np.exp(-t * 4) * np.minimum(1, t / 0.002)
    if art == 'echo':
        return np.where(((t * f) % 1.0) < 0.125, 1.0, -1.0) * huelle(n, d=0.2, s=0.3)
    if art == 'bass':
        return (4 * np.abs(((t * f) % 1.0) - 0.5) - 1) * huelle(n, d=0.8, s=0.8)
    if art == 'arp':
        return np.where(((t * f) % 1.0) < 0.5, 1.0, -1.0) * huelle(n, d=0.15, s=0.15)
    if art == 'pad':        # zwei verstimmte Saegezaehne, langsam ein- und ausgeblendet
        w = ((t * f) % 1.0) * 2 - 1 + ((t * f * 1.006) % 1.0) * 2 - 1
        ein = np.minimum(1, t / 0.35)
        aus = np.minimum(1, (n / RATE - t) / 0.3)
        return w * 0.5 * ein * np.maximum(aus, 0)
    raise ValueError(art)


def rendern(ev, art, laut, achtel):
    n_ach = int(achtel * RATE)
    out = np.zeros(len(ev) * n_ach + RATE)
    i = 0
    while i < len(ev):
        e = ev[i]
        if e in ('.', '-'):
            i += 1
            continue
        lang = 1
        while i + lang < len(ev) and ev[i + lang] == '-':
            lang += 1
        noten = e.split('+')
        n = lang * n_ach - (int(0.012 * RATE) if art not in ('pad', 'glocke') else 0)
        if art == 'glocke':
            n = max(n, int(1.2 * RATE))
        for nt in noten:
            out[i * n_ach:i * n_ach + n] += welle(art, freq(nt), n) * laut
        i += lang
    return out[:len(ev) * n_ach]


def spur(zeilen):
    ev = []
    for z in zeilen:
        t = z.split()
        assert len(t) == 8, z
        ev.extend(t)
    return ev


def akkord(sym):
    """'Am', 'F#', 'B' (= b-Dur), 'H', 'Dm' -> (Grundton-Halbton 0..11, moll)"""
    moll = sym.endswith('m')
    if moll:
        sym = sym[:-1]
    h = NOTEN[sym[0]] + sym[1:].count('#') - sym[1:].count('b')
    return h % 12, moll


NAMEN12 = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'B', 'H']


def note(h, okt):
    return NAMEN12[h % 12] + str(okt + h // 12)


def begleitung(akk_zeilen, stil):
    """aus Akkordsymbolen je Takt ('C', 'F G' = halber Takt je) Bass, Arpeggio und Flaeche bauen"""
    bass, arp, pad = [], [], []
    for takt in akk_zeilen:
        teile = takt.split()
        for k in range(8):
            a = teile[0] if len(teile) == 1 or k < 4 else teile[1]
            g, moll = akkord(a)
            terz, quinte = g + (3 if moll else 4), g + 7
            r, q = note(g, 2), note(quinte, 2)
            if stil == 'treibend':
                bass.append([r, r, q, r, r, r, q, r][k])
            elif stil == 'huepf':
                bass.append([r, '.', q, '.', r, '.', q, '.'][k])
            else:
                bass.append({0: r, 1: '-', 2: '-', 3: '-', 4: q if len(teile) == 1 else r, 5: '-', 6: '-', 7: '-'}[k])
            tri = [note(g, 4), note(terz, 4), note(quinte, 4), note(g, 5)]
            arp.append(tri[[0, 1, 2, 3, 2, 1, 2, 1][k]])
            if k == 0 or (k == 4 and len(teile) > 1):
                pad.append(note(g, 3) + '+' + note(terz, 3) + '+' + note(quinte, 3))
            else:
                pad.append('-')
    return bass, arp, pad


rng = np.random.default_rng(7)


def kick():
    n = int(0.09 * RATE); t = np.arange(n) / RATE
    f = 120 * np.exp(-t * 30) + 45
    return np.sin(2 * np.pi * np.cumsum(f) / RATE) * np.exp(-t * 28)


def hat():
    n = int(0.03 * RATE)
    return rng.uniform(-1, 1, n) * np.exp(-np.arange(n) / RATE * 140)


def snare():
    n = int(0.12 * RATE); t = np.arange(n) / RATE
    return (rng.uniform(-1, 1, n) * 0.8 + 0.4 * np.sin(2 * np.pi * 190 * t)) * np.exp(-t * 30)


def schlagzeug(laenge, achtel, stil):
    n_ach = int(achtel * RATE)
    dr = np.zeros(laenge)
    for k in range(laenge // n_ach):
        p = k * n_ach; pos = k % 8

        def add(x, l):
            e = min(laenge, p + len(x)); dr[p:e] += x[:e - p] * l
        if stil == 'beat':
            if pos in (0, 4): add(kick(), 0.30)
            if pos in (2, 6): add(snare(), 0.12)
            if pos % 2 == 1: add(hat(), 0.05)
        elif stil == 'treibend':
            if pos in (0, 3, 4): add(kick(), 0.30)
            if pos in (2, 6): add(snare(), 0.14)
            add(hat(), 0.04)
        elif stil == 'leise':
            if pos == 0: add(kick(), 0.18)
            if pos in (2, 6): add(hat(), 0.04)
    return dr


def stueck(nr, bpm, A, B, akk_a, akk_b, stimme='lead', stil='ruhig', drums='leise', flaeche=0.0, spieluhr=0.0):
    achtel = 60.0 / bpm / 2
    lead = A + B + A + B
    akk = akk_a + akk_b + akk_a + akk_b
    bass, arp, pad = begleitung(akk, stil)
    ev = spur(lead)
    mel = rendern(ev, stimme, 0.24 if stimme == 'lead' else 0.34, achtel)
    if stimme == 'lead':
        mel += rendern(['.'] + ev[:-1], 'echo', 0.06, achtel)
    mel += rendern(bass, 'bass', 0.30, achtel)
    a = list(arp)
    n_ach_takt = 8
    halb = len(A + B) * n_ach_takt
    a[:halb] = ['.'] * halb if spieluhr == 0 else a[:halb]      # Arpeggio erst beim zweiten Durchgang
    mel += rendern(a, 'glocke' if spieluhr else 'arp', spieluhr if spieluhr else 0.07, achtel)
    if flaeche:
        mel += rendern(pad, 'pad', flaeche, achtel)
    mel += schlagzeug(len(mel), achtel, drums)
    mix = np.tanh(mel * 1.1) * 0.9
    musik = np.clip(mix * 127, -127, 127).astype(np.int8)
    name = 'MUSIK.RAW' if nr == 0 else f'MUSIK{nr}.RAW'
    musik.tofile(os.path.join(WURZEL, 'daten', name))
    with wave.open(os.path.join(WURZEL, 'shots', f'musik{nr}.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(1); w.setframerate(RATE)
        w.writeframes((musik.astype(np.int16) + 128).astype(np.uint8).tobytes())
    print(name, round(len(musik) / RATE, 1), 's')


def alle_stuecke():
    # 0 Titel: geheimnisvoll, a-Moll, Flaechen und Arpeggio
    stueck(0, 96,
           ["A4 . C5 . E5 - A5 -", "G5 - F5 - E5 - C5 -", "E5 . G5 . C6 - H5 -", "A5 - G5 - D5 - - -",
            "A4 . C5 . E5 - A5 -", "C6 - H5 - A5 - F5 -", "D5 - F5 - A5 - G5 -", "G#5 - - - E5 - - -"],
           ["F5 - A5 - C6 - A5 -", "G5 - H5 - D6 - H5 -", "E5 - G5 - H5 - E6 -", "C6 - - - A5 - - -",
            "A5 - C6 - F6 - E6 -", "D6 - H5 - G5 - D5 -", "E5 - G#5 - H5 - D6 -", "C6 - - - A5 - - -"],
           ['Am', 'F', 'C', 'G', 'Am', 'F', 'Dm', 'E'], ['F', 'G', 'Em', 'Am', 'F', 'G', 'E', 'Am'],
           drums='leise', flaeche=0.10)
    # 1 Ballon: froehlich, F-Dur
    stueck(1, 132,
           ["C5 . F5 . A5 . F5 .", "E5 . G5 . C6 - - .", "D5 . F5 . A5 . D6 .", "C6 . B5 . A5 . G5 .",
            "C5 . F5 . A5 . C6 .", "E6 - D6 . C6 . G5 .", "B5 . A5 . G5 . E5 .", "F5 - - . . . C5 ."],
           ["D6 . B5 . F5 . B5 .", "C6 . A5 . F5 . A5 .", "B5 . G5 . D5 . G5 .", "C6 - - . E5 . G5 .",
            "D6 . C6 . B5 . D6 .", "C6 . A5 . F5 . A5 .", "G5 . B5 . E5 . G5 .", "F5 - - . . . . ."],
           ['F', 'C', 'Dm', 'B', 'F', 'C', 'B C', 'F'], ['B', 'F', 'Gm', 'C', 'B', 'F', 'Gm C', 'F'],
           stil='huepf', drums='beat')
    # 2 Wolken: luftig, D-Dur
    stueck(2, 108,
           ["F#5 - A5 - D6 - A5 -", "E5 - - - C#6 - A5 -", "D5 - F#5 - H5 - F#5 -", "G5 - - - H5 - D6 -",
            "F#6 - E6 - D6 - A5 -", "E6 - C#6 - A5 - E5 -", "G5 - F#5 - E5 - C#5 -", "D5 - - - - - - -"],
           ["H5 - D6 - G6 - D6 -", "A5 - F#5 - D5 - F#5 -", "G5 - E5 - H4 - E5 -", "C#5 - E5 - A5 - - -",
            "D6 - H5 - G5 - H5 -", "A5 - - F#5 - - D5 -", "E5 - G5 - F#5 - E5 -", "D5 - - - - - - -"],
           ['D', 'A', 'Hm', 'G', 'D', 'A', 'G A', 'D'], ['G', 'D', 'Em', 'A', 'G', 'D', 'Em A', 'D'],
           stimme='weich', drums='leise', flaeche=0.06, spieluhr=0.10)
    # 3 Rakete: treibend, e-Moll
    stueck(3, 150,
           ["E5 . E5 G5 . G5 H5 .", "C6 . H5 . G5 . E5 .", "D5 . F#5 . A5 . D6 .", "D#6 - - . H5 . . .",
            "E5 . G5 . H5 . E6 .", "E6 . D6 . C6 . H5 .", "A5 . C6 . E6 . A5 .", "H5 - D#6 - F#6 - - ."],
           ["G6 . E6 . C6 . E6 .", "F#6 . D6 . A5 . D6 .", "E6 . H5 . G5 . H5 .", "E6 - - . . . E5 .",
            "G5 . C6 . E6 . G6 .", "F#6 . D6 . A5 . F#5 .", "D#5 . F#5 . H5 . D#6 .", "H5 - - . . . . ."],
           ['Em', 'C', 'D', 'H', 'Em', 'C', 'Am', 'H'], ['C', 'D', 'Em', 'Em', 'C', 'D', 'H', 'H'],
           stil='treibend', drums='treibend')
    # 4 Weltraum: schwebend, C lydisch, Flaechen
    stueck(4, 84,
           ["G5 - - - E5 - - -", "F#5 - - - A5 - - -", "H5 - - - G5 - - -", "E5 - - - - - - -",
            "A5 - C6 - F6 - E6 -", "D6 - - - H5 - - -", "C6 - - - G5 - - -", "E5 - - - - - - -"],
           ["A5 - - - C6 - E6 -", "H5 - - - G5 - - -", "A5 - C6 - F6 - - -", "E6 - - - C6 - - -",
            "A5 - - - F5 - - -", "G5 - H5 - D6 - - -", "C6 - - - A5 - - -", "H5 - - - - - - -"],
           ['C', 'D', 'Em', 'Am', 'F', 'G', 'C', 'C'], ['Am', 'Em', 'F', 'C', 'F', 'G', 'Am', 'G'],
           stimme='weich', drums='none', flaeche=0.14, spieluhr=0.12)
    # 5 Saturn: wehmuetig, a-Moll, Spieluhr
    stueck(5, 92,
           ["E5 - A5 - C6 - H5 -", "A5 - - - F5 - - -", "G5 - H5 - D6 - C6 -", "E5 - - - - - - -",
            "F5 - A5 - C6 - A5 -", "D6 - C6 - A5 - F5 -", "E5 - G#5 - H5 - D6 -", "C6 - - - A5 - - -"],
           ["A5 - - C6 - - F6 -", "D6 - - H5 - - G5 -", "E5 - G5 - C6 - E6 -", "C6 - - - A5 - - -",
            "F5 - A5 - D6 - F6 -", "E6 - - - G#5 - - -", "A5 - - - - - - -", ". . . . . . . ."],
           ['Am', 'Dm', 'G', 'C', 'F', 'Dm', 'E', 'Am'], ['F', 'G', 'C', 'Am', 'Dm', 'E', 'Am', 'Am'],
           stimme='weich', drums='none', flaeche=0.10, spieluhr=0.14)
    # 6 Mond: huepfend, G-Dur
    stueck(6, 120,
           ["G5 . H5 . D6 . H5 .", "A5 . F#5 . D5 . . .", "E5 . G5 . H5 . G5 .", "C6 . . . E5 . . .",
            "G5 . H5 . D6 . G6 .", "F#6 . D6 . A5 . F#5 .", "E5 . G5 . F#5 . A5 .", "G5 . . . D5 . . ."],
           ["E6 . C6 . G5 . C6 .", "D6 . H5 . G5 . H5 .", "C6 . A5 . E5 . A5 .", "F#5 . A5 . D6 . . .",
            "E6 . D6 . C6 . E6 .", "D6 . H5 . G5 . D5 .", "E5 . A5 . F#5 . D5 .", "G5 . . . . . . ."],
           ['G', 'D', 'Em', 'C', 'G', 'D', 'C D', 'G'], ['C', 'G', 'Am', 'D', 'C', 'G', 'Am D', 'G'],
           stil='huepf', drums='beat', flaeche=0.05)
    # 7 Raumstation (Raetsel): ruhig, C-Dur
    stueck(7, 100,
           ["E5 - G5 - C6 - G5 -", "A5 - - - E5 - - -", "F5 - A5 - C6 - A5 -", "H5 - - - G5 - - -",
            "E5 - G5 - C6 - E6 -", "C6 - A5 - E5 - - -", "D5 - F5 - G5 - H5 -", "C6 - - - - - - -"],
           ["A5 - C6 - F6 - C6 -", "G5 - - - E5 - - -", "F5 - A5 - D6 - A5 -", "H5 - - - G5 - - -",
            "G5 - H5 - E6 - H5 -", "C6 - A5 - E5 - A5 -", "F5 - A5 - D5 - H4 -", "C5 - - - - - - -"],
           ['C', 'Am', 'F', 'G', 'C', 'Am', 'Dm G', 'C'], ['F', 'C', 'Dm', 'G', 'Em', 'Am', 'Dm G', 'C'],
           stimme='weich', drums='none', flaeche=0.07, spieluhr=0.09)
    # 8 Lunos Hoehle: geheimnisvoll, d-Moll
    stueck(8, 80,
           ["D5 - - F5 - - A5 -", "B5 - - - A5 - - -", "G5 - - B5 - - D6 -", "C#6 - - - A5 - - -",
            "D6 - - C6 - - A5 -", "B5 - - G5 - - D5 -", "E5 - G5 - C#5 - E5 -", "D5 - - - - - - -"],
           ["F5 - B5 - D6 - B5 -", "C6 - A5 - F5 - A5 -", "D6 - B5 - G5 - B5 -", "C#6 - - - E5 - - -",
            "F5 - A5 - D6 - F6 -", "E6 - - - C6 - - -", "D6 - B5 - A5 - C#6 -", "D6 - - - - - - -"],
           ['Dm', 'B', 'Gm', 'A', 'Dm', 'B', 'Gm A', 'Dm'], ['B', 'F', 'Gm', 'A', 'Dm', 'C', 'B A', 'Dm'],
           stimme='weich', drums='none', flaeche=0.12, spieluhr=0.10)
    # 9 Weltraum-Party: froehlich, C-Dur
    stueck(9, 140,
           ["C5 . E5 G5 . C6 . G5", "A5 . G5 . E5 . D5 .", "E5 . A5 C6 . E6 . C6", "F5 . A5 . C6 . A5 .",
            "C6 . C6 E6 . G6 . E6", "D6 . H5 . G5 . D6 .", "C6 . A5 . H5 . D6 .", "C6 - - . . . G5 ."],
           ["A5 . C6 . F6 . C6 .", "H5 . D6 . G6 . D6 .", "E6 . H5 . G5 . E6 .", "C6 . A5 . E5 . A5 .",
            "F6 . E6 . D6 . C6 .", "H5 . C6 . D6 . G5 .", "A5 . C6 . D6 . H5 .", "C6 - - . . . . ."],
           ['C', 'G', 'Am', 'F', 'C', 'G', 'F G', 'C'], ['F', 'G', 'Em', 'Am', 'F', 'G', 'F G', 'C'],
           stil='treibend', drums='beat', flaeche=0.05)
    # 10 Erzaehler und Reisekarte: Spieluhr, F-Dur
    stueck(10, 72,
           ["A5 - - - C6 - - -", "D6 - - - A5 - - -", "B5 - - - D6 - - -", "C6 - - - G5 - - -",
            "A5 - C6 - F6 - - -", "E6 - D6 - A5 - - -", "G5 - B5 - A5 - G5 -", "F5 - - - - - - -"],
           ["F5 - A5 - D6 - - -", "D6 - - - B5 - - -", "C6 - A5 - F5 - - -", "G5 - - - E5 - - -",
            "F5 - A5 - D6 - F6 -", "D6 - - - B5 - - -", "G5 - - - E5 - - -", "F5 - - - - - - -"],
           ['F', 'Dm', 'B', 'C', 'F', 'Dm', 'B C', 'F'], ['Dm', 'B', 'F', 'C', 'Dm', 'B', 'C', 'F'],
           stimme='glocke', drums='none', flaeche=0.09, spieluhr=0.08)


# ---------- Geraeusche ----------
def datei(name, laut=0.45, von=0.0, bis=None, hoeher=1.0, aus_ms=30):
    """Geraeusch aus daten/sfx (CC0); hoeher > 1 = hoeher und kuerzer abspielen"""
    from scipy.io import wavfile
    r, x = wavfile.read(os.path.join(WURZEL, 'daten', 'sfx', name))
    x = x.astype(float)
    if x.ndim > 1:
        x = x.mean(axis=1)
    x = x[int(von * r):int(bis * r) if bis else None]
    n = int(len(x) * RATE / r / hoeher)
    x = np.interp(np.arange(n) * r * hoeher / RATE, np.arange(len(x)), x)
    x -= x.mean()
    ein = int(0.004 * RATE)
    x[:ein] *= np.linspace(0, 1, ein)
    aus = min(len(x) // 3, int(aus_ms / 1000 * RATE))
    x[-aus:] *= np.linspace(1, 0, aus)
    return x / max(1e-6, np.abs(x).max()) * laut


def geraeusche():
    sfx = {
        'SPRUNG': datei('sprung.wav', 0.35),
        'STERN': datei('stern.wav', 0.4),
        'HERZ': datei('herz.wav', 0.4),
        'AUTSCH': datei('autsch.wav', 0.55),
        'KLICK': datei('klick.wav', 0.35),
        'OK': datei('ok.wav', 0.4),
        'TRUHE': datei('truhe.wav', 0.5),
        'ZIEL': datei('ziel.wav', 0.5),
        'SCHADE': datei('schade.wav', 0.45),
        'PUFF': datei('brems.wav', 0.35),
        'GLOCKE': datei('glocke.wav', 0.45, bis=0.9, hoeher=1.4),
        'FLAMME': datei('duese.wav', 0.40, von=0.2, bis=0.8, aus_ms=120),
        'DUESE': datei('duese.wav', 0.40, von=0.2, bis=1.4, hoeher=1.25, aus_ms=250),
        'START': datei('start.wav', 0.60, aus_ms=500),
        'FUNK': datei('funk.wav', 0.30, bis=0.9, aus_ms=100),
        'RING': datei('kraftfeld.wav', 0.40, aus_ms=150),
        'METALL': datei('metall.wav', 0.45),
        'TUER': datei('tuer.wav', 0.40),
        'PIEP': datei('piep.wav', 0.30),
        'MOTOR': datei('motor.wav', 0.35, bis=1.5, aus_ms=400),
    }
    with open(os.path.join(WURZEL, 'src', 'gen_sfx.h'), 'w', newline='\n') as f:
        f.write("/* erzeugt von werkzeug/musik.py */\n")
        namen = list(sfx)
        f.write("enum { " + ", ".join("T_" + n for n in namen) + ", T_ANZAHL };\n")
        for n, x in sfx.items():
            d = np.clip(x * 127, -127, 127).astype(np.int8)
            f.write(f"static const signed char sfx_{n.lower()}[{len(d)}] = {{" + ",".join(map(str, d)) + "};\n")
        f.write("static const signed char *const sfx_daten[] = {" + ",".join("sfx_" + n.lower() for n in namen) + "};\n")
        f.write("static const int sfx_laenge[] = {" + ",".join(f"sizeof sfx_{n.lower()}" for n in namen) + "};\n")
    print("Geraeusche:", len(sfx))


if __name__ == "__main__":
    os.makedirs(os.path.join(WURZEL, 'daten'), exist_ok=True)
    os.makedirs(os.path.join(WURZEL, 'shots'), exist_ok=True)
    geraeusche()
    if '--nur-sfx' not in sys.argv:
        alle_stuecke()
