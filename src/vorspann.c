/* Vorspann: kurzer Film vor dem Titelbild (ca. 40 s, laeuft zur Titelmusik).
   Erzaehlt ohne Worte, worum es geht: Saturn verliert seine Ringe, auf der Erde schaut Merle
   in den Nachthimmel, Kosmo und die Rakete warten - dann fliegt der Titel herein.
   Enter, Esc oder Klick: sofort zum Titel. */

#define V_LAENGE 40000
static long v_ms;

static void vorspann_start(void)
{
    teilchen_weg();
    wechsel(Z_VORSPANN);
    musik_wahl(0);
    v_ms = 0;
}

/* Ringstuecke fliegen auseinander (Pseudo-3D: sie kommen auf uns zu und werden groesser) */
static void v_ringstuecke(int cx, int cy, float f)
{
    int i;
    for (i = 0; i < 9; i++) {
        float w = i * 0.698f + 0.3f, z = 1.0f - f * (0.6f + (i % 3) * 0.15f);
        int x, y, s, k;
        if (z < 0.08f) continue;
        x = cx + (int)(cosf(w) * (66.0f + f * 90.0f / z));          /* starten am Ring, fliegen nach aussen */
        y = cy + (int)(sinf(w) * (14.0f + f * 50.0f / z));
        if (abs(x - cx) < 46 && abs(y - cy) < 44) continue;          /* nie vor Saturns Gesicht */
        s = 2 + (int)(1.5f / z);
        if (s > 9) s = 9;
        for (k = -s; k <= s; k++) {     /* kleines gebogenes Goldstueck */
            int yy = y + k * k / (s + 2);
            fkreis(x + k, yy, s / 3 + 1, F_LINIE);
        }
        for (k = -s + 1; k < s; k++) {
            int yy = y + k * k / (s + 2);
            fkreis(x + k, yy, s / 3, (k + 20) % 4 < 2 ? F_GOLD : F_GELB);
        }
        if ((tick_nr + i * 7) % 20 < 3) glitzer(x, y, 1);
    }
}

/* Titelbuchstaben fliegen einzeln aus der Tiefe herein */
static void v_titel(float t)
{
    static const char *const Z1 = "Merles", *const Z2 = "Weltraumreise";
    int n1 = (int)strlen(Z1), n2 = (int)strlen(Z2), i;
    char c[2] = {0, 0};
    for (i = 0; i < n1 + n2; i++) {
        float lt = t - i * 0.12f;
        int gross = i < n1 ? 4 : 3, zx, zy, x, y, sk;
        if (lt <= 0) continue;
        if (i < n1) { zx = 160 - n1 * 16 + i * 32 + 16; zy = 56; c[0] = Z1[i]; }
        else { zx = 160 - n2 * 12 + (i - n1) * 24 + 12; zy = 100; c[0] = Z2[i - n1]; }
        if (lt < 0.5f) {                                   /* faellt aus der Tiefe: klein und von der Mitte her */
            float q = lt / 0.5f;
            sk = 1 + (int)(q * (gross - 1));
            x = 160 + (int)((zx - 160) * q); y = 90 + (int)((zy - 90) * q);
        } else { sk = gross; x = zx; y = zy + (int)(sinf((t - i * 0.2f) * 3.0f) * 2); }
        text_bei(x + 2, y + 2, c, F_LINIE, sk);
        text_bei(x, y, c, i < n1 ? F_PINK : F_GELB, sk);
    }
}

/* Dorf bei Nacht hinter dem Huegel: richtige Haeuser aus dem Ballon-Dorf, abgedunkelt,
   die Fenster leuchten warm. Die Hauswaende stehen hinter der Huegelkante, nichts schwebt. */
