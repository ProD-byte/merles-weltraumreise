/* Merles Weltraumreise – Raumstationen mit Raetseln (wird in spiel.c eingebunden).
   Kosmo stellt die Aufgaben. Alles geht mit der Maus oder mit Pfeiltasten + Enter.
   Falsche Antworten kosten nichts. */

static void malen_start(void);
static int r_blase_da(void);
/* Hinweis unten; weicht, solange Kosmo dort etwas Kurzes sagt */
static void text_mitte(int y, const char *s, int c, int sk);
static const char *r_meldung;
static void r_hinweis(int y, const char *s, int c, int sk) { if (!r_blase_da() && !r_meldung) text_mitte(y, s, c, sk); }
static int malen_tick(const Eingabe *e);
static void malen_zeichnen(void);
static void malen_auto(Eingabe *e);

static int r_art, r_nr, r_anzahl, r_timer, r_meldung_zeit, r_gut, r_fertig, r_wahl;
static const char *r_meldung;

/* ---------- Woerter (passend zu Teil 1 eingestuft) ---------- */
typedef struct { const char *wort; int bild; } Wort;
static const Wort WOERTER[3][8] = {
    {{"UFO", B_UFO}, {"MOND", B_MOND}, {"HASE", B_HASE}, {"HELM", B_HELM}, {"RING", B_RING}, {"ERDE", B_ERDE}, {"STERN", B_STERN}, {"SONNE", B_SONNE}},
    {{"STERN", B_STERN}, {"SONNE", B_SONNE}, {"WOLKE", B_WOLKE}, {"BALLON", B_BALLON}, {"RAKETE", B_RAKETE}, {"KOMET", B_KOMET}, {"VOGEL", B_VOGEL}, {"DRACHE", B_DRACHE}},
    {{"SATURN", B_SATURN}, {"PLANET", B_PLANET}, {"ASTRONAUT", B_ASTRONAUT}, {"SATELLIT", B_SATELLIT}, {"MONDHASE", B_MONDHASE}, {"FLUGZEUG", B_FLUGZEUG}, {"ASTEROID", B_ASTEROID}, {"RAKETE", B_RAKETE}},
};
static int w_benutzt;
static const Wort *wort_neu(void)
{
    int i;
    if (r_nr == 0) w_benutzt = 0;
    do i = zuf(8); while (w_benutzt & (1 << i));
    w_benutzt |= 1 << i;
    return &WOERTER[stufe][i];
}

/* ---------- Rechnen: Treibstoff tanken ---------- */
static int r_a, r_b, r_minus, r_loesung, r_opt[3], r_falsch_opt[3], r_eingabe, r_tank, r_flug;   /* r_flug: Kanister fliegt in den Tank */
static void rechnen_neu(void)
{
    int i, j;
    for (;;) {
        r_minus = stufe > 0 && zuf(2);
        if (stufe == 0) { r_a = 1 + zuf(9); r_b = 1 + zuf(10 - r_a); r_minus = 0; }
        else if (!r_minus) { r_a = 2 + zuf(17); r_b = 1 + zuf(20 - r_a); }
        else { r_a = 3 + zuf(18); r_b = 1 + zuf(r_a - 1); }
        r_loesung = r_minus ? r_a - r_b : r_a + r_b;
        if (stufe == 2) {   /* Zehneruebergang */
            if (!r_minus && !(r_a < 10 && r_loesung > 10)) continue;
            if (r_minus && !(r_a > 10 && r_loesung < 10)) continue;
        }
        if (r_loesung >= 0 && r_loesung <= 20) break;
    }
    r_opt[0] = r_loesung;
    for (i = 1; i < 3; i++) {
        int v;
        do { v = r_loesung + (zuf(2) ? 1 : -1) * (1 + zuf(3)); for (j = 0; j < i; j++) if (r_opt[j] == v) v = -1; } while (v < 0 || v > 20);
        r_opt[i] = v;
    }
    for (i = 2; i > 0; i--) { int t; j = zuf(i + 1); t = r_opt[i]; r_opt[i] = r_opt[j]; r_opt[j] = t; }
    memset(r_falsch_opt, 0, sizeof r_falsch_opt);
    r_wahl = 1; r_eingabe = -1; r_flug = 0;
}

/* ---------- Woerter schreiben: Funkspruch ---------- */
static const Wort *r_wort;
static int r_pos, r_fehler, r_salat_n;
static char r_salat[16];
static int r_salat_weg[16];
static void wort_neu_aufgabe(void)
{
    int i, n;
    r_wort = wort_neu();
    r_pos = 0; r_fehler = 0;
    n = (int)strlen(r_wort->wort);
    for (i = 0; i < n; i++) r_salat[i] = r_wort->wort[i];
    r_salat_n = n + (stufe == 0 ? 1 : 2);
    for (i = n; i < r_salat_n; i++) r_salat[i] = (char)('A' + zuf(26));
    for (i = r_salat_n - 1; i > 0; i--) { int j = zuf(i + 1); char t = r_salat[i]; r_salat[i] = r_salat[j]; r_salat[j] = t; }
    memset(r_salat_weg, 0, sizeof r_salat_weg);
    r_wahl = 0;
}
static int salat_x(int i) { int w = r_salat_n > 10 ? 26 : 28; return (W - r_salat_n * w) / 2 + i * w + w / 2; }
static int salat_y(int i) { return 150 + (int)(sinf(tick_nr * 0.05f + i) * 3); }

