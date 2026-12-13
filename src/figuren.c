/* Merles Weltraumreise – Figuren und Dinge (wird in spiel.c eingebunden).
   Fast alles wird aus Kreisen, Ellipsen und Linien gemalt; Merle selbst kommt aus den Pixelbildern von Teil 1. */

/* dunkler Schatten unter Figuren: Pixel durch dunklere Farbe ersetzen */
static void schatten_ellipse(int cx, int cy, int rx, int ry)
{
    int x, y;
    for (y = -ry; y <= ry; y++)
        for (x = -rx; x <= rx; x++)
            if (x * x * ry * ry + y * y * rx * rx <= rx * rx * ry * ry) {
                int xx = cx + x, yy = cy + y, c;
                if ((unsigned)xx >= W || (unsigned)yy >= H) continue;
                c = fb[yy * W + xx];
                if (c >= P_MOND && c < P_MOND + 16) c = c - 4 < P_MOND ? P_MOND : c - 4;
                else if (c >= P_HUEGEL && c < P_HUEGEL + 8) c = c - 3 < P_HUEGEL ? P_HUEGEL : c - 3;
                else continue;
                fb[yy * W + xx] = (unsigned char)c;
            }
}

/* Mundformen 0..5 (0 zu/laecheln, 1 leicht offen, 2 A, 3 O, 4 E, 5 S); gross: 0 klein, 1 gross */
static void mund_zeichnen(int mx, int my, int m, int gross)
{
    if (!gross) {
        switch (m) {
        case 0: px(mx - 2, my - 1, F_LINIE); rechteck(mx - 1, my, 3, 1, F_LINIE); px(mx + 2, my - 1, F_LINIE); break;
        case 1: rechteck(mx - 1, my, 3, 2, F_MUND); break;
        case 2: rechteck(mx - 2, my - 1, 4, 4, F_LINIE); rechteck(mx - 1, my, 2, 2, F_MUND); break;
        case 3: rechteck(mx - 1, my - 1, 3, 3, F_LINIE); px(mx, my, F_MUND); break;
        case 4: rechteck(mx - 2, my, 5, 2, F_LINIE); rechteck(mx - 1, my, 3, 1, F_WEISS); break;
        default: rechteck(mx - 2, my, 5, 1, F_LINIE); break;
        }
        return;
    }
    switch (m) {
    case 0:
        linie(mx - 6, my, mx + 6, my, F_LINIE); linie(mx - 6, my + 1, mx + 6, my + 1, F_LINIE);
        px(mx - 7, my - 1, F_LINIE); px(mx + 7, my - 1, F_LINIE); px(mx - 8, my - 2, F_LINIE); px(mx + 8, my - 2, F_LINIE);
        break;
    case 1: oval(mx, my, 7, 3, F_LINIE, F_MUND); break;
    case 2: oval(mx, my + 3, 8, 7, F_LINIE, F_MUND); oval(mx, my + 6, 4, 2, F_MUND, F_ROSA); break;
    case 3: oval(mx, my + 2, 5, 6, F_LINIE, F_MUND); break;
    case 4: oval(mx, my, 10, 4, F_LINIE, F_MUND); rechteck(mx - 7, my - 3, 15, 2, F_WEISS); break;
    default: oval(mx, my, 8, 3, F_LINIE, F_LINIE); rechteck(mx - 6, my - 1, 13, 2, F_WEISS); break;
    }
}
static void traurig_mund(int mx, int my, int b)
{
    int i;
    for (i = -b; i <= b; i++) { int dy = (b * b - i * i) / (b * 2 + 1); px(mx + i, my - dy, F_LINIE); px(mx + i, my - dy + 1, F_LINIE); }
}

/* ---------- Merle ---------- */
static void merle_kopf(int x, int y, int spiegel)
{
    int i, j;
    for (j = 0; j < 14; j++)
        for (i = 0; i < M_LAUF1.w; i++) {
            int v = M_LAUF1.p[j * M_LAUF1.w + (spiegel ? M_LAUF1.w - 1 - i : i)];
            if (v) px(x + i, y + j, v - 1);
        }
}
/* Glashelm um einen Kopf (Mittelpunkt, Radius) */
static void glashelm(int cx, int cy, int r)
{
    kreislinie(cx, cy, r, F_LINIE);
    kreislinie(cx, cy, r - 1, F_HELM);
    px(cx - r / 2, cy - r / 2 - 1, F_WEISS); px(cx - r / 2 - 1, cy - r / 2, F_WEISS); px(cx - r / 2 + 1, cy - r / 2 - 2, F_WEISS);
    px(cx - r / 2 - 2, cy - r / 2 + 2, F_WEISS);
}
/* Merle im Raumanzug, zu Fuss; art 0/1 laufen, 2 springen, 3 autsch, 4 winken; fussy = Fussunterkante */
static void merle_astronaut(int x, int fussy, int art, int spiegel)
{
    const Bild *b = art == 0 ? &M_A_LAUF1 : art == 1 ? &M_A_LAUF2 : art == 2 ? &M_A_SPRUNG : art == 3 ? &M_A_AUTSCH : &M_A_WINK;
    int y = fussy - b->h;
    /* Rucksack */
    rechteck(spiegel ? x + 15 : x + 1, y + 15, 5, 9, F_LINIE);
    rechteck(spiegel ? x + 16 : x + 2, y + 16, 3, 7, F_ANZUG2);
    if (spiegel) bild_spiegel(b, x, y); else bild(b, x, y);
    glashelm(x + 10 + (spiegel ? 0 : 1), y + 7, 11);
}

