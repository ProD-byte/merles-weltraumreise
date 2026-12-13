/* Merles Weltraumreise – Outro wie im Kino: das Lied "Merle fliegt zu den Sternen" (MUSIK11.RAW)
   mit Bildern aus der Reise, Kinobalken, Untertiteln und Abspann. Wird in spiel.c eingebunden.
   Die Bilder richten sich nach der Musik-Zeit, damit alles genau zum Lied passt. */

#include "gen_outro.h"

#define OUTRO_MUSIK 11
#define OUTRO_LAENGE 269500L          /* ms */
#define BALKEN 22                     /* Kinobalken oben */
#define BALKEN_U 166                  /* unterer Balken ab hier */

/* Szenenwechsel (ms) */
static const long O_SZ[] = {
    0, 12000, 21900, 27400, 32780, 45080, 57060, 78180, 89500, 99620, 114920, 126720,
    138000, 158300, 169620, 182200, 188160, 191180, 197600, 228200, 239640, 253000, OUTRO_LAENGE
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
/* 1 = fertig */
static int outro_tick(const Eingabe *e, int abbruch)
{
    long m = outro_zeit();
    if (m + 3000 < o_ms && o_ms > OUTRO_LAENGE - 4000) m = OUTRO_LAENGE;   /* Musik hat von vorn angefangen */
    o_ms = m;
    while (o_szene < O_SZN - 1 && o_ms >= O_SZ[o_szene + 1]) o_szene++;
    /* Abblenden an den Schnitten */
    {
        long d = 100000;
        int i;
        for (i = 1; i < O_SZN; i++) { long x = labs(o_ms - O_SZ[i]); if (x < d) d = x; }
        pal_hell = o_ms < 1500 ? (int)(o_ms * 64 / 1500) : d < 300 ? (int)(d * 64 / 300) : 64;
        if (o_ms > OUTRO_LAENGE - 1500) pal_hell = (int)((OUTRO_LAENGE - o_ms) * 64 / 1500);
    }
    /* Feuerwerk und Glitzer */
    if (o_szene == 18 && ztimer % 35 == 0) feuerwerk_rakete(40 + zuf(240), 30 + zuf(60));
    if (o_szene == 19 && ztimer % 50 == 0) feuerwerk_rakete(40 + zuf(240), 30 + zuf(50));
    if (o_szene == 13 && ztimer % 20 == 0) glitzer(80 + zuf(160), 50 + zuf(100), 3);
    if (o_szene == 5 && ztimer % 25 == 0) glitzer(110 + zuf(100), 40 + zuf(100), 2);
    (void)e;
    if (abbruch || o_ms >= OUTRO_LAENGE) { pal_hell = 64; return 1; }
    return 0;
}

/* --- Szenen --- */
static float o_t(void) { return (o_ms - O_SZ[o_szene]) / 1000.0f; }                       /* Sekunden in der Szene */
static float o_anteil(void) { return (float)(o_ms - O_SZ[o_szene]) / (float)(O_SZ[o_szene + 1] - O_SZ[o_szene]); }

static void o_fenster(int cx, int cy, int r)       /* rundes Raketenfenster, aussen Blech */
{
    int x, y;
    licht_pruefen();
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++) {
            int dx = x - cx, dy = y - cy, d = dx * dx + dy * dy;
            if (d < r * r) continue;
            if (d < (r + 3) * (r + 3)) { fb[y * W + x] = F_LINIE; continue; }
            if (d < (r + 12) * (r + 12)) { fb[y * W + x] = (unsigned char)rampe(P_SZ + 16, 8, 170 - (dx + dy) * 90 / (r + 12), x, y); continue; }
            fb[y * W + x] = (unsigned char)rampe(P_SZ + 16, 8, 90 + (y & 31 ? 0 : -40) + ((x + 8) % 48 < 2 ? -40 : 0), x, y);
        }
    for (x = 0; x < 12; x++) { float a = x * 0.5236f; fkreis(cx + (int)(cosf(a) * (r + 7)), cy + (int)(sinf(a) * (r + 7)), 1, F_GRAU2); }
    tab_ellipse(cx - r / 3, cy - r / 3, r / 3, r / 5, L_HELL, 3);
}
static void o_figuren_reihe(int gy, int tanz)
{
    int hopp = tanz ? (int)(fabsf(sinf(tick_nr * 0.15f)) * 5) : 0;
    knopf_zeichnen(276, gy, 0, 0, tanz);
    luno_zeichnen(214, gy - hopp, 1, 0, 0, 2);
    kosmo_zeichnen(160, gy - hopp, 1, 0, 0, 1);
    merle_astronaut(96, gy - (tanz && (tick_nr / 18) & 1 ? 6 : 0), tanz ? ((tick_nr / 18) & 1 ? 2 : 4) : 4, 0);
}
static void o_mondsitz(void)
{
    mond_hg(0);
    erde_zeichnen(250, 50, 34);
    merle_astronaut(110, 170, 4, 1);
    kosmo_zeichnen(150, 170, 1, 0, 0, 0);
    schatten_weich(120, 171, 14, 2);
}

