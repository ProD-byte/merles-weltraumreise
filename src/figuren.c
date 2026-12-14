/* Merles Weltraumreise – Figuren und Dinge (wird in spiel.c eingebunden).
   Fast alles wird aus Kreisen, Ellipsen und Linien gemalt; Merle selbst kommt aus den Pixelbildern von Teil 1. */
static void wolke_zeichnen(int cx, int cy, int w, int dunkel);
static void blitz_zeichnen(int x, int y);
static void erde_zeichnen(int cx, int cy, int r);
static void sonne_zeichnen(int cx, int cy, int r);
static void moehre_zeichnen(int cx, int cy);

/* dunkler Schatten unter Figuren: Pixel durch dunklere Farbe ersetzen */
static void schatten_ellipse(int cx, int cy, int rx, int ry) { schatten_weich(cx, cy, rx, ry); }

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
    int i;
    {   /* Glas nur am Rand leicht blaeulich, damit Merles Gesicht klar zu sehen bleibt */
        int x, y;
        for (y = -r; y <= r; y++) for (x = -r; x <= r; x++) {
            int d = x * x + y * y;
            if (d < r * r && d >= (r - 3) * (r - 3) && (unsigned)(cx + x) < W && (unsigned)(cy + y) < H) fb[(cy + y) * W + cx + x] = ltab[L_KALT][fb[(cy + y) * W + cx + x]];
        }
    }
    kreislinie(cx, cy, r, F_LINIE);
    kreislinie(cx, cy, r - 1, F_HELM);
    for (i = 0; i < 7; i++) { float a = 3.6f + i * 0.13f; px(cx + (int)(cosf(a) * (r - 3)), cy + (int)(sinf(a) * (r - 3)), F_WEISS); }
    px(cx - r / 2 + 1, cy - r / 2 + 3, F_WEISS);
    px(cx + r / 2, cy + r / 2, F_HELM2); px(cx + r / 2 + 1, cy + r / 2 - 1, F_HELM2);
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
    int y, ky = cy + 40;                     /* Korb-Oberkante */
    /* Seile */
    linie(cx - 18, cy + 14, cx - 9, ky, F_HOLZ2); linie(cx + 18, cy + 14, cx + 9, ky, F_HOLZ2);
    linie(cx - 6, cy + 24, cx - 4, ky, F_HOLZ2); linie(cx + 6, cy + 24, cx + 4, ky, F_HOLZ2);
    /* Huelle: runde Kugel (r 24), unten weich zum Brennerring zulaufend, gewoelbte Bahnen */
    for (y = -25; y <= 27; y++) {
        int w, x;
        if (y <= 10) w = (int)(sqrtf((float)(24 * 24 - (y + 1) * (y + 1) > 0 ? 24 * 24 - (y + 1) * (y + 1) : 0)) + 0.5f);
        else { float t = (y - 10) / 17.0f; int w10 = (int)(sqrtf(24.0f * 24 - 121) + 0.5f); w = (int)(w10 + (6 - w10) * t * t * (3 - 2 * t) * 0.5f + (6 - w10) * t * 0.5f); }
        if (w < 1) continue;
        for (x = -w; x <= w; x++) {
            float u = (float)x / (w + 0.5f);
            int bahn = (int)((asinf(u) / 3.1416f + 0.5f) * 7.999f), c;
            c = bahn & 1 ? F_GELB : F_ROT;
            if (bahn == 3 || bahn == 4) c = bahn == 3 ? F_WEISS : F_ROT;
            if (x == -w || x == w || y == -25) c = F_LINIE;
            px(cx + x, cy + y, c);
        }
    }
    for (y = -24; y <= 26; y += 1) {   /* Naehte der Bahnen als feine Linien */
        int x;
        for (x = -3; x <= 3; x++) {
            int w = y <= 10 ? (int)sqrtf((float)(24 * 24 - (y + 1) * (y + 1))) : 0, xx;
            if (!w || x == 0) continue;
            xx = (int)(w * sinf(x * 3.1416f / 8.0f));
            if (abs(xx) < w) px(cx + xx, cy + y, x < 0 ? P_ROT + 1 : P_ROT + 2);   /* durchgehende Naht */
        }
    }
    ellipse_licht(cx, cy, 25, 28);
    for (y = 0; y < 5; y++) px(cx - 12 + y, cy - 15 - y, F_WEISS);               /* Glanz */
    px(cx - 13, cy - 12, F_WEISS); px(cx - 14, cy - 10, F_WEISS);
    rechteck(cx - 6, cy + 26, 13, 3, F_HOLZ2);
    /* Brenner mit Flamme und Schein */
    rechteck(cx - 3, cy + 30, 7, 3, F_GRAU2);
    if (flamme) {
        int h = 7 + (int)(tick_nr % 4);
        leuchten(cx, cy + 22, 22, L_WARM, 1);
        fellipse(cx, cy + 30 - h / 2, 4, h / 2 + 1, P_FEUER + 5);
        fellipse(cx, cy + 30 - h / 3, 3, h / 3 + 1, P_FEUER + 11);
        fellipse(cx, cy + 30 - h / 4, 1, h / 4 + 1, P_FEUER + 15);
    }
    /* Merle und Kosmo schauen aus dem Korb, beide mit Gesicht nach vorn */
    {   /* Merle: blondes Haar, seitlicher Pony, offene Haare ueber den Korbrand */
        int mx = cx - 5, my = ky - 7 + wackel, x, y;
        for (y = -8; y <= 7; y++)
            for (x = -8; x <= 8; x++) {
                int d = x * x + (y + 1) * (y + 1);
                if (y < 0 ? d > 64 : abs(x) > 8 - (y > 4)) continue;
                px(mx + x, my + y, d >= 50 && y < 0 ? F_LINIE : abs(x) == 8 ? F_LINIE : y > 3 ? F_SATURN1 : (x + 20) % 4 == 0 ? F_HAAR2 : F_HAAR);
            }
        fellipse(mx, my + 1, 5, 5, F_HAUT);                                       /* Gesicht */
        for (x = -5; x <= 5; x++) { int u = my - 3 + (x + 5) / 4; if (x > -4) vlinie(mx + x, my - 5, u, x > 2 ? F_SATURN1 : F_HAAR); }   /* Pony schraeg */
        px(mx - 2, my + 1, F_LINIE); px(mx + 2, my + 1, F_LINIE);                 /* Augen */
        px(mx - 3, my + 3, F_WANGE); px(mx + 3, my + 3, F_WANGE);
        px(mx - 1, my + 4, F_MUND); px(mx, my + 4, F_MUND); px(mx + 1, my + 4, F_MUND);
    }
    {   /* Kosmo: Raumanzug-Helm mit Gesicht, Antenne blinkt */
        int kx = cx + 7, kyy = ky - 6 + (wackel ? 0 : 1);
        vlinie(kx, kyy - 11, kyy - 8, F_LINIE); fkreis(kx, kyy - 12, 1, (tick_nr / 15) & 1 ? F_ROT : F_ORANGE);
        fkreis(kx, kyy, 8, F_LINIE); fkreis(kx, kyy, 7, F_ANZUG);
        fkreis(kx, kyy + 1, 5, F_HELM2); fkreis(kx, kyy + 1, 4, F_HAUT);
        rechteck(kx - 3, kyy - 3, 7, 2, F_HAAR2);                                  /* Stirnfransen */
        px(kx - 2, kyy + 1, F_LINIE); px(kx + 2, kyy + 1, F_LINIE);
        px(kx - 1, kyy + 3, F_LINIE); px(kx, kyy + 4, F_LINIE); px(kx + 1, kyy + 3, F_LINIE);
        px(kx - 4, kyy - 4, F_WEISS); px(kx - 5, kyy - 3, F_WEISS);              /* Glanz auf dem Helm */
    }
    /* Korb aus Weide */
    rechteck(cx - 12, ky, 25, 13, F_LINIE);
    for (y = 0; y < 11; y++) {
        int x;
        for (x = 0; x < 23; x++) px(cx - 11 + x, ky + 1 + y, ((x + (y / 2 & 1) * 2) & 3) < 2 ? F_HOLZ : F_HELLBRAUN);
    }
    zylinder_licht(cx - 11, ky + 1, 23, 11, 1);
    rechteck(cx - 13, ky, 27, 2, F_HOLZ2); rechteck(cx - 13, ky, 27, 1, F_HELLBRAUN);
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
            else if (rk_dir == 2) px(rk_cx - u * rk_s - i, rk_cy + v * rk_s + j, c);   /* nach links */
            else if (rk_dir == 3) px(rk_cx + v * rk_s + i, rk_cy + u * rk_s + j, c);   /* nach unten */
            else px(rk_cx + u * rk_s + i, rk_cy + v * rk_s + j, c);
        }
}
static void rk_feld(int u0, int u1, int v0, int v1, int c) { int u, v; for (u = u0; u <= u1; u++) for (v = v0; v <= v1; v++) rk_px(u, v, c); }
static int rk_licht(int v, int b, int c)   /* Zylinderlicht quer zur Flugrichtung */
{
    int q = b ? v * 8 / (b + 1) : 0;
    if (q <= -6) return ltab[L_HELL2][c];
    if (q <= -3) return ltab[L_HELL][c];
    if (q >= 6) return ltab[L_DUNKEL2][c];
    if (q >= 2) return ltab[L_DUNKEL][c];
    return c;
}
static int rk_fenster_leer;
static void rakete_zeichnen(int cx, int cy, int richtung, int flamme, int gross)
{
    int u, v;
    licht_pruefen();
    rk_cx = cx; rk_cy = cy; rk_dir = richtung; rk_s = gross ? 2 : 1;
    /* Flamme mit Schein */
    if (flamme) {
        int l = 9 + (int)(tick_nr % 5) + (flamme > 1 ? 7 : 0), gx = richtung ? cx - 22 * rk_s : cx, gy = richtung ? cy : cy + 22 * rk_s;
        leuchten(gx, gy, (7 + l / 2) * rk_s, L_WARM, 1);
        for (u = 0; u < l; u++) {
            int b = 4 - u * 4 / l + ((tick_nr + u) & 1 && u > 3);
            for (v = -b; v <= b; v++) {
                int k = abs(v) * 16 / (b + 1) + u * 10 / l;
                rk_px(-15 - u, v, u < 2 ? P_FEUER + 15 : k < 6 ? P_FEUER + 14 - u / 3 : k < 12 ? P_FEUER + 10 - u / 3 : P_FEUER + 4);
            }
        }
        if ((tick_nr & 3) == 0) {
            float ax = richtung ? (float)(gx - l * rk_s) : (float)gx + zuf(5) - 2, ay = richtung ? (float)gy + zuf(5) - 2 : (float)(gy + l * rk_s);
            teilchen(ax, ay, richtung ? -0.8f - zuff() : (zuff() - 0.5f) * 0.4f, richtung ? (zuff() - 0.5f) * 0.4f : 0.6f + zuff() * 0.5f, P_WOLKE + 6 + zuf(6), 30 + zuf(20), 1);
        }
    }
    /* Flossen */
    for (u = -16; u <= -5; u++) {
        int b = 10 + (u < -11 ? 2 : (u + 11 > 0 ? -(u + 11) / 2 : 0)), c;
        for (v = 5; v <= b; v++) {
            c = v == b || u == -16 ? F_LINIE : F_ROT;
            rk_px(u, v, c == F_LINIE ? c : ltab[L_DUNKEL][c]); rk_px(u, -v, c == F_LINIE ? c : ltab[L_HELL][c]);
        }
    }
    rk_feld(-16, -16, -11, 11, F_LINIE);
    /* Rumpf */
    for (u = -15; u <= 13; u++) {
        int b = u < 6 ? 5 : 5 - (u - 5) * 5 / 9;
        for (v = -b; v <= b; v++) {
            int c = F_WEISS;
            if (u > 6) c = F_ROT;
            if (u == -13 || u == -12) c = F_ROT;
            if (u == 0 || u == -7) c = F_GRAU;                           /* Blechnaehte */
            if (abs(v) == b) c = F_LINIE;
            else c = rk_licht(v, b, c);
            rk_px(u, v, c);
        }
    }
    rk_px(14, 0, F_LINIE); rk_px(15, 0, F_LINIE);
    rk_px(-15, -6, F_GRAU2); rk_px(-15, 6, F_GRAU2);                     /* Duese */
    /* Fenster mit Merle (leer, wenn Merle gerade draussen steht) */
    for (u = -4; u <= 4; u++) for (v = -4; v <= 4; v++) if (u * u + v * v <= 17) rk_px(u - 1, v, u * u + v * v >= 12 ? (u * u + v * v >= 15 ? F_LINIE : F_GRAU) : F_HELM2);
    if (rk_fenster_leer) { rk_px(1, -2, F_WEISS); rk_px(2, -2, F_WEISS); rk_px(2, -1, F_WEISS); }
    else {
    rk_px(0, -1, F_HAUT); rk_px(-1, -1, F_HAUT); rk_px(0, 0, F_HAUT); rk_px(-1, 0, F_HAUT); rk_px(-2, 0, F_HAUT); rk_px(-2, -1, F_HAUT);
    rk_px(1, -1, F_HAAR); rk_px(1, 0, F_HAAR); rk_px(1, 1, F_HAAR); rk_px(0, 1, F_HAAR); rk_px(-1, 1, F_HAAR); rk_px(-2, 1, F_HAAR);
    rk_px(2, -1, F_HAAR); rk_px(2, 0, F_HAAR);
    rk_px(1, -2, F_WEISS); rk_px(2, -2, F_WEISS);
    }
    /* Nieten und Streifen */
    rk_px(-9, -3, F_GRAU2); rk_px(-9, 3, F_GRAU2); rk_px(5, -3, F_GRAU2); rk_px(5, 3, F_GRAU2);
    rk_px(-5, -4, F_BLAU); rk_px(-5, 4, F_BLAU);
}