/* ---------- Ballon mit Merle und Kosmo im Korb ---------- */
static void ballon_zeichnen(int cx, int cy, int flamme, int wackel)
{
    static const int streifen[6] = {F_ROT, F_GELB, F_ROT, F_GELB, F_ROT, F_GELB};
    int y, ky = cy + 40;                     /* Korb-Oberkante */
    /* Seile */
    linie(cx - 18, cy + 14, cx - 9, ky, F_HOLZ2); linie(cx + 18, cy + 14, cx + 9, ky, F_HOLZ2);
    linie(cx - 6, cy + 24, cx - 4, ky, F_HOLZ2); linie(cx + 6, cy + 24, cx + 4, ky, F_HOLZ2);
    /* Huelle: Kugel, unten spitz zulaufend, senkrechte Streifen */
    for (y = -26; y <= 26; y++) {
        float t = 1.0f - (float)(y * y) / (26.0f * 26.0f);
        int w = y < 12 ? (int)(23 * sqrtf(t > 0 ? t : 0)) : (int)(23 * sqrtf(t > 0 ? t : 0)) - (y - 12) / 2, x;
        if (y > 22) w = 6 - (y - 22);
        if (w < 2) w = 2;
        for (x = -w; x <= w; x++) {
            int sx = (x + w) * 6 / (2 * w + 1), c = streifen[sx];
            if (x == -w || x == w) c = F_LINIE;
            else if (x < -w / 2 && y < 0 && c == F_GELB) c = F_WEISS;
            px(cx + x, cy + y, c);
        }
        if (y == -26) rechteck(cx - 4, cy - 27, 9, 1, F_LINIE);
    }
    rechteck(cx - 9, cy - 4, 2, 2, F_WEISS);
    rechteck(cx - 6, cy + 26, 13, 3, F_HOLZ2);
    /* Flamme */
    if (flamme) {
        int h = 5 + (int)(tick_nr % 4);
        fellipse(cx, cy + 32 - h / 2, 3, h / 2 + 1, P_FEUER + 6);
        fellipse(cx, cy + 32 - h / 3, 2, h / 3 + 1, P_FEUER + 14);
    }
    /* Merle und Kosmo schauen aus dem Korb */
    merle_kopf(cx - 14, ky - 11 + wackel, 0);
    {   /* Kosmos Helm */
        int kx = cx + 8, kyy = ky - 5;
        fkreis(kx, kyy, 6, F_ANZUG);
        fkreis(kx + 1, kyy, 4, F_HELM2);
        px(kx, kyy - 1, F_WEISS); px(kx + 3, kyy - 1, F_WEISS);
        vlinie(kx, kyy - 9, kyy - 6, F_ANZUG2); px(kx, kyy - 10, (tick_nr / 15) & 1 ? F_ROT : F_ORANGE);
        kreislinie(kx, kyy, 6, F_LINIE);
    }
    /* Korb */
    rechteck(cx - 12, ky, 25, 12, F_LINIE);
    rechteck(cx - 11, ky + 1, 23, 10, F_HOLZ);
    for (y = 0; y < 5; y++) rechteck(cx - 11, ky + 2 + y * 2, 23, 1, (y & 1) ? F_HOLZ2 : F_HELLBRAUN);
    rechteck(cx - 13, ky, 27, 2, F_HOLZ2);
}

/* ---------- Rakete ----------
   richtung 0 = nach oben, 1 = nach rechts; gross 1 = doppelt so gross */
