/* Merles Weltraumreise – Outro wie im Kino: das Lied "Merle fliegt zu den Sternen" (MUSIK11.RAW)
   mit Bildern aus der Reise, Grossaufnahmen von Merle (sie singt mit), Kinobalken, Untertiteln
   und Abspann. Wird in spiel.c eingebunden. Alles richtet sich nach der Musik-Zeit. */

#include "gen_outro.h"

#define OUTRO_MUSIK 11
#define OUTRO_LAENGE 269500L          /* ms */
#define BALKEN 22                     /* Kinobalken oben */
#define BALKEN_U 166                  /* unterer Balken ab hier */

enum {
    T_TITEL, T_RAMPE, T_AUFSTIEG, T_WOLKEN, T_FENSTER, T_ERDE_POV, T_KOSMO_FENSTER, T_NACHTFLUG,
    T_NAH_STERNE, T_MURMEL, T_SATURN_TRAURIG, T_FREUNDE, T_KOMET, T_STEUER, T_MOEHRE, T_RAETSELN,
    T_KOSMO_LACHT, T_MONDNAH, T_MONDLAUF, T_MURMEL_HAND, T_RINGE, T_HOEHLE, T_GAEHNEN, T_DORF_NACHT,
    T_MOND_NETT, T_NAH_JUBEL, T_PARTY, T_GRUPPE, T_GUTE_NACHT, T_WEGFLUG, T_ABSPANN, T_ENDE
};
static const long O_SZ[][2] = {
    {0, T_TITEL}, {12000, T_RAMPE}, {21900, T_AUFSTIEG}, {27400, T_WOLKEN},
    {32780, T_FENSTER}, {38840, T_ERDE_POV}, {44600, T_KOSMO_FENSTER}, {50000, T_NACHTFLUG},
    {56300, T_NAH_STERNE}, {65900, T_MURMEL}, {77060, T_SATURN_TRAURIG}, {88000, T_FREUNDE},
    {99620, T_KOMET}, {109340, T_STEUER}, {114920, T_MOEHRE}, {120400, T_RAETSELN},
    {126000, T_KOSMO_LACHT}, {131660, T_MONDNAH}, {137800, T_MONDLAUF}, {147200, T_MURMEL_HAND},
    {157700, T_RINGE}, {169620, T_HOEHLE}, {181500, T_GAEHNEN}, {188160, T_DORF_NACHT},
    {191180, T_MOND_NETT}, {196800, T_NAH_JUBEL}, {206160, T_PARTY}, {228200, T_GRUPPE},
    {240000, T_GUTE_NACHT}, {244820, T_WEGFLUG}, {253000, T_ABSPANN}, {OUTRO_LAENGE, T_ENDE}
};
#define O_SZN (int)(sizeof O_SZ / sizeof O_SZ[0] - 1)
static long o_ms, o_start_tick;
static int o_szene;

static void ende_zeigen(void);
static void outro_start(void)
{
    teilchen_weg();
    musik_lautstaerke(160);
    musik_wahl(OUTRO_MUSIK);
    stimme_stop();
    wechsel(Z_OUTRO);
    o_ms = 0; o_szene = 0; o_start_tick = (long)tick_nr;
}
static long outro_zeit(void)
{
    long m = musik_zeit_ms(OUTRO_MUSIK);
    if (m < 0) m = ((long)tick_nr - o_start_tick) * 1000L / TICKS;
    return m;
}
static int o_typ(void) { return (int)O_SZ[o_szene][1]; }
/* 1 = fertig */
static int outro_tick(const Eingabe *e, int abbruch)
{
    long m = outro_zeit();
    int typ;
    if (m + 3000 < o_ms && o_ms > OUTRO_LAENGE - 4000) m = OUTRO_LAENGE;   /* Musik hat von vorn angefangen */
    o_ms = m;
    while (o_szene < O_SZN - 1 && o_ms >= O_SZ[o_szene + 1][0]) o_szene++;
    typ = o_typ();
    {   /* Abblenden an den Schnitten */
        long d = 100000;
        int i;
        for (i = 1; i < O_SZN; i++) { long x = labs(o_ms - O_SZ[i][0]); if (x < d) d = x; }
        (void)d;
        pal_hell = o_ms < 1500 ? (int)(o_ms * 64 / 1500) : 64;
        if (o_ms > OUTRO_LAENGE - 1500) pal_hell = (int)((OUTRO_LAENGE - o_ms) * 64 / 1500);
    }
    if (typ == T_PARTY && ztimer % 35 == 0) feuerwerk_rakete(40 + zuf(240), 30 + zuf(60));
    if ((typ == T_GRUPPE || typ == T_NAH_JUBEL) && ztimer % 45 == 0) feuerwerk_rakete(40 + zuf(240), 30 + zuf(50));
    if (typ == T_RINGE && ztimer % 20 == 0) glitzer(80 + zuf(160), 50 + zuf(100), 3);
    if (typ == T_MURMEL && o_ms > 74500 && ztimer % 15 == 0) glitzer(160 + zuf(30) - 15, 90 + zuf(30) - 15, 2);
    (void)e;
    if (abbruch || o_ms >= OUTRO_LAENGE) { pal_hell = 64; return 1; }
    return 0;
}

/* ---------- Hilfen ---------- */
static float o_t(void) { return (o_ms - O_SZ[o_szene][0]) / 1000.0f; }
static float o_anteil(void) { return (float)(o_ms - O_SZ[o_szene][0]) / (float)(O_SZ[o_szene + 1][0] - O_SZ[o_szene][0]); }

