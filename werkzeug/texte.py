# Merles Weltraumreise - die Geschichte: alle Sprechtexte an einer Stelle.
# Erzeugt src/gen_texte.h (fuer das Spiel). Das Sprecher-Fenster (sprecher.py) liest dieselbe Liste.
# Jede Zeile: (Nummer, Sprecher, Szene, Text). Die Aufnahme dazu heisst daten/sprache/SPRnn.RAW.
# Ist ein Satz schon aufgenommen, den Text nicht mehr aendern, sonst passt die Aufnahme nicht.
import os

SAETZE = [
    # --- Maerchen-Anfang ---
    (1, "Erzähler", "maerchen", "Es war einmal, weit draußen im Weltall, ein wunderschöner Planet mit glitzernden Ringen: der Saturn."),
    (2, "Erzähler", "maerchen", "Jede Nacht funkelten seine Ringe, und alle Sterne freuten sich darüber."),
    (3, "Erzähler", "maerchen", "Doch eines Nachts - husch! - waren die Ringe verschwunden. Nur eine Spur aus glitzernden Eisbröckchen blieb zurück ..."),
    # --- in Knopfs Sternwarte ---
    (4, "Knopf", "anfang", "Hallo Merle! Erkennst du mich? Ich bin Knopf, der Schneemann. Heute bin ich Raumfahrer!"),
    (5, "Knopf", "anfang", "Gerade hat mich der Saturn angefunkt. Hör mal!"),
    (6, "Saturn", "anfang", "Hilfe! Jemand hat meine Ringe gestohlen! Ohne sie bin ich so traurig und kahl."),
    (7, "Knopf", "anfang", "Merle, du musst herausfinden, wer die Ringe genommen hat - und warum."),
    (8, "Kosmo", "anfang", "Hallo Merle! Ich bin Kosmo, der kleine Raumfahrer. Ich komme mit!"),
    (9, "Knopf", "anfang", "Zuerst fliegt ihr mit dem Ballon hoch hinauf. Dort oben wartet unsere Rakete. Gute Reise!"),
    # --- vor den Etappen ---
    (10, "Kosmo", "ballon", "Mit dem Pfeil nach oben machst du Feuer, dann steigt der Ballon. Pass auf die Vögel auf!"),
    (11, "Kosmo", "wolken", "Jetzt geht es hoch in die Wolken. Die dunklen Gewitterwolken lieber nicht berühren!"),
    (12, "Knopf", "wolken", "Haltet die Augen offen. Vielleicht findet ihr eine Spur vom Ringdieb!"),
    (14, "Knopf", "rakete", "Da ist die Rakete! Steigt ein und schnallt euch an. Wir zählen zusammen rückwärts!"),
    (16, "Kosmo", "weltall", "Wir sind im Weltall! Da vorne fliegen Steine herum, das sind Asteroiden. Weich ihnen aus!"),
    (18, "Saturn", "saturn", "Da seid ihr ja! Seht ihr? Ohne meine Ringe sehe ich ganz kahl aus."),
    (19, "Saturn", "saturn", "Ein paar Ringstücke sind unterwegs heruntergefallen. Sammelt sie bitte ein!"),
    (21, "Knopf", "landung", "Jetzt kommt die Mondlandung. Mit dem Pfeil nach oben bremst du. Ganz sanft aufsetzen!"),
    (22, "Kosmo", "mond", "Wir sind auf dem Mond! Hier kann man ganz hoch hüpfen."),
    (23, "Kosmo", "mond", "Da sind Hasenspuren! Und lange Ohren hinter dem Felsen ... Komm, wir gehen hinterher!"),
    # --- Spuren unterwegs (waehrend des Flugs) ---
    (13, "Kosmo", "spur_pfoten", "Schau mal, Merle! Pfotenspuren auf der Wolke! Wer hat denn so lange Pfoten?"),
    (15, "Kosmo", "countdown", "Zehn, neun, acht, sieben, sechs, fünf, vier, drei, zwei, eins ... Start!"),
    (17, "Kosmo", "spur_moehre", "Was schwebt denn da? Ein angeknabberter Möhrenrest! Wer isst denn im Weltall Möhren?"),
    (20, "Kosmo", "spur_mond", "Die Spur aus Eisbröckchen führt ... zum Mond!"),
    # --- Lunos Hoehle ---
    (24, "Erzähler", "hoehle", "Am Ende der Spur fand Merle eine kleine Höhle. Darin glitzerte und funkelte es."),
    (25, "Luno", "hoehle", "Oh! Besuch! Hallo ... ich bin Luno, der Mondhase."),
    (26, "Kosmo", "hoehle", "Da sind ja die Saturnringe! Luno, hast du sie genommen?"),
    (27, "Luno", "hoehle", "Ja ... aber nur ausgeliehen. Auf dem Mond ist es so grau und still. Niemand kommt mich je besuchen."),
    (28, "Luno", "hoehle", "Ich dachte, wenn mein Mond so schön glitzert wie der Saturn, dann kommt vielleicht endlich jemand vorbei."),
    (29, "Luno", "hoehle", "Es tut mir leid. Ich wollte den Saturn nicht traurig machen."),
    (30, "Knopf", "hoehle", "Ach, Luno. Weißt du was? Merle ist doch zu dir gekommen!"),
    (31, "Kosmo", "hoehle", "Und ab jetzt besuchen wir dich ganz oft. Versprochen!"),
    (32, "Luno", "hoehle", "Wirklich? Juhu! Dann bringen wir die Ringe sofort zurück!"),
    # --- Ringe zurueck ---
    (33, "Erzähler", "rueckgabe", "Zusammen flogen sie mit der Rakete zum Saturn und legten ihm die Ringe wieder um."),
    (34, "Saturn", "rueckgabe", "Meine Ringe! Danke, Merle! Danke, Kosmo! Und dir, Luno, schenke ich einen kleinen Ring für deinen Mond."),
    (35, "Luno", "rueckgabe", "Ein eigener Ring! Danke, Saturn! Jetzt glitzert mein Mond auch."),
    # --- Party und Schluss ---
    (36, "Knopf", "party", "Merle, du hast das Rätsel gelöst! Du bist die beste Weltraum-Detektivin!"),
    (37, "Kosmo", "party", "Und jetzt feiern wir eine Weltraum-Party!"),
    (38, "Erzähler", "schluss", "Und seitdem fliegt Merle immer wieder zum Mond und besucht ihren Freund Luno."),
    (39, "Erzähler", "schluss", "Und wenn sie nicht gelandet sind, dann fliegen sie noch heute."),
    # --- Kosmo an den Raumstationen ---
    (40, "Kosmo", "rechnen", "Unsere Rakete braucht Treibstoff! Rechne richtig, dann füllt sich der Tank."),
    (41, "Kosmo", "wort", "Kannst du die Wörter schreiben? Schau dir das Bild an!"),
    (42, "Kosmo", "puzzle", "Oh, mein Weltraumbild ist in Stücke gefallen! Zieh die Teile an die richtige Stelle."),
    (43, "Kosmo", "sternbild", "Verbinde die Sterne der Reihe nach. Fang bei eins an!"),
    (44, "Kosmo", "lesen", "Jetzt lesen wir! Welches Bild passt zu dem Wort?"),
    (45, "Kosmo", "schatten", "Hier sind lauter Schatten! Welcher Schatten gehört zu dem Ding?"),
    (46, "Kosmo", "malen", "Jetzt malen wir ein Bild von unserer Reise. Klick auf eine Farbe und dann ins Bild!"),
    (47, "Kosmo", "richtig", "Richtig! Super gemacht!"),
    (48, "Kosmo", "richtig", "Toll, Merle!"),
    (49, "Kosmo", "falsch", "Fast! Probier's nochmal!"),
    # --- Kosmo feuert an ---
    (50, "Kosmo", "mut_start", "Los geht's, Merle!"),
    (51, "Kosmo", "mut_start", "Auf ins Abenteuer!"),
    (52, "Kosmo", "mut_autsch", "Hoppla! Macht nichts, weiter!"),
    (53, "Kosmo", "mut_autsch", "Nicht aufgeben, Merle!"),
    (54, "Kosmo", "mut_super", "Wow, super geflogen!"),
    (55, "Kosmo", "mut_super", "Weiter so!"),
    (56, "Kosmo", "mut_haelfte", "Schon die Hälfte geschafft!"),
    (57, "Kosmo", "mut_fast", "Gleich sind wir da!"),
    (58, "Kosmo", "landung_hoppla", "Hoppla, zu schnell! Nochmal ganz sanft!"),
    (59, "Kosmo", "landung_gut", "Perfekt gelandet!"),
]