static int rk_cx, rk_cy, rk_dir, rk_s;
static void rk_px(int u, int v, int c)          /* u: entlang der Flugrichtung, v: quer */
{
    int i, j;
    for (j = 0; j < rk_s; j++)
        for (i = 0; i < rk_s; i++) {
            if (rk_dir == 0) px(rk_cx + v * rk_s + i, rk_cy - u * rk_s - j, c);
            else px(rk_cx + u * rk_s + i, rk_cy + v * rk_s + j, c);
        }
}
static void rk_feld(int u0, int u1, int v0, int v1, int c) { int u, v; for (u = u0; u <= u1; u++) for (v = v0; v <= v1; v++) rk_px(u, v, c); }
static void rakete_zeichnen(int cx, int cy, int richtung, int flamme, int gross)
{
    int u, v;
    rk_cx = cx; rk_cy = cy; rk_dir = richtung; rk_s = gross ? 2 : 1;
    /* Flamme */
    if (flamme) {
        int l = 8 + (int)(tick_nr % 5) + (flamme > 1 ? 6 : 0);
        for (u = 0; u < l; u++) {
            int b = 4 - u * 4 / l;
            for (v = -b; v <= b; v++) rk_px(-15 - u, v, u < 3 ? P_FEUER + 15 : (abs(v) < b - 1 ? P_FEUER + 12 - u / 3 : P_FEUER + 4));
        }
    }
    /* Flossen */
    for (u = -15; u <= -6; u++) {
        int b = 9 + (-6 - u) / 3 * 0 + (u < -10 ? 2 : (u + 10 > 0 ? -(u + 10) / 2 : 0));
        for (v = 5; v <= b; v++) { rk_px(u, v, F_ROT); rk_px(u, -v, F_ROT); }
    }
    rk_feld(-15, -15, -10, 10, F_LINIE);
    /* Rumpf */
    for (u = -14; u <= 12; u++) {
        int b = u < 6 ? 5 : 5 - (u - 5) * 5 / 8;
        for (v = -b; v <= b; v++) {
            int c = abs(v) == b ? F_LINIE : (v < -2 ? F_ANZUG2 : F_ANZUG);
            if (u > 6) c = abs(v) == b ? F_LINIE : F_ROT;
            if (u == -12 || u == -11) c = abs(v) == b ? F_LINIE : F_ROT;
            rk_px(u, v, c);
        }
    }
    rk_px(13, 0, F_LINIE); rk_px(14, 0, F_LINIE);
    /* Fenster mit Merle */
    for (u = -4; u <= 4; u++) for (v = -4; v <= 4; v++) if (u * u + v * v <= 16) rk_px(u - 1, v, u * u + v * v >= 12 ? F_LINIE : F_HELM2);
    rk_px(0, -1, F_HAUT); rk_px(-1, -1, F_HAUT); rk_px(0, 0, F_HAUT); rk_px(-1, 0, F_HAUT); rk_px(-2, 0, F_HAUT); rk_px(-2, -1, F_HAUT);
    rk_px(1, -1, F_HAAR); rk_px(1, 0, F_HAAR); rk_px(1, 1, F_HAAR); rk_px(0, 1, F_HAAR); rk_px(-1, 1, F_HAAR); rk_px(-2, 1, F_HAAR);
    rk_px(2, -1, F_HAAR); rk_px(2, 0, F_HAAR);
    rk_px(1, -2, F_WEISS);
    /* Nieten */
    rk_px(-8, -3, F_GRAU); rk_px(-8, 3, F_GRAU);
}

/* ---------- Knopf der Schneemann, jetzt Raumfahrer ---------- */
static void schneekugel(int cx, int cy, int r)
{
    fkreis(cx, cy, r + 1, F_LINIE);
    fkreis(cx, cy, r, F_SCHNEE3);
    fkreis(cx - 2, cy - 2, r - 2, F_SCHNEE2);
    fkreis(cx - 4, cy - 4, r - 6, F_WEISS);
}
static void knopf_zeichnen(int cx, int gy, int mund, int redet, int jubel)
{
    float t = (float)tick_nr;
    float atem = sinf(t * 0.05f) * 1.2f;
    int hopp = jubel ? (int)fabsf(sinf(t * 0.12f) * 6) : 0;
    int y1 = gy - 24 - hopp, y2 = gy - 56 + (int)atem - hopp, y3 = gy - 84 + (int)(atem * 1.3f) - hopp;
    int blink = (tick_nr % 190) < 7, i;
    float arm = redet ? sinf(t * 0.12f) * 0.4f : sinf(t * 0.03f) * 0.1f;
    /* Arme mit Handschuhen */
    {
        float al = 3.5f - arm, ar = -0.4f + arm * 1.2f;
        int lx = cx - 18 + (int)(cosf(al) * 26), ly = y2 - 4 + (int)(sinf(al) * 26);
        int rx = cx + 18 + (int)(cosf(ar) * 26), ry = y2 - 4 + (int)(sinf(ar) * 26);
        if (jubel) { lx = cx - 30; ly = y2 - 30; rx = cx + 30; ry = y2 - 30; }
        dlinie(cx - 18, y2 - 4, lx, ly, F_HOLZ2); dlinie(cx + 18, y2 - 4, rx, ry, F_HOLZ2);
        fkreis(lx, ly, 3, F_ORANGE); fkreis(rx, ry, 3, F_ORANGE);
    }
    /* Sauerstoff-Rucksack */
    rechteck(cx + 14, y2 - 18, 12, 26, F_LINIE);
    rechteck(cx + 15, y2 - 17, 10, 24, F_ANZUG2);
    schneekugel(cx, y1, 25);
    schneekugel(cx, y2, 19);
    /* Guertel mit Funkgeraet */
    rechteck(cx - 19, y2 + 10, 38, 4, F_ANZUG2);
    rechteck(cx - 5, y2 + 8, 10, 7, F_LINIE); rechteck(cx - 4, y2 + 9, 8, 5, F_GRAU2);
    px(cx - 2, y2 + 10, (tick_nr / 20) & 1 ? F_HELLGRUEN : F_GRUEN2); px(cx + 1, y2 + 10, F_ROT);
    for (i = 0; i < 2; i++) fkreis(cx, y2 - 8 + i * 9, 2, F_LINIE);
    schneekugel(cx, y3, 16);
    /* Augen */
    {
        int ey = y3 - 4;
        if (blink) { rechteck(cx - 8, ey, 4, 2, F_LINIE); rechteck(cx + 2, ey, 4, 2, F_LINIE); }
        else { rechteck(cx - 8, ey - 2, 4, 6, F_LINIE); rechteck(cx + 2, ey - 2, 4, 6, F_LINIE); px(cx - 7, ey - 1, F_WEISS); px(cx + 3, ey - 1, F_WEISS); }
        px(cx - 11, y3 + 3, F_ROSA); px(cx - 10, y3 + 3, F_ROSA); px(cx + 8, y3 + 3, F_ROSA); px(cx + 9, y3 + 3, F_ROSA);
    }
    /* Karottennase */
    for (i = 0; i < 10; i++) vlinie(cx - 2 - i, y3 - 1 + i / 5, y3 + 2 - i / 4, i < 3 ? F_ORANGE : F_KAROTTE);
    mund_zeichnen(cx - 1, y3 + 8, mund, 1);
    /* Glashelm mit Antenne */
    glashelm(cx, y3 - 1, 22);
    vlinie(cx + 12, y3 - 30, y3 - 19, F_ANZUG2);
    fkreis(cx + 12, y3 - 31, 2, (tick_nr / 20) & 1 ? F_ROT : F_ORANGE);
    rechteck(cx - 16, y3 + 16, 32, 4, F_ANZUG2);   /* Helmring */
    rechteck(cx - 16, y3 + 16, 32, 1, F_ANZUG);
}