/* Mund zum Gesang: 0 = zu (laecheln), 1..3 = offen, 4 = "o" */
static int o_mund(void)
{
    int i;
    for (i = 0; i < OUTRO_WOERTER; i++)
        if (o_ms >= OUTRO_WORT[i][0] && o_ms < OUTRO_WORT[i][1]) {
            float p = (float)(o_ms - OUTRO_WORT[i][0]) / (float)(OUTRO_WORT[i][1] - OUTRO_WORT[i][0]);
            int m = 1 + (int)(sinf(p * 3.1416f) * 2.6f);
            if (m > 3) m = 3;
            if (i % 5 == 2 && m >= 2) m = 4;
            return m;
        }
    return 0;
}
static int o_blinzeln(void) { return (o_ms % 3100) < 130; }
/* Takt des Liedes (ca. 85 Schlaege pro Minute): 1.0 genau auf dem Schlag, faellt dann ab */
#define O_SCHLAG 702.8f
#define O_PHASE 172.0f
static float o_takt(void)
{
    float p = fmodf((float)o_ms - O_PHASE, O_SCHLAG) / O_SCHLAG;
    if (p < 0) p += 1.0f;
    return (1.0f - p) * (1.0f - p);
}
static int o_hopp(int h) { return (int)(o_takt() * h); }
static int merle_zwinkern;          /* 1 = rechtes Auge zu */
/* Sternschnuppe, alle paar Sekunden an anderer Stelle */
static void o_sternschnuppe(int seed)
{
    long per = 3700 + seed * 450, z = (o_ms + seed * 1111) % per;
    int x0 = 40 + (int)((o_ms / per * 97 + seed * 53) % 220), y0 = BALKEN + 6 + (int)((o_ms / per * 31 + seed * 17) % 50), i;
    if (z > 700) return;
    for (i = 0; i < 14; i++) {
        int x = x0 + (int)(z / 6) - i * 2, y = y0 + (int)(z / 14) - i;
        px(x, y, i < 3 ? F_WEISS : i < 8 ? F_SCHNEE2 : F_SCHNEE3);
    }
    leuchten(x0 + (int)(z / 6), y0 + (int)(z / 14), 5, L_HELL, 1);
}
/* Kreisblende wie im Zeichentrickfilm */
static void o_kreisblende(void)
{
    long d = 100000;
    int i, x, y;
    for (i = 1; i < O_SZN; i++) { long q = labs(o_ms - O_SZ[i][0]); if (q < d) d = q; }
    if (d >= 380 || o_ms < 2000) return;
    {
        int rr = (int)(d * 190 / 380), r2 = rr * rr;
        for (y = BALKEN; y < BALKEN_U; y++)
            for (x = 0; x < W; x++) { int dx = x - 160, dy = y - 94; if (dx * dx + dy * dy > r2) fb[y * W + x] = F_SCHWARZ; }
    }
}

/* Bild wackeln lassen (Raketenbrummen) */
static void o_wackeln(int st)
{
    int dx = zuf(2 * st + 1) - st, dy = zuf(2 * st + 1) - st, y;
    if (dy > 0) memmove(fb + dy * W, fb, (size_t)(W * (H - dy)));
    else if (dy < 0) memmove(fb, fb - dy * W, (size_t)(W * (H + dy)));
    if (dx) for (y = 0; y < H; y++) { if (dx > 0) memmove(fb + y * W + dx, fb + y * W, (size_t)(W - dx)); else memmove(fb + y * W, fb + y * W - dx, (size_t)(W + dx)); }
}

/* ganzes Bild um n Zeilen nach oben schieben */
static void o_hoch(int n) { memmove(fb, fb + n * W, (size_t)(W * (H - n))); }
/* Raketenhuelle mit rundem Fenster: alles ausserhalb des Kreises wird Blech */
static void o_innen(void);
static int o_innensicht;          /* 1 = wir schauen von drinnen hinaus */
static void o_fenster(int cx, int cy, int r)
{
    int x, y;
    licht_pruefen();
    if (o_innensicht) {
        static unsigned char rette[W * H];
        memcpy(rette, fb, sizeof rette);
        o_innen();
        for (y = 0; y < H; y++) for (x = 0; x < W; x++) { int dx = x - cx, dy = y - cy; if (dx * dx + dy * dy < r * r) fb[y * W + x] = rette[y * W + x]; }
        for (y = 0; y < H; y++) for (x = 0; x < W; x++) { int dx = x - cx, dy = y - cy, d = dx * dx + dy * dy; if (d >= r * r && d < (r + 8) * (r + 8)) fb[y * W + x] = d < (r + 2) * (r + 2) || d >= (r + 6) * (r + 6) ? F_LINIE : (dx + dy) < 0 ? F_GRAU : F_GRAU2; }
        for (x = 0; x < 12; x++) { float a = x * 0.5236f; fkreis(cx + (int)(cosf(a) * (r + 4)), cy + (int)(sinf(a) * (r + 4)), 1, F_SCHNEE3); }
        return;
    }
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++) {
            int dx = x - cx, dy = y - cy, d = dx * dx + dy * dy, c;
            if (d < r * r) continue;
            if (d < (r + 3) * (r + 3)) c = F_LINIE;
            else if (d < (r + 13) * (r + 13)) c = (dx + dy) < -r / 2 ? F_WEISS : (dx + dy) > r / 2 ? F_GRAU : F_SCHNEE3;
            else if (d < (r + 15) * (r + 15)) c = F_GRAU2;
            else {
                c = F_SCHNEE2;
                if (y % 48 == 0 || (x + 10) % 64 == 0) c = F_SCHNEE3;
                if (y > cy + r + 30 && y < cy + r + 40) c = F_ROT;
                if (x > 270) c = ltab[L_DUNKEL][c];
            }
            fb[y * W + x] = (unsigned char)c;
        }
    for (x = 0; x < 16; x++) { float a = x * 0.3927f; px(cx + (int)(cosf(a) * (r + 8)), cy + (int)(sinf(a) * (r + 8)), F_GRAU2); }
    for (y = 0; y < 12; y++) px(8 + (y % 6) * 52, 30 + (y / 6) * 112, F_GRAU);
}
/* Spiegelungen im Glas: schraege Lichtstreifen */
static void o_glas(int cx, int cy, int r)
{
    int y, k, off = (int)(o_ms / 40) % (4 * r);
    licht_pruefen();
    for (y = -r + 1; y < r; y++) {
        int w = (int)sqrtf((float)(r * r - y * y));
        for (k = 0; k < 2; k++) {
            int x0 = -r + off - 2 * r + k * 14 - y, x1 = x0 + (k ? 5 : 10), aa = x0 < -w ? -w : x0, bb = x1 > w ? w : x1;
            if (aa < bb) tab_zeile(cy + y, cx + aa, cx + bb, ltab[L_HELL]);
        }
    }
    tab_ellipse(cx - r / 2, cy - r / 2, r / 4, r / 6, L_HELL2, 2);
}
/* Innenraum hinter Merle */
static void o_innen(void)
{
    int x;
    rechteck(0, 0, W, H, F_DUNKEL);
    for (x = 0; x < W; x += 40) vlinie(x, 0, H - 1, F_LINIE);
    tab_ellipse(110, 40, 40, 20, L_KALT, 3);
}