/* ---------- Lesen und Schatten: ein Wort/Ding, mehrere Karten ---------- */
static int r_karten[4], r_karten_n, r_richtig_karte, r_ding, r_falsch_k[4];
static void karten_neu(int lesen)
{
    int i, j;
    if (lesen) { r_wort = wort_neu(); r_ding = r_wort->bild; r_karten_n = 3; }
    else {
        static const int dinge[12] = {B_RAKETE, B_UFO, B_SATURN, B_HASE, B_BALLON, B_STERN, B_VOGEL, B_FLUGZEUG, B_SATELLIT, B_DRACHE, B_HELM, B_ASTRONAUT};
        do r_ding = dinge[zuf(12)]; while (w_benutzt & (1 << (r_ding & 31)));
        w_benutzt |= 1 << (r_ding & 31);
        r_karten_n = stufe == 0 ? 3 : 4;
    }
    r_karten[0] = r_ding;
    for (i = 1; i < r_karten_n; i++) {
        int b, ok;
        do {
            b = lesen ? WOERTER[stufe][zuf(8)].bild : zuf(B_ANZAHL - 1);
            ok = b != r_ding && b != B_MONDHASE && !(r_ding == B_MONDHASE && b == B_HASE) && !(r_ding == B_HASE && b == B_MONDHASE);
            for (j = 0; j < i; j++) if (r_karten[j] == b) ok = 0;
        } while (!ok);
        r_karten[i] = b;
    }
    for (i = r_karten_n - 1; i > 0; i--) { int t; j = zuf(i + 1); t = r_karten[i]; r_karten[i] = r_karten[j]; r_karten[j] = t; }
    for (i = 0; i < r_karten_n; i++) if (r_karten[i] == r_ding) r_richtig_karte = i;
    memset(r_falsch_k, 0, sizeof r_falsch_k);
    r_wahl = 0;
}
static int karte_x(int i) { int w = r_karten_n == 3 ? 64 : 56, g = 8; return (W - 40 - r_karten_n * w - (r_karten_n - 1) * g) / 2 + i * (w + g); }
static int karte_w(void) { return r_karten_n == 3 ? 64 : 56; }

/* ---------- Puzzle mit der Maus ---------- */
#define PZB 144
#define PZH 96
#define PZX 12
#define PZY 40
static unsigned char pz_bild[PZB * PZH];
static int pz_sp, pz_zl, pz_n, pz_tw, pz_th;
static float pz_x[12], pz_y[12];
static int pz_drin[12], pz_halt = -1, pz_dx, pz_dy, pz_cur, pz_slot, pz_taste_halt, pz_ordnung[12];
static void puzzle_bild_malen(void)
{
    int y;
    weltraum_hg(40);
    saturn_zeichnen(100 + 90, 40 + 30, 20, 1.0f, -1, 2);
    mond_klein(100 + 30, 40 + 74, 20);
    luno_zeichnen(100 + 30, 40 + 56, 1, 0, 0, 1);
    rakete_zeichnen(100 + 80, 40 + 70, 1, 1, 0);
    erde_zeichnen(100 + 128, 40 + 86, 14);
    for (y = 0; y < PZH; y++) memcpy(pz_bild + y * PZB, fb + (y + 40) * W + 100, PZB);
}
static void puzzle_neu(void)
{
    int i;
    pz_sp = stufe == 0 ? 2 : 3; pz_zl = stufe == 2 ? 3 : 2;
    pz_n = pz_sp * pz_zl; pz_tw = PZB / pz_sp; pz_th = PZH / pz_zl;
    puzzle_bild_malen();
    for (i = 0; i < pz_n; i++) pz_ordnung[i] = i;
    for (i = pz_n - 1; i > 0; i--) { int j = zuf(i + 1), t = pz_ordnung[i]; pz_ordnung[i] = pz_ordnung[j]; pz_ordnung[j] = t; }
    for (i = 0; i < pz_n; i++) {   /* lose Teile rechts verteilen */
        /* unter dem Titel (bis y 38) und ueber dem Hinweis (ab y 184) */
        int k = pz_ordnung[i];
        if (pz_n <= 4) { pz_x[k] = 168 + (i % 2) * (pz_tw + 6) + zuf(2); pz_y[k] = 44 + (i / 2) * (pz_th + 8) + zuf(4); }
        else if (pz_n <= 6) { pz_x[k] = 166 + (i % 3) * 50; pz_y[k] = 48 + (i / 3) * (pz_th + 14) + zuf(4); }
        else { pz_x[k] = 166 + (i % 3) * 50; pz_y[k] = 42 + (i / 3) * (pz_th + 12) + zuf(3); }
        pz_drin[k] = 0;
    }
    pz_halt = -1; pz_cur = pz_ordnung[0]; pz_slot = 0; pz_taste_halt = 0;
}
static int pz_lose_naechste(int von, int d)
{
    int i, k = 0;
    for (i = 0; i < pz_n; i++) if (pz_ordnung[i] == von) k = i;
    for (i = 1; i <= pz_n; i++) { int j = pz_ordnung[(k + d * i + pz_n * 4) % pz_n]; if (!pz_drin[j]) return j; }
    return -1;
}
static void puzzle_teil_malen(int t, int x0, int y0)
{
    int tx = (t % pz_sp) * pz_tw, ty = (t / pz_sp) * pz_th, j;
    for (j = 0; j < pz_th; j++) {
        int yy = y0 + j, x = x0, w = pz_tw, sx0 = 0;
        if ((unsigned)yy >= H) continue;
        if (x < 0) { sx0 = -x; w += x; x = 0; }
        if (x + w > W) w = W - x;
        if (w > 0) memcpy(fb + yy * W + x, pz_bild + (ty + j) * PZB + tx + sx0, (size_t)w);
    }
}
static int puzzle_fertig(void) { int i; for (i = 0; i < pz_n; i++) if (!pz_drin[i]) return 0; return 1; }

