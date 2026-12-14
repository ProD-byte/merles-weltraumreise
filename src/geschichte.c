/* Merles Weltraumreise – Erzaehlszenen (wird in spiel.c eingebunden).
   Wer spricht, bewegt lippensynchron den Mund: zu jeder Aufnahme SPRnn.RAW gibt es SPRnn.LIP
   mit 30 Mundformen pro Sekunde. Ohne Aufnahme bewegt sich der Mund nach den Buchstaben. */

#define LIPMAX 1500
static unsigned char g_lip[LIPMAX];
static int g_lip_n, g_stimme, g_ende_zeit;
static int sprecher_mund;
static int g_szene, g_satz, g_timer, g_phase, g_pt, g_ende_timer;

static int satz_suchen(int szene, int ab)
{
    int i;
    for (i = ab; i < SAETZE_N; i++) if (saetze[i].szene == szene) return i;
    return -1;
}
static int satz_zufall(int szene)
{
    int i, n = 0, k;
    for (i = 0; i < SAETZE_N; i++) if (saetze[i].szene == szene) n++;
    if (!n) return -1;
    k = zuf(n);
    for (i = 0; i < SAETZE_N; i++) if (saetze[i].szene == szene && k-- == 0) return i;
    return -1;
}
/* Mundformen aus dem Text raten (wenn es keine Aufnahme gibt) */
static void lip_aus_text(const char *t)
{
    int n = 0;
    while (*t && n < LIPMAX - 10) {
        int c = zeichen(&t), m, k;
        if (c >= 'a' && c <= 'z') c -= 32;
        switch (c) {
        case 'A': case 0x84: case 0x8E: m = 2; break;
        case 'O': case 'U': case 0x94: case 0x81: case 0x99: case 0x9A: m = 3; break;
        case 'E': case 'I': m = 4; break;
        case 'S': case 'F': case 'Z': case 'C': case 0xE1: m = 5; break;
        case 'M': case 'B': case 'P': m = 0; break;
        case ' ': m = 1; break;
        case '.': case '!': case '?': case ',': case ':': m = 0; break;
        default: m = 1;
        }
        for (k = 0; k < ((c == '.' || c == '!' || c == '?') ? 8 : (c == ',' ? 5 : 3)); k++) g_lip[n++] = (unsigned char)m;
    }
    g_lip_n = n;
}
/* Aufnahme und Mundformen laden; extra = Lesezeit ohne Aufnahme */
static void satz_laden(int i, int extra)
{
    char name[16];
    FILE *f;
    g_stimme = stimme_spielen(saetze[i].nr);
    g_lip_n = 0;
    if (g_stimme) {
        sprintf(name, "SPR%02d.LIP", saetze[i].nr);
        if ((f = fopen(name, "rb")) != NULL) { g_lip_n = (int)fread(g_lip, 1, LIPMAX, f); fclose(f); }
    }
    if (!g_lip_n) lip_aus_text(saetze[i].text);
    g_ende_zeit = g_stimme ? 0 : g_lip_n * 2 + extra;
}
/* Mundform jetzt; 0 = Satz zu Ende */
static int mund_jetzt(int timer, int *mund)
{
    int b;
    if (g_stimme) {
        long p = stimme_pos();
        if (p < 0) { *mund = 0; return 0; }
        b = (int)(p * 30 / RATE);
    } else {
        b = timer / 2;
        if (timer >= g_ende_zeit) { *mund = 0; return 0; }
    }
    *mund = b < g_lip_n ? g_lip[b] : 0;
    return 1;
}

