# Merles Weltraumreise – Teil 2 von Merles Winterflitzer

Ein Lernspiel für Kinder für DOS, DOSBox und die [Dave Box](https://github.com/ProD-byte/davebox).
VGA Mode 13h (320×200), Sound Blaster (8 Bit, Auto-Init-DMA, eigener Mischer), Tastatur-Interrupt,
Maus über INT 33h, Joystick/Gamepad über Port 201h. Alles geht auch ohne Maus mit Pfeiltasten und Enter.

**Herunterladen:** [MERLE2.ZIP](https://github.com/ProD-byte/merles-weltraumreise/releases/latest/download/MERLE2.ZIP)
(entpacken, in DOSBox `MERLE2.EXE` starten).

Teil 1: [Merles Winterflitzer](https://github.com/ProD-byte/merles-winterflitzer)

## Ablauf
„Es war einmal …“: Dem Saturn sind über Nacht die Ringe geklaut worden. Kapitän Orion,
Astronaut und Chef der Sternwarte, bittet Merle um Hilfe, und Kosmo, der kleine Astronaut, fliegt mit.

- **7 Etappen mit Reisekarte:** Ballon über das Dorf, Ballon in den Wolken, Raketenstart mit Countdown,
  Weltall, beim Saturn (Ringstücke sammeln), Mondlandung (sanft aufsetzen, „Hoppla“ statt Absturz),
  Spaziergang auf dem Mond bis zu einer Höhle
- **7 Raumstationen mit Kosmo:** Treibstoff tanken (Rechnen bis 20), Funkspruch (Wörter schreiben),
  Weltraum-Puzzle (Bildteile mit der Maus ziehen), Sternbild (Punkte 1–20 verbinden), Lesen (Wort → Bild),
  Schatten-Rätsel, Ausmalbild (Füllen mit der Maus, speichert `MALBILDn.BMP`)
- Hinweise unterwegs zum Mitraten, wer der Dieb ist – mit freundlichem Ende und Weltraum-Party
- **11 eigene Musikstücke** (Chiptune, in `werkzeug/musik.py` erzeugt)
- **Outro wie im Kino**: Nach dem Sieg läuft das Lied „Merle fliegt zu den Sternen“ (ProDMusicKI) mit Bildern der Reise, Untertiteln und Abspann (`src/outro.c`, `werkzeug/outro_text.py`)
- Geräusche von [Kenney](https://kenney.nl) (CC0), u. a. „Sci-Fi Sounds“ – Quellen in `daten/sfx/QUELLEN.txt`
- Bestenliste mit 9 Plätzen, Spielstand mit „Weiter“

Stufen: Leicht/Mittel/Schwer (Herzen, Tempo, Zahlenraum, Wortlänge, Puzzlegröße, Sternbild 10/15/20 Punkte).

## Aufbau
- `src/spiel.c`: Ablauf, Menüs, Zeichenhilfen, Teilchen (plattformunabhängig, bindet die anderen Teile ein)
- `src/etappen.c`: die 7 Etappen (Ballon, Rakete, Landung, Mond)
- `src/karte.c`: Reisekarte
- `src/raetsel.c`: Raumstationen; `src/malen.c`: Ausmalbild
- `src/geschichte.c`: Erzählszenen, Sprechblasen, Lippen
- `src/figuren.c`, `src/hintergrund.c`: Figuren und Hintergründe
- `src/beste.c`: Bestenliste
- `src/dosmain.c`: DOS-Teil (DJGPP): Grafik, Sound Blaster, Tastatur, Maus, Joystick
- `src/pcshot.c`: PC-Vorschau mit Autopilot, schreibt BMP-Bilder
- `werkzeug/sprites.py`: Palette und Pixel-Figuren → `src/gen_sprites.h`
- `werkzeug/texte.py`: alle Sätze → `src/gen_texte.h`
- `werkzeug/musik.py`: Musik → `daten/MUSIK*.RAW` (8 Bit signed, 22222 Hz), Geräusche → `src/gen_sfx.h`
- `werkzeug/schachtel.py`: Dave-Box-Schachtel und Bildschirmfotos
- `src/gen_font.h`: VGA-Schrift 8×16

## Bauen
`./build.sh` → `dist/MERLE2.EXE`, `dist/MUSIK*.RAW`, `dist/LIESMICH.TXT`, `dist/DAVEBOX/`, `dist/MERLE2.ZIP`
(braucht DJGPP und CWSDPMI in `D:\Projekte\_werkzeuge`, MinGW für die Vorschau, Python mit numpy und Pillow).

Testoptionen: `MERLE2 -auto` (Autopilot), `-start n` (0–6 Etappe, 10–16 Station, 20–25 Szene),
`-bild tick` (BMP speichern), `-dauer ticks`, `-log`, `-nosound`, `-nojoy`, `-nomaus`.
Vorschau: `werkzeug/pcshot.exe ordner tick…`, `-start n`, `-cover datei.bmp`, `-schachtel datei.bmp`.

## Sprecher
Erzähler, Orion, Kosmo, Saturn und Luno werden eingesprochen. Alle Sätze stehen in `werkzeug/texte.py`.
Aufnehmen: `python werkzeug/sprecher.py` starten und http://127.0.0.1:8778/ öffnen.
Leertaste = Aufnahme starten/stoppen, ↑/↓ = Satz wählen, Enter = anhören.
Jede Aufnahme wird zu `daten/sprache/SPRnn.RAW` und `SPRnn.LIP` (30 Mundformen pro Sekunde).
Fehlt eine Aufnahme, zeigt das Spiel nur den Text, und der Mund bewegt sich nach den Buchstaben.