/* ---------- Sternbild ---------- */
static const signed char SB_RAKETE[10][2] = {{50, 4}, {64, 24}, {64, 58}, {80, 84}, {62, 78}, {50, 94}, {38, 78}, {20, 84}, {36, 58}, {36, 24}};
static const signed char SB_HASE[15][2] = {{40, 96}, {24, 82}, {24, 62}, {36, 48}, {28, 24}, {32, 4}, {44, 22}, {47, 44}, {55, 44}, {58, 22}, {70, 4}, {74, 24}, {66, 48}, {78, 62}, {78, 82}};
static signed char sb_p[20][2];
static int sb_n, sb_naechst, sb_cur, sb_hinweis, sb_fertig_t;
static const char *sb_name;
static void sternbild_neu(void)
{
    int i;
    if (stufe == 0) { sb_n = 10; for (i = 0; i < 10; i++) { sb_p[i][0] = SB_RAKETE[i][0]; sb_p[i][1] = SB_RAKETE[i][1]; } sb_name = "Eine Rakete!"; }
    else if (stufe == 1) { sb_n = 15; for (i = 0; i < 15; i++) { sb_p[i][0] = SB_HASE[i][0]; sb_p[i][1] = SB_HASE[i][1]; } sb_name = "Ein Hase - wie Luno!"; }
    else {                      /* Ballon: 16 Punkte Huelle + 4 Korb */
        for (i = 0; i < 16; i++) { float a = 1.9f + i * (5.7f / 15.0f); sb_p[i][0] = (signed char)(50 + cosf(a) * 34 * (i == 0 || i == 15 ? 0.45f : 1)); sb_p[i][1] = (signed char)(38 + sinf(a) * 34 + (i == 0 || i == 15 ? 10 : 0)); }
        sb_p[16][0] = 58; sb_p[16][1] = 96; sb_p[17][0] = 62; sb_p[17][1] = 84;
        sb_p[18][0] = 38; sb_p[18][1] = 84; sb_p[19][0] = 42; sb_p[19][1] = 96;
        { signed char t[2]; t[0] = sb_p[16][0]; t[1] = sb_p[16][1]; sb_p[16][0] = sb_p[17][0]; sb_p[16][1] = sb_p[17][1]; sb_p[17][0] = t[0]; sb_p[17][1] = t[1]; }
        sb_n = 20; sb_name = "Ein Ballon!";
    }
    sb_naechst = 0; sb_cur = zuf(sb_n); sb_hinweis = 0; sb_fertig_t = 0;
}
static int sb_x(int i) { return 70 + sb_p[i][0] * 18 / 10; }
static int sb_y(int i) { return 40 + sb_p[i][1] * 14 / 10; }
static void sternbild_waehle(int i)
{
    if (i == sb_naechst) {
        sb_naechst++; ton(T_STERN); glitzer(sb_x(i), sb_y(i), 5);
        if (sb_naechst >= sb_n) { sb_fertig_t = 1; ton(T_TRUHE); }
    } else { sb_hinweis = 50; ton(T_PUFF); }
}

/* ---------- Start / Meldungen ---------- */
static void station_start(int art)
{
    r_art = art; r_nr = 0; r_timer = 0; r_meldung = NULL; r_meldung_zeit = 0; r_gut = 0; r_fertig = 0; r_tank = 0;
    zz += 991 + (unsigned long)tick_nr;
    teilchen_weg();
    musik_wahl(7);
    musik_lautstaerke(60);
    wechsel(art == R_MALEN ? Z_MALEN : Z_STATION);
    if (art == R_MALEN) { malen_start(); kosmo_sagt(SZ_MALEN); return; }
    r_anzahl = art == R_RECHNEN || art == R_LESEN || art == R_SCHATTEN ? 5 : art == R_WORT ? (stufe == 0 ? 3 : 4) : 1;
    switch (art) {
    case R_RECHNEN: rechnen_neu(); kosmo_sagt(SZ_RECHNEN); break;
    case R_WORT: wort_neu_aufgabe(); kosmo_sagt(SZ_WORT); break;
    case R_PUZZLE: puzzle_neu(); kosmo_sagt(SZ_PUZZLE); break;
    case R_STERNBILD: sternbild_neu(); kosmo_sagt(SZ_STERNBILD); break;
    case R_LESEN: karten_neu(1); kosmo_sagt(SZ_LESEN); break;
    default: w_benutzt = 0; karten_neu(0); kosmo_sagt(SZ_SCHATTEN); break;
    }
}
static void r_richtig(int bonus)
{
    kosmo_sagt(SZ_RICHTIG);
    sterne += bonus; ton(T_TRUHE); glitzer(W / 2, 90, 24);
    r_meldung = r_nr + 1 < r_anzahl ? "Richtig! Super!" : "Alles geschafft!"; r_meldung_zeit = 80; r_gut = 1;
}
static void r_falsch(const char *text)
{
    kosmo_sagt(SZ_FALSCH);
    ton(T_PUFF); r_meldung = text ? text : "Fast! Probier nochmal!"; r_meldung_zeit = 60; r_gut = 0;
}
static void naechste_aufgabe(void)
{
    if (r_art == R_RECHNEN) rechnen_neu();
    else if (r_art == R_WORT) wort_neu_aufgabe();
    else if (r_art == R_LESEN) karten_neu(1);
    else if (r_art == R_SCHATTEN) karten_neu(0);
}