/* ---------- Sprechblase ---------- */
static const char *const SPRECHER_NAME[5] = {"Orion", "Kosmo", "Saturn", "Luno", "Erzähler"};
static const int SPRECHER_FARBE[5] = {F_BLAU, F_ORANGE, P_SATURN + 6, F_PINK, P_GOLD + 3};
static int umbrechen(const char *text, char zeile[6][44], int breite)
{
    int n = 0, len = 0;
    const char *s = text, *wort;
    zeile[0][0] = 0;
    while (*s && n < 6) {
        int wl = 0, wb = 0;
        const char *p;
        while (*s == ' ') s++;
        if (!*s) break;
        wort = s;
        while (*s && *s != ' ') { s++; wb++; }
        for (p = wort; p < s;) { zeichen(&p); wl++; }
        if (len + (len ? 1 : 0) + wl > breite) { n++; if (n >= 6) break; zeile[n][0] = 0; len = 0; }
        if (len) { strcat(zeile[n], " "); len++; }
        strncat(zeile[n], wort, (size_t)wb);
        len += wl;
    }
    if (n < 6 && zeile[n][0]) n++;
    return n;
}
/* Blase unten (unten = 1) oder oben; zipfel_x < 0: ohne Zipfel (Erzaehler) */
static void sprechblase(const char *text, int wer, int zipfel_x, int zipfel_y, int unten)
{
    char zeile[6][44];
    int n = umbrechen(text, zeile, 36), i, h = n * 16 + 6, y0 = unten ? 195 - h : 17, nb;
    int bg = wer == WER_ERZAEHLER ? F_SCHNEE2 : F_WEISS;
    rechteck(10, y0 + 2, W - 16, h, F_LINIE);
    rechteck(8, y0, W - 16, h, bg);
    rahmen(8, y0, W - 16, h, F_LINIE);
    nb = textbreite(SPRECHER_NAME[wer], 1) + 8;
    rechteck(14, y0 - 14, nb, 15, F_LINIE);
    rechteck(15, y0 - 13, nb - 2, 14, SPRECHER_FARBE[wer]);
    text_roh(18, y0 - 15, SPRECHER_NAME[wer], F_WEISS, 1);
    if (zipfel_x >= 0 && unten) {
        int l = 8;
        for (i = 0; i < l; i++) rechteck(zipfel_x - i, y0 - l + i + 1, 2 * i + 1, 1, bg);
        linie(zipfel_x - l, y0, zipfel_x, y0 - l, F_LINIE);
        linie(zipfel_x + l, y0, zipfel_x, y0 - l, F_LINIE);
    } else if (zipfel_x >= 0) {     /* Zipfel nach unten zum Sprecher */
        int yb = y0 + h - 1, l = zipfel_y - yb - 2, zx = zipfel_x < 30 ? 30 : zipfel_x > W - 30 ? W - 30 : zipfel_x;
        if (l > 12) l = 12;
        if (l > 3) {
            for (i = 0; i < l; i++) rechteck(zx - (l - i) / 2, yb + i, (l - i) / 2 * 2 + 1, 1, bg);
            linie(zx - l / 2, yb, zx, yb + l, F_LINIE); linie(zx + l / 2, yb, zx, yb + l, F_LINIE);
        }
    }
    for (i = 0; i < n; i++) text_roh(16, y0 + 3 + i * 16, zeile[i], F_LINIE, 1);
}

/* ---------- Funkbild: kleiner Bildschirm oben rechts mit Orion oder Saturn ---------- */
static unsigned char fb_rette[W * H];
static void funkbild(int wer, int mund, int redet)
{
    int x0 = 226, y0 = 80, w = 88, h = 60, y;
    memcpy(fb_rette, fb, sizeof fb_rette);
    rechteck(x0, y0, w, h, P_HIMMEL + 2);
    if (wer == WER_ORION) knopf_zeichnen(x0 + 46, y0 + 128, mund, redet, 0);
    else saturn_zeichnen(x0 + 44, y0 + 34, 22, 0.0f, mund, 0);
    for (y = 0; y < h; y += 2) { int x; for (x = 0; x < w; x += 3) if (((x + y + (int)tick_nr) % 13) == 0) px(x0 + x, y0 + y, P_HIMMEL + 30); }
    /* ausserhalb des Fensters wiederherstellen */
    for (y = 0; y < H; y++) {
        if (y < y0 || y >= y0 + h) memcpy(fb + y * W, fb_rette + y * W, W);
        else { memcpy(fb + y * W, fb_rette + y * W, (size_t)x0); memcpy(fb + y * W + x0 + w, fb_rette + y * W + x0 + w, (size_t)(W - x0 - w)); }
    }
    rahmen(x0 - 1, y0 - 1, w + 2, h + 2, F_LINIE);
    rahmen(x0 - 2, y0 - 2, w + 4, h + 4, F_GRAU);
    rahmen(x0 - 3, y0 - 3, w + 6, h + 6, F_LINIE);
    {   /* Schild "FUNK" als Reiter oben auf dem Rahmen, mit blinkender Lampe */
        int an = (tick_nr / 20) & 1;
        int ty = y0 + h + 2;            /* unter dem Rahmen: oben liegt oft die Sprechblase */
        rechteck(x0 - 3, ty, 52, 15, F_LINIE);
        rechteck(x0 - 2, ty, 50, 14, F_GRAU2);
        text_roh(x0 + 2, ty - 2, "FUNK", F_WEISS, 1);
        fkreis(x0 + 41, ty + 6, 3, F_LINIE); fkreis(x0 + 41, ty + 6, 2, an ? F_ROT : F_DUNKEL);
        if (an) px(x0 + 40, ty + 5, F_WEISS);
    }
}

