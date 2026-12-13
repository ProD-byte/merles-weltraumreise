/* Merles Weltraumreise – Hintergruende (wird in spiel.c eingebunden).
   Jede Funktion setzt ihre Himmelsfarben selbst (die Palette wird jedes Bild neu uebertragen). */

/* ---------- Weltall ---------- */
static void nebel(int cx, int cy, int r, int hell)
{
    int i;
    for (i = 0; i < 4; i++) {
        int rr = r - i * r / 5, x, y;
        for (y = -rr; y <= rr; y += 2)
            for (x = -rr; x <= rr; x += 2)
                if (x * x + y * y <= rr * rr && ((x + y + i) & 3) == 0) {
                    px(cx + x, cy + y / 2, P_NEBEL + hell + i * 2);
                    px(cx + x + 1, cy + y / 2, P_NEBEL + hell + i * 2);
                }
    }
}
static void weltraum_hg(float versatz)
{
    int y;
    himmel_farben(1, 1, 6, 6, 3, 16);
    for (y = 0; y < H; y++) memset(fb + y * W, P_HIMMEL + y * 64 / H, W);
    {
        int nx = (int)(260 - versatz * 0.05f) % 520;
        if (nx < -60) nx += 520;
        nebel(nx, 60, 46, 0);
        nebel((nx + 300) % 520 - 60, 150, 36, 2);
    }
    sternenhimmel(versatz, 0, H, 64);
}

/* ---------- Tag: Dorf, Wiesen, Huegel ---------- */
static void huegel(float kam, float par, int basis, int amp, int c, float f)
{
    int x;
    for (x = 0; x < W; x++) {
        float wx = (x + kam * par) * f;
        int y = basis - (int)((sinf(wx) * 0.6f + sinf(wx * 2.3f + 1.0f) * 0.4f) * amp);
        if (y < H) rechteck(x, y, 1, H - y, c);
    }
}
static void haus(int x, int gy, int w, int h, int dach, int kirche)
{
    int i;
    rechteck(x, gy - h, w, h, F_LINIE);
    rechteck(x + 1, gy - h + 1, w - 2, h - 1, kirche ? F_SCHNEE2 : F_WEISS);
    for (i = 0; i <= w / 2 + 2; i++) rechteck(x + w / 2 - i, gy - h - (w / 2 + 2) + i, 2 * i, 1, dach);
    rechteck(x + w / 2 - 2, gy - 7, 4, 7, F_HOLZ2);
    if (w > 14) { rechteck(x + 3, gy - h + 4, 4, 4, F_HELM2); rechteck(x + w - 7, gy - h + 4, 4, 4, F_HELM2); }
    if (kirche) {
        rechteck(x + w / 2 - 4, gy - h - w / 2 - 22, 8, 22, F_SCHNEE2);
        rahmen(x + w / 2 - 4, gy - h - w / 2 - 22, 8, 22, F_LINIE);
        for (i = 0; i < 8; i++) rechteck(x + w / 2 - i / 2, gy - h - w / 2 - 34 + i * 3 / 2, i + 1, 2, dach);
        vlinie(x + w / 2, gy - h - w / 2 - 40, gy - h - w / 2 - 34, F_GOLD);
        rechteck(x + w / 2 - 2, gy - h - w / 2 - 38, 5, 1, F_GOLD);
    }
}
static void baum(int x, int gy, int h)
{
    rechteck(x - 1, gy - h / 3, 3, h / 3, F_HOLZ2);
    fkreis(x, gy - h / 2 - h / 6, h / 3, F_GRUEN2);
    fkreis(x - 2, gy - h / 2 - h / 5, h / 4, F_GRUEN);
}
static void dorf_hg(float kam)
{
    int i;
    himmel_farben(20, 38, 63, 48, 58, 63);
    himmel_zeichnen(H);
    sonne_zeichnen(270, 30, 12);
    for (i = 0; i < 4; i++) {
        int x = (int)(i * 110 - kam * 0.1f) % 440;
        if (x < -60) x += 440;
        wolke_zeichnen(x, 26 + (i * 17) % 30, 50, 0);
    }
    huegel(kam, 0.2f, 150, 14, P_HUEGEL + 3, 0.012f);
    huegel(kam, 0.45f, 165, 10, P_HUEGEL + 5, 0.02f);
    /* Haeuser */
    for (i = 0; i < 8; i++) {
        int x = (int)(i * 90 - kam * 0.6f) % 720;
        if (x < -60) x += 720;
        if (x > W + 30) continue;
        if (i == 3) haus(x, 176, 24, 16, F_ROT, 1);
        else haus(x, 176, 14 + (i * 7) % 10, 10 + (i * 5) % 6, i & 1 ? F_ROT : F_HOLZ, 0);
        baum(x + 40, 178, 18 + (i * 3) % 10);
    }
    rechteck(0, 176, W, 24, P_HUEGEL + 6);
    for (i = 0; i < 40; i++) {
        int x = (int)(i * 23 - kam) % 920;
        if (x < 0) x += 920;
        if (x < W) { px(x, 180 + (i * 7) % 16, i & 1 ? F_GELB : F_ROSA); px(x, 181 + (i * 7) % 16, F_GRUEN); }
    }
}