/* ---------- Kosmo, der kleine Raumfahrer ---------- */
static void kosmo_zeichnen(int cx, int gy, int s, int mund, int redet, int winkt)
{
    /* s: 1 = normal (ca. 46 Pixel hoch), 2 = gross */
    float t = (float)tick_nr;
    int hopp = (int)fabsf(sinf(t * 0.05f) * (redet ? 2 : 0.6f));
    int k = s, by = gy - 8 * k - hopp, ky = gy - 30 * k - hopp, r = 11 * k, blink = (tick_nr % 170) < 6;
    /* Beine */
    rechteck(cx - 7 * k, gy - 9 * k - hopp, 5 * k, 9 * k + hopp, F_LINIE);
    rechteck(cx + 2 * k, gy - 9 * k - hopp, 5 * k, 9 * k + hopp, F_LINIE);
    rechteck(cx - 6 * k, gy - 9 * k - hopp, 3 * k, 8 * k + hopp, F_ANZUG);
    rechteck(cx + 3 * k, gy - 9 * k - hopp, 3 * k, 8 * k + hopp, F_ANZUG);
    rechteck(cx - 8 * k, gy - 3 * k, 6 * k, 3 * k, F_ORANGE); rechteck(cx + 2 * k, gy - 3 * k, 6 * k, 3 * k, F_ORANGE);
    /* Koerper */
    oval(cx, by - 6 * k, 10 * k, 9 * k, F_LINIE, F_ANZUG);
    rechteck(cx - 9 * k, by - 4 * k, 18 * k, 2 * k, F_ORANGE);
    rechteck(cx - 3 * k, by - 11 * k, 6 * k, 5 * k, F_ANZUG2);
    px(cx - 2 * k, by - 10 * k, F_ROT); px(cx + k, by - 10 * k, F_HELLGRUEN);
    /* Arme */
    {
        float w = winkt ? -0.8f + sinf(t * 0.25f) * 0.5f : 2.4f + (redet ? sinf(t * 0.15f) * 0.3f : 0);
        int ax = cx + 9 * k + (int)(cosf(w) * 10 * k), ay = by - 10 * k + (int)(sinf(w) * 10 * k);
        dlinie(cx - 9 * k, by - 10 * k, cx - 14 * k, by - 2 * k, F_LINIE);
        dlinie(cx - 9 * k, by - 9 * k, cx - 13 * k, by - 2 * k, F_ANZUG);
        dlinie(cx + 9 * k, by - 10 * k, ax, ay, F_LINIE);
        dlinie(cx + 8 * k, by - 9 * k, ax - 1, ay, F_ANZUG);
        fkreis(cx - 14 * k, by - 2 * k, 2 * k, F_ORANGE); fkreis(ax, ay, 2 * k, F_ORANGE);
    }
    /* Helm mit Gesicht */
    fkreis(cx, ky, r + 1, F_LINIE);
    fkreis(cx, ky, r, F_ANZUG);
    fkreis(cx, ky + k, r - 3 * k, F_HELM2);
    fkreis(cx, ky + k, r - 4 * k, F_HAUT);
    rechteck(cx - 6 * k, ky - 6 * k, 12 * k, 3 * k, F_HAAR2);
    if (blink) { rechteck(cx - 4 * k, ky, 2 * k, k, F_LINIE); rechteck(cx + 2 * k, ky, 2 * k, k, F_LINIE); }
    else { rechteck(cx - 4 * k, ky - k, 2 * k, 3 * k, F_LINIE); rechteck(cx + 2 * k, ky - k, 2 * k, 3 * k, F_LINIE); }
    px(cx - 5 * k, ky + 3 * k, F_WANGE); px(cx + 5 * k, ky + 3 * k, F_WANGE);
    if (k == 1) mund_zeichnen(cx, ky + 5, mund, 0);
    else mund_zeichnen(cx, ky + 10, mund, 1);
    /* Glanz und Antenne */
    px(cx - 6 * k, ky - 7 * k, F_WEISS); px(cx - 7 * k, ky - 6 * k, F_WEISS);
    vlinie(cx + 6 * k, ky - r - 6 * k, ky - r + k, F_ANZUG2);
    fkreis(cx + 6 * k, ky - r - 6 * k, k + 1, (tick_nr / 20) & 1 ? F_ROT : F_GELB);
}