/* ---------- Takt ---------- */
static int station_tick(const Eingabe *e)
{
    int ok = gedrueckt(e->ok, alt.ok), i;
    if (r_art == R_MALEN) { kosmo_tick(); return malen_tick(e); }
    kosmo_tick();
    if (kosmo_satz >= 0 && r_timer < 2) {           /* Kosmo erklaert erst */
        if ((ok || klick) && kosmo_timer > 15) { stimme_stop(); kosmo_satz = -1; sprecher_mund = 0; r_timer = 2; }
        return 0;
    }
    r_timer++;
    if (r_meldung_zeit > 0) {
        r_meldung_zeit--;
        if (r_meldung_zeit == 0) {
            r_meldung = NULL;
            if (r_gut) {
                r_gut = 0;
                r_nr++;
                if (r_nr >= r_anzahl) { musik_lautstaerke(100); return 1; }
                naechste_aufgabe();
            }
        }
        if (r_gut) return 0;
    }
    if (r_timer < 10) return 0;

    switch (r_art) {
    case R_RECHNEN:
        if (r_flug > 0) { if (++r_flug > 40) { r_flug = 0; r_tank++; r_richtig(3); } return 0; }
        if (gedrueckt(e->links, alt.links) && r_wahl > 0) { r_wahl--; ton(T_KLICK); r_eingabe = -1; }
        if (gedrueckt(e->rechts, alt.rechts) && r_wahl < 2) { r_wahl++; ton(T_KLICK); r_eingabe = -1; }
        for (i = 0; i < 3; i++) if (klick && maus_in(96 + i * 62, 140, 48, 40)) { r_wahl = i; ok = 1; r_eingabe = -1; }
        if (e->zeichen >= '0' && e->zeichen <= '9') {
            int v = (r_eingabe < 0 ? 0 : r_eingabe) * 10 + (e->zeichen - '0');
            r_eingabe = v > 20 ? e->zeichen - '0' : v; ton(T_KLICK);
        }
        if (e->zeichen == 8) r_eingabe = r_eingabe >= 10 ? r_eingabe / 10 : -1;
        if (ok || (r_eingabe >= 0 && r_eingabe == r_loesung && (r_eingabe >= 10 || r_loesung < 2))) {
            int antwort = r_eingabe >= 0 ? r_eingabe : r_opt[r_wahl];
            if (antwort == r_loesung) { for (i = 0; i < 3; i++) if (r_opt[i] == antwort) r_wahl = i; r_flug = 1; ton(T_DUESE); }
            else { for (i = 0; i < 3; i++) if (r_opt[i] == antwort) r_falsch_opt[i] = 1; r_falsch(NULL); }
            r_eingabe = -1;
        }
        break;
    case R_WORT: {
        int c = 0, n = (int)strlen(r_wort->wort);
        if (gedrueckt(e->links, alt.links)) { do r_wahl = (r_wahl + r_salat_n - 1) % r_salat_n; while (r_salat_weg[r_wahl]); ton(T_KLICK); }
        if (gedrueckt(e->rechts, alt.rechts)) { do r_wahl = (r_wahl + 1) % r_salat_n; while (r_salat_weg[r_wahl]); ton(T_KLICK); }
        if (ok) c = r_salat[r_wahl];
        for (i = 0; i < r_salat_n; i++) if (klick && !r_salat_weg[i] && maus_in(salat_x(i) - 12, salat_y(i) - 12, 24, 24)) { r_wahl = i; c = r_salat[i]; }
        if (e->zeichen >= 'A' && e->zeichen <= 'Z') c = e->zeichen;
        if (c) {
            if (c == r_wort->wort[r_pos]) {
                for (i = 0; i < r_salat_n; i++) if (!r_salat_weg[i] && r_salat[i] == c) { r_salat_weg[i] = 1; break; }
                r_pos++; r_fehler = 0; ton(T_FUNK);
                if (r_salat_weg[r_wahl]) for (i = 0; i < r_salat_n && r_salat_weg[r_wahl]; i++) r_wahl = (r_wahl + 1) % r_salat_n;
                if (r_pos >= n) r_richtig(4);
            } else { r_fehler++; r_falsch("Hmm, ein anderer Buchstabe!"); }
        }
        break;
    }
    case R_LESEN: case R_SCHATTEN: {
        int kw = karte_w();
        if (gedrueckt(e->links, alt.links) && r_wahl > 0) { r_wahl--; ton(T_KLICK); }
        if (gedrueckt(e->rechts, alt.rechts) && r_wahl < r_karten_n - 1) { r_wahl++; ton(T_KLICK); }
        for (i = 0; i < r_karten_n; i++) if (klick && maus_in(karte_x(i), r_art == R_LESEN ? 96 : 112, kw, 58)) { r_wahl = i; ok = 1; }
        if (ok) {
            if (r_wahl == r_richtig_karte) r_richtig(3);
            else { r_falsch_k[r_wahl] = 1; r_falsch(r_art == R_LESEN ? "Lies nochmal genau!" : "Schau genau hin!"); }
        }
        break;
    }
    case R_STERNBILD:
        if (sb_hinweis > 0) sb_hinweis--;
        if (sb_fertig_t) { if (++sb_fertig_t == 120) r_richtig(10); return 0; }
        if (klick) {
            int best = -1, bd = 12 * 12;
            for (i = 0; i < sb_n; i++) { int dx = maus_x - sb_x(i), dy = maus_y - sb_y(i); if (dx * dx + dy * dy < bd) { bd = dx * dx + dy * dy; best = i; } }
            if (best >= 0) { sb_cur = best; sternbild_waehle(best); }
        }
        {   /* Pfeile: zum naechsten Stern in dieser Richtung */
            int dxr = gedrueckt(e->rechts, alt.rechts) - gedrueckt(e->links, alt.links), dyr = gedrueckt(e->runter, alt.runter) - gedrueckt(e->hoch, alt.hoch);
            if (dxr || dyr) {
                int best = -1, bd = 1 << 30;
                for (i = 0; i < sb_n; i++) {
                    int dx = sb_x(i) - sb_x(sb_cur), dy = sb_y(i) - sb_y(sb_cur), d;
                    if (i == sb_cur) continue;
                    if (dxr && dx * dxr <= 0) continue;
                    if (dyr && dy * dyr <= 0) continue;
                    d = dx * dx + dy * dy + (dxr ? dy * dy * 2 : dx * dx * 2);
                    if (d < bd) { bd = d; best = i; }
                }
                if (best >= 0) { sb_cur = best; ton(T_KLICK); }
            }
            if (ok) sternbild_waehle(sb_cur);
        }
        break;
    default: {      /* Puzzle */
        int n = pz_n;
        if (puzzle_fertig()) { if (!r_gut && r_meldung_zeit == 0) { r_richtig(10); r_meldung_zeit = 150; } return 0; }
        /* Maus: ziehen und loslassen */
        if (klick && pz_halt < 0) {
            int k;
            for (k = n - 1; k >= 0; k--) {
                int t = pz_ordnung[k];
                if (!pz_drin[t] && maus_in((int)pz_x[t], (int)pz_y[t], pz_tw, pz_th)) { pz_halt = t; pz_dx = maus_x - (int)pz_x[t]; pz_dy = maus_y - (int)pz_y[t]; ton(T_KLICK);
                    for (i = k; i < n - 1; i++) pz_ordnung[i] = pz_ordnung[i + 1];
                    pz_ordnung[n - 1] = t; break; }
            }
        }
        if (pz_halt >= 0 && !pz_taste_halt) {
            pz_x[pz_halt] = (float)(maus_x - pz_dx); pz_y[pz_halt] = (float)(maus_y - pz_dy);
            if (!maus_unten) {
                int t = pz_halt, zx = PZX + (t % pz_sp) * pz_tw, zy = PZY + (t / pz_sp) * pz_th;
                if (abs((int)pz_x[t] - zx) < pz_tw / 2 && abs((int)pz_y[t] - zy) < pz_th / 2) { pz_x[t] = (float)zx; pz_y[t] = (float)zy; pz_drin[t] = 1; ton(T_OK); glitzer(zx + pz_tw / 2, zy + pz_th / 2, 10); sterne++; }
                pz_halt = -1;
                if (pz_drin[pz_cur]) { int nx = pz_lose_naechste(pz_cur, 1); if (nx >= 0) pz_cur = nx; }
            }
        }
        /* Tasten: Teil waehlen, Enter, Platz waehlen, Enter */
        if (!pz_taste_halt) {
            if (pz_drin[pz_cur]) { int nx = pz_lose_naechste(pz_cur, 1); if (nx >= 0) pz_cur = nx; }
            if (gedrueckt(e->rechts, alt.rechts) || gedrueckt(e->runter, alt.runter)) { int nx = pz_lose_naechste(pz_cur, 1); if (nx >= 0) pz_cur = nx; ton(T_KLICK); }
            if (gedrueckt(e->links, alt.links) || gedrueckt(e->hoch, alt.hoch)) { int nx = pz_lose_naechste(pz_cur, -1); if (nx >= 0) pz_cur = nx; ton(T_KLICK); }
            if (ok && !pz_drin[pz_cur]) { pz_taste_halt = 1; ton(T_KLICK); }
        } else {
            if (gedrueckt(e->links, alt.links) && pz_slot % pz_sp > 0) { pz_slot--; ton(T_KLICK); }
            if (gedrueckt(e->rechts, alt.rechts) && pz_slot % pz_sp < pz_sp - 1) { pz_slot++; ton(T_KLICK); }
            if (gedrueckt(e->hoch, alt.hoch) && pz_slot >= pz_sp) { pz_slot -= pz_sp; ton(T_KLICK); }
            if (gedrueckt(e->runter, alt.runter) && pz_slot + pz_sp < n) { pz_slot += pz_sp; ton(T_KLICK); }
            if (gedrueckt(e->zurueck, alt.zurueck)) pz_taste_halt = 0;
            if (ok) {
                pz_taste_halt = 0;
                if (pz_slot == pz_cur) { int t = pz_cur; pz_x[t] = (float)(PZX + (t % pz_sp) * pz_tw); pz_y[t] = (float)(PZY + (t / pz_sp) * pz_th); pz_drin[t] = 1; ton(T_OK); glitzer((int)pz_x[t] + pz_tw / 2, (int)pz_y[t] + pz_th / 2, 10); sterne++; }
                else r_falsch("Das Teil passt woanders hin!");
            }
        }
        break;
    }
    }
    return 0;
}