/* Merle in Grossaufnahme (von vorn). bx/by: Blickrichtung -3..3, mund 0..5 (5 = gaehnen),
   lid 0 offen / 1 halb / 2 zu, frage 1 = Augenbraue hoch, helm 1 = mit Glashelm */
static void merle_nah(int cx, int cy, int bx, int by, int mund, int lid, int frage, int helm)
{
    int x, y, i;
    licht_pruefen();
    /* Haare hinten und Schultern */
    oval(cx, cy + 14, 47, 52, F_LINIE, F_HAAR);
    for (i = -4; i <= 4; i++) linie(cx + i * 10, cy - 10, cx + i * 11 + (i < 0 ? -3 : 3), cy + 62, F_HAAR2);
    oval(cx, cy + 82, 62, 30, F_LINIE, F_ANZUG);
    ellipse_licht(cx, cy + 82, 62, 30);
    rechteck(cx - 18, cy + 50, 36, 6, F_GRAU); rahmen(cx - 18, cy + 50, 36, 6, F_LINIE);
    fkreis(cx - 30, cy + 64, 5, F_BLAU); px(cx - 30, cy + 64, F_WEISS);
    rechteck(cx - 9, cy + 34, 18, 16, F_HAUT2);
    /* Gesicht mit Schattenseite rechts */
    oval(cx, cy + 4, 34, 38, F_LINIE, F_HAUT);
    for (y = -37; y <= 41; y++)
        for (x = 20; x <= 34; x++) {
            long d = (long)x * x * 38 * 38 + (long)y * y * 34 * 34;
            int yy = cy + 4 + y, xx = cx + x;
            if ((unsigned)yy >= H || (unsigned)xx >= W) continue;
            if (d < (long)33 * 33 * 38 * 38 && d > (long)25 * 25 * 38 * 38 && fb[yy * W + xx] == F_HAUT) fb[yy * W + xx] = F_HAUT2;
        }
    /* Pony */
    for (x = -33; x <= 33; x++) {
        int unten = cy - 16 + abs(((x + 40) % 11) - 5) - (abs(x) > 24 ? (abs(x) - 24) / 2 - 10 : 0);
        for (y = cy - 40; y < unten; y++) {
            int c = fb[y * W + cx + x];
            if (c == F_HAUT || c == F_HAUT2 || c == F_LINIE) px(cx + x, y, (x + y) % 9 == 0 ? F_HAAR2 : F_HAAR);
        }
        px(cx + x, unten, F_HAAR2);
    }
    /* Augenbrauen */
    for (i = 0; i < 2; i++) {      /* freundliche Boegen */
        int ex = cx + (i ? 14 : -14), hoch = frage && i == 0 ? 4 : 0;
        for (x = -6; x <= 6; x++) { int by2 = cy - 11 - hoch + (x * x) / 12; px(ex + x, by2, F_HAAR2); px(ex + x, by2 + 1, F_HAAR2); }
    }
    /* Augen */
    for (i = 0; i < 2; i++) {
        int ex = cx + (i ? 14 : -14), ey = cy + 3;
        if (lid >= 2 || (o_blinzeln() && lid == 0) || (merle_zwinkern && i == 1)) {
            for (x = -6; x <= 6; x++) px(ex + x, ey + 1 + (36 - x * x) / 14, F_LINIE);
            continue;
        }
        oval(ex, ey, 7, 8, F_LINIE, F_WEISS);
        fellipse(ex + bx, ey + by, 4, 5, F_HAAR2);
        fellipse(ex + bx, ey + by, 2, 3, F_LINIE);
        rechteck(ex + bx - 2, ey + by - 3, 2, 2, F_WEISS);
        px(ex + bx + 2, ey + by + 2, F_WEISS);
        if (lid == 1) { rechteck(ex - 7, ey - 8, 15, 8, F_HAUT); linie(ex - 7, ey, ex + 7, ey, F_LINIE); }
        else { linie(ex - 7, ey - 6, ex - 9, ey - 8, F_LINIE); linie(ex + 7, ey - 6, ex + 9, ey - 8, F_LINIE); }
    }
    /* Nase, Wangen */
    px(cx + 1, cy + 14, F_HAUT2); px(cx + 2, cy + 15, F_HAUT2); px(cx, cy + 16, F_HAUT2); px(cx + 1, cy + 16, F_HAUT2);
    fellipse(cx - 22, cy + 18, 6, 3, F_WANGE); fellipse(cx + 22, cy + 18, 6, 3, F_WANGE);
    /* Mund */
    {
        int my = cy + 26;
        switch (mund) {
        case 0:
            for (x = -8; x <= 8; x++) px(cx + x, my + (64 - x * x) / 20 - 3, F_LINIE);
            for (x = -7; x <= 7; x++) px(cx + x, my + (64 - x * x) / 20 - 2, F_MUND);
            break;
        case 4:
            oval(cx, my, 4, 5, F_LINIE, F_MUND); fellipse(cx, my + 2, 2, 2, F_ROSA);
            break;
        case 5:
            oval(cx, my + 2, 9, 11, F_LINIE, F_MUND); fellipse(cx, my + 7, 6, 4, F_ROSA);
            break;
        default: {     /* lachender offener Mund (D-Form) */
            int w = 6 + mund * 2, h = 2 + mund * 2;
            for (x = -w; x <= w; x++) {
                int ob = my - 2 + (x * x * 2) / (w * w) * -1 + (abs(x) > w - 2 ? -1 : 0);
                int un = my - 2 + (int)(h * sqrtf(1.0f - (float)(x * x) / (float)(w * w + 1)));
                for (y = ob; y <= un; y++) px(cx + x, y, y == ob || y == un || abs(x) == w ? F_LINIE : (y > un - 3 && abs(x) < w - 3 && mund >= 2) ? F_ROSA : F_MUND);
            }
            break;
        }
        }
    }
    if (helm) {
        for (i = 64; i < 72; i++) kreislinie(cx, cy + 10, i, i == 64 || i == 71 ? F_LINIE : i < 67 ? F_ANZUG2 : F_ANZUG);
        o_glas(cx, cy + 10, 63);
    }
}
/* winkende Hand im Handschuh */
static void o_hand(int x, int y, float w)
{
    int hx = x + (int)(sinf(w) * 10);
    dlinie(x, y + 50, hx, y + 14, F_LINIE);
    rechteck(hx - 9, y - 2, 18, 18, F_LINIE); rechteck(hx - 8, y - 1, 16, 16, F_ANZUG);
    rechteck(hx - 9, y - 12, 4, 11, F_LINIE); rechteck(hx - 5, y - 14, 4, 13, F_LINIE); rechteck(hx - 1, y - 14, 4, 13, F_LINIE); rechteck(hx + 3, y - 12, 4, 11, F_LINIE);
    rechteck(hx - 8, y - 11, 2, 11, F_ANZUG); rechteck(hx - 4, y - 13, 2, 13, F_ANZUG); rechteck(hx, y - 13, 2, 13, F_ANZUG); rechteck(hx + 4, y - 11, 2, 11, F_ANZUG);
    rechteck(hx + 9, y + 2, 5, 8, F_LINIE); rechteck(hx + 9, y + 3, 4, 6, F_ANZUG);
    ellipse_licht(hx, y + 2, 11, 16);
}
static void o_erde_lacht(int cx, int cy, int r, float wie)
{
    int k = r / 8 + 1, x;
    erde_zeichnen(cx, cy, r);
    if (wie <= 0) return;
    fkreis(cx - r / 3, cy - r / 5, k, F_LINIE); fkreis(cx + r / 3, cy - r / 5, k, F_LINIE);
    px(cx - r / 3, cy - r / 5 - k / 2, F_WEISS); px(cx + r / 3, cy - r / 5 - k / 2, F_WEISS);
    for (x = -r / 3; x <= r / 3; x++) { int yy = cy + r / 5 + (int)((r * r / 9 - x * x) * wie / (r + 1)) / 3; px(cx + x, yy, F_LINIE); px(cx + x, yy + 1, F_LINIE); }
    fkreis(cx - r / 2, cy + r / 8, k, F_WANGE); fkreis(cx + r / 2, cy + r / 8, k, F_WANGE);
}
/* Hand haelt die Erde wie eine Murmel zwischen Daumen und Zeigefinger */
static void o_murmelhand(int x, int y)
{
    int i;
    for (i = -11; i <= 11; i++) dlinie(x + 14 + i / 2, y + 30 + i, x + 70 + i, y + 110 + i / 2, i == -11 || i == 11 ? F_LINIE : F_ANZUG);   /* Arm */
    oval(x + 12, y + 30, 18, 16, F_LINIE, F_ANZUG);                         /* Handflaeche */
    oval(x - 2, y + 8, 6, 17, F_LINIE, F_ANZUG);                            /* Zeigefinger oben */
    oval(x + 4, y + 40, 15, 6, F_LINIE, F_ANZUG);                           /* Daumen unten */
    for (i = 0; i < 3; i++) linie(x + 18, y + 22 + i * 6, x + 28, y + 22 + i * 6, F_SCHNEE3);  /* weitere Finger */
    ellipse_licht(x + 10, y + 26, 22, 26);
    rechteck(x + 26, y + 40, 18, 5, F_GRAU);
}
/* Daumen hoch im Handschuh (verdeckt die Erde) */
static void o_daumen(int x, int y)
{
    int i;
    for (i = -15; i <= 15; i++) dlinie(x + 6 + i, y + 40, W + 20 + i, H + 40, i == -15 || i == 15 ? F_LINIE : F_ANZUG);  /* Arm schraeg von unten rechts */
    for (i = -15; i <= 15; i++) px(x + 60 + i, y + 70 + i / 3, F_GRAU);
    oval(x + 4, y + 34, 22, 18, F_LINIE, F_ANZUG);                     /* Faust */
    for (i = 0; i < 3; i++) { linie(x - 14, y + 30 + i * 7, x + 10, y + 30 + i * 7, F_SCHNEE3); px(x - 16, y + 30 + i * 7, F_LINIE); }
    oval(x - 10, y + 10, 8, 16, F_LINIE, F_ANZUG);                     /* Daumen nach oben */
    linie(x - 15, y + 2, x - 13, y - 2, F_WEISS);
    ellipse_licht(x, y + 26, 26, 34);
}
static void o_figuren_reihe(int gy, int tanz)
{
    int hopp = tanz ? (int)(fabsf(sinf(tick_nr * 0.15f)) * 5) : 0;
    luno_zeichnen(184, gy - hopp, 1, 0, 0, 2);
    kosmo_zeichnen(140, gy - hopp, 1, 0, 0, 1);
    merle_astronaut(96, gy - (tanz && (tick_nr / 18) & 1 ? 6 : 0), tanz ? ((tick_nr / 18) & 1 ? 2 : 4) : 4, 0);
    o_hoch(10);
    funkbild(WER_ORION, (tick_nr / 10) & 1, tanz);       /* Orion ist auf der Erde und feiert per Funk mit */
}
static void o_bubble(int x, int y, const char *s)
{
    int w = textbreite(s, 1) + 12;
    rechteck(x - w / 2, y, w, 22, F_WEISS); rahmen(x - w / 2, y, w, 22, F_LINIE);
    linie(x - 6, y + 22, x - 12, y + 30, F_LINIE); linie(x + 2, y + 22, x - 12, y + 30, F_LINIE);
    text_roh(x - w / 2 + 6, y + 3, s, F_LINIE, 1);
}