/* ---------- Kapitaen Orion ---------- */
/* Anzugteil: Rechteck mit Zylinderlicht */
static void anzugteil(int x, int y, int w, int h, int c, int senkrecht)
{
    rechteck(x - 1, y - 1, w + 2, h + 2, F_LINIE);
    rechteck(x, y, w, h, c);
    zylinder_licht(x, y, w, h, senkrecht);
}
/* Kapitaen Orion: ein richtiger Astronaut (gy = Fussunterkante, ca. 120 Pixel gross) */
static void knopf_zeichnen(int cx, int gy, int mund, int redet, int jubel)
{
    float t = (float)tick_nr;
    float atem = sinf(t * 0.05f) * 1.0f;
    int hopp = jubel ? (int)fabsf(sinf(t * 0.12f) * 6) : 0;
    int hy = gy - 100 + (int)atem - hopp, ty = gy - 78 - hopp, blink = (tick_nr % 190) < 7, i;
    float arm = redet ? sinf(t * 0.12f) * 0.45f : sinf(t * 0.03f) * 0.08f;
    /* Rucksack */
    anzugteil(cx - 22, ty - 4, 44, 34, F_GRAU, 1);
    /* Beine und Stiefel */
    anzugteil(cx - 15, ty + 34, 13, 34 + hopp, F_WEISS, 1);
    anzugteil(cx + 2, ty + 34, 13, 34 + hopp, F_WEISS, 1);
    rechteck(cx - 15, ty + 48, 13, 4, F_GRAU); rechteck(cx + 2, ty + 48, 13, 4, F_GRAU);    /* Knie */
    anzugteil(cx - 17, gy - 9, 16, 9, F_GRAU2, 0); anzugteil(cx + 1, gy - 9, 16, 9, F_GRAU2, 0);
    rechteck(cx - 17, gy - 2, 16, 2, F_LINIE); rechteck(cx + 1, gy - 2, 16, 2, F_LINIE);
    /* Rumpf */
    anzugteil(cx - 18, ty, 36, 38, F_WEISS, 1);
    rechteck(cx - 18, ty + 28, 36, 4, F_BLAU); rechteck(cx - 3, ty + 28, 6, 4, F_GRAU);        /* Guertel */
    rechteck(cx - 10, ty + 8, 20, 12, F_LINIE); rechteck(cx - 9, ty + 9, 18, 10, F_GRAU2);    /* Steuerkasten */
    for (i = 0; i < 4; i++) px(cx - 7 + i * 4, ty + 12, ((tick_nr / 12) + i) % 4 == 0 ? F_HELLGRUEN : i & 1 ? F_ROT : F_GELB);
    rechteck(cx - 7, ty + 15, 14, 2, F_HELM2);
    fkreis(cx - 12, ty + 4, 3, F_BLAU); px(cx - 12, ty + 4, F_WEISS); px(cx - 13, ty + 3, F_ROT);  /* Abzeichen */
    rechteck(cx + 8, ty + 3, 6, 4, F_ROT); rechteck(cx + 8, ty + 3, 3, 2, F_BLAU);             /* Flagge */
    /* Arme mit Handschuhen */
    {
        float al = 2.0f - arm, ar = 1.1f + arm * 1.2f;
        int lx = cx - 19 + (int)(cosf(al) * 30), ly = ty + 4 + (int)(sinf(al) * 30);
        int rx = cx + 19 + (int)(cosf(ar) * 30), ry = ty + 4 + (int)(sinf(ar) * 30);
        int k;
        if (jubel) { lx = cx - 30; ly = ty - 26; rx = cx + 30; ry = ty - 26; }
        /* dicke runde Anzugaermel: erst Umriss, dann Fuellung, dann Schattenseite und Manschette */
        for (k = 0; k <= 16; k++) { fkreis(cx - 19 + (lx - cx + 19) * k / 16, ty + 5 + (ly - ty - 5) * k / 16, 6, F_LINIE); fkreis(cx + 19 + (rx - cx - 19) * k / 16, ty + 5 + (ry - ty - 5) * k / 16, 6, F_LINIE); }
        for (k = 0; k <= 16; k++) { fkreis(cx - 19 + (lx - cx + 19) * k / 16, ty + 5 + (ly - ty - 5) * k / 16, 5, F_WEISS); fkreis(cx + 19 + (rx - cx - 19) * k / 16, ty + 5 + (ry - ty - 5) * k / 16, 5, F_WEISS); }
        for (k = 0; k <= 16; k++) { px(cx - 19 + (lx - cx + 19) * k / 16, ty + 9 + (ly - ty - 5) * k / 16, F_SCHNEE3); px(cx + 19 + (rx - cx - 19) * k / 16, ty + 9 + (ry - ty - 5) * k / 16, F_SCHNEE3); }
        fkreis(cx - 19 + (lx - cx + 19) * 13 / 16, ty + 5 + (ly - ty - 5) * 13 / 16, 5, F_GRAU);
        fkreis(cx + 19 + (rx - cx - 19) * 13 / 16, ty + 5 + (ry - ty - 5) * 13 / 16, 5, F_GRAU);
        fkreis(lx, ly, 5, F_LINIE); fkreis(lx, ly, 4, F_GRAU2); kugel_licht(lx, ly, 4, 0);
        fkreis(rx, ry, 5, F_LINIE); fkreis(rx, ry, 4, F_GRAU2); kugel_licht(rx, ry, 4, 0);
    }
    /* Helmring */
    rechteck(cx - 14, hy + 18, 28, 5, F_LINIE); rechteck(cx - 13, hy + 19, 26, 3, F_GRAU2); rechteck(cx - 13, hy + 19, 26, 1, F_WEISS);
    /* Helm: weisse Schale mit grossem Visier */
    fkreis(cx, hy, 22, F_LINIE);
    fkreis(cx, hy, 21, F_WEISS);
    kugel_licht(cx, hy, 21, 0);
    oval(cx + 1, hy + 2, 16, 14, F_LINIE, F_HELM2);
    /* Gesicht hinter dem Visier */
    fellipse(cx + 1, hy + 4, 11, 12, F_HAUT);       /* glatt, ohne Punkteraster */
    fellipse(cx + 1, hy - 7, 11, 4, F_HAAR2); rechteck(cx - 9, hy - 7, 4, 6, F_HAAR2); rechteck(cx + 8, hy - 7, 3, 5, F_HAAR2);
    {
        int ey = hy + 1;
        rechteck(cx - 6, ey - 4, 5, 1, F_HAAR2); rechteck(cx + 3, ey - 4, 5, 1, F_HAAR2);        /* Brauen */
        if (blink) { rechteck(cx - 6, ey, 4, 1, F_LINIE); rechteck(cx + 4, ey, 4, 1, F_LINIE); }
        else { rechteck(cx - 6, ey - 2, 4, 4, F_WEISS); rechteck(cx + 4, ey - 2, 4, 4, F_WEISS);
               rechteck(cx - 5, ey - 1, 2, 3, F_LINIE); rechteck(cx + 5, ey - 1, 2, 3, F_LINIE); px(cx - 5, ey - 1, F_WEISS); px(cx + 5, ey - 1, F_WEISS); }
        px(cx + 1, ey + 3, F_HAUT2); px(cx + 2, ey + 4, F_HAUT2); px(cx, ey + 4, F_HAUT2);    /* Nase */
        px(cx - 7, ey + 5, F_WANGE); px(cx + 9, ey + 5, F_WANGE);
        mund_zeichnen(cx + 1, ey + 9, mund, 0);
        if (mund == 0) { rechteck(cx - 2, ey + 9, 7, 1, F_LINIE); px(cx - 3, ey + 8, F_LINIE); px(cx + 5, ey + 8, F_LINIE); }
    }
    /* Glas mit Spiegelung, goldene Sonnenblende oben */
    for (i = -15; i <= 15; i++) { int yy = hy + 2 - (int)(13 * sqrtf(1.0f - i * i / 256.0f)); px(cx + 1 + i, yy + 1, F_HELM); }
    for (i = 0; i < 9; i++) { float a = 3.5f + i * 0.12f; px(cx + 1 + (int)(cosf(a) * 13), hy + 2 + (int)(sinf(a) * 11), F_WEISS); }
    px(cx - 8, hy + 6, F_WEISS); px(cx - 9, hy + 4, F_WEISS);
    for (i = -14; i <= 14; i++) { int yy = hy - 11 - (14 * 14 - i * i) / 40; rechteck(cx + 1 + i, yy, 1, 3, i < -6 ? P_GOLD + 7 : i < 4 ? P_GOLD + 5 : P_GOLD + 3); }
    /* Lampe und Antenne */
    rechteck(cx - 24, hy - 2, 5, 6, F_GRAU2); px(cx - 24, hy, F_GELB);
    rechteck(cx + 14, hy - 15, 7, 3, F_LINIE); rechteck(cx + 15, hy - 14, 5, 1, F_GRAU2);   /* Fuss auf dem Helm */
    rechteck(cx + 17, hy - 25, 2, 10, F_LINIE); vlinie(cx + 17, hy - 24, hy - 16, F_GRAU2);
    fkreis(cx + 18, hy - 26, 3, F_LINIE); fkreis(cx + 18, hy - 26, 2, (tick_nr / 20) & 1 ? F_ROT : F_ORANGE);
}