/* ---------- hoch in den Wolken ---------- */
static void wolken_hg(float kam)
{
    int i;
    himmel_farben(14, 30, 60, 46, 56, 63);
    himmel_zeichnen(H);
    sonne_zeichnen(40, 26, 10);
    for (i = 0; i < 6; i++) {
        int x = (int)(i * 80 - kam * 0.25f) % 480;
        if (x < -60) x += 480;
        wolke_zeichnen(x, 60 + (i * 31) % 60, 60, 0);
    }
    for (i = 0; i < 6; i++) {   /* Wolkenmeer unten */
        int x = (int)(i * 70 - kam * 0.7f) % 420;
        if (x < -60) x += 420;
        wolke_zeichnen(x, 186, 90, 0);
    }
    rechteck(0, 192, W, 8, P_WOLKE + 7);
}

/* ---------- Raketenberg mit Startturm ---------- */
static void startturm(int x, int gy)
{
    int y;
    for (y = gy - 90; y < gy; y += 6) { linie(x - 18, y, x - 8, y + 6, F_ROT); linie(x - 8, y, x - 18, y + 6, F_ROT); }
    vlinie(x - 18, gy - 90, gy, F_LINIE); vlinie(x - 8, gy - 90, gy, F_LINIE);
    rechteck(x - 22, gy - 92, 18, 3, F_GRAU2);
    rechteck(x - 8, gy - 60, 10, 2, F_GRAU2);
    rechteck(x - 30, gy, 60, 4, F_GRAU2);
    rechteck(x - 30, gy, 60, 1, F_GRAU);
}
/* turm_x: wo der Startturm steht (0 = keiner); der Gipfel liegt darunter */
static void berg_hg(int turm_x)
{
    int x, gx = turm_x ? turm_x : 170;
    himmel_farben(18, 34, 62, 50, 58, 63);
    himmel_zeichnen(H);
    wolke_zeichnen(40, 60, 54, 0);
    wolke_zeichnen(gx > 200 ? 150 : 280, 40, 44, 0);
    for (x = 0; x < W; x++) {
        int y = 118 + abs(x - gx) / 2 + (int)(sinf(x * 0.07f) * 4);
        rechteck(x, y, 1, H - y, x < gx ? F_GRAU : F_GRAU2);
        if (y < 134) rechteck(x, y, 1, 4, F_WEISS);
    }
    rechteck(gx - 40, 122, 80, 78, F_GRAU2);
    for (x = gx - 40; x < gx + 40; x++) px(x, 122, F_LINIE);
    huegel(0, 0, 190, 6, P_HUEGEL + 4, 0.03f);
    if (turm_x) startturm(gx, 122);
}