SPRECHER = ["Knopf", "Kosmo", "Saturn", "Luno", "Erzähler"]
SZENEN = ["maerchen", "anfang", "ballon", "wolken", "rakete", "weltall", "saturn", "landung", "mond",
          "hoehle", "rueckgabe", "party", "schluss",
          "spur_pfoten", "countdown", "spur_moehre", "spur_mond",
          "rechnen", "wort", "puzzle", "sternbild", "lesen", "schatten", "malen", "richtig", "falsch",
          "mut_start", "mut_autsch", "mut_super", "mut_haelfte", "mut_fast", "landung_hoppla", "landung_gut"]

if __name__ == "__main__":
    wurzel = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    nummern = [s[0] for s in SAETZE]
    assert len(nummern) == len(set(nummern)), "doppelte Nummer"
    with open(os.path.join(wurzel, "src", "gen_texte.h"), "w", encoding="utf-8", newline="\n") as f:
        f.write("/* erzeugt von werkzeug/texte.py - nicht von Hand aendern */\n")
        f.write("enum { " + ", ".join("SZ_" + s.upper() for s in SZENEN) + ", SZ_ANZAHL };\n")
        f.write("enum { " + ", ".join("WER_" + w.upper().replace("Ä", "AE") for w in SPRECHER) + " };\n")
        f.write("typedef struct { int nr, wer, szene; const char *text; } Satz;\n")
        f.write("static const Satz saetze[] = {\n")
        for nr, wer, sz, t in SAETZE:
            t = t.replace("\\", "\\\\").replace('"', '\\"')
            f.write(f'    {{{nr}, {SPRECHER.index(wer)}, SZ_{sz.upper()}, "{t}"}},\n')
        f.write("};\n#define SAETZE_N (int)(sizeof saetze / sizeof saetze[0])\n")
    print("ok", len(SAETZE), "Saetze")