/* ---------- Buehnen ---------- */
enum { BG_WELTALL, BG_STERNWARTE, BG_DORF, BG_WOLKEN, BG_BERG, BG_MONDNAH, BG_MOND, BG_HOEHLE };
typedef struct { int bg, musik, merle_x, kosmo_x, knopf_x, luno_x, saturn_x, saturn_y, saturn_r, funk; } Buehne;
/* x = 0: nicht da; funk: wer im Funkbild erscheint (-1 = keiner) */
static const Buehne BUEHNE[SZ_SCHLUSS + 1] = {
    /* maerchen  */ {BG_WELTALL, 10, 0, 0, 0, 0, 170, 86, 44, -1},
    /* anfang    */ {BG_STERNWARTE, 7, 70, 116, 236, 0, 0, 0, 0, -1},
    /* ballon    */ {BG_DORF, 1, 0, 0, 0, 0, 0, 0, 0, -1},     /* Kosmo sitzt schon mit Merle im Korb */
    /* wolken    */ {BG_WOLKEN, 2, 0, 0, 0, 0, 0, 0, 0, WER_ORION},
    /* rakete    */ {BG_BERG, 3, 104, 130, 0, 0, 0, 0, 0, WER_ORION},
    /* weltall   */ {BG_WELTALL, 4, 0, 0, 0, 0, 0, 0, 0, -1},
    /* saturn    */ {BG_WELTALL, 5, 0, 0, 0, 0, 210, 124, 50, -1},
    /* landung   */ {BG_MONDNAH, 4, 0, 0, 0, 0, 0, 0, 0, WER_ORION},
    /* mond      */ {BG_MOND, 6, 110, 156, 0, 0, 0, 0, 0, -1},
    /* hoehle    */ {BG_HOEHLE, 8, 60, 104, 0, 180, 0, 0, 0, WER_ORION},
    /* rueckgabe */ {BG_WELTALL, 5, 0, 0, 0, 0, 210, 122, 44, -1},
    /* party     */ {BG_MOND, 9, 90, 140, 0, 200, 0, 0, 0, WER_ORION},
    /* schluss   */ {BG_WELTALL, 10, 0, 0, 0, 0, 0, 0, 0, -1},
};
static float g_ringe;          /* Saturnringe in der Szene (0..1) */
static int g_luno_ring;        /* Luno hat seinen kleinen Ring bekommen */
static float g_hase_x;         /* Maerchen: Schatten mit langen Ohren huscht mit den Ringen davon */

static void geschichte_start(int szene)
{
    g_szene = szene; g_satz = -1; g_timer = 0; g_phase = 0; g_pt = 0; g_ende_timer = 0;
    g_ringe = szene == SZ_MAERCHEN ? 1.0f : 0.0f;
    g_luno_ring = 0; g_hase_x = -1;
    pal_hell = 0;
    teilchen_weg();
    musik_wahl(BUEHNE[szene].musik);
    musik_lautstaerke(70);
    wechsel(Z_GESCHICHTE);
}

static int g_sprecher(void) { return g_satz >= 0 && g_phase == 1 ? saetze[g_satz].wer : -1; }