/* ---------- Saturn ----------
   ringe: 0 = ohne, 1 = ganz da (dazwischen erscheinen sie von links nach rechts)
   laune: 0 traurig, 1 normal, 2 froh; mund: Mundform beim Sprechen (-1 = keine Mundbewegung) */
static void saturn_ring(int cx, int cy, int r, float ringe, int vorne)
{
    int y, x, a = r * 2, b = r / 2 + 1, ai = r + r / 4, bi = r / 3;
    float grenze = -a + 2.0f * a * ringe;
    if (ringe <= 0.0f) return;
    for (y = -b; y <= b; y++) {
        if (vorne && y < 0) continue;
        if (!vorne && y > 0) continue;
        for (x = -a; x <= a; x++) {
            long d = (long)x * x * b * b + (long)y * y * a * a, di = (long)x * x * bi * bi + (long)y * y * ai * ai;
            if (d > (long)a * a * b * b) continue;
            if (di < (long)ai * ai * bi * bi) continue;
            if (x > grenze) continue;
            if (!vorne && x * x + y * y < r * r) continue;
            {
                int ring = (int)(sqrtf((float)d / (float)(b * b)) * 8 / a);
                px(cx + x, cy + y, ring == 6 ? P_SATURN + 4 : P_EIS + 3 + (ring & 3) + ((x + y + (int)tick_nr / 6) % 23 == 0 ? 3 : 0));
            }
        }
    }
}
static void saturn_zeichnen(int cx, int cy, int r, float ringe, int mund, int laune)
{
    int y;
    saturn_ring(cx, cy, r, ringe, 0);
    for (y = -r; y <= r; y++) {
        float t = 1.0f - (float)(y * y) / (float)(r * r);
        int w = (int)(r * sqrtf(t > 0 ? t : 0) + 0.5f), x;
        int band = ((y + r) * 10 / (2 * r + 1)) & 1;
        for (x = -w; x <= w; x++) {
            int licht = 11 - (x + w) * 2 / (2 * w + 1) * 2 - (abs(y) * 4 / (r + 1)) - (x > w / 2 ? 3 : 0);
            int c = P_SATURN + licht + (band ? -2 : 1) - (laune == 0 && ringe < 0.5f ? 2 : 0);
            if (c < P_SATURN) c = P_SATURN;
            if (c > P_SATURN + 15) c = P_SATURN + 15;
            px(cx + x, cy + y, x == -w || x == w ? F_LINIE : c);
        }
    }
    rechteck(cx - r / 2, cy - r - 1, r, 1, F_LINIE);
    rechteck(cx - r / 2, cy + r + 1, r, 1, F_LINIE);
    /* Gesicht */
    if (r >= 14) {
        int e = r / 3, ey = cy - r / 5, blink = (tick_nr % 220) < 8, k = r / 14;
        if (k < 1) k = 1;
        if (blink) { rechteck(cx - e - 2 * k, ey, 4 * k, k, F_LINIE); rechteck(cx + e - 2 * k, ey, 4 * k, k, F_LINIE); }
        else {
            fkreis(cx - e, ey, 2 * k + 1, F_WEISS); fkreis(cx + e, ey, 2 * k + 1, F_WEISS);
            fkreis(cx - e + (laune == 0 ? 0 : 1), ey + (laune == 0 ? 1 : 0), k + 1, F_LINIE);
            fkreis(cx + e + (laune == 0 ? 0 : 1), ey + (laune == 0 ? 1 : 0), k + 1, F_LINIE);
        }
        if (laune == 0) {   /* traurige Brauen und Traene */
            linie(cx - e - 3 * k, ey - 3 * k - 1, cx - e + 2 * k, ey - 5 * k - 1, F_LINIE);
            linie(cx + e + 3 * k, ey - 3 * k - 1, cx + e - 2 * k, ey - 5 * k - 1, F_LINIE);
            if ((tick_nr / 40) % 3 == 0) fellipse(cx - e - 2 * k, ey + 4 * k + (int)(tick_nr % 40) / 4, k, k + 1, F_HELM);
        }
        fkreis(cx - e - 3 * k, ey + 4 * k, k + 1, F_WANGE); fkreis(cx + e + 3 * k, ey + 4 * k, k + 1, F_WANGE);
        if (mund >= 0 && mund != 0) mund_zeichnen(cx, cy + r / 3, mund, r >= 30);
        else if (laune == 0) traurig_mund(cx, cy + r / 3 + 2, r / 5);
        else mund_zeichnen(cx, cy + r / 3, 0, r >= 30);
    }
    saturn_ring(cx, cy, r, ringe, 1);
}