/* ---------- Zeichnen ---------- */
static void r_karte(int x, int y, int w, int h, int c)
{
    rechteck(x + 2, y + 2, w, h, F_LINIE);
    rechteck(x, y, w, h, c);
    rechteck(x, y, w, 1, F_WEISS); rechteck(x, y, 1, h, F_WEISS);
    rechteck(x, y + h - 1, w, 1, F_LINIE); rechteck(x + w - 1, y, 1, h, F_LINIE);
}
static void auswahl_rahmen(int x, int y, int w, int h)
{
    int c = (tick_nr / 8) & 1 ? F_GELB : F_ORANGE;
    rahmen(x - 2, y - 2, w + 4, h + 4, c); rahmen(x - 3, y - 3, w + 6, h + 6, c);
}
static void kanister(int x, int y, int zahl, int farbe_)
{
    char s[16];
    rechteck(x + 2, y + 2, 44, 36, F_LINIE);
    rechteck(x, y, 44, 36, F_LINIE);
    rechteck(x + 1, y + 1, 42, 34, farbe_);
    rechteck(x + 28, y - 5, 10, 6, F_LINIE); rechteck(x + 29, y - 4, 8, 4, F_GRAU);
    rechteck(x + 4, y + 3, 4, 30, F_WEISS);
    sprintf(s, "%d", zahl);
    text(x + 24 - textbreite(s, 2) / 2, y + 3, s, F_WEISS, 2);
}
static void tank_zeichnen(void)
{
    int i;
    rakete_zeichnen(36, 100, 0, 0, 1);
    rechteck(8, 136, 14, 46, F_LINIE);
    for (i = 0; i < 5; i++) rechteck(9, 177 - i * 9, 12, 8, i < r_tank ? (i < 2 ? F_ORANGE : F_HELLGRUEN) : F_GRAU2);
}