static int geschichte_tick(const Eingabe *e)
{
    int ok = gedrueckt(e->ok, alt.ok) || klick;
    g_pt++; g_timer++;
    if (gedrueckt(e->zurueck, alt.zurueck)) { stimme_stop(); g_phase = 3; g_pt = 0; }
    switch (g_phase) {
    case 0:     /* einblenden */
        pal_hell = g_pt * 2 > 64 ? 64 : g_pt * 2;
        if (g_pt > 40) { g_phase = 1; g_satz = satz_suchen(g_szene, 0); if (g_satz >= 0) satz_laden(g_satz, 90); g_timer = 0; }
        break;
    case 1: {
        int m;
        if (g_satz < 0) { g_phase = 2; g_pt = 0; break; }
        if (mund_jetzt(g_timer, &m)) sprecher_mund = m;
        else { sprecher_mund = 0; g_ende_timer++; }
        /* Ereignisse zu bestimmten Saetzen */
        if (saetze[g_satz].nr == 3 && g_timer > 60) {
            if (g_hase_x < 0) g_hase_x = 120;
            g_ringe -= 0.006f; if (g_ringe < 0) g_ringe = 0;
            g_hase_x -= 0.7f;
        }
        if (saetze[g_satz].nr == 33) { g_ringe += 0.004f; if (g_ringe > 1) g_ringe = 1; if (g_timer % 9 == 0 && g_ringe < 1) glitzer(150 + zuf(120), 70 + zuf(30), 3); }
        if (saetze[g_satz].nr == 34 && g_timer == 200) { g_luno_ring = 1; glitzer(70, 150, 20); ton(T_RING); }
        if (saetze[g_satz].nr == 5 && g_timer == 30) ton(T_FUNK);
        if (g_szene == SZ_PARTY && g_timer % 45 == 0) { feuerwerk_rakete(40 + zuf(240), 20 + zuf(60)); }
        if ((ok && g_timer > 15) || g_ende_timer > 30 || (spiel_auto && g_timer > 60)) {
            int n;
            stimme_stop();
            n = satz_suchen(g_szene, g_satz + 1);
            if (saetze[g_satz].nr == 3) g_ringe = 0;
            if (saetze[g_satz].nr == 33) g_ringe = 1;
            if (saetze[g_satz].nr == 34) g_luno_ring = 1;
            if (n < 0) { g_phase = 2; g_pt = 0; g_satz = -1; }
            else { g_satz = n; satz_laden(n, 90); g_timer = 0; g_ende_timer = 0; }
        }
        break;
    }
    case 2:     /* kurz nachklingen */
        if (g_pt > 40 || ok) { g_phase = 3; g_pt = 0; }
        break;
    default:    /* ausblenden */
        pal_hell = 64 - g_pt * 3;
        if (pal_hell <= 0) { pal_hell = 64; return 1; }
        break;
    }
    return 0;
}