static void outro_zeichnen(void)
{
    float t = o_t(), a = o_anteil();
    int i;
    switch (o_szene) {
    case 0:     /* Titel ueber den Sternen */
        weltraum_hg(o_ms * 0.004f);
        erde_zeichnen(250, 150, 30);
        if (o_ms > 2000) text_mitte(56, "Merles", F_PINK, 2);
        if (o_ms > 3500) text_mitte(84, "Weltraumreise", F_GELB, 3);
        if (o_ms > 6500) text_mitte(134, "Merle fliegt zu den Sternen", F_SCHNEE2, 1);
        break;
    case 1:     /* Countdown an der Startrampe */
        berg_hg(266);
        rakete_zeichnen(272, 92, 0, t > 8.0f ? 2 : 0, 1);
        if (t > 4.0f && (ztimer & 1)) { float w = zuff() * 3.1416f; teilchen(272 + cosf(w) * 20, 118, cosf(w) * (1.2f + zuff()), -0.3f - zuff() * 0.6f, P_WOLKE + 12, 70 + zuf(40), 5); }
        if (t < 9.5f) { char s[12]; int n = 10 - (int)(t * 10.0f / 9.5f); sprintf(s, "%d", n < 1 ? 1 : n); text_bei(130, 70, s, F_WEISS, 4); }
        break;
    case 2: {   /* Aufstieg am Berg */
        int dy = (int)(a * 300);
        berg_hg_dy(266, dy);
        for (i = 0; i < 3; i++) teilchen(160 + zuf(10) - 5, 140, (zuff() - 0.5f), 1.0f + zuff(), P_FEUER + 8 + zuf(8), 25, 1);
        rakete_zeichnen(160, 110 - (int)(a * 20), 0, 2, 1);
        break;
    }
    case 3:     /* durch die Wolken */
        wolken_hg(o_ms * 0.06f);
        for (i = 0; i < 4; i++) { int y = (int)(t * 60 + i * 80) % 280 - 40; wolke_var((i * 97 + 30) % 320, y, 60 + (i & 1) * 24, 0, i); }
        rakete_zeichnen(160, 100, 0, 2, 1);
        break;
    case 4:     /* die Erde wird klein */
        weltraum_hg(o_ms * 0.01f);
        erde_zeichnen(170, 150 + (int)(a * 30), 110 - (int)(a * 70));
        rakete_zeichnen(-30 + (int)(a * 380), 70 - (int)(a * 20), 1, 1, 1);
        break;
    case 5:     /* Kosmo winkt durchs Fenster */
        weltraum_hg(o_ms * 0.03f);
        kosmo_zeichnen(160, 150, 2, (tick_nr / 12) & 1 ? 2 : 0, 0, 1);
        o_fenster(160, 94, 70);
        break;
    case 6: {   /* die Erde wird zur Murmel */
        float w = t * 0.35f, ex = 160 + cosf(w) * 120, ey = 96 + sinf(w) * 34;
        weltraum_hg(o_ms * 0.005f);
        if (sinf(w) < 0) rakete_zeichnen((int)ex, (int)ey, 1, 1, 0);
        erde_zeichnen(160, 96, 46);
        leuchten(160, 96, 60, L_KALT, 1);
        if (sinf(w) >= 0) rakete_zeichnen((int)ex, (int)ey, 1, 1, 0);
        break;
    }
    case 7:     /* Saturn ohne Ringe */
        weltraum_hg(o_ms * 0.01f);
        saturn_zeichnen(220, 96, 46, 0.0f, -1, 0);
        rakete_zeichnen(-20 + (int)(a * 130), 90, 1, 1, 1);
        break;
    case 8:     /* Freunde: in der Sternwarte */
        sternwarte_hg();
        saturn_zeichnen(60, 106, 20, 0.0f, -1, 1);
        knopf_zeichnen(250, 172, 0, 0, 0);
        kosmo_zeichnen(160, 168, 1, 0, 0, 1);
        merle_astronaut(100, 168, 4, 0);
        break;
    case 9:     /* Komet */
        weltraum_hg(o_ms * 0.05f);
        komet_zeichnen(330 - (int)(a * 420), 20 + (int)(a * 120));
        rakete_zeichnen(100, 110 + (int)(sinf(t * 2.0f) * 6), 1, 1, 1);
        break;
    case 10:    /* Moehrenkruemel im Sternenlicht */
        weltraum_hg(o_ms * 0.02f);
        for (i = 0; i < 9; i++) { int kx = 180 + i * 18 + (int)(sinf(t + i) * 3), ky = 90 + (int)(sinf(t * 0.8f + i * 0.7f) * 8); fkreis(kx, ky, 1, F_KAROTTE); }
        moehre_zeichnen(150, 92 + (int)(sinf(t * 1.3f) * 5));
        leuchten(150, 92, 16, L_WARM, 1);
        if ((ztimer / 8) % 5 == 0) glitzer(150, 92, 1);
        rakete_zeichnen(-30 + (int)(a * 120), 130, 1, 1, 0);
        break;
    case 11:    /* der Mond kommt naeher */
        mondnah_hg(o_ms * 0.01f);
        rakete_zeichnen(160, 40 + (int)(a * 60), 0, 1, 1);
        break;
    case 12: {  /* auf dem Mond spazieren */
        float kam = t * 20;
        mond_hg(kam);
        merle_astronaut(110, 170, (tick_nr / 12) & 1, 0);
        kosmo_zeichnen(80, 170, 1, 0, 0, 0);
        schatten_weich(120, 171, 9, 2); schatten_weich(80, 171, 8, 2);
        break;
    }
    case 13: {  /* Saturn bekommt die Ringe zurueck */
        float r = a * 1.6f;
        weltraum_hg(o_ms * 0.01f);
        saturn_zeichnen(160, 96, 48, r > 1.0f ? 1.0f : r, -1, r > 0.6f ? 2 : 1);
        break;
    }
    case 14:    /* Luno in der Hoehle */
        hoehle_hg(0);
        luno_zeichnen(200, 172, 1, 0, 0, 2);
        kosmo_zeichnen(150, 172, 1, 0, 0, 1);
        merle_astronaut(100, 172, 4, 0);
        break;
    case 15: case 17:   /* Merle sitzt auf dem Mond und schaut zur Erde */
        o_mondsitz();
        break;
    case 16:    /* das Dorf schlaeft */
        dorf_hg(0);
        tab_bild(L_DUNKEL2, 16);
        tab_bild(L_DUNKEL2, 16);
        tab_bild(L_KALT, 12);
        sternenhimmel(0, 0, 100, 64);
        for (i = 0; i < 6; i++) { int x = 30 + i * 52, y = 150 + (i & 1) * 4; px(x, y, F_GELB); px(x + 1, y, F_GELB); leuchten(x, y, 6, L_WARM, 1); }
        mond_klein(270, 34, 12);
        break;
    case 18:    /* Party auf dem Mond */
        mond_hg(0);
        saturn_zeichnen(140, 64, 18, 1.0f, -1, 2);
        for (i = 0; i < 5; i++) { int x = 30 + i * 70; linie(x, BALKEN + 4, x + 70, BALKEN + 10, F_SCHNEE3); fellipse(x + 35, BALKEN + 9, 3, 4, (i + tick_nr / 20) & 1 ? F_GELB : F_PINK); leuchten(x + 35, BALKEN + 9, 6, L_WARM, 1); }
        o_figuren_reihe(176, 1);
        break;
    case 19:    /* Gruppenbild */
        mond_hg(0);
        saturn_zeichnen(120, 62, 20, 1.0f, -1, 2);
        o_figuren_reihe(176, 0);
        if (ztimer % 30 == 0) konfetti(10);
        break;
    case 20:    /* Gute Nacht, du Erde */
        weltraum_hg(o_ms * 0.004f);
        erde_zeichnen(110, 110, 40 - (int)(a * 20));
        rakete_zeichnen(150 + (int)(a * 200), 100 - (int)(a * 70), 1, 1, 0);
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
            if (y > BALKEN - 4 && y < BALKEN_U) text_mitte(y, ABSPANN[i], i == 0 ? F_GELB : i == 2 || i == 10 || i == 13 ? F_SCHNEE2 : F_WEISS, 1);
        }
        if (y0 + i * 18 < 70) text_mitte(80, "Ende", F_GELB, 3);
        break;
    }
    }
    teilchen_zeichnen();
    /* Kinobalken und Untertitel */
    rechteck(0, 0, W, BALKEN, F_SCHWARZ);
    rechteck(0, BALKEN_U, W, H - BALKEN_U, F_SCHWARZ);
    for (i = 0; i < OUTRO_ZEILEN; i++)
        if (o_ms >= OUTRO_ZEILE[i].von && o_ms < OUTRO_ZEILE[i].bis) {
            text_mitte(BALKEN_U + 1, OUTRO_ZEILE[i].a, F_SCHNEE2, 1);
            text_mitte(BALKEN_U + 17, OUTRO_ZEILE[i].b, F_SCHNEE2, 1);
        }
    if (o_ms < 6000) text(W - 132, 4, "Esc = überspringen", F_GRAU, 1);
}