/* ---------- Kosmo, der kleine Raumfahrer ---------- */
static int kosmo_schritt = -1, kosmo_dir = 0;     /* Laufen: Schrittphase, -1 = steht */
/* Kosmos Arm: runder Anzugaermel mit Volumen und oranger Faeustling mit Daumen */
static void kosmo_arm(int x0, int y0, int x1, int y1, int k)
{
    int r = k < 2 ? 1 : k + k / 2, n = abs(x1 - x0) + abs(y1 - y0) + 1, i, d;
    for (d = 0; d < 2; d++)
        for (i = 0; i <= n; i++) fkreis(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, d ? r : r + 1, d ? F_ANZUG : F_LINIE);
    if (k >= 2) for (i = n / 2; i <= n; i++) px(x0 + (x1 - x0) * i / n + r / 2, y0 + (y1 - y0) * i / n + r / 2, F_SCHNEE3);
    fkreis(x1, y1, 2 * k + 1, F_LINIE); fkreis(x1, y1, 2 * k, F_ORANGE);
    fkreis(x1 + (x1 > x0 ? -2 : 2) * k, y1 - k, k, F_LINIE); if (k > 1) fkreis(x1 + (x1 > x0 ? -2 : 2) * k, y1 - k, k - 1, F_ORANGE);   /* Daumen */
    if (k >= 2) { px(x1 - k / 2, y1 - k, F_GELB); px(x1 - k / 2 + 1, y1 - k, F_GELB); }
}
static void kosmo_zeichnen(int cx, int gy, int s, int mund, int redet, int winkt)
{
    /* s: 1 = normal (ca. 46 Pixel hoch), 2 = gross */
    float t = (float)tick_nr;
    int hopp = (int)fabsf(sinf(t * 0.05f) * (redet ? 2 : 0.6f));
    int k = s, by = gy - 8 * k - hopp, ky = gy - 30 * k - hopp, r = 11 * k, blink = (tick_nr % 170) < 6;
    /* Beine: stehen oder laufen (kosmo_schritt >= 0: Schrittphase) */
    if (kosmo_schritt >= 0) {
        int ph = kosmo_schritt & 3, i;
        hopp = (ph & 1) ? k : 0;
        by = gy - 8 * k - hopp; ky = gy - 30 * k - hopp;
        for (i = 0; i < 2; i++) {
            int vorn = (ph < 2) == i, hebt = (ph & 1) == 0 && vorn, lx = cx + (i ? 2 : -7) * k + (vorn ? 3 * k : -2 * k), fy = gy - (hebt ? 4 * k : 0);
            rechteck(lx, gy - 9 * k - hopp, 5 * k, fy - (gy - 9 * k - hopp), F_LINIE);
            rechteck(lx + k, gy - 9 * k - hopp, 3 * k, fy - (gy - 9 * k - hopp) - k, F_ANZUG);
            rechteck(lx - k + (kosmo_dir ? 0 : k), fy - 3 * k, 6 * k, 3 * k, F_ORANGE);
        }
    } else {
        rechteck(cx - 7 * k, gy - 9 * k - hopp, 5 * k, 9 * k + hopp, F_LINIE);
        rechteck(cx + 2 * k, gy - 9 * k - hopp, 5 * k, 9 * k + hopp, F_LINIE);
        rechteck(cx - 6 * k, gy - 9 * k - hopp, 3 * k, 8 * k + hopp, F_ANZUG);
        rechteck(cx + 3 * k, gy - 9 * k - hopp, 3 * k, 8 * k + hopp, F_ANZUG);
        rechteck(cx - 8 * k, gy - 3 * k, 6 * k, 3 * k, F_ORANGE); rechteck(cx + 2 * k, gy - 3 * k, 6 * k, 3 * k, F_ORANGE);
    }
    /* Koerper */
    oval(cx, by - 6 * k, 10 * k, 9 * k, F_LINIE, F_ANZUG);
    rechteck(cx - 9 * k, by - 4 * k, 18 * k, 2 * k, F_ORANGE);
    rechteck(cx - 3 * k, by - 11 * k, 6 * k, 5 * k, F_ANZUG2);
    px(cx - 2 * k, by - 10 * k, F_ROT); px(cx + k, by - 10 * k, F_HELLGRUEN);
    ellipse_licht(cx, by - 6 * k, 10 * k, 9 * k);
    /* Arme */
    {
        float w = winkt ? -0.8f + sinf(t * 0.25f) * 0.5f : 2.4f + (redet ? sinf(t * 0.15f) * 0.3f : 0);
        int ax = cx + 9 * k + (int)(cosf(w) * 10 * k), ay = by - 10 * k + (int)(sinf(w) * 10 * k);
        kosmo_arm(cx - 8 * k, by - 10 * k, cx - 14 * k, by - 2 * k, k);
        kosmo_arm(cx + 8 * k, by - 10 * k, ax, ay, k);
    }
    /* Helm mit Gesicht */
    fkreis(cx, ky, r + 1, F_LINIE);
    fkreis(cx, ky, r, F_ANZUG);
    kugel_licht(cx, ky, r, 0);
    fkreis(cx, ky + k, r - 3 * k, F_HELM2);
    fkreis(cx, ky + k, r - 4 * k, F_HAUT);
    rechteck(cx - 6 * k, ky - 6 * k, 12 * k, 3 * k, F_HAAR2);
    if (blink) { rechteck(cx - 4 * k, ky, 2 * k, k, F_LINIE); rechteck(cx + 2 * k, ky, 2 * k, k, F_LINIE); }
    else { rechteck(cx - 4 * k, ky - k, 2 * k, 3 * k, F_LINIE); rechteck(cx + 2 * k, ky - k, 2 * k, 3 * k, F_LINIE); }
    px(cx - 5 * k, ky + 3 * k, F_WANGE); px(cx + 5 * k, ky + 3 * k, F_WANGE);
    if (k == 1) mund_zeichnen(cx, ky + 5, mund, 0);
    else mund_zeichnen(cx, ky + 10, mund, 1);
    /* Licht, Glas und Antenne */
    {                  /* gross: kein Punktraster ueber dem Gesicht, nur ein sauberer Glanzbogen auf dem Glas */
        int i;
        for (i = 0; i < 9; i++) { float w = 3.5f + i * 0.09f; px(cx + (int)(cosf(w) * (r - 4 * k)), ky + k + (int)(sinf(w) * (r - 4 * k)), F_WEISS); px(cx + (int)(cosf(w) * (r - 4 * k - 1)), ky + k + (int)(sinf(w) * (r - 4 * k - 1)), F_WEISS); }
    }
    px(cx - 6 * k, ky - 7 * k, F_WEISS); px(cx - 7 * k, ky - 6 * k, F_WEISS); px(cx - 8 * k, ky - 4 * k, F_WEISS);
    vlinie(cx + 6 * k, ky - r - 6 * k, ky - r + k, F_ANZUG2);
    fkreis(cx + 6 * k, ky - r - 6 * k, k + 1, (tick_nr / 20) & 1 ? F_ROT : F_GELB);
}