/* ---------- Mondoberflaeche ---------- */
static int mond_boden_y(float wx);
static void mond_hg(float kam)
{
    int x, i;
    himmel_farben(0, 0, 4, 4, 4, 14);
    himmel_zeichnen(H);
    sternenhimmel(kam, 0, 150, 64);
    erde_zeichnen(250 - (int)(kam * 0.02f) % 400, 36, 16);
    /* ferne Mondhuegel */
    for (x = 0; x < W; x++) {
        float wx = (x + kam * 0.3f) * 0.015f;
        int y = 140 - (int)((sinf(wx) * 0.6f + sinf(wx * 2.7f) * 0.4f) * 14);
        rechteck(x, y, 1, H - y, P_MOND + 4);
    }
    for (i = 0; i < 6; i++) {
        int cx = (int)(i * 70 - kam * 0.3f) % 420;
        if (cx < -30) cx += 420;
        fellipse(cx, 150 + (i * 5) % 8, 12, 2, P_MOND + 2);
    }
}
static void station_hg(void)
{
    int y, x;
    himmel_farben(0, 0, 6, 8, 4, 20);
    /* Wand */
    for (y = 0; y < H; y++) memset(fb + y * W, (y / 12) & 1 ? F_ANZUG2 : F_GRAU, W);
    for (y = 11; y < H; y += 12) memset(fb + y * W, F_GRAU2, W);
    for (x = 8; x < W; x += 40) for (y = 4; y < H; y += 12) { px(x, y, F_GRAU2); px(x + 20, y + 6, F_GRAU2); }
    /* Bullauge mit Erde */
    fkreis(278, 40, 30, F_LINIE);
    fkreis(278, 40, 28, F_GRAU2);
    fkreis(278, 40, 25, P_HIMMEL + 4);
    for (x = 0; x < 14; x++) px(258 + (x * 13) % 40, 22 + (x * 7) % 36, F_WEISS);
    erde_zeichnen(286, 48, 10);
    px(268, 26, F_WEISS); px(267, 27, F_WEISS);
    /* Boden */
    rechteck(0, 176, W, 24, F_GRAU2);
    for (x = 0; x < W; x += 16) rechteck(x, 176, 1, 24, F_LINIE);
    rechteck(0, 176, W, 2, F_ANZUG);
}
static void sternwarte_hg(void)
{
    int y, x;
    himmel_farben(2, 2, 10, 10, 8, 28);
    for (y = 0; y < 150; y++) memset(fb + y * W, P_HIMMEL + y * 40 / 150, W);
    /* Kuppel-Schlitz zum Himmel */
    for (y = 0; y < 90; y++) rechteck(130 - (90 - y) / 6, y, 60 + (90 - y) / 3, 1, P_HIMMEL + 2);
    sternenhimmel(0, 0, 90, 64);
    for (y = 0; y < 90; y++) { px(130 - (90 - y) / 6 - 1, y, F_LINIE); px(190 + (90 - y) / 6, y, F_LINIE); }
    for (x = 0; x < W; x += 30) linie(x, 0, 160 + (x - 160) / 3, 150, P_HIMMEL + 12);
    /* Fernrohr */
    for (x = 0; x < 50; x++) rechteck(150 + x, 120 - x * 7 / 10, 8, 7, x < 4 ? F_LINIE : F_GOLD);
    rechteck(160, 118, 6, 40, F_GRAU2);
    /* Bildschirm (Funk) */
    rechteck(20, 80, 80, 56, F_LINIE);
    rechteck(23, 83, 74, 50, P_HIMMEL + 1);
    rechteck(48, 136, 24, 10, F_GRAU2);
    /* Boden */
    for (y = 150; y < H; y++) memset(fb + y * W, (y & 2) ? F_HOLZ2 : F_HOLZ, W);
}
static void hoehle_hg(int ringe_da)
{
    int x, y, i;
    himmel_farben(4, 4, 8, 10, 10, 18);
    for (y = 0; y < H; y++) memset(fb + y * W, P_HIMMEL + y * 30 / H, W);
    for (x = 0; x < W; x++) {   /* Decke und Waende */
        int d = 24 + (int)(sinf(x * 0.08f) * 8 + sinf(x * 0.21f) * 4);
        rechteck(x, 0, 1, d, P_MOND + 3);
        if ((x % 23) < 3) rechteck(x, d, 1, 6 - (x % 23) * 2, P_MOND + 3);
    }
    for (y = 0; y < H; y++) { int w = 20 + (int)(sinf(y * 0.1f) * 6); rechteck(0, y, w, 1, P_MOND + 4); rechteck(W - w, y, w, 1, P_MOND + 4); }
    rechteck(0, 170, W, 30, P_MOND + 6);
    for (x = 0; x < W; x += 9) px(x + (x / 9 % 3), 172 + (x / 9 % 5) * 5, P_MOND + 9);
    if (ringe_da) {     /* die geklauten Ringe glitzern an der Wand */
        for (i = 0; i < 3; i++) {
            int cx = 90 + i * 70, cy = 100 + (i & 1) * 12;
            kreislinie(cx, cy, 22, P_EIS + 4); kreislinie(cx, cy, 21, P_EIS + 6); kreislinie(cx, cy, 20, P_EIS + 3);
            kreislinie(cx, cy, 19, P_SATURN + 9);
            if ((tick_nr / 8 + i * 3) % 12 == 0) glitzer(cx + 20, cy - 4, 3);
        }
    }
    /* Lunos Moehren-Vorrat und Bettchen */
    for (i = 0; i < 3; i++) moehre_zeichnen(40 + i * 6, 166 - i * 3);
    fellipse(282, 166, 22, 6, F_LILA); fellipse(282, 163, 20, 4, F_PINK);
}
