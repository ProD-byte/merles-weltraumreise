# Merles Weltraumreise – Untertitel fuer das Outro (Lied "Merle fliegt zu den Sternen").
# Zeiten aus der Spracherkennung (daten/lied/whisper.json), Text aus dem Liedtext.
# Erzeugt src/gen_outro.h und daten/MUSIK11.RAW (8 Bit signed, mono, 22222 Hz).
import json, os, subprocess
HIER = os.path.dirname(os.path.abspath(__file__)); W = os.path.dirname(HIER)
TEXT = [
 ("Die Rakete brummt,", "der Himmel wird ganz still,"),
 ("die Wolken sind schon weit,", "so weit ich will."),
 ("Ich schau durchs runde Fenster,", "hinaus ins tiefe Blau,"),
 ("da unten liegt die Erde –", "so klein, ich seh's genau."),
 ("Kosmo winkt mir zu,", "die Sterne funkeln hell,"),
 ("wir fliegen durch die Nacht,", "nicht langsam und nicht schnell."),
] + [("Merle fliegt zu den Sternen,", "ganz leise durch die Nacht,"),
 ("die Erde wird zur Murmel,", "die blau und grün uns lacht."),
 ("Wir finden Saturns Ringe,", "egal, wie weit es ist –"),
 ("weil man auf großen Reisen", "die Freunde nie vergisst.")] + [
 ("Ein Komet saust vorbei", "mit seinem langen Schweif,"),
 ("ich halt mich gut am Steuer,", "ganz ruhig, ganz steif."),
 ("Ein Krümel einer Möhre", "schwebt da im Sternenlicht –"),
 ("wer hat die wohl verloren?", "Ich weiß es noch nicht."),
 ("Kosmo lacht und sagt:", "„Wir sind bald da!“"),
 ("Der Mond, der wartet schon –", "ganz nah, ganz nah."),
] + [("Merle fliegt zu den Sternen,", "ganz leise durch die Nacht,"),
 ("die Erde wird zur Murmel,", "die blau und grün uns lacht."),
 ("Wir finden Saturns Ringe,", "egal, wie weit es ist –"),
 ("weil man auf großen Reisen", "die Freunde nie vergisst.")] + [
 ("Und wenn ich mal ganz müde bin,", "dann schau ich zu der Erde hin."),
 ("Dort unten schläft", "mein Haus, mein Bett –"),
 ("und hier oben", "ist's auch nett."),
] + [("Merle fliegt zu den Sternen,", "ganz leise durch die Nacht,"),
 ("die Erde wird zur Murmel,", "die blau und grün uns lacht."),
 ("Wir finden Saturns Ringe,", "egal, wie weit es ist –"),
 ("weil man auf großen Reisen", "die Freunde nie vergisst.")] + [
 ("Gute Nacht, du Erde …", ""),
 ("wir fliegen weiter …", "zu den Sternen."),
]
seg = json.load(open(os.path.join(W, "daten/lied/whisper.json"), encoding="utf8"))
seg = [s for s in seg if s["a"] < 260]
assert len(seg) == len(TEXT), (len(seg), len(TEXT))
z = []
woerter = []
def dos(t): return t.replace("…", "...").replace("„", '\\"').replace("“", '\\"')
for s, (a, b) in zip(seg, TEXT):
    a, b = dos(a), dos(b)
    w = s["w"]
    start = s["a"]
    if len(w) > 1 and w[1][0] - w[0][0] > 1.5: start = w[1][0] - 1.0   # erstes Wort zu frueh erkannt
    for i, ww in enumerate(w):
        v = start if i == 0 else ww[0]
        e = min(ww[1], w[i + 1][0]) if i + 1 < len(w) else ww[1]
        if e - v > 1.6: e = v + 1.6
        if e > v: woerter.append((int(v * 1000), int(e * 1000)))
    z.append((int(start * 1000), int(min(s["e"], w[-1][1] + 1.2) * 1000), a, b))
with open(os.path.join(W, "src/gen_outro.h"), "w", encoding="utf8", newline="\n") as f:
    f.write("/* erzeugt von werkzeug/outro_text.py */\n")
    f.write("static const struct { long von, bis; const char *a, *b; } OUTRO_ZEILE[] = {\n")
    for v, bb, a, b in z: f.write(f'    {{{v}, {bb}, "{a}", "{b}"}},\n')
    f.write("};\n#define OUTRO_ZEILEN (int)(sizeof OUTRO_ZEILE / sizeof OUTRO_ZEILE[0])\n")
    f.write("/* gesungene Woerter (fuer den Mund) */\nstatic const long OUTRO_WORT[][2] = {\n")
    for i in range(0, len(woerter), 6): f.write("    " + " ".join(f"{{{v}, {e}}}," for v, e in woerter[i:i + 6]) + "\n")
    f.write("};\n#define OUTRO_WOERTER (int)(sizeof OUTRO_WORT / sizeof OUTRO_WORT[0])\n")
ziel = os.path.join(W, "daten/MUSIK11.RAW")
subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", os.path.join(W, "daten/lied/outro.mp3"),
                "-af", "loudnorm=I=-16:TP=-1.5", "-ac", "1", "-ar", "22222", "-f", "s8", ziel], check=True)
print(len(z), "Zeilen,", os.path.getsize(ziel), "Bytes Musik")