/* ---------- Luno, der kleine Mondhase ---------- */
static void luno_zeichnen(int cx, int gy, int s, int mund, int redet, int froh)
{
    float t = (float)tick_nr;
    int k = s, hopp = froh == 2 ? (int)fabsf(sinf(t * 0.15f) * 8) : (redet ? (int)fabsf(sinf(t * 0.1f) * 1.5f) : 0);
    int ky = gy - 22 * k - hopp, blink = (tick_nr % 150) < 6;
    float wack = sinf(t * 0.06f) * (froh ? 2.0f : 0.8f);
    /* Ohren */
    oval(cx - 5 * k + (int)wack, ky - 15 * k, 3 * k, 10 * k, F_LINIE, F_WEISS);
    oval(cx + 5 * k - (int)wack, ky - 14 * k, 3 * k, 10 * k, F_LINIE, F_WEISS);
    fellipse(cx - 5 * k + (int)wack, ky - 15 * k, k, 7 * k, F_ROSA);
    fellipse(cx + 5 * k - (int)wack, ky - 14 * k, k, 7 * k, F_ROSA);
    /* Koerper und Fuesse */
    oval(cx, gy - 9 * k - hopp, 10 * k, 9 * k, F_LINIE, F_WEISS);
    fellipse(cx + 1, gy - 7 * k - hopp, 5 * k, 5 * k, F_SCHNEE2);
    oval(cx - 6 * k, gy - 2 * k - hopp / 2, 5 * k, 2 * k, F_LINIE, F_WEISS);
    oval(cx + 6 * k, gy - 2 * k - hopp / 2, 5 * k, 2 * k, F_LINIE, F_WEISS);
    fkreis(cx - 11 * k, gy - 8 * k - hopp, 3 * k, F_WEISS);   /* Puschel */
    /* Kopf */
    oval(cx, ky, 9 * k, 8 * k, F_LINIE, F_WEISS);
    if (blink) { rechteck(cx - 4 * k, ky - k, 2 * k, k, F_LINIE); rechteck(cx + 2 * k, ky - k, 2 * k, k, F_LINIE); }
    else {
        fkreis(cx - 3 * k, ky - k, k + 1, F_LINIE); fkreis(cx + 3 * k, ky - k, k + 1, F_LINIE);
        px(cx - 3 * k, ky - k - 1, F_WEISS); px(cx + 3 * k, ky - k - 1, F_WEISS);
    }
    rechteck(cx - k, ky + 2 * k, 2 * k + 1, k + 1, F_ROSA);
    px(cx - 6 * k, ky + 3 * k, F_WANGE); px(cx + 6 * k, ky + 3 * k, F_WANGE);
    linie(cx - 3 * k, ky + 3 * k, cx - 9 * k, ky + 2 * k, F_SCHNEE3); linie(cx + 3 * k, ky + 3 * k, cx + 9 * k, ky + 2 * k, F_SCHNEE3);
    if (froh == 0 && !redet) traurig_mund(cx, ky + 6 * k, 2 * k);
    else mund_zeichnen(cx, ky + 5 * k, mund, k >= 2);
    /* Pfoten */
    fkreis(cx - 6 * k, gy - 10 * k - hopp, 2 * k, F_WEISS); kreislinie(cx - 6 * k, gy - 10 * k - hopp, 2 * k, F_LINIE);
    fkreis(cx + 6 * k, gy - 10 * k - hopp, 2 * k, F_WEISS); kreislinie(cx + 6 * k, gy - 10 * k - hopp, 2 * k, F_LINIE);
}