static void geschichte_zeichnen(void)
{
    const Buehne *b = &BUEHNE[g_szene];
    int wer = g_sprecher(), mund = sprecher_mund, zx = -1, zy = 0;
    int i;
    float t = (float)tick_nr;
    rk_fenster_leer = b->merle_x != 0;          /* steht Merle im Bild, ist das Raketenfenster leer */
    switch (b->bg) {
    case BG_WELTALL: weltraum_hg(t * 0.15f); break;
    case BG_STERNWARTE: sternwarte_hg(); saturn_zeichnen(60, 106, 20, 0.0f, wer == WER_SATURN ? mund : -1, 0); break;
    case BG_DORF: dorf_hg(0); break;
    case BG_WOLKEN: wolken_hg(t * 0.3f); break;
    case BG_BERG: berg_hg(250); break;
    case BG_MONDNAH: mondnah_hg(t * 0.1f); break;
    case BG_MOND: mond_hg(t * 0.2f); break;
    default: hoehle_hg(g_szene == SZ_HOEHLE); break;
    }
    /* Szenen-Bilder */
    switch (g_szene) {
    case SZ_MAERCHEN:
        if (g_hase_x > 0) {     /* nur ein Schatten mit langen Ohren */
            int hx = (int)g_hase_x, hy = 98 - (int)fabsf(sinf(t * 0.15f) * 10), k;
            for (k = 1; k < 9; k++) { int ex = hx - k * 11, ey = 98 + (k & 1) * 3; if ((tick_nr / 6 + k) % 3) { px(ex, ey, F_WEISS); px(ex - 1, ey, P_EIS + 6); px(ex + 1, ey, P_EIS + 6); px(ex, ey - 1, P_EIS + 6); px(ex, ey + 1, P_EIS + 6); } }   /* Spur aus Eisbroeckchen */
            fellipse(hx, hy, 8, 7, F_GRAU2); fellipse(hx - 3, hy - 12, 3, 8, F_GRAU2); fellipse(hx + 3, hy - 12, 3, 8, F_GRAU2);   /* heller Rand im Sternenlicht */
            fellipse(hx, hy, 7, 6, F_LINIE); fellipse(hx - 3, hy - 12, 2, 7, F_LINIE); fellipse(hx + 3, hy - 12, 2, 7, F_LINIE);
            for (k = 0; k < 3; k++) kreislinie(hx + 12, hy - 2, 6 + k, k == 1 ? P_GOLD + 6 : P_EIS + 5 + k);
        }
        break;
    case SZ_BALLON: ballon_zeichnen(120, 124, (tick_nr / 30) & 1, 0); zx = 128; zy = 96; break;
    case SZ_WOLKEN: ballon_zeichnen(120, 104 + (int)(sinf(t * 0.03f) * 4), (tick_nr / 40) % 3 == 0, 0); zx = 126; zy = 76; break;
    case SZ_RAKETE: rakete_zeichnen(150, 100, 0, 0, 1); break;   /* links vom Funkbild, gut sichtbar */
    case SZ_WELTALL:
        for (i = 0; i < 3; i++) asteroid_zeichnen(330 - (int)fmodf(t * (0.4f + i * 0.15f) + i * 120, 380), 60 + i * 38, 9 + i * 3, (int)tick_nr + i * 40);   /* die Steine, von denen Kosmo spricht */
        rakete_zeichnen(120 + (int)(sinf(t * 0.02f) * 10), 110, 1, 1, 1); zx = 120; zy = 96; break;
    case SZ_SATURN: rakete_zeichnen(70, 120 + (int)(sinf(t * 0.03f) * 4), 1, 1, 0); break;
    case SZ_LANDUNG: rakete_zeichnen(140, 116 + (int)(sinf(t * 0.03f) * 3), 0, 1, 1); zx = 140; zy = 84; break;
    case SZ_MOND:
        rakete_zeichnen(48, 140, 0, 0, 1);
        for (i = 0; i < 6; i++) { fellipse(190 + i * 18, 166 + (i & 1) * 3, 2, 1, P_MOND + 4); fellipse(193 + i * 18, 166 + (i & 1) * 3, 2, 1, P_MOND + 4); }
        fellipse(290, 158, 22, 14, P_MOND + 5); fellipse(286, 154, 18, 10, P_MOND + 7);
        if (g_satz >= 0 && saetze[g_satz].nr == 23) { int o = (int)(fabsf(sinf(t * 0.05f)) * 4); fellipse(282, 138 - o, 2, 7, F_WEISS); fellipse(290, 139 - o, 2, 7, F_WEISS); px(282, 136 - o, F_ROSA); px(290, 137 - o, F_ROSA); }
        break;
    case SZ_RUECKGABE:
        {   /* oben im Bild, damit der Erzaehlkasten unten nichts verdeckt: Luno fliegt auf seinem Mond neben der Rakete mit */
            int my = 116 + (int)(sinf(t * 0.04f) * 2);
            mond_klein(56, my, 18);
            if (g_luno_ring) { kreislinie(56, my, 23, P_EIS + 6); kreislinie(56, my, 24, P_GOLD + 6); }
            luno_zeichnen(56, my - 16, 1, wer == WER_LUNO ? mund : 0, wer == WER_LUNO, g_luno_ring ? 2 : 1);
            rakete_zeichnen(118, 96 + (int)(sinf(t * 0.03f + 1) * 3), 1, 0, 0);
            if (wer == WER_LUNO) { zx = 56; zy = my - 50; }
        }
        break;
    case SZ_PARTY:
        saturn_zeichnen(206, 82, 16, 1.0f, -1, 2);       /* frei am Himmel unter der Sprechblase, er feiert mit */
        rakete_zeichnen(40, 136, 0, 0, 1);
        {   /* Wimpelgirlande: durchhaengende Schnur mit bunten Dreiecken */
            static const int wf[5] = {F_ROT, F_GELB, F_HELLGRUEN, F_BLAU, F_PINK};
            int x, k = 0;
            /* von der Raketenspitze quer ueber die Berge bis zum rechten Rand */
            for (x = 46; x < W; x++) { int b = x - 46, y = 104 + b * (274 - b) / 1600; px(x, y, F_SCHNEE3); }
            for (x = 58; x < W; x += 16) {
                int b = x - 46, y = 105 + b * (274 - b) / 1600, c = wf[k++ % 5], j;
                for (j = 0; j < 9; j++) rechteck(x - 5 + j / 2, y + j, 11 - (j / 2) * 2, 1, j == 8 ? F_LINIE : c);
                px(x - 5, y, F_LINIE); px(x + 5, y, F_LINIE);
            }
        }
        break;
    case SZ_SCHLUSS:
        erde_zeichnen(60, 150, 40);
        mond_klein(240, 70, 26);
        kreislinie(240, 70, 32, P_EIS + 6); kreislinie(240, 70, 33, P_GOLD + 6);
        luno_zeichnen(240, 46, 1, 0, 0, 2);
        rakete_zeichnen(150 + (int)(g_pt * 0.1f) % 40, 110 - (int)(g_pt * 0.05f) % 20, 1, 1, 0);
        break;
    default: break;
    }
    /* Figuren */
    if (b->saturn_x) {
        int laune = g_szene == SZ_RUECKGABE ? (g_ringe > 0.9f ? 2 : 1) : (g_ringe > 0.5f ? 1 : 0);
        saturn_zeichnen(b->saturn_x, b->saturn_y, b->saturn_r, g_ringe, wer == WER_SATURN ? mund : -1, g_szene == SZ_MAERCHEN && g_ringe > 0.5f ? 2 : laune);
        if (wer == WER_SATURN) { zx = b->saturn_x; zy = b->saturn_y - b->saturn_r; }
    }
    if (b->knopf_x) { knopf_zeichnen(b->knopf_x, 186, wer == WER_ORION ? mund : 0, wer == WER_ORION, 0); if (wer == WER_ORION) { zx = b->knopf_x - 10; zy = 86; } }
    if (b->luno_x) {
        int froh = g_szene == SZ_PARTY ? 2 : (g_satz >= 0 && saetze[g_satz].nr >= 30) ? 1 : 0;
        luno_zeichnen(b->luno_x, 188, 2, wer == WER_LUNO ? mund : 0, wer == WER_LUNO, froh);
        if (wer == WER_LUNO) { zx = b->luno_x; zy = 96; }
    }
    if (b->merle_x) merle_astronaut(b->merle_x - 10, 188, g_szene == SZ_PARTY && (tick_nr / 20) & 1 ? 2 : 4, 0);
    if (b->kosmo_x) { kosmo_zeichnen(b->kosmo_x, 188, 1, wer == WER_KOSMO ? mund : 0, wer == WER_KOSMO, g_szene == SZ_PARTY || g_szene == SZ_ANFANG); if (wer == WER_KOSMO) { zx = b->kosmo_x; zy = 140; } }
    if (b->funk >= 0) {
        int fw = b->funk;
        if (wer != fw) fw = -1;     /* Funkbild nur, solange wirklich jemand von weit weg funkt */
        if (fw >= 0) { funkbild(fw, wer == fw ? mund : 0, wer == fw); if (wer == fw) { zx = 270; zy = 78; } }
    }
    if (wer == WER_SATURN && g_szene == SZ_ANFANG) { zx = 60; zy = 84; }
    teilchen_zeichnen();
    if (g_satz >= 0 && g_phase == 1) {
        sprechblase(saetze[g_satz].text, saetze[g_satz].wer, wer == WER_ERZAEHLER ? -1 : zx, zy, wer == WER_ERZAEHLER);
        if (g_timer > 15 && !g_stimme) text(W - 72, 2, "Enter \x1a", F_SCHNEE2, 1);
    }
}
static void geschichte_auto(Eingabe *e) { (void)e; }