static int v_kamm(int x) { float q = (x - 250) / 220.0f; return 228 - (int)(78 * sqrtf(fmaxf(0.0f, 1.0f - q * q))); }
static void v_nachtdorf(void)
{
    static const short HX[6] = {172, 196, 222, 248, 270, 294}, HW[6] = {18, 16, 20, 14, 18, 16}, HH[6] = {14, 12, 15, 12, 14, 12};
    static const unsigned char DACH[6] = {F_ROT, F_HOLZ2, F_ROT, F_ROT, F_HOLZ2, F_ROT};
    int i, x, y;
    memcpy(mn_rette, fb, sizeof mn_rette);
    for (i = 0; i < 5; i++) { int tx = 186 + i * 27; fellipse(tx, v_kamm(tx) - 6, 5, 9, F_TANNE); }     /* Baeume hinter den Haeusern */
    for (i = 0; i < 6; i++) {
        haus_wand = i & 1 ? F_HELLBRAUN : F_WEISS; haus_fachwerk = i == 4;
        haus(HX[i], v_kamm(HX[i] + HW[i] / 2) + 2, HW[i], HH[i], DACH[i], i == 2);
    }
    haus_wand = haus_fachwerk = -1;
    for (y = 60; y < 166; y++)                  /* nachtblau: nur was neu gezeichnet wurde */
        for (x = 160; x < W; x++)
            if (fb[y * W + x] != mn_rette[y * W + x]) fb[y * W + x] = ltab[L_DUNKEL2][fb[y * W + x]];
    for (i = 0; i < 6; i++) {                   /* Fenster leuchten warm, eins geht ab und zu aus */
        int gy = v_kamm(HX[i] + HW[i] / 2) + 2, k;
        for (k = 0; k < 2; k++) {
            int fx = k ? HX[i] + HW[i] - 7 : HX[i] + 3, fy = gy - HH[i] + 3;
            if (HW[i] <= 11 || (i * 3 + k + v_ms / 1700) % 7 == 0) continue;
            rechteck(fx + 1, fy + 1, 2, 2, F_GELB);
        }
    }
    /* Huegel davor, mit hellerer Kante im Mondlicht */
    for (x = 0; x < W; x++) {
        int t = v_kamm(x);
        if (x < 150) { float q = (x - 60) / 150.0f; int t2 = 214 - (int)(70 * sqrtf(fmaxf(0.0f, 1.0f - q * q))); if (t2 < t) t = t2; }
        vlinie(x, t, 165, F_TANNE2); px(x, t, F_TANNE);
    }
}