/* ---------- Dinge unterwegs ---------- */
static void vogel_zeichnen(int x, int y, int spiegel)
{
    const Bild *b = (tick_nr / 10 + x) & 1 ? &D_VOGEL1 : &D_VOGEL2;
    if (spiegel) bild_spiegel(b, x - 5, y - 4); else bild(b, x - 5, y - 4);
}
static void drache_zeichnen(int x, int y, int schnur_bis)
{
    int i, w = (int)(sinf(tick_nr * 0.05f + x) * 3);
    for (i = 0; i < 9; i++) { rechteck(x - i, y - 9 + i, 2 * i + 1, 1, i < 4 ? F_PINK : F_LILA); rechteck(x - i, y + 9 - i, 2 * i + 1, 1, i < 4 ? F_TUERKIS : F_BLAU); }
    linie(x, y - 9, x, y + 9, F_LINIE); linie(x - 8, y, x + 8, y, F_LINIE);
    for (i = 0; i < 4; i++) { int sx = x + w + (i & 1) * 2 - 1, sy = y + 12 + i * 5; linie(sx - 2, sy, sx + 2, sy + 2, i & 1 ? F_GELB : F_ROT); }
    if (schnur_bis > y) linie(x, y + 9, x - 20 + w, schnur_bis, F_SCHNEE3);
}
static void wolke_zeichnen(int cx, int cy, int w, int dunkel)
{
    int c1 = dunkel ? P_GEWITTER + 2 : P_WOLKE + 3, c2 = dunkel ? P_GEWITTER + 5 : P_WOLKE + 7, i;
    for (i = 0; i < 5; i++) {
        int x = cx - w / 2 + i * w / 4, r = w / 5 + (i == 2 ? w / 10 : 0) - (i == 0 || i == 4 ? w / 14 : 0);
        fkreis(x, cy + 2, r, c1);
    }
    for (i = 0; i < 5; i++) {
        int x = cx - w / 2 + i * w / 4, r = w / 5 + (i == 2 ? w / 10 : 0) - (i == 0 || i == 4 ? w / 14 : 0);
        fkreis(x - 1, cy - 1, r - 2, c2);
    }
    rechteck(cx - w / 2, cy + 2, w, w / 6, c1);
}
static void blitz_zeichnen(int x, int y)
{
    int i, xx = x;
    for (i = 0; i < 5; i++) { int nx = xx + (i & 1 ? -5 : 4); dlinie(xx, y + i * 6, nx, y + i * 6 + 6, F_GELB); xx = nx; }
}
static void asteroid_zeichnen(int cx, int cy, int r, int dreh)
{
    int i;
    float a0 = dreh * 0.03f;
    fkreis(cx, cy, r, F_LINIE);
    fkreis(cx, cy, r - 1, F_HELLBRAUN);
    fkreis(cx + r / 4, cy + r / 4, r - r / 3, F_BRAUN);
    fkreis(cx - r / 5, cy - r / 5, r / 2, F_HELLBRAUN);
    for (i = 0; i < 3; i++) {
        int kx = cx + (int)(cosf(a0 + i * 2.1f) * r * 0.5f), ky = cy + (int)(sinf(a0 + i * 2.1f) * r * 0.5f);
        fkreis(kx, ky, r / 5 + 1, F_HOLZ2);
        px(kx - 1, ky - 1, F_BRAUN);
    }
}
static void komet_zeichnen(int cx, int cy)
{
    int i;
    for (i = 0; i < 30; i++) {
        int b = 4 - i / 8;
        rechteck(cx + i, cy - i / 3 - b / 2, 2, b + 1, i < 6 ? P_EIS + 7 : i < 16 ? P_EIS + 5 : P_EIS + 2);
    }
    fkreis(cx, cy, 4, F_WEISS);
    fkreis(cx, cy, 2, P_EIS + 7);
}
static void satellit_zeichnen(int cx, int cy)
{
    int i;
    rechteck(cx - 26, cy - 5, 18, 10, F_LINIE); rechteck(cx + 9, cy - 5, 18, 10, F_LINIE);
    for (i = 0; i < 4; i++) { rechteck(cx - 25 + i * 4, cy - 4, 3, 8, F_BLAU); rechteck(cx + 10 + i * 4, cy - 4, 3, 8, F_BLAU); }
    rechteck(cx - 9, cy - 1, 19, 2, F_GRAU);
    oval(cx, cy, 7, 6, F_LINIE, P_GOLD + 5);
    linie(cx, cy - 6, cx + 4, cy - 12, F_GRAU); fkreis(cx + 4, cy - 12, 2, F_WEISS);
}
static void flugzeug_zeichnen(int cx, int cy, int spiegel)
{
    int d = spiegel ? -1 : 1, i;
    fellipse(cx, cy, 18, 4, F_LINIE); fellipse(cx, cy, 17, 3, F_WEISS);
    for (i = 0; i < 5; i++) rechteck(cx - 8 + i * 4, cy - 1, 2, 2, F_HELM2);
    for (i = 0; i < 8; i++) { rechteck(cx - d * 2 - (d < 0 ? i : 0), cy + 2 + i / 2, i, 1, F_BLAU); rechteck(cx - d * 2 - (d < 0 ? i : 0), cy - 2 - i / 2, i, 1, F_BLAU); }
    for (i = 0; i < 7; i++) rechteck(cx - d * 15, cy - 3 - i, 3, 1, F_ROT);
}
static void ringstueck_zeichnen(int cx, int cy)
{
    int f = (int)(tick_nr / 6 + cx) % 8;
    fellipse(cx, cy, 6, 3, F_LINIE);
    fellipse(cx, cy, 5, 2, P_EIS + 4);
    rechteck(cx - 3, cy - 1, 6, 1, P_EIS + 7);
    if (f < 2) { px(cx + 3, cy - 4, F_WEISS); px(cx + 2, cy - 5, F_WEISS); px(cx + 4, cy - 5, F_WEISS); px(cx + 3, cy - 6, F_WEISS); }
}
static void moehre_zeichnen(int cx, int cy)
{
    int i;
    for (i = 0; i < 12; i++) rechteck(cx - 6 + i, cy - (12 - i) / 5, 1, (12 - i) / 5 * 2 + 1, i == 4 || i == 8 ? F_ORANGE : F_KAROTTE);
    rechteck(cx - 8, cy - 1, 3, 3, F_WEISS);    /* angeknabbert */
    linie(cx + 6, cy, cx + 10, cy - 3, F_HELLGRUEN); linie(cx + 6, cy, cx + 10, cy + 2, F_GRUEN);
}
static void ufo_zeichnen(int cx, int cy, int s)
{
    fellipse(cx, cy - 3 * s, 6 * s, 5 * s, F_HELM);
    px(cx - 3 * s, cy - 6 * s, F_WEISS);
    oval(cx, cy, 14 * s, 4 * s, F_LINIE, F_GRAU);
    rechteck(cx - 13 * s, cy, 26 * s, s, F_GRAU2);
    px(cx - 8 * s, cy, F_GELB); px(cx, cy + s, F_GELB); px(cx + 8 * s, cy, F_GELB);
}
static void erde_zeichnen(int cx, int cy, int r)
{
    fkreis(cx, cy, r + 1, F_LINIE);
    fkreis(cx, cy, r, P_ERDE + 4);
    fkreis(cx - r / 3, cy - r / 4, r / 3, P_ERDE + 12);
    fellipse(cx + r / 3, cy + r / 3, r / 3, r / 5, P_ERDE + 11);
    fellipse(cx - r / 4, cy + r / 2, r / 4, r / 6, P_ERDE + 13);
    px(cx - r / 2, cy - r / 2, F_WEISS);
}
static void sonne_zeichnen(int cx, int cy, int r)
{
    int i;
    for (i = 0; i < 8; i++) {
        float a = i * 0.785f + tick_nr * 0.005f;
        dlinie(cx + (int)(cosf(a) * (r + 2)), cy + (int)(sinf(a) * (r + 2)), cx + (int)(cosf(a) * (r + 7)), cy + (int)(sinf(a) * (r + 7)), F_GELB);
    }
    fkreis(cx, cy, r, F_ORANGE);
    fkreis(cx - 1, cy - 1, r - 2, F_GELB);
}
static void mond_klein(int cx, int cy, int r)
{
    fkreis(cx, cy, r + 1, F_LINIE);
    fkreis(cx, cy, r, P_MOND + 12);
    fkreis(cx - r / 3, cy - r / 4, r / 4, P_MOND + 8);
    fkreis(cx + r / 3, cy + r / 3, r / 3, P_MOND + 8);
    fkreis(cx + r / 4, cy - r / 2, r / 6 + 1, P_MOND + 9);
}