/* ---------- Kosmo spricht an Stationen und waehrend der Etappen ---------- */
static int kosmo_satz = -1, kosmo_timer, kosmo_ende;
static void kosmo_sagt(int szene)
{
    int i = satz_zufall(szene);
    kosmo_satz = -1;
    if (i < 0) return;
    kosmo_satz = i; kosmo_timer = 0; kosmo_ende = 0;
    satz_laden(i, 60);
}
static void kosmo_tick(void)
{
    int m;
    if (kosmo_satz < 0) return;
    kosmo_timer++;
    if (mund_jetzt(kosmo_timer, &m)) sprecher_mund = m;
    else { sprecher_mund = 0; if (++kosmo_ende > 40) kosmo_satz = -1; }
}
/* Kosmo sitzt mit im Ballon/in der Rakete: normale Sprechblase oben, Zipfel zeigt zu Merle und Kosmo.
   Die Blase weicht auf die andere Seite aus, wenn die beiden darunter sind. */
static int ruf_sx = -1000, ruf_sy = -1000;
static void kosmo_ruf_zeichnen(void)
{
    char zeile[6][44];
    int n, i, w = 0, h, tx, rechts, nb, zx, y0 = 30, yb, rich, l;
    if (kosmo_satz < 0) return;
    n = umbrechen(saetze[kosmo_satz].text, zeile, 25);
    for (i = 0; i < n; i++) if (textbreite(zeile[i], 1) > w) w = textbreite(zeile[i], 1);
    h = n * 16 + 4;
    {   static int satz_alt = -1, seite;
        if (kosmo_satz != satz_alt) { satz_alt = kosmo_satz; seite = ruf_sx > -30 && ruf_sx < 14 + w + 34 && ruf_sy < y0 + h + 60; }
        rechts = seite;                         /* bleibt fuer den ganzen Satz gleich, springt nicht */
    }
    if (rechts) {               /* rechts schmaler umbrechen, damit links Platz fuer Merle bleibt */
        n = umbrechen(saetze[kosmo_satz].text, zeile, 19); w = 0;
        for (i = 0; i < n; i++) if (textbreite(zeile[i], 1) > w) w = textbreite(zeile[i], 1);
        h = n * 16 + 4;
    }
    tx = rechts ? W - 6 - (w + 10) : 6;
    rechteck(tx + 2, y0 + 2, w + 10, h, F_LINIE);                       /* Schatten */
    rechteck(tx, y0, w + 10, h, F_WEISS); rahmen(tx, y0, w + 10, h, F_LINIE);
    nb = textbreite(SPRECHER_NAME[WER_KOSMO], 1) + 8;                    /* Namensschild wie in der Geschichte */
    rechteck(tx + 6, y0 - 14, nb, 15, F_LINIE);
    rechteck(tx + 7, y0 - 13, nb - 2, 14, SPRECHER_FARBE[WER_KOSMO]);
    text_roh(tx + 10, y0 - 15, SPRECHER_NAME[WER_KOSMO], F_WEISS, 1);
    for (i = 0; i < n; i++) text_roh(tx + 5, y0 + 2 + i * 16, zeile[i], F_LINIE, 1);
    /* Zipfel nach unten, schraeg in Richtung der beiden */
    yb = y0 + h - 1;
    zx = ruf_sx < tx + 14 ? tx + 14 : ruf_sx > tx + w - 4 ? tx + w - 4 : ruf_sx;
    rich = ruf_sx < zx - 10 ? -1 : ruf_sx > zx + 10 ? 1 : 0;
    l = 9;
    for (i = 0; i < l; i++) { int b = (l - i) / 2, m = zx + rich * i * 2 / 3; rechteck(m - b, yb + i, 2 * b + 1, 1, F_WEISS); px(m - b - 1, yb + i, F_LINIE); px(m + b + 1, yb + i, F_LINIE); }
    px(zx + rich * l * 2 / 3, yb + l, F_LINIE);
}