static void vorspann_zeichnen(void)
{
    float t = v_ms / 1000.0f;
    int i;
    if (v_ms < 4000) {                         /* Sterne gehen auf */
        rechteck(0, 0, W, H, F_DUNKEL);
        sterne3d(160, 100, 0.002f + t * 0.001f, 0);
        if (v_ms > 1000) text_mitte(92, "Ein Weltraum-Abenteuer", F_SCHNEE3, 1);
        if (v_ms > 2000) text_mitte(108, "für Merle", F_SCHNEE2, 1);
    } else if (v_ms < 10000) {                 /* Flug durch die Sterne zum Saturn */
        float f = (v_ms - 4000) / 6000.0f;
        rechteck(0, 0, W, H, F_DUNKEL);
        weltraum_hg(v_ms * 0.01f);
        sterne3d(160, 96, 0.012f * (1.2f - f), 1);
        saturn_zeichnen(160, 96, 6 + (int)(f * f * 34), 1.0f, -1, 2);
    } else if (v_ms < 16000) {                 /* die Ringe zerspringen, Saturn wird traurig */
        float f = (v_ms - 10000) / 6000.0f, ringe = f < 0.25f ? 1.0f : f > 0.45f ? 0.0f : 1.0f - (f - 0.25f) / 0.2f;
        weltraum_hg(v_ms * 0.01f);
        saturn_zeichnen(160, 96, 40, ringe, -1, f > 0.5f ? 0 : 2);
        if (f > 0.25f) v_ringstuecke(160, 96, (f - 0.25f) / 0.75f);
        if (f > 0.2f && f < 0.3f) for (i = 0; i < 3; i++) linie(60 + i * 90, 60, 160, 96, F_WEISS);   /* Knall */
        if (f > 0.6f) {                         /* eine Traene */
            int ty = 100 + (int)(fmodf(t * 18.0f, 20.0f));
            fellipse(144, ty, 2, 3, F_BLAU); px(144, ty - 1, F_WEISS);
        }
    } else if (v_ms < 22000) {                 /* weit weg: die Erde */
        float f = (v_ms - 16000) / 6000.0f;
        rechteck(0, 0, W, H, F_DUNKEL);
        sternenhimmel(v_ms * 0.01f, 0, H, 64);
        globus(160, 100, 20 + (int)(f * 50), v_ms / 6000.0f, 0);
        if (f > 0.5f) { long z = (v_ms - 19000) % 3000; if (z < 600) { int x = 220 - (int)(z / 5), y = 40 + (int)(z / 20); for (i = 0; i < 12; i++) px(x + i * 2, y - i, i < 3 ? F_WEISS : F_SCHNEE3); } }
    } else if (v_ms < 29000) {                 /* zu Hause: Merle schaut in den Nachthimmel */
        float f = (v_ms - 22000) / 7000.0f;
        int y;
        rechteck(0, 0, W, H, F_DUNKEL);
        weltraum_hg(v_ms * 0.002f);                                   /* Milchstrasse ueber dem Dorf */
        sternenhimmel(v_ms * 0.003f, 0, 150, 80);
        for (y = 0; y < 3; y++) {               /* Sternschnuppen */
            long z = (v_ms + y * 1900) % 2600;
            if (z < 500) { int x = 260 - (int)(z / 4) - y * 50, yy = 30 + y * 12 + (int)(z / 18); for (i = 0; i < 12; i++) px(x + i * 2, yy - i, i < 3 ? F_WEISS : F_SCHNEE3); }
        }
        v_nachtdorf();
        merle_jacke = 1;                        /* zu Hause noch in ihrer Leo-Jacke */
        merle_profil(110, 100 - (int)(f * 4), f > 0.55f ? 1 : 0, f > 0.8f ? 2 : 0, 0);
        merle_jacke = 0;
    } else if (v_ms < 34000) {                 /* Kosmo winkt, die Rakete wartet */
        float f = (v_ms - 29000) / 5000.0f;
        weltraum_hg(v_ms * 0.004f);
        boden3d(0, 128, H, 64.0f + f * 40.0f, 0.0f);
        rakete_zeichnen(228, 120, 0, f > 0.7f, 1);
        kosmo_zeichnen(110 - (int)((1.0f - f) * 30), 160, 2, (tick_nr / 10) & 1 ? 2 : 0, 1, 1);
    } else {                                    /* der Titel fliegt herein */
        float f = (v_ms - 34000) / 1000.0f;
        rechteck(0, 0, W, H, F_DUNKEL);
        weltraum_hg(v_ms * 0.01f);
        sterne3d(160, 90, 0.006f, 1);
        v_titel(f);
        if (f > 3.0f) text_mitte(150, "Teil 2", F_SCHNEE2, 1);
    }
    teilchen_zeichnen();
    /* Kinobalken */
    rechteck(0, 0, W, BALKEN, F_SCHWARZ);
    rechteck(0, BALKEN_U, W, H - BALKEN_U, F_SCHWARZ);
    text_mitte(BALKEN_U + 12, "Enter = überspringen", F_GRAU, 1);      /* mitten im unteren Balken, weit weg vom Bildrand */
}

/* 1 = fertig (zum Titel) */
static int vorspann_tick(int abbruch)
{
    v_ms = (long)ztimer * 1000 / TICKS;
    pal_hell = v_ms < 1500 ? (int)(v_ms * 64 / 1500) : 64;
    if (v_ms > V_LAENGE - 800) pal_hell = (int)((V_LAENGE - v_ms) * 64 / 800);
    if (pal_hell < 0) pal_hell = 0;
    if (v_ms > 10000 && v_ms < 10100 && ztimer % 3 == 0) ton(T_PUFF);
    if (abbruch || v_ms >= V_LAENGE) { pal_hell = 64; return 1; }
    return 0;
}