static int r_blase_da(void) { return kosmo_satz >= 0 && r_timer >= 2 && r_meldung == NULL && textbreite(saetze[kosmo_satz].text, 1) + 10 < 240; }
static void station_zeichnen(void)
{
    static const char *const titel[R_ANZAHL] = {"Treibstoff tanken", "Funkspruch", "Weltraum-Puzzle", "Sternbild", "Lesen", "Schatten-Rätsel", "Ausmalbild"};
    char s[48];
    int i;
    if (r_art == R_MALEN) { malen_zeichnen(); return; }
    station_hg();
    kosmo_zeichnen(290, 176, 1, kosmo_satz >= 0 ? sprecher_mund : 0, kosmo_satz >= 0, r_gut);
    {   const char *tt = r_art == R_STERNBILD && sb_fertig_t ? sb_name : titel[r_art];
        if (textbreite(tt, 2) <= W - 16) text_mitte(3, tt, F_GELB, 2); else text_mitte(7, tt, F_GELB, 1); }
    if (kosmo_satz >= 0 && r_timer < 2) {
        sprechblase(saetze[kosmo_satz].text, WER_KOSMO, 290, 138, 0);       /* oben, Zipfel nach unten zu Kosmo */
        if (kosmo_timer > 15) text(W - 104, 186, "Enter \x1a", F_WEISS, 1);
        return;
    }
    if (r_anzahl > 1) {
        int nr = r_nr + 1 > r_anzahl ? r_anzahl : r_nr + 1;
        if (r_art == R_LESEN || r_art == R_SCHATTEN) {   /* Fortschritt als kleine Punkte unter dem Titel */
            int k, x0 = 160 - (r_anzahl - 1) * 6;
            for (k = 0; k < r_anzahl; k++) {
                int x = x0 + k * 12, fertig = k < r_nr || (k == r_nr && r_gut);
                fkreis(x, 34, 3, F_LINIE);
                fkreis(x, 34, 2, fertig ? F_GELB : k == r_nr ? ((tick_nr / 15) & 1 ? F_WEISS : F_SCHNEE2) : F_GRAU2);
                if (fertig) px(x - 1, 33, F_WEISS);
            }
        }
        else { sprintf(s, "Aufgabe %d von %d", nr, r_anzahl); text_mitte(38, s, F_SCHNEE2, 1); }
    }

    switch (r_art) {
    case R_RECHNEN:
        tank_zeichnen();
        r_karte(76, 56, 176, 74, F_DUNKEL);
        if (stufe < 2 && r_a + (r_minus ? 0 : r_b) <= 10) {
            int n = r_a + (r_minus ? 0 : r_b), x = 164 - n * 8;
            for (i = 0; i < n; i++) {
                int xx = x + i * 16 + (i >= r_a ? 6 : 0);
                if (r_minus && i >= r_a - r_b) bild_farbe(&D_STERN, xx, 62, F_GRAU);
                else bild(&D_STERN, xx, 62);
            }
        }
        sprintf(s, "%d %c %d = %s", r_a, r_minus ? '-' : '+', r_b, r_eingabe >= 0 || r_gut ? "" : "?");
        if (r_gut) { char t[16]; sprintf(t, "%d", r_minus ? r_a - r_b : r_a + r_b); strcat(s, t); }   /* geloest: Ergebnis zeigen */
        else if (r_eingabe >= 0) { char t[16]; sprintf(t, "%d", r_eingabe); strcat(s, t); }
        if (textbreite(s, 3) <= 170) text_bei(164, 84, s, F_WEISS, 3); else text_bei(164, 90, s, F_WEISS, 2);
        for (i = 0; i < 3; i++) {
            int x = 96 + i * 62, y = 140;
            if (r_flug && i == r_wahl) { float f = r_flug / 40.0f; x = (int)(x + (10 - x) * f); y = (int)(y + (130 - y) * f); }
            kanister(x, y, r_opt[i], r_falsch_opt[i] ? F_GRAU2 : F_ROT);
            if (i == r_wahl && !r_flug && !r_gut) auswahl_rahmen(x, y, 44, 36);
        }
        r_hinweis(186, "Kanister klicken oder Zahl tippen", F_SCHNEE2, 1);
        break;
    case R_WORT: {
        int n = (int)strlen(r_wort->wort), x0 = (W - 40 - n * 20) / 2;
        /* Bildschirm mit dem Bild */
        rechteck(104, 52, 76, 56, F_LINIE); rechteck(106, 54, 72, 52, P_HIMMEL + 4);
        bildchen(r_wort->bild, 142, 80);
        for (i = 0; i < n; i++) {
            int x = x0 + i * 20;
            rechteck(x + 2, 136, 16, 2, F_WEISS);
            if (i < r_pos) { char t[2]; t[0] = r_wort->wort[i]; t[1] = 0; text(x + 2, 114, t, F_GELB, 2); }
            else if (i == r_pos && r_fehler >= 2 && (tick_nr / 15) & 1) { char t[2]; t[0] = r_wort->wort[i]; t[1] = 0; text(x + 2, 114, t, F_SCHNEE3, 2); }
            else if (i == r_pos && (tick_nr / 20) & 1) rechteck(x + 2, 132, 16, 3, F_ORANGE);
        }
        for (i = 0; i < r_salat_n; i++) {   /* Buchstaben-Sterne */
            char t[2];
            int x = salat_x(i), y = salat_y(i);
            if (r_salat_weg[i]) continue;
            t[0] = r_salat[i]; t[1] = 0;
            fkreis(x, y, 11, F_LINIE); fkreis(x, y, 10, i == r_wahl ? F_ORANGE : F_BLAU); fkreis(x - 3, y - 3, 3, i == r_wahl ? F_GELB : F_HELM2);
            text(x - 4, y - 8, t, F_WEISS, 1);
            if (i == r_wahl) kreislinie(x, y, 13, (tick_nr / 8) & 1 ? F_GELB : F_ORANGE);
        }
        r_hinweis(186, "Buchstaben klicken oder tippen", F_SCHNEE2, 1);
        break;
    }
    case R_LESEN: case R_SCHATTEN: {
        int kw = karte_w(), ky = r_art == R_LESEN ? 96 : 112;
        if (r_art == R_LESEN) {
            r_karte(70, 44, 180, 42, F_DUNKEL);
            text_bei(160, 50, r_wort->wort, F_WEISS, 3);
        } else {
            r_karte(126, 40, 68, 62, F_KARTE2);
            bildchen_gross(r_ding, 160, 71);
            text_bei(104, 64, "\x1a", F_GELB, 2);
        }
        for (i = 0; i < r_karten_n; i++) {
            int x = karte_x(i);
            r_karte(x, ky, kw, 58, r_art == R_LESEN ? (r_falsch_k[i] ? F_GRAU2 : F_KARTE2) : F_KARTE);
            if (r_art == R_LESEN) bildchen_gross(r_karten[i], x + kw / 2, ky + 29);
            else {          /* Schatten: Bild malen und alles ausser dem Grund schwarz machen */
                int xx, yy;
                bildchen_gross(r_karten[i], x + kw / 2, ky + 29);
                for (yy = ky + 1; yy < ky + 57; yy++) for (xx = x + 1; xx < x + kw - 1; xx++) if (fb[yy * W + xx] != F_KARTE) fb[yy * W + xx] = F_LINIE;
                rechteck(x, ky, kw, 1, F_WEISS); rechteck(x, ky, 1, 58, F_WEISS);
                if (r_falsch_k[i]) { linie(x + 4, ky + 4, x + kw - 5, ky + 53, F_ROT); linie(x + kw - 5, ky + 4, x + 4, ky + 53, F_ROT); }
            }
            if (i == r_wahl && !r_gut) auswahl_rahmen(x, ky, kw, 58);
            if (r_gut && i == r_richtig_karte) rahmen(x - 2, ky - 2, kw + 4, 62, F_HELLGRUEN);
        }
        r_hinweis(186, r_art == R_LESEN ? "Welches Bild passt zum Wort?" : "Welcher Schatten passt?", F_SCHNEE2, 1);
        break;
    }
    case R_STERNBILD: {
        rechteck(56, 34, 200, 150, F_LINIE);
        for (i = 0; i < 148; i++) memset(fb + (35 + i) * W + 57, P_HIMMEL + 1 + i / 40, 198);
        for (i = 1; i < sb_naechst; i++) dlinie(sb_x(i - 1), sb_y(i - 1), sb_x(i), sb_y(i), F_GELB);
        if (sb_fertig_t) dlinie(sb_x(sb_n - 1), sb_y(sb_n - 1), sb_x(0), sb_y(0), F_GELB);
        int mx = 0, my = 0;
        for (i = 0; i < sb_n; i++) { mx += sb_x(i); my += sb_y(i); }
        mx /= sb_n; my /= sb_n;
        for (i = 0; i < sb_n; i++) {
            char t[4];
            int x = sb_x(i), y = sb_y(i), da = i < sb_naechst, an = i == sb_cur;
            fkreis(x, y, 3, F_LINIE);
            fkreis(x, y, 2, da ? F_GELB : F_WEISS);
            if (an && !sb_fertig_t) kreislinie(x, y, 6, (tick_nr / 8) & 1 ? F_ORANGE : F_GELB);
            if (sb_hinweis && i == sb_naechst && (sb_hinweis / 6) & 1) kreislinie(x, y, 8, F_HELLGRUEN);
            sprintf(t, "%d", i + 1);
            {   /* Zahl nach aussen schieben (weg von der Mitte), damit sie keine Linie kreuzt */
                float dx = (float)(x - mx), dy = (float)(y - my), l = sqrtf(dx * dx + dy * dy) + 0.01f;
                int tw = textbreite(t, 1), lx = x + (int)(dx / l * 11) - tw / 2, ly = y + (int)(dy / l * 11) - 8;
                if (lx < 58) lx = 58;
                if (lx + tw > 254) lx = 254 - tw;
                if (ly < 30) ly = 30;
                if (ly > 168) ly = 168;
                text(lx, ly, t, da ? F_GELB : F_HELM, 1);
            }
        }
        if (sb_fertig_t) { if (sb_fertig_t % 20 == 1) glitzer(sb_x(zuf(sb_n)), sb_y(zuf(sb_n)), 6); }
        else { sprintf(s, "Klick auf die %d!", sb_naechst + 1); r_hinweis(186, s, F_GELB, 1); }
        break;
    }
    default: {   /* Puzzle */
        int n = pz_n, k;
        rechteck(PZX - 3, PZY - 3, PZB + 6, PZH + 6, F_LINIE);
        rahmen(PZX - 2, PZY - 2, PZB + 4, PZH + 4, F_GRAU);
        rechteck(PZX, PZY, PZB, PZH, P_HIMMEL + 2);
        for (i = 1; i < pz_sp; i++) vlinie(PZX + i * pz_tw, PZY, PZY + PZH - 1, F_ANZUG2);
        for (i = 1; i < pz_zl; i++) rechteck(PZX, PZY + i * pz_th, PZB, 1, F_ANZUG2);
        for (i = 0; i < n; i++) if (pz_drin[i]) puzzle_teil_malen(i, (int)pz_x[i], (int)pz_y[i]);
        if (pz_taste_halt) { int sx_ = PZX + (pz_slot % pz_sp) * pz_tw, sy_ = PZY + (pz_slot / pz_sp) * pz_th; auswahl_rahmen(sx_, sy_, pz_tw, pz_th); }
        for (k = 0; k < n; k++) {
            int t = pz_ordnung[k];
            if (pz_drin[t]) continue;
            rechteck((int)pz_x[t] + 2, (int)pz_y[t] + 2, pz_tw, pz_th, F_LINIE);
            puzzle_teil_malen(t, (int)pz_x[t], (int)pz_y[t]);
            rahmen((int)pz_x[t], (int)pz_y[t], pz_tw, pz_th, F_WEISS);
            if (t == pz_cur && pz_halt < 0) auswahl_rahmen((int)pz_x[t], (int)pz_y[t], pz_tw, pz_th);
        }
        if (puzzle_fertig() && (tick_nr / 10) % 4 == 0) glitzer(PZX + zuf(PZB), PZY + zuf(PZH), 3);
        r_hinweis(186, pz_taste_halt ? "Pfeile: Platz  Enter: hinlegen" : "Teile ins Bild ziehen", F_SCHNEE2, 1);
        break;
    }
    }
    teilchen_zeichnen();
    {   /* Lob oder kurzer Spruch: unten in der Hinweiszeile, Zipfel zeigt zu Kosmo - nie ueber der Aufgabe */
        const char *t = r_meldung ? r_meldung : r_blase_da() ? saetze[kosmo_satz].text : NULL;
        if (t) {
            int w = textbreite(t, 1) + 10, bx = W - 44 - w, c = r_meldung ? (r_gut ? F_GRUEN : F_ORANGE) : F_WEISS, i;
            if (bx < 4) bx = 4;
            r_karte(bx, 178, w, 18, c); text_roh(bx + 5, 179, t, r_meldung ? F_WEISS : F_LINIE, 1);
            for (i = 0; i < 5; i++) { vlinie(bx + w + i, 183 + i / 2, 191 - i / 2, c); px(bx + w + i, 182 + i / 2, F_LINIE); px(bx + w + i, 192 - i / 2, F_LINIE); }
        }
    }
}