/* ---------- kleine Bilder fuer Woerter und Memory (ca. 40x34) ---------- */
enum { B_UFO, B_MOND, B_HASE, B_HELM, B_RING, B_ERDE, B_STERN, B_SONNE, B_WOLKE, B_BALLON, B_RAKETE, B_KOMET,
       B_VOGEL, B_DRACHE, B_SATURN, B_PLANET, B_ASTRONAUT, B_SATELLIT, B_MONDHASE, B_FLUGZEUG, B_ASTEROID, B_HERZ, B_ANZAHL };
static void bildchen(int b, int cx, int cy)
{
    switch (b) {
    case B_UFO: ufo_zeichnen(cx, cy + 3, 1); break;
    case B_MOND: mond_klein(cx, cy, 13); break;
    case B_HASE: luno_zeichnen(cx, cy + 16, 1, 0, 0, 1); break;
    case B_HELM:
        fkreis(cx, cy, 13, F_LINIE); fkreis(cx, cy, 12, F_ANZUG); fkreis(cx + 2, cy + 1, 8, F_HELM2);
        px(cx - 1, cy - 3, F_WEISS); px(cx - 2, cy - 2, F_WEISS); rechteck(cx - 12, cy + 9, 24, 4, F_ANZUG2); break;
    case B_RING: { int i; for (i = 0; i < 3; i++) { kreislinie(cx, cy, 12 - i, i == 1 ? P_GOLD + 7 : P_GOLD + 4); } kreislinie(cx, cy, 9, F_LINIE); kreislinie(cx, cy, 13, F_LINIE); fkreis(cx, cy - 13, 3, F_TUERKIS); px(cx - 1, cy - 14, F_WEISS); break; }
    case B_ERDE: erde_zeichnen(cx, cy, 13); break;
    case B_STERN: bild_gross(&D_STERN, cx - 9, cy - 10, 2); break;
    case B_SONNE: sonne_zeichnen(cx, cy, 8); break;
    case B_WOLKE: wolke_zeichnen(cx, cy + 2, 34, 0); break;
    case B_BALLON: {
        int y;
        for (y = -12; y <= 12; y++) { int w = (int)(11 * sqrtf(1.0f - (float)(y * y) / 145.0f)); if (y > 6) w -= (y - 6) / 2; rechteck(cx - w, cy - 4 + y, 2 * w + 1, 1, (y + 12) / 5 & 1 ? F_GELB : F_ROT); }
        linie(cx - 6, cy + 6, cx - 3, cy + 12, F_HOLZ2); linie(cx + 6, cy + 6, cx + 3, cy + 12, F_HOLZ2);
        rechteck(cx - 4, cy + 12, 9, 5, F_HOLZ); break;
    }
    case B_RAKETE: rakete_zeichnen(cx, cy + 2, 0, 0, 0); break;
    case B_KOMET: komet_zeichnen(cx - 12, cy + 4); break;
    case B_VOGEL: bild_gross(&D_VOGEL1, cx - 11, cy - 7, 2); break;
    case B_DRACHE: drache_zeichnen(cx, cy - 4, 0); break;
    case B_SATURN: saturn_zeichnen(cx, cy, 8, 1.0f, -1, 1); break;
    case B_PLANET: fkreis(cx, cy, 12, F_LINIE); fkreis(cx, cy, 11, F_LILA); fellipse(cx, cy - 3, 11, 2, F_PINK); fellipse(cx, cy + 5, 10, 2, F_PINK); fkreis(cx - 4, cy - 5, 2, F_ROSA); break;
    case B_ASTRONAUT: merle_astronaut(cx - 10, cy + 16, 4, 0); break;
    case B_SATELLIT: satellit_zeichnen(cx, cy); break;
    case B_MONDHASE: mond_klein(cx, cy + 16, 12); luno_zeichnen(cx, cy + 6, 1, 0, 0, 1); break;
    case B_FLUGZEUG: flugzeug_zeichnen(cx, cy, 0); break;
    case B_ASTEROID: asteroid_zeichnen(cx, cy, 12, 0); break;
    default: bild_gross(&D_HERZ, cx - 9, cy - 8, 2); break;
    }
}