/* ---------- Saturn ----------
   ringe: 0 = ohne, 1 = ganz da (dazwischen erscheinen sie von links nach rechts)
   laune: 0 traurig, 1 normal, 2 froh; mund: Mundform beim Sprechen (-1 = keine Mundbewegung) */
static void saturn_ring(int cx, int cy, int r, float ringe, int vorne)
{
    static const signed char band[16] = {0, 3, 5, 6, 4, 7, 9, 10, 8, -1, 11, 12, 10, 9, 6, 2};   /* -1 = Luecke */
    int y, x, a = r * 2 + r / 6, b = a / 4 + 1, ai = r + r / 5;
    float grenze = -a + 2.0f * a * ringe;
    if (ringe <= 0.0f) return;
    licht_pruefen();
    for (y = -b; y <= b; y++) {
        if (vorne && y < 0) continue;
        if (!vorne && y > 0) continue;
        for (x = -a; x <= a; x++) {
            long d = (long)x * x * b * b + (long)y * y * a * a;
            int t, k, c, xx = cx + x, yy = cy + y;
            if (d > (long)a * a * b * b) continue;
            if (x > grenze) continue;
            if (!vorne && x * x + y * y * 16 < r * r && abs(x) < r) continue;     /* hinter dem Planeten */
            t = (int)(sqrtf((float)d) / (float)b);                               /* 0..a */
            if (t < ai) continue;
            k = (t - ai) * 16 / (a - ai + 1);
            if (k > 15) k = 15;
            if (band[k] < 0) continue;
            if (k < 2 && (int)BAYER(xx, yy) > 6) continue;                       /* innen zart */
            c = band[k] < 6 ? P_SATURN + 6 + band[k] : P_EIS + band[k] - 6;
            if (c > P_EIS + 7) c = P_EIS + 7;
            if (x < -a / 2) c = ltab[L_HELL][c];
            if (!vorne && x > 0 && x < r + r / 2) c = ltab[L_DUNKEL2][c];          /* Planetenschatten */
            if ((x * 7 + y * 13 + (int)tick_nr / 5) % 61 == 0) c = F_WEISS;
            if (abs(d - (long)a * a * b * b) < (long)a * b * 2) c = F_LINIE;
            px(xx, yy, c);
        }
    }
}
static void saturn_zeichnen(int cx, int cy, int r, float ringe, int mund, int laune)
{
    int y, rr = r > KM_MAX ? KM_MAX : r, d = 2 * rr + 1;
    const signed char *m;
    licht_pruefen();
    m = kugel_maske(rr);
    saturn_ring(cx, cy, r, ringe, 0);
    for (y = -r; y <= r; y++) {
        float t = 1.0f - (float)(y * y) / (float)(r * r);
        int w = (int)(r * sqrtf(t > 0 ? t : 0) + 0.5f), x, yy = cy + y;
        int bandv = 120 + (rausch(7, (y + r) * 96 / r, 4) - 128) * 3 / 2 + ((((y + r) * 12 / (2 * r + 1)) & 1) ? 40 : -10);
        if ((unsigned)yy >= H) continue;
        for (x = -w; x <= w; x++) {
            int xx = cx + x, v = bandv + (rausch(x * 32 / (r + 1) + 300, (y + r) * 128 / r, 3) - 128) / 4, c, l = 0;
            if ((unsigned)xx >= W) continue;
            if (m) { int my = y * rr / r, mx = x * rr / r; l = m[(my + rr) * d + mx + rr]; if (l == -100) l = -2; }
            v += l * 38 - (laune == 0 && ringe < 0.5f ? 30 : 0);
            c = rampe(P_SATURN, 16, v, xx, yy);
            if (x == -w || x == w) c = F_LINIE;
            fb[yy * W + xx] = (unsigned char)c;
        }
    }
    if (ringe > 0.0f)                                                     /* Schatten der Ringe auf dem Planeten */
        for (y = r / 5; y < r / 5 + 3 + r / 20; y++) { int w = (int)(r * sqrtf(1.0f - (float)(y * y) / (r * r))); tab_zeile_raster(cy + y, cx - w + 1, cx - w + 1 + (int)(2 * w * ringe) - 2, ltab[L_DUNKEL], 16); }
    if (r >= 14) leuchten(cx, cy, r + r / 4, L_WARM, 1);
    /* Gesicht */
    if (r >= 14) {
        int fy = cy - (ringe > 0.3f ? r / 6 : 0);   /* mit Ringen sitzt das Gesicht hoeher, damit der Mund nicht hinter dem Ring verschwindet */
        int e = r / 3, ey = fy - r / 5, blink = (tick_nr % 220) < 8, k = r / 14;
        if (k < 1) k = 1;
        if (blink) { rechteck(cx - e - 2 * k, ey, 4 * k, k, F_LINIE); rechteck(cx + e - 2 * k, ey, 4 * k, k, F_LINIE); }
        else {
            fkreis(cx - e, ey, 2 * k + 1, F_WEISS); fkreis(cx + e, ey, 2 * k + 1, F_WEISS);
            fkreis(cx - e + (laune == 0 ? 0 : 1), ey + (laune == 0 ? 1 : 0), k + 1, F_LINIE);
            fkreis(cx + e + (laune == 0 ? 0 : 1), ey + (laune == 0 ? 1 : 0), k + 1, F_LINIE);
            px(cx - e - k / 2, ey - k, F_WEISS); px(cx + e - k / 2, ey - k, F_WEISS);
        }
        if (laune == 0) {   /* traurige Brauen und Traene */
            linie(cx - e - 3 * k, ey - 3 * k - 1, cx - e + 2 * k, ey - 5 * k - 1, F_LINIE);
            linie(cx + e + 3 * k, ey - 3 * k - 1, cx + e - 2 * k, ey - 5 * k - 1, F_LINIE);
            if ((tick_nr / 40) % 3 == 0) { int ty = ey + 4 * k + (int)(tick_nr % 40) / 4; fellipse(cx - e - 2 * k, ty, k, k + 1, F_HELM); px(cx - e - 2 * k, ty - k, F_WEISS); }
        }
        fkreis(cx - e - 3 * k, ey + 4 * k, k + 1, F_WANGE); fkreis(cx + e + 3 * k, ey + 4 * k, k + 1, F_WANGE);
        if (mund >= 0 && mund != 0) mund_zeichnen(cx, fy + r / 3, mund, r >= 30);
        else if (laune == 0) traurig_mund(cx, fy + r / 3 + 2, r / 5);
        else mund_zeichnen(cx, fy + r / 3, 0, r >= 30);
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
    ellipse_licht(cx, gy - 9 * k - hopp, 10 * k, 9 * k);
    /* Kopf */
    oval(cx, ky, 9 * k, 8 * k, F_LINIE, F_WEISS);
    ellipse_licht(cx, ky, 9 * k, 8 * k);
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
static Spr ast_spr[24];
static void male_asteroid(int cx, int cy, int r)
{
    int x, y;
    for (y = -r - 2; y <= r + 2; y++)
        for (x = -r - 2; x <= r + 2; x++) {
            float a = atan2f((float)y, (float)x);
            int rand = r - 1 + (rausch((int)(a * 40 + 200), r * 9, 3) - 128) * r / 300, d2 = x * x + y * y, v, n, n2;
            if (d2 > rand * rand) continue;
            n = fbm(x * 4 + r * 50, y * 4, 3, 3); n2 = fbm(x * 4 + r * 50 + 5, y * 4 + 5, 3, 3);
            v = 150 - (x + y) * 70 / (r + 1) + (n2 - n) * 5 - d2 * 60 / (rand * rand + 1);
            px(cx + x, cy + y, d2 > (rand - 1) * (rand - 1) ? F_LINIE : rampe(P_SZ + 16, 8, v, cx + x, cy + y));
        }
    for (x = 0; x < 3; x++) {                            /* Krater */
        int kx = cx + (x - 1) * r / 2 + (x == 1 ? 1 : 0), ky = cy + (x == 2 ? r / 3 : -r / 4), kr = r / 5 + 1;
        fkreis(kx, ky, kr, ltab[L_DUNKEL2][P_SZ + 18 > 0 ? P_SZ + 19 : 0]);
        px(kx + kr - 1, ky + kr - 1, P_SZ + 22);
    }
}
static void asteroid_zeichnen(int cx, int cy, int r, int dreh)
{
    if (r < 4) r = 4;
    if (r > 23) r = 23;
    if (!ast_spr[r].p) {
        verlauf(P_SZ + 16, 8, 14, 9, 5, 50, 40, 28);
        licht_pruefen();
        spr_bauen(&ast_spr[r], 2 * r + 6, 2 * r + 6, male_asteroid, r);
    }
    spr_zeichnen(&ast_spr[r], cx, cy, (dreh / 50) & 3);
}
static void komet_zeichnen(int cx, int cy)
{
    int i, j;
    for (i = 0; i < 46; i++) {
        int b = 6 - i / 8, yy = cy - i / 3;
        for (j = -b; j <= b; j++) {
            int xx = cx + i, v = 255 - i * 5 - abs(j) * 30;
            if (v < 40 || (int)BAYER(xx, yy + j) * 16 > v + 40) continue;
            px(xx, yy + j, rampe(P_EIS, 8, v, xx, yy + j));
        }
    }
    leuchten(cx, cy, 14, L_KALT, 2);
    fkreis(cx, cy, 4, P_EIS + 6);
    fkreis(cx - 1, cy - 1, 2, F_WEISS);
    if ((tick_nr & 3) == 0) teilchen((float)cx + 4, (float)cy, 0.6f + zuff(), (zuff() - 0.6f) * 0.5f, P_EIS + 5 + zuf(3), 20, 1);
}
static void satellit_zeichnen(int cx, int cy)
{
    int i;
    rechteck(cx - 26, cy - 5, 18, 10, F_LINIE); rechteck(cx + 9, cy - 5, 18, 10, F_LINIE);
    for (i = 0; i < 4; i++) { rechteck(cx - 25 + i * 4, cy - 4, 3, 8, P_BLAU + 2); rechteck(cx + 10 + i * 4, cy - 4, 3, 8, P_BLAU + 2); px(cx - 25 + i * 4, cy - 4, P_BLAU + 6); px(cx + 10 + i * 4, cy - 4, P_BLAU + 6); }
    if ((tick_nr / 25) & 1) { px(cx - 26, cy - 6, F_ROT); leuchten(cx - 26, cy - 6, 5, L_WARM, 1); }
    rechteck(cx - 9, cy - 1, 19, 2, F_GRAU);
    oval(cx, cy, 7, 6, F_LINIE, P_GOLD + 5);
    for (i = -5; i <= 5; i += 3) vlinie(cx + i, cy - 4, cy + 4, P_GOLD + 3);
    ellipse_licht(cx, cy, 7, 6);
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
    ellipse_licht(cx, cy, 14 * s, 4 * s);
    rechteck(cx - 13 * s, cy, 26 * s, s, F_GRAU2);
    px(cx - 8 * s, cy, F_GELB); px(cx, cy + s, F_GELB); px(cx + 8 * s, cy, F_GELB);
}
static void mond_klein(int cx, int cy, int r)
{
    fkreis(cx, cy, r + 1, F_LINIE);
    fkreis(cx, cy, r, P_MOND + 12);
    fkreis(cx - r / 3, cy - r / 4, r / 4, P_MOND + 8);
    fkreis(cx + r / 3, cy + r / 3, r / 3, P_MOND + 8);
    fkreis(cx + r / 4, cy - r / 2, r / 6 + 1, P_MOND + 9);
    px(cx - r / 3 + 1, cy - r / 4 + 1, P_MOND + 14);
    kugel_licht(cx, cy, r, 1);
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

/* gefuellter Fuenfzackstern mit Umriss und Glanz, frei skalierbar */
static void stern_gross(int cx, int cy, int r)
{
    int x, y, k;
    float px_[10], py_[10];
    for (k = 0; k < 10; k++) { float w = -1.5708f + k * 0.62832f, rr = k & 1 ? r * 0.45f : (float)r; px_[k] = cx + cosf(w) * rr; py_[k] = cy + 2 + sinf(w) * rr; }
    for (y = cy - r - 1; y <= cy + r + 3; y++)
        for (x = cx - r - 1; x <= cx + r + 1; x++) {
            int innen = 0, rand = 0, a, b;
            for (a = 0, b = 9; a < 10; b = a++)
                if (((py_[a] > y + 0.5f) != (py_[b] > y + 0.5f)) && (x + 0.5f < (px_[b] - px_[a]) * (y + 0.5f - py_[a]) / (py_[b] - py_[a]) + px_[a])) innen = !innen;
            if (!innen) continue;
            {   /* Rand: ein Nachbar draussen */
                int d, dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
                for (d = 0; d < 4 && !rand; d++) {
                    int in2 = 0; float qx = x + dx[d] + 0.5f, qy = y + dy[d] + 0.5f;
                    for (a = 0, b = 9; a < 10; b = a++)
                        if (((py_[a] > qy) != (py_[b] > qy)) && (qx < (px_[b] - px_[a]) * (qy - py_[a]) / (py_[b] - py_[a]) + px_[a])) in2 = !in2;
                    if (!in2) rand = 1;
                }
            }
            px(x, y, rand ? F_LINIE : (x - cx) + (y - cy) < -r / 3 ? F_WEISS : (x - cx) + (y - cy) > r / 2 ? F_GOLD : F_GELB);
        }
}
static void herz_gross(int cx, int cy, int r)
{
    int x, y;
    for (y = -r; y <= r; y++)
        for (x = -r; x <= r; x++) {
            float fx = x / (float)r * 1.2f, fy = -y / (float)r * 1.3f + 0.25f, q = fx * fx + fy * fy - 1, v = q * q * q - fx * fx * fy * fy * fy;
            float fx2 = (abs(x) + 1) / (float)r * 1.2f, fy2 = -(y - 1) / (float)r * 1.3f + 0.25f, q2 = fx2 * fx2 + fy2 * fy2 - 1, v2 = q2 * q2 * q2 - fx2 * fx2 * fy2 * fy2 * fy2;
            if (v > 0) continue;
            px(cx + x, cy + y, v2 > 0 ? F_LINIE : (x < -r / 3 && y < -r / 4) ? F_ROSA : F_ROT);
        }
}
/* grosse Bilder fuer die Karten beim Lesen und Schatten: neu gezeichnet, nicht hochgezoomt */
static void bildchen_gross(int b, int cx, int cy)
{
    int i, y;
    switch (b) {
    case B_UFO: ufo_zeichnen(cx, cy + 4, 2); break;
    case B_MOND: mond_klein(cx, cy, 22); break;
    case B_HELM:
        fkreis(cx, cy, 23, F_LINIE); fkreis(cx, cy, 22, F_ANZUG); fkreis(cx + 3, cy + 2, 15, F_LINIE); fkreis(cx + 3, cy + 2, 14, F_HELM2);
        fellipse(cx - 2, cy - 5, 3, 5, F_WEISS); rechteck(cx - 20, cy + 16, 40, 7, F_ANZUG2); rahmen(cx - 21, cy + 15, 42, 9, F_LINIE); break;
    case B_RING:
        for (i = 0; i < 5; i++) kreislinie(cx, cy + 3, 19 - i, i == 0 || i == 4 ? F_LINIE : i == 1 ? P_GOLD + 8 : P_GOLD + 5);
        fkreis(cx, cy - 18, 6, F_LINIE); fkreis(cx, cy - 18, 5, F_TUERKIS); fkreis(cx - 2, cy - 20, 1, F_WEISS); break;
    case B_ERDE: erde_zeichnen(cx, cy, 22); break;
    case B_STERN: stern_gross(cx, cy, 22); break;
    case B_BALLON:
        for (y = -20; y <= 18; y++) { int w = (int)(18 * sqrtf(fmaxf(0.0f, 1.0f - (float)(y * y) / 400.0f))); if (y > 8) w -= (y - 8); if (w < 1) continue; rechteck(cx - w - 1, cy - 6 + y, 2 * w + 3, 1, F_LINIE); rechteck(cx - w, cy - 6 + y, 2 * w + 1, 1, ((y + 20) / 8) & 1 ? F_GELB : F_ROT); }
        linie(cx - 9, cy + 12, cx - 5, cy + 20, F_HOLZ2); linie(cx + 9, cy + 12, cx + 5, cy + 20, F_HOLZ2);
        rechteck(cx - 7, cy + 20, 15, 8, F_LINIE); rechteck(cx - 6, cy + 21, 13, 6, F_HOLZ); break;
    case B_SONNE:       /* klare Sonne mit Strahlen, ohne Punktschein */
        for (i = 0; i < 12; i++) { float w = i * 0.5236f; int x1 = cx + (int)(cosf(w) * 14), y1 = cy + (int)(sinf(w) * 14), x2 = cx + (int)(cosf(w) * (i & 1 ? 19 : 23)), y2 = cy + (int)(sinf(w) * (i & 1 ? 19 : 23)); linie(x1, y1, x2, y2, F_ORANGE); linie(x1 + 1, y1, x2 + 1, y2, F_GELB); }
        fkreis(cx, cy, 13, F_LINIE); fkreis(cx, cy, 12, F_GELB); fkreis(cx + 2, cy + 2, 9, F_GELB); fellipse(cx + 4, cy + 5, 6, 4, F_GOLD); fkreis(cx - 4, cy - 4, 3, F_WEISS);
        break;
    case B_MONDHASE: mond_klein(cx + 16, cy + 14, 10); luno_zeichnen(cx - 4, cy + 27, 1, 0, 0, 1); break;
    case B_SATURN: saturn_zeichnen(cx, cy, 13, 1.0f, -1, 1); break;
    case B_PLANET: fkreis(cx, cy, 22, F_LINIE); fkreis(cx, cy, 21, F_LILA); fellipse(cx, cy - 6, 20, 4, F_PINK); fellipse(cx, cy + 9, 18, 4, F_PINK); fkreis(cx - 8, cy - 9, 4, F_ROSA); break;
    case B_ASTEROID: asteroid_zeichnen(cx, cy, 15, 0); break;
    case B_HERZ: herz_gross(cx, cy, 22); break;
    default: bildchen(b, cx, cy); break;
    }
}