/* ---------- Autopilot (Tests) ---------- */
static void station_auto(Eingabe *e)
{
    int i;
    if (r_art == R_MALEN) { malen_auto(e); return; }
    if (kosmo_satz >= 0 && r_timer < 2) { if (kosmo_timer > 60 && kosmo_timer % 20 == 0) e->ok = 1; return; }
    if (r_timer < 30 || r_meldung_zeit > 0 || tick_nr % 14) return;
    switch (r_art) {
    case R_RECHNEN:
        if (r_flug) return;
        for (i = 0; i < 3; i++) if (r_opt[i] == r_loesung) break;
        if (r_nr == 0 && r_timer < 60) { e->ok = 1; return; }   /* einmal absichtlich daneben */
        if (r_wahl < i) e->rechts = 1; else if (r_wahl > i) e->links = 1; else e->ok = 1;
        break;
    case R_WORT: e->zeichen = r_wort->wort[r_pos]; break;
    case R_LESEN: case R_SCHATTEN:
        if (r_wahl < r_richtig_karte) e->rechts = 1; else if (r_wahl > r_richtig_karte) e->links = 1; else e->ok = 1;
        break;
    case R_STERNBILD:
        if (sb_fertig_t) return;
        if (sb_cur != sb_naechst) {     /* Maus-Klick simulieren */
            e->maus = 1; e->mx = sb_x(sb_naechst); e->my = sb_y(sb_naechst); e->mknopf = 1;
        }
        else e->ok = 1;
        break;
    default:        /* Puzzle mit Tasten */
        if (!pz_taste_halt) { e->ok = 1; return; }
        if (pz_slot % pz_sp < pz_cur % pz_sp) e->rechts = 1;
        else if (pz_slot % pz_sp > pz_cur % pz_sp) e->links = 1;
        else if (pz_slot / pz_sp < pz_cur / pz_sp) e->runter = 1;
        else if (pz_slot / pz_sp > pz_cur / pz_sp) e->hoch = 1;
        else e->ok = 1;
        break;
    }
}