static int o_tz;          /* Teilchen schon gezeichnet */
static void outro_zeichnen(void)
{
    float t = o_t(), a = o_anteil();
    int i, m = o_mund();
    switch (o_typ()) {
    case T_TITEL: {     /* Titel: Buchstaben fallen einzeln herein */
        static const char *const WORT = "Weltraumreise";
        int n = (int)strlen(WORT);
        weltraum_hg(o_ms * 0.004f);
        o_sternschnuppe(0); o_sternschnuppe(3);
        erde_zeichnen(292, 146, 18);
        saturn_zeichnen(48, 50, 12, 0.0f, -1, 0);           /* am Anfang hat Saturn seine Ringe noch nicht */
        mond_klein(30, 140, 8);
        if (o_ms > 2000) { int y = 56 - (o_ms < 2600 ? (int)((2600 - o_ms) / 10) : 0); text_mitte(y, "Merles", F_PINK, 2); }
        for (i = 0; i < n; i++) {
            long t0 = 3200 + i * 140;
            char c[2] = {WORT[i], 0};
            int y = 84;
            if (o_ms < t0) continue;
            if (o_ms < t0 + 500) { float q = (o_ms - t0) / 500.0f; y = 84 - (int)((1 - q) * (1 - q) * 80) - (int)(sinf(q * 3.1416f) * 0) ; }
            text_roh(4 + i * 24, y, c, F_GELB, 3);
            if (o_ms >= t0 && o_ms < t0 + 120) glitzer(16 + i * 24, y + 24, 2);
        }
        if (o_ms > 6500) text_mitte(134, "Merle fliegt zu den Sternen", F_SCHNEE2, 1);
        break;
    }
    case T_RAMPE:
        berg_hg(266);
        rakete_zeichnen(272, 92, 0, t > 8.0f ? 2 : 0, 1);
        if ((tick_nr / 20) & 1) leuchten(246, 40, 10, L_WARM, 2);
        if (t > 4.0f && (ztimer & 1)) { float w = zuff() * 3.1416f; teilchen(272 + cosf(w) * 20, 118, cosf(w) * (1.2f + zuff()), -0.3f - zuff() * 0.6f, P_WOLKE + 12, 70 + zuf(40), 5); }
        if (t < 9.5f) { char s[12]; int n = 10 - (int)(t * 10.0f / 9.5f); sprintf(s, "%d", n < 1 ? 1 : n); text_bei(130, 70, s, F_WEISS, 4); }
        break;
    case T_AUFSTIEG:
        berg_hg_dy(266, (int)(a * 300));
        for (i = 0; i < 3; i++) teilchen(160 + zuf(10) - 5, 140, (zuff() - 0.5f), 1.0f + zuff(), P_FEUER + 8 + zuf(8), 25, 1);
        rakete_zeichnen(160, 110 - (int)(a * 20), 0, 2, 1);
        for (i = 0; i < 4; i++) vogel_zeichnen(40 + i * 22 - (int)(t * 30), 60 + (i & 1) * 8 + (int)(t * 4), 1);
        if (ztimer % 3 == 0) teilchen(150 + zuf(20), 150, (zuff() - 0.5f) * 3, 0.3f, P_WOLKE + 12, 90, 5);
        teilchen_zeichnen();
        o_wackeln(t < 3.0f ? 2 : 1);
        break;
    case T_WOLKEN:
        wolken_hg(o_ms * 0.06f);
        for (i = 0; i < 4; i++) { int y = (int)(t * 60 + i * 80) % 280 - 40; wolke_var((i * 97 + 30) % 320, y, 60 + (i & 1) * 24, 0, i); }
        rakete_zeichnen(160, 100, 0, 2, 1);
        if (ztimer % 2 == 0) teilchen(160 + zuf(6) - 3, 130, (zuff() - 0.5f) * 0.6f, 1.5f, P_WOLKE + 10, 60, 5);
        break;
    case T_FENSTER: {   /* "Ich schau durchs runde Fenster" – Merle schaut sich um */
        int bx = t < 2.0f ? -3 : t < 4.0f ? 3 : 0;
        o_innen();
        merle_nah(160, 86, bx, t < 4.0f ? 1 : 0, m, 0, 0, 0);
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        break;
    }
    case T_ERDE_POV:    /* Blick aus dem Fenster: die Erde, ganz klein */
        weltraum_hg(o_ms * 0.01f);
        o_erde_lacht(160, 94 + (int)(a * 10), 60 - (int)(a * 44), 0);
        satellit_zeichnen(60 + (int)(a * 200), 60 + (int)(a * 30));
        mond_klein(200 - (int)(a * 30), 60, 6);
        o_innensicht = 1;
        o_fenster(160, 94, 70);
        o_innensicht = 0;
        o_glas(160, 94, 70);
        break;
    case T_KOSMO_FENSTER:   /* Kosmo sitzt drinnen und winkt durchs Fenster */
        o_innen();
        kosmo_zeichnen(160, 150, 2, (tick_nr / 12) & 1 ? 2 : 0, 0, 1);
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        break;
    case T_NACHTFLUG:
        weltraum_hg(o_ms * 0.08f);
        fkreis(260 - (int)(t * 40), 50, 9, F_ROT); kugel_licht(260 - (int)(t * 40), 50, 9, 0);          /* der rote Planet zieht vorbei */
        o_sternschnuppe(1);
        for (i = 0; i < 14; i++) { int y = BALKEN + 6 + (i * 37) % 136, x = W - (int)((o_ms / 3 + i * 97) % (W + 60)); linie(x, y, x + 20, y, F_SCHNEE3); }
        rakete_zeichnen(150, 94 + (int)(sinf(t * 1.5f) * 4), 1, 1, 1);
        break;
    case T_NAH_STERNE:  /* "Merle fliegt zu den Sternen, ganz leise durch die Nacht" */
        o_innen();
        merle_nah(160, 86 - o_hopp(2), (int)(sinf(t * 0.8f) * 2), -3, m, t > 5.0f ? 1 : 0, 0, 0);
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        for (i = 0; i < 6; i++) if ((ztimer / 6 + i * 7) % 20 < 3) glitzer(110 + (i * 37) % 100, 40 + (i * 53) % 100, 1);
        break;
    case T_MURMEL: {    /* die Erde wird zur Murmel ... und lacht */
        int r = 70 - (int)((a < 0.6f ? a / 0.6f : 1.0f) * 46);
        float lacht = o_ms > 73500 ? (o_ms - 73500) / 1200.0f : 0;
        float wr = t * 0.6f, wm = t * 0.9f + 1.0f;
        int rdir = -sinf(wr) >= 0 ? 1 : 2;
        weltraum_hg(o_ms * 0.005f);
        if (sinf(wm) < 0) mond_klein((int)(160 + cosf(wm) * (r + 30)), (int)(94 + sinf(wm) * 14), 5);
        if (sinf(wr) < 0) rakete_zeichnen((int)(160 + cosf(wr) * 110), (int)(94 + sinf(wr) * 40), rdir, 1, 0);
        o_erde_lacht(160, 94, r, lacht > 1 ? 1 : lacht);
        leuchten(160, 94, r + 14, L_KALT, 1);
        if (sinf(wm) >= 0) mond_klein((int)(160 + cosf(wm) * (r + 30)), (int)(94 + sinf(wm) * 14), 5);
        if (sinf(wr) >= 0) rakete_zeichnen((int)(160 + cosf(wr) * 110), (int)(94 + sinf(wr) * 40), rdir, 1, 0);
        break;
    }
    case T_SATURN_TRAURIG:
        weltraum_hg(o_ms * 0.01f);
        saturn_zeichnen(220, 96, 46, 0.0f, -1, 0);
        for (i = 0; i < 4; i++) { int sx = 210 + i * 8 - (int)((o_ms / 30 + i * 50) % 160); if (sx > 20) px(sx, 96 + i * 9, P_GOLD + 5); }   /* verlorene Glitzerkruemel */
        rakete_zeichnen(-20 + (int)(a * 130), 90, 1, 1, 1);
        break;
    case T_FREUNDE:
        sternwarte_hg();
        saturn_zeichnen(60, 106, 20, 0.0f, -1, 1);
        knopf_zeichnen(250, 172 - o_hopp(2), 0, 0, 0);
        kosmo_zeichnen(160, 168 - o_hopp(3), 1, 0, 0, 1);
        merle_astronaut(100, 168 - o_hopp(3), 4, 0);
        o_hoch(10);
        tab_bild(L_WARM, 10);                               /* Erinnerung: warm getoent */
        for (i = 0; i < 3; i++) { int hy = 120 - (int)((o_ms / 20 + i * 40) % 100); if (hy > BALKEN) bild(&D_HERZ, 130 + i * 30, hy); }
        break;
    case T_KOMET:
        weltraum_hg(o_ms * 0.05f);
        komet_zeichnen(330 - (int)(a * 420), 20 + (int)(a * 120));
        if (ztimer % 2 == 0) teilchen(330 - a * 420 + 10, 20 + a * 120, 1.0f + zuff(), (zuff() - 0.5f), zuf(2) ? P_EIS + 7 : P_GOLD + 6, 40, 3);
        teilchen_zeichnen(); o_tz = 1;                      /* Funken gehoeren zum Kometen, also hinter die Rakete */
        rakete_zeichnen(100, 110 + (int)(sinf(t * 2.0f) * 6), 1, 1, 1);
        break;
    case T_STEUER:      /* "ich halt mich gut am Steuer, ganz ruhig, ganz steif" */
        o_innen();
        leuchten(40 + (int)(a * 240), 40, 50, L_KALT, 1);       /* der Komet leuchtet vorbei */
        merle_nah(160, 74, 0, 0, m ? m : 4, 0, 0, 1);
        rechteck(0, 150, W, 50, F_GRAU2);
        for (i = 0; i < 8; i++) fkreis(30 + i * 38, 158, 3, (tick_nr / 10 + i) % 4 ? F_GELB : F_ROT);
        rechteck(150, 128, 20, 40, F_LINIE); rechteck(152, 128, 16, 40, F_GRAU);
        oval(160, 126, 18, 10, F_LINIE, F_ROT); ellipse_licht(160, 126, 18, 10);
        oval(144, 122, 10, 9, F_LINIE, F_ANZUG); oval(176, 122, 10, 9, F_LINIE, F_ANZUG);
        ellipse_licht(144, 122, 10, 9); ellipse_licht(176, 122, 10, 9);
        o_wackeln(1);
        break;
    case T_MOEHRE:
        weltraum_hg(o_ms * 0.02f);
        for (i = 0; i < 9; i++) { int kx = 180 + i * 18 + (int)(sinf(t + i) * 3), ky = 90 + (int)(sinf(t * 0.8f + i * 0.7f) * 8); fkreis(kx, ky, 1, F_KAROTTE); }
        moehre_zeichnen(150, 92 + (int)(sinf(t * 1.3f) * 5));
        for (i = 0; i < 4; i++) { int fx = 230 + (int)(sinf(t * 2 + i) * 4) + i * 20, fy = 50 + i * 7; if ((ztimer / 10 + i) % 4 == 0) px(fx, fy, F_WEISS); }
        mond_klein(290, 60, 16);
        leuchten(150, 92, 16, L_WARM, 1);
        if ((ztimer / 8) % 5 == 0) glitzer(150, 92, 1);
        rakete_zeichnen(-30 + (int)(a * 120), 130, 1, 1, 0);
        break;
    case T_RAETSELN:    /* "wer hat die wohl verloren? Ich weiss es noch nicht" */
        o_innen();
        merle_nah(160, 86, -2, -3, m, 0, 1, 0);
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        for (i = 0; i < 3; i++) if (t > 1.0f + i * 1.2f) text_roh(236 + i * 22, 34 + (i & 1) * 12 + (int)(sinf(t * 3 + i) * 2), "?", F_GELB, 2);
        break;
    case T_KOSMO_LACHT:
        o_innen();
        kosmo_zeichnen(160, 150 - (int)(fabsf(sinf(t * 6.0f)) * 6), 2, 2 + ((tick_nr / 6) & 1), 1, 1);
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        if (o_ms > 129000) o_bubble(260, 30, "Bald da!");
        break;
    case T_MONDNAH: {   /* der Mond wartet ... und jemand lugt hervor */
        int oh = t > 2.0f ? ((t - 2.0f) * 8 > 9 ? 9 : (int)((t - 2.0f) * 8)) : 0;
        mondnah_hg(o_ms * 0.01f);
        if (oh) { fellipse(232, 118 - oh, 2, oh, F_WEISS); fellipse(240, 119 - oh, 2, oh, F_WEISS); px(232, 118 - oh + 1, F_ROSA); px(240, 119 - oh + 1, F_ROSA); }
        rakete_zeichnen(150, 40 + (int)(a * 60), 0, 1, 1);
        break;
    }
    case T_MONDLAUF:
        mond_hg(t * 20);
        for (i = 0; i < 8; i++) { int fx = 100 - i * 14 + (int)(fmodf(t * 20, 14)); if (fx > 0) fellipse(fx, 173 + (i & 1), 2, 1, P_MOND + 5); }   /* Fussspuren */
        if (ztimer % 12 == 0) { teilchen(112, 169, -0.4f, -0.3f, P_MOND + 12, 30, 6); teilchen(82, 169, -0.4f, -0.3f, P_MOND + 12, 30, 6); }
        merle_astronaut(110, 170, (tick_nr / 12) & 1, 0);
        kosmo_schritt = (int)(tick_nr / 8) & 3;
        kosmo_zeichnen(80, 170, 1, 0, 0, 0);
        kosmo_schritt = -1;
        schatten_weich(120, 171, 9, 2); schatten_weich(80, 171, 8, 2);
        o_hoch(10);
        break;
    case T_MURMEL_HAND: {   /* "die Erde wird zur Murmel": Merle haelt sie zwischen zwei Fingern */
        int ex = 222, ey = 66;
        weltraum_hg(o_ms * 0.004f);
        o_sternschnuppe(2);
        rechteck(0, 150, W, 16, P_MOND + 6);
        merle_zwinkern = t > 4.0f && t < 6.0f;
        merle_nah(110, 86 - o_hopp(2), 3, -1, m, 0, 0, 1);
        merle_zwinkern = 0;
        o_erde_lacht(ex + (int)(sinf(t * 1.1f) * 8), ey + 30 - o_hopp(6), 18, t > 1.5f ? 1.0f : t / 1.5f);   /* kleine lachende Erde huepft im Takt */
        if ((ztimer / 9) % 6 == 0) glitzer(ex, ey + 30, 1);
        break;
    }
    case T_RINGE: {
        float r = a * 1.6f;
        weltraum_hg(o_ms * 0.01f);
        saturn_zeichnen(160, 96 - (r > 1.0f ? o_hopp(3) : 0), 48, r > 1.0f ? 1.0f : r, -1, r > 0.6f ? 2 : 1);
        if (r > 1.0f) { mond_klein(40, 140, 14); luno_zeichnen(40, 128, 1, 0, 0, 2); }
        break;
    }
    case T_HOEHLE:
        hoehle_hg(0);
        luno_zeichnen(200, 172, 1, 0, 0, 2);
        kosmo_zeichnen(150, 172 - o_hopp(3), 1, 0, 0, 1);
        merle_astronaut(100, 172, 4, 0);
        o_hoch(12);
        for (i = 0; i < 3; i++) { int hy = 120 - (int)((o_ms / 22 + i * 36) % 90); if (hy > BALKEN) bild(&D_HERZ, 150 + i * 16, hy); }
        break;
    case T_GAEHNEN:     /* "Und wenn ich mal ganz muede bin, dann schau ich zu der Erde hin" */
        o_innen();
        if (t < 3.0f) merle_nah(160, 86, 0, -1, t > 0.4f && t < 2.6f ? 5 : m, 2, 0, 0);
        else merle_nah(160, 86, 3, 3, m, 1, 0, 0);
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        if (t >= 3.0f) { erde_zeichnen(206, 136, 7); tab_ellipse(206, 136, 8, 8, L_HELL, 2); }   /* die Erde spiegelt sich in der Scheibe */
        break;
    case T_DORF_NACHT:
        dorf_hg(0);
        tab_bild(L_DUNKEL2, 16);
        tab_bild(L_DUNKEL2, 16);
        tab_bild(L_KALT, 12);
        sternenhimmel(0, 0, 100, 64);
        o_sternschnuppe(4);
        for (i = 0; i < 6; i++) {          /* Fenster gehen nacheinander aus: alle gehen schlafen */
            int x = 30 + i * 52, y = 150 + (i & 1) * 4;
            if (t * 2.2f > i + 1) continue;
            px(x, y, F_GELB); px(x + 1, y, F_GELB); leuchten(x, y, 6, L_WARM, 1);
        }
        mond_klein(270, 34, 12);
        px(266, 34, F_LINIE); px(273, 34, F_LINIE); for (i = -3; i <= 3; i++) px(270 + i, 38 + (9 - i * i) / 4, F_LINIE);  /* der Mond laechelt */
        break;
    case T_MOND_NETT:
        mond_hg(0);
        erde_zeichnen(250, 50, 34);
        merle_astronaut(110, 170, 4, 1);
        kosmo_zeichnen(150, 170 - o_hopp(2), 1, 0, 0, 0);
        luno_zeichnen(196, 170, 1, 0, 0, 1);
        moehre_zeichnen(212, 150);
        o_hoch(10);
        o_sternschnuppe(5);
        schatten_weich(120, 171, 14, 2);
        break;
    case T_NAH_JUBEL:   /* Grossaufnahme im Helm, dahinter Feuerwerk */
        weltraum_hg(o_ms * 0.004f);
        teilchen_zeichnen();
        rechteck(0, 150, W, 16, P_MOND + 6); linie(0, 150, W, 150, P_MOND + 10);
        merle_nah(160, 80, (int)(sinf(t) * 2), -2, m, 0, 0, 1);
        break;
    case T_PARTY:
        mond_hg(0);
        saturn_zeichnen(140, 64, 18, 1.0f, -1, 2);
        for (i = 0; i < 5; i++) { int x = 30 + i * 70; linie(x, BALKEN + 4, x + 70, BALKEN + 10, F_SCHNEE3); fellipse(x + 35, BALKEN + 9, 3, 4, (i + tick_nr / 20) & 1 ? F_GELB : F_PINK); leuchten(x + 35, BALKEN + 9, 6, L_WARM, 1); }
        for (i = 0; i < 4; i++) {           /* Discolichter im Takt */
            int lx = 40 + i * 80, k, art = ((o_ms / 703) + i) & 1 ? L_WARM : L_KALT;
            for (k = BALKEN; k < 176; k++) { int w = (k - BALKEN) / 5 + 1, mx = lx + (int)(sinf(t * 1.5f + i) * (k - BALKEN) / 3); tab_zeile(k, mx - w, mx + w, ltab[art]); }
        }
        o_figuren_reihe(176, 1);
        break;
    case T_GRUPPE: {        /* Gruppenfoto: Klick! */
        long foto = 233200;
        mond_hg(0);
        saturn_zeichnen(120, 62, 20, 1.0f, -1, 2);
        o_figuren_reihe(176, 0);
        if (o_ms < foto && ztimer % 30 == 0) konfetti(10);
        if (o_ms >= foto && o_ms < foto + 180) { rechteck(0, BALKEN, W, BALKEN_U - BALKEN, F_WEISS); break; }
        if (o_ms >= foto) {             /* Polaroid-Rahmen */
            rechteck(0, BALKEN, W, 20, F_WEISS); rechteck(0, BALKEN_U - 6, W, 6, F_WEISS);
            rechteck(0, BALKEN, 8, BALKEN_U - BALKEN, F_WEISS); rechteck(W - 8, BALKEN, 8, BALKEN_U - BALKEN, F_WEISS);
            text_mitte(BALKEN + 3, "Freunde für immer", F_LINIE, 1);
            if (o_ms < foto + 1500) text_roh(14, 48, "Klick!", F_ROT, 1);
        }
        break;
    }
    case T_GUTE_NACHT:  /* "Gute Nacht, du Erde": Merle winkt aus dem Fenster */
        o_innen();
        merle_nah(150, 86, 3, 2, m, a > 0.75f ? 1 : 0, 0, 0);
        o_hand(204, 100, t * 6.0f);
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        break;
    case T_WEGFLUG:
        weltraum_hg(o_ms * 0.004f);
        erde_zeichnen(110, 110, 40 - (int)(a * 20));
        rakete_zeichnen(150 + (int)(a * 200), 100 - (int)(a * 70), 1, 1, 0);
        if (ztimer % 2 == 0) teilchen(140 + a * 200, 100 - a * 70, -0.5f, (zuff() - 0.5f) * 0.4f, zuf(2) ? P_GOLD + 6 : F_WEISS, 60, 3);
        o_sternschnuppe(6);
        break;
    default: {  /* Abspann */
        static const char *const ABSPANN[] = {
            "Merles Weltraumreise", "", "Es spielten mit:", "", "Merle", "Kosmo, der kleine Astronaut", "Kapitän Orion",
            "Luno, der Mondhase", "Saturn", "", "Lied:", "Merle fliegt zu den Sternen", "", "Musik:", "ProDMusicKI", "",
            "Danke fürs Spielen!", NULL
        };
        int y0 = BALKEN_U - (int)(t * 26);
        weltraum_hg(o_ms * 0.004f);
        for (i = 0; ABSPANN[i]; i++) {
            int y = y0 + i * 18;
            if (y > BALKEN - 30 && y < BALKEN_U + 30) {
                text_mitte(y, ABSPANN[i], i == 0 ? F_GELB : i == 2 || i == 10 || i == 13 ? F_SCHNEE2 : F_WEISS, 1);
                switch (i) {                /* kleine Bilder neben den Namen */
                case 4: merle_kopf(290, y + 1, 1); break;
                case 5: kosmo_zeichnen(30, y + 16, 1, 0, 0, 1); break;
                case 6: fkreis(290, y + 7, 7, F_LINIE); fkreis(290, y + 7, 6, F_ANZUG); fellipse(290, y + 7, 4, 3, F_GOLD); px(288, y + 5, F_WEISS); vlinie(290, y - 4, y, F_GRAU); px(290, y - 5, F_ROT); break;
                case 7: luno_zeichnen(30, y + 16, 1, 0, 0, 1); break;
                case 8: saturn_zeichnen(290, y + 8, 7, 1.0f, -1, 2); break;
                case 16: bild(&D_HERZ, 240, y + 4); bild(&D_HERZ, 70, y + 4); break;
                default: break;
                }
            }
        }
        if (y0 + i * 18 < 70) text_mitte(80, "Ende", F_GELB, 3);
        break;
    }
    }
    if (!o_tz && o_typ() != T_NAH_JUBEL && o_typ() != T_AUFSTIEG) teilchen_zeichnen();
    o_tz = 0;
    o_kreisblende();
    /* Kinobalken und Untertitel */
    rechteck(0, 0, W, BALKEN, F_SCHWARZ);
    rechteck(0, BALKEN_U, W, H - BALKEN_U, F_SCHWARZ);
    for (i = 0; i < OUTRO_ZEILEN; i++)
        if (o_ms >= OUTRO_ZEILE[i].von && o_ms < OUTRO_ZEILE[i].bis) {
            text_mitte(BALKEN_U + 1, OUTRO_ZEILE[i].a, F_SCHNEE2, 1);
            text_mitte(BALKEN_U + 17, OUTRO_ZEILE[i].b, F_SCHNEE2, 1);
        }
    if (o_ms < 6000) text(W - 152, 4, "Esc = überspringen", F_GRAU, 1);
}
