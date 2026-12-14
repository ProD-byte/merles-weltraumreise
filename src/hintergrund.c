/* Merles Weltraumreise – Hintergruende (wird in spiel.c eingebunden).
   Grosse, ruhige Teile (Berge, Waelder, Felder, Nebel, Mondgestein, Stationswaende) werden einmal als Ebene
   gemalt (Rauschen, Licht von links oben, Raster) und dann jedes Bild mit Parallaxe kopiert.
   Jede Szene setzt ihre Farbverlaeufe selbst; die Palette wird jedes Bild neu uebertragen. */

/* ---------- Farben je Szene ---------- */
static void rampen_standard(void)
{
    verlauf(P_NEBEL, 8, 5, 2, 14, 40, 14, 44);        /* Nebel: lila -> pink */
    verlauf(P_NEBEL + 8, 8, 2, 7, 20, 18, 44, 56);    /* Nebel: blau -> tuerkis */
    verlauf(P_WOLKE, 16, 14, 16, 26, 63, 63, 63);     /* Wolken: Gewittergrau -> weiss */
    verlauf(P_HUEGEL, 8, 6, 20, 8, 36, 56, 22);
    verlauf(P_SZ, 8, 14, 18, 26, 44, 48, 54);         /* Stahl */
    verlauf(P_SZ + 8, 8, 4, 14, 18, 22, 44, 46);      /* Tuerkis-Stahl */
    verlauf(P_SZ + 16, 8, 30, 18, 4, 63, 52, 24);     /* Bernstein */
    verlauf(P_MOND, 16, 8, 8, 10, 60, 59, 56);
}

/* ---------- weiche Wolke aus Rauschen (nur beim Vorbereiten, ist langsam) ----------
   hell: Grundhelligkeit 0..255 (Gewitter ~70, normal ~200) */
/* Bilderbuch-Wolke aus runden Bauschen: flacher Boden, Licht von oben links, Schattenrand unten rechts */
static void wolke_bausch(int bx, int by, int r, int boden, int hell)
{
    int i, j;
    for (j = -r; j <= r; j++) {
        int yy = by + j;
        if (yy > boden || (unsigned)yy >= H) continue;
        for (i = -r; i <= r; i++) {
            int d = i * i + j * j, v, xx = bx + i;
            if (d > r * r + r / 2 || (unsigned)xx >= W) continue;
            v = hell + 40 - (j + r) * 70 / (2 * r + 1) - i * 20 / (r + 1);
            if (d > (r - 2) * (r - 2) && i + j > 0) v -= 45;               /* Schattenrand */
            if (d < (r / 2) * (r / 2) && i + j < -r / 2) v += 30;           /* Glanz */
            if (yy > boden - 3) v -= 40;                                    /* Unterseite */
            px(xx, yy, rampe(P_WOLKE, 16, v, xx, yy));
        }
    }
}
static void wolke_voll(int cx, int cy, int rx, int ry, int seed, int hell)
{
    int n = 3 + rx / 9, k, boden = cy + ry / 3 + 1;
    if (n > 9) n = 9;
    for (k = 0; k < n; k++) {                                   /* untere Reihe */
        float t = n > 1 ? (float)k / (n - 1) : 0.5f, sb = sinf(t * 3.1416f);
        int r = (int)(ry * (0.35f + 0.3f * sb)) + (rperm[(seed + k * 7) & 255] % 3), x = cx - rx + r + (int)(t * (2 * rx - 2 * r));
        wolke_bausch(x, boden - r + 2, r, boden, hell - 10);
    }
    for (k = 0; k < n - 2; k++) {                               /* obere Bausche */
        float t = n > 3 ? (float)k / (n - 3) : 0.5f, sb = sinf((0.15f + t * 0.7f) * 3.1416f);
        int r = (int)(ry * (0.4f + 0.35f * sb)) + (rperm[(seed * 3 + k * 11) & 255] % 4), x = cx - rx * 2 / 3 + (int)(t * rx * 4 / 3) + (rperm[(seed + k) & 255] % 5) - 2;
        wolke_bausch(x, boden - r - (int)(ry * 0.5f * sb), r, boden, hell);
    }
}
/* Sonne mit Schein */
static void sonne_hell(int cx, int cy, int r)
{
    int i;
    leuchten(cx, cy, r * 5, L_WARM, 1);
    leuchten(cx, cy, r * 3, L_HELL, 1);
    leuchten(cx, cy, r * 2, L_HELL, 2);
    licht_pruefen();
    for (i = 0; i < 12; i++) {                /* Strahlen */
        float a = i * 0.5236f + tick_nr * 0.002f;
        int k, l = r * 2 + (i & 1) * r * 2;
        for (k = r + 2; k < r + l; k++) {
            int x = cx + (int)(cosf(a) * k), y = cy + (int)(sinf(a) * k);
            if ((unsigned)x < W && (unsigned)y < H && (int)BAYER(x, y) * (r + l) < (r + l - k) * 12)
                fb[y * W + x] = ltab[L_HELL][fb[y * W + x]];
        }
    }
    {
        int x, y;
        for (y = -r; y <= r; y++)
            for (x = -r; x <= r; x++) {
                int d = x * x + y * y;
                if (d > r * r + r) continue;
                px(cx + x, cy + y, rampe(P_GOLD, 8, 255 - d * 120 / (r * r + 1) - (x + y) * 4, cx + x, cy + y));
            }
        rechteck(cx - r / 3, cy - r / 2, 2, 2, F_WEISS);
    }
}
static void sonne_zeichnen(int cx, int cy, int r) { sonne_hell(cx, cy, r); }

/* ---------- Baeume, Haeuser ---------- */
static void baum(int x, int gy, int h)
{
    int k, r = h / 3 + 1;
    rechteck(x - 1, gy - h / 3 - 1, 3, h / 3 + 1, F_HOLZ2);
    px(x - 1, gy - h / 3, F_HOLZ);
    for (k = 0; k < 5; k++) {
        int bx = x + (k == 1 ? -r / 2 : k == 2 ? r / 2 : 0), by = gy - h / 2 - h / 6 + (k == 3 ? -r / 2 : k == 4 ? r / 3 : 0);
        int rr = k == 0 ? r : r * 2 / 3, i, j;
        for (j = -rr; j <= rr; j++)
            for (i = -rr; i <= rr; i++) {
                int d = i * i + j * j, v;
                if (d > rr * rr + rr) continue;
                v = 170 - (i + j) * 90 / (rr + 1) + ((rausch((x + i) * 3, (by + j) * 3, 2)) - 128) / 2 - d * 40 / (rr * rr + 1);
                px(bx + i, by + j, rampe(P_HUEGEL, 8, v, bx + i, by + j));
            }
    }
}
/* art: 0 runder Laubbaum, 1 Apfelbaum, 2 Pappel, 3 Busch, 4 Birke */
static void baum_art(int x, int gy, int h, int art)
{
    int i, j;
    if (art == 0) { baum(x, gy, h); return; }
    if (art == 1) {
        baum(x, gy, h);
        for (i = 0; i < 7; i++) { int ax = x + (int)(rperm[(x + i * 17) & 255] % (h * 2 / 3 + 1)) - h / 3, ay = gy - h / 2 - h / 6 + (int)(rperm[(x * 3 + i * 29) & 255] % (h / 2 + 1)) - h / 4; px(ax, ay, F_ROT); px(ax + 1, ay, P_ROT + 2); }
        return;
    }
    if (art == 2 || art == 4) {                                  /* schlanke Krone */
        int rx = art == 2 ? h / 6 + 1 : h / 4 + 1, ry = h / 2, cy = gy - h / 2 - 2;
        rechteck(x - 1, gy - h / 4, 2, h / 4, art == 4 ? F_WEISS : F_HOLZ2);
        if (art == 4) { px(x - 1, gy - 3, F_LINIE); px(x, gy - 6, F_LINIE); }
        for (j = -ry; j <= ry; j++)
            for (i = -rx; i <= rx; i++) {
                long d = (long)i * i * ry * ry + (long)j * j * rx * rx;
                if (d > (long)rx * rx * ry * ry) continue;
                px(x + i, cy + j, rampe(P_HUEGEL, 8, (art == 4 ? 200 : 150) - (i + j / 2) * 120 / (rx + 1), x + i, cy + j));
            }
        return;
    }
    for (i = -h / 2; i <= h / 2; i++) {                          /* Busch */
        int hh = (int)(h / 3 * sqrtf(1.0f - (float)(i * i) / (h * h / 4 + 1))) + 1;
        for (j = 0; j < hh; j++) px(x + i, gy - 1 - j, rampe(P_HUEGEL, 8, 120 - i * 60 / (h / 2 + 1) + j * 40 / hh, x + i, gy - 1 - j));
    }
    if (h > 10) { px(x - 2, gy - h / 4, F_ROSA); px(x + 3, gy - h / 5, F_GELB); px(x + 1, gy - h / 4 - 1, F_WEISS); }
}
/* Scheune, Windmuehle, Heu, Zaun, Tiere */
static void scheune(int x, int gy, int w, int h)
{
    int i, dh = h * 2 / 3;
    licht_pruefen();
    rechteck(x, gy - h, w, h, P_ROT + 3); rechteck(x + w - 3, gy - h, 3, h, P_ROT + 1);
    for (i = x + 2; i < x + w - 3; i += 3) vlinie(i, gy - h, gy - 1, P_ROT + 2);
    rahmen(x - 1, gy - h - 1, w + 2, h + 1, F_LINIE);
    for (i = 0; i <= dh; i++) { int a = w / 2 + 1 - i * (w / 2 + 1) / (dh + 1) + 1; rechteck(x + w / 2 - a, gy - h - i, 2 * a, 1, i & 1 ? F_GRAU : F_GRAU2); px(x + w / 2 - a - 1, gy - h - i, F_LINIE); px(x + w / 2 + a, gy - h - i, F_LINIE); }
    rechteck(x + w / 2 - 4, gy - 9, 8, 9, F_WEISS); rechteck(x + w / 2 - 3, gy - 8, 6, 8, P_ROT + 2);
    linie(x + w / 2 - 3, gy - 8, x + w / 2 + 2, gy - 1, F_WEISS); linie(x + w / 2 + 2, gy - 8, x + w / 2 - 3, gy - 1, F_WEISS);
    rechteck(x + w / 2 - 2, gy - h - dh / 2, 4, 3, F_LINIE); px(x + w / 2 - 1, gy - h - dh / 2 + 1, F_GELB);
}
static void muehle_rumpf(int x, int gy)
{
    int y;
    for (y = 0; y < 30; y++) { int w = 7 - y / 7; rechteck(x - w, gy - 1 - y, 2 * w + 1, 1, y & 1 ? F_SCHNEE2 : F_WEISS); rechteck(x + w - 1, gy - 1 - y, 2, 1, F_GRAU); px(x - w - 1, gy - 1 - y, F_LINIE); px(x + w + 1, gy - 1 - y, F_LINIE); }
    for (y = 0; y < 6; y++) rechteck(x - 4 + y / 2, gy - 36 + y, 9 - y, 1, P_ROT + 3 + (y & 1));
    rechteck(x - 2, gy - 8, 4, 7, F_HOLZ2); rechteck(x - 1, gy - 22, 3, 3, F_LINIE); px(x, gy - 21, F_GELB);
}
static void muehle_fluegel(int x, int y, float a)
{
    int k;
    for (k = 0; k < 4; k++) {
        float b = a + k * 1.5708f, c = cosf(b), s = sinf(b);
        int i;
        for (i = 2; i < 17; i++) {
            int px1 = x + (int)(c * i), py1 = y + (int)(s * i), qx = x + (int)(c * i - s * 4), qy = y + (int)(s * i + c * 4);
            px(px1, py1, F_HOLZ2);
            if (i > 4) linie(px1, py1, qx, qy, (i & 1) ? F_WEISS : F_SCHNEE3);
        }
    }
    fkreis(x, y, 2, F_HOLZ2); px(x, y, F_LINIE);
}
static void heuhaufen(int x, int gy, int r)
{
    int i, j;
    for (j = 0; j <= r; j++) for (i = -r; i <= r; i++) if (i * i + j * j * 2 <= r * r) px(x + i, gy - 1 - j, rampe(P_SZ + 16, 8, 200 - (i + j) * 60 / (r + 1) - (((i + j) & 3) == 0 ? 30 : 0), x + i, gy - 1 - j));
}
static void zaun(int x0, int x1, int gy)
{
    int x;
    for (x = x0; x <= x1; x++) { if ((x - x0) % 5 == 0) { vlinie(x, gy - 6, gy - 1, F_HOLZ2); px(x, gy - 7, F_HOLZ); } else { px(x, gy - 5, F_HOLZ); px(x, gy - 3, F_HOLZ); } }
}
static void tier(int x, int gy, int kuh, int dir)
{
    int d = dir ? 1 : -1;
    rechteck(x - 4, gy - 6, 9, 4, F_LINIE); rechteck(x - 3, gy - 5, 7, 2, kuh ? F_WEISS : F_SCHNEE2);
    if (kuh) { px(x - 1, gy - 5, F_LINIE); px(x + 2, gy - 4, F_LINIE); px(x + 3, gy - 5, F_LINIE); }
    else { px(x - 2, gy - 6, F_WEISS); px(x + 1, gy - 6, F_WEISS); px(x + 3, gy - 6, F_WEISS); }
    rechteck(x + d * 5 - (d < 0 ? 2 : 0), gy - 8, 3, 3, kuh ? F_WEISS : F_LINIE); px(x + d * 6, gy - 7, F_LINIE);
    if (kuh) px(x + d * 5, gy - 9, F_HELLBRAUN);
    vlinie(x - 3, gy - 2, gy - 1, F_LINIE); vlinie(x + 3, gy - 2, gy - 1, F_LINIE);
}
static void tanne(int x, int gy, int h)
{
    int y;
    rechteck(x - 1, gy - 3, 2, 3, F_HOLZ2);
    for (y = 0; y < h; y++) {
        int w = (y % (h / 3 + 1)) * 2 / 3 + y / 4 + 1, i;
        for (i = -w; i <= w; i++) {
            int v = 120 - i * 50 / (w + 1) + (y & 1) * 20 - (i > 0 ? 40 : 0);
            px(x + i, gy - 3 - h + y, rampe(P_SZ + 8, 8, v, x + i, gy - 3 - h + y));
        }
    }
}
/* Haus: Wand, Ziegeldach, Fenster mit Licht, Tuer; kirche = Turm mit Uhr */
static int haus_wand = -1, haus_fachwerk = -1;   /* -1 = nach x waehlen */
static void haus(int x, int gy, int w, int h, int dach, int kirche)
{
    int i, j, dh = (licht_pruefen(), w / 2 + 2), wand = haus_wand >= 0 ? haus_wand : kirche ? F_SCHNEE2 : (x & 4) ? F_WEISS : F_HELLBRAUN;
    rechteck(x, gy - h, w, h, wand);
    rechteck(x + w - 2, gy - h, 2, h, ltab[L_DUNKEL][wand]);          /* Schattenseite */
    rahmen(x - 1, gy - h - 1, w + 2, h + 1, F_LINIE);
    if (!kirche && (haus_fachwerk >= 0 ? haus_fachwerk : (x & 8)) && w > 12)                                 /* Fachwerk */
        for (i = x + 3; i < x + w - 2; i += 5) { vlinie(i, gy - h, gy - 1, F_HOLZ2); linie(i, gy - h, i + 4, gy - h + 5, F_HOLZ2); }
    for (j = 0; j <= dh; j++) {                                       /* Dach mit Ziegelreihen */
        int y = gy - h - dh + j, x0 = x + w / 2 - j - 1, x1 = x + w / 2 + j;
        for (i = x0; i <= x1; i++) {
            int db = dach == F_ROT ? P_ROT : dach, c;
            if (db >= 96) c = rampe(db, db == P_BLAU ? 7 : 8, 160 - (i - x0) * 60 / (x1 - x0 + 1) - ((j & 1) ? 30 : 0) - (((i + (j / 2) * 2) & 3) == 0 ? 40 : 0), i, y);
            else c = (j & 1) ? F_HOLZ2 : dach;
            px(i, y, c);
        }
        px(x0 - 1, y, F_LINIE); px(x1 + 1, y, F_LINIE);
    }
    if (!kirche) { rechteck(x + w - 5, gy - h - dh + 1, 3, 4, F_ROT); rechteck(x + w - 5, gy - h - dh, 3, 1, F_LINIE); }
    rechteck(x + w / 2 - 2, gy - 7, 4, 7, F_HOLZ2); px(x + w / 2 + 1, gy - 4, F_GOLD);
    if (w > 11)
        for (i = 0; i < 2; i++) {
            int fx = i ? x + w - 7 : x + 3, fy = gy - h + 3;
            rechteck(fx, fy, 4, 4, F_LINIE); rechteck(fx + 1, fy + 1, 2, 2, (x / 7 + i) % 3 ? F_HELM2 : F_GELB);
            px(fx + 1, fy + 1, F_WEISS);
        }
    if (kirche) {
        int tx = x + w / 2 - 4, ty = gy - h - dh - 22;
        rechteck(tx, ty, 8, 22 + dh, F_SCHNEE2); rechteck(tx + 6, ty, 2, 22 + dh, F_GRAU);
        rahmen(tx - 1, ty, 10, 22 + dh, F_LINIE);
        fkreis(tx + 4, ty + 7, 2, F_WEISS); px(tx + 4, ty + 6, F_LINIE); px(tx + 5, ty + 7, F_LINIE);
        for (i = 0; i < 10; i++) rechteck(tx + 4 - i / 2, ty - 12 + i, i + 1, 1, rampe(P_ROT, 8, 140 - i * 6, tx, ty - 12 + i));
        vlinie(tx + 4, ty - 18, ty - 12, P_GOLD + 6);
        rechteck(tx + 2, ty - 16, 5, 1, P_GOLD + 6);
    }
}

/* ======================= Tag: Dorf (Ballon) ======================= */
static void dorf_farben(void)
{
    himmel_farben3(18, 12, 26, 56, 30, 46, 63, 54, 58, 62);
    verlauf(P_SZ, 8, 22, 30, 46, 50, 54, 62);         /* ferne Berge (Dunst) */
    verlauf(P_SZ + 8, 8, 3, 12, 8, 22, 40, 16);       /* Wald */
    verlauf(P_SZ + 16, 8, 34, 24, 6, 63, 56, 26);     /* Kornfelder */
    verlauf(P_NEBEL, 8, 26, 16, 8, 50, 36, 20);       /* Acker braun */
    verlauf(P_NEBEL + 8, 8, 30, 44, 10, 52, 60, 24);  /* helle Wiese */
    verlauf(P_HUEGEL, 8, 6, 22, 6, 34, 54, 18);
    verlauf(P_WOLKE, 16, 30, 36, 50, 63, 63, 63);
}
/* Bergkette als Hoehenlinie; Gestein mit Licht von links, Schnee oben */
static int ridge_glatt(int wx, int basis, int amp, int seed)
{
    return basis - (fbm(wx + seed, seed, 6, 3) - 60) * amp / 140;
}
static int ridge(int wx, int basis, int amp, int seed)
{
    return ridge_glatt(wx, basis, amp, seed) - (rausch(wx * 2 + seed, seed + 9, 3) - 128) * amp / 1400;
}
/* Bilderbuch-Flanken: Licht von links, Schattenseite rechts vom Grat, nach unten breiter werdend */
#define RG_RAND 90
static short rg[W + 2 * RG_RAND];
static void rg_fuellen(int wx0, int basis, int amp, int seed)
{
    int i;
    for (i = 0; i < W + 2 * RG_RAND; i++) rg[i] = (short)ridge_glatt(wx0 + i - RG_RAND, basis, amp, seed);
}
static int flanke(int x, int tiefe)
{
    int d = 2 + tiefe / 2, h;
    if (d > RG_RAND - 1) d = RG_RAND - 1;
    h = rg[x + RG_RAND - d] - rg[x + RG_RAND + d];
    h = h * 12 / (d + 4);
    return h > 6 ? 6 : h < -6 ? -6 : h;
}
/* Felsfarbe: Hangneigung (glatt) + 2D-Praegung */
static int fels(int wx, int y, int hang)
{
    int a = fbm(wx + 11, y * 2, 4, 3), b = fbm(wx + 14, y * 2 + 3, 4, 3), c = rausch(wx * 3, y * 4, 2);
    if (hang > 6) hang = 6;
    if (hang < -6) hang = -6;
    (void)a; (void)b; (void)c;
    return 140 + hang * 22 + (rausch(wx, y * 2, 6) - 128) / 10;
}
static void male_berge(int wx0)
{
    int x, y;
    rg_fuellen(wx0, 128, 70, 300);
    for (x = 0; x < W; x++) {
        int wx = wx0 + x, top = ridge(wx, 128, 70, 300);
        for (y = top < 0 ? 0 : top; y < 150; y++) {
            int tex = fbm(wx * 2, y * 3, 3, 3), v = fels(wx, y, flanke(x, y - top)) + 10 + (y - top) / 2;
            int schnee = y < top + 6 + (tex - 100) / 14 && top < 96;
            if (y > 118) v += (y - 118) * 3;           /* unten mehr Dunst */
            px(x, y, schnee ? rampe(P_WOLKE, 16, v + 60, x, y) : rampe(P_SZ, 8, v, x, y));
        }
    }
}
static void male_waldhuegel(int wx0)
{
    int x, y;
    for (x = 0; x < W; x++) {
        int wx = wx0 + x, top = 150 - (fbm(wx + 999, 77, 6, 3) - 80) * 30 / 140, hang = (fbm(wx + 997, 77, 6, 3) - fbm(wx + 1001, 77, 6, 3));
        for (y = top < 0 ? 0 : top; y < 168; y++) {
            int k = fbm(wx * 3, y * 4, 2, 2), k2 = fbm(wx * 3 + 4, y * 4 + 4, 2, 2);
            int v = 110 + (k2 - k) * 2 + hang * 10 - (y - top) / 2 + (y == top ? 40 : 0);
            px(x, y, rampe(P_SZ + 8, 8, v, x, y));
        }
    }
}
static void male_dorf(int wx0)
{
    int x, y, i, k;
    /* Felder: Baender, nach unten breiter */
    static const int band_y[6] = {160, 166, 173, 181, 190, 200};
    for (k = 0; k < 5; k++) {
        int y0 = band_y[k], y1 = band_y[k + 1], fx = 0, nr = 0;
        while (fx < EB_W) {
            int fw = 50 + ((rperm[(k * 37 + nr) & 255]) % 90), typ = rperm[(k * 91 + nr * 7) & 255] % 4;
            for (x = fx; x < fx + fw && x < EB_W; x++) {
                int X = x - wx0;
                if (X < 0 || X >= W) continue;
                for (y = y0; y < y1; y++) {
                    int f = (x * (y1 - y0 + 3) + y * 7) % 7, n = rausch(x * 4, y * 4, 3), v, c;
                    switch (typ) {
                    case 0: v = 150 + (f < 3 ? 40 : -10) + (n - 128) / 3 - (y - y0) * 6; c = rampe(P_SZ + 16, 8, v, X, y); break;
                    case 1: v = 140 + (((x + y * 2) & 3) == 0 ? -50 : 10) + (n - 128) / 3; c = rampe(P_NEBEL, 8, v, X, y); break;
                    case 2: v = 130 + (n - 128) / 2 + (y - y0) * 4; c = rampe(P_HUEGEL, 8, v, X, y); break;
                    default: v = 150 + (n - 128) / 2 + (((x / 3 + y) & 1) ? 15 : -15); c = rampe(P_NEBEL + 8, 8, v, X, y); break;
                    }
                    px(X, y, c);
                }
                if (x == fx) for (y = y0; y < y1; y++) px(X, y, rampe(P_SZ + 8, 8, 90, X, y));   /* Hecke */
            }
            fx += fw; nr++;
        }
        for (x = 0; x < W; x++) {                                     /* Hecke oben am Band */
            int n = rausch((wx0 + x) * 8, k * 40, 3);
            px(x, y0, rampe(P_SZ + 8, 8, 60 + n / 3, x, y0));
            if (n > 150) px(x, y0 - 1, rampe(P_SZ + 8, 8, 100 + n / 4, x, y0 - 1));
        }
    }
    /* Weg */
    for (y = 160; y < 200; y++) {
        int mx = 300 + (y - 160) * (y - 160) / 6, bw = 1 + (y - 160) / 6;
        for (k = -1; k <= 1; k++) for (x = mx - bw; x <= mx + bw; x++) { int X = x - wx0 + k * EB_W; if (X >= 0 && X < W) px(X, y, rampe(P_NEBEL, 8, 190 + (rausch(x * 5, y * 5, 2) - 128) / 3, X, y)); }
    }
    /* Haeuser und Baeume */
    {
        /* typ: 0 Haus  1 Kirche  2 Scheune  3 Muehle  4 Baum  5 Tanne  6 Heu  7 Zaun  8 Kuh  9 Schaf
           a,b: Haus = Breite/Hoehe, Baum = Hoehe/Art; wand/dach nur fuer Haeuser */
        static const short D[][7] = {
            /* x   gy  typ  a   b  wand        dach */
            {  8, 162, 4, 18, 1, 0, 0}, { 26, 163, 0, 16, 10, F_WEISS, F_ROT}, { 47, 161, 4, 15, 2, 0, 0},
            { 60, 164, 7, 30, 0, 0, 0}, { 66, 166, 8, 0, 1, 0, 0}, { 84, 165, 8, 0, 0, 0, 0},
            {102, 162, 2, 26, 14, 0, 0}, {132, 163, 6, 5, 0, 0, 0}, {142, 164, 6, 4, 0, 0, 0},
            {160, 161, 4, 20, 0, 0, 0}, {178, 163, 0, 20, 12, F_HELLBRAUN, P_BLAU}, {204, 162, 4, 13, 4, 0, 0},
            {214, 164, 4, 9, 3, 0, 0}, {232, 163, 1, 24, 15, 0, 0}, {262, 162, 0, 13, 9, P_GOLD + 6, F_HOLZ},
            {282, 161, 5, 18, 0, 0, 0}, {294, 162, 5, 14, 0, 0, 0}, {318, 163, 3, 0, 0, 0, 0},
            {340, 164, 7, 26, 0, 0, 0}, {350, 166, 9, 0, 0, 0, 0}, {360, 165, 9, 0, 1, 0, 0}, {372, 166, 9, 0, 0, 0, 0},
            {394, 162, 4, 22, 1, 0, 0}, {412, 163, 0, 18, 11, F_ROSA, P_ROT}, {436, 161, 4, 16, 2, 0, 0},
            {452, 164, 4, 10, 3, 0, 0}, {470, 162, 0, 22, 13, F_SCHNEE2, P_NEBEL}, {498, 163, 4, 17, 4, 0, 0},
            {514, 165, 6, 6, 0, 0, 0}, {530, 162, 0, 14, 9, F_HELLBRAUN, P_ROT}, {548, 161, 5, 20, 0, 0, 0},
            {566, 163, 4, 19, 0, 0, 0}, {586, 162, 0, 17, 12, F_WEISS, F_GRAU2}, {610, 164, 4, 12, 3, 0, 0},
            {626, 161, 4, 14, 2, 0, 0},
        };
        for (i = 0; i < (int)(sizeof D / sizeof D[0]); i++)
            for (k = -1; k <= 1; k++) {
                int X = D[i][0] - wx0 + k * EB_W, gy = D[i][1];
                if (X < -40 || X > W + 40) continue;
                switch (D[i][2]) {
                case 0: haus_wand = D[i][5]; haus_fachwerk = (i % 3) == 1; haus(X, gy, D[i][3], D[i][4], D[i][6], 0); haus_wand = haus_fachwerk = -1; break;
                case 1: haus(X, gy, D[i][3], D[i][4], F_ROT, 1); break;
                case 2: scheune(X, gy, D[i][3], D[i][4]); break;
                case 3: muehle_rumpf(X, gy); break;
                case 4: baum_art(X, gy, D[i][3], D[i][4]); break;
                case 5: tanne(X, gy, D[i][3]); break;
                case 6: heuhaufen(X, gy, D[i][3]); break;
                case 7: zaun(X, X + D[i][3], gy); break;
                default: tier(X, gy, D[i][2] == 8, D[i][4]); break;
                }
            }
    }
}
static void male_wiese(int wx0)
{
    int x, y;
    for (x = 0; x < W; x++) {
        int wx = wx0 + x, top = 188 + (rausch(wx * 2, 5, 4) - 128) / 40;
        for (y = top; y < H; y++) {
            int n = rausch(wx * 6, y * 3, 2), v = 160 - (y - top) * 8 + (n - 128) / 2;
            px(x, y, rampe(P_HUEGEL, 8, v, x, y));
        }
        if ((rperm[wx & 255] & 7) == 0) { int h = 2 + (rperm[(wx * 3) & 255] & 3); vlinie(x, top - h, top, rampe(P_HUEGEL, 8, 200, x, top)); }
        if ((rperm[(wx * 7) & 255] % 23) == 0) {           /* Blumen */
            int c = (wx & 1) ? F_GELB : (wx & 2) ? F_PINK : F_WEISS;
            vlinie(x, top - 3, top, F_GRUEN2);
            px(x, top - 4, c); px(x - 1, top - 4, c); px(x + 1, top - 4, c); px(x, top - 5, c); px(x, top - 4, F_GELB);
        }
    }
}
static void male_wolken_fern(int wx0)
{
    int i, k;
    for (i = 0; i < 7; i++) {
        int wx = i * 92 + (i * 31) % 40, cy = 22 + (i * 23) % 50, rx = 26 + (i * 13) % 22;
        for (k = -1; k <= 1; k++) {
            int X = wx - wx0 + k * EB_W;
            if (X < -rx || X > W + rx) continue;
            wolke_voll(X, cy, rx, rx / 3 + 3, i * 211, 200);
        }
    }
}
static void dorf_hg(float kam)
{
    dorf_farben();
    himmel_band(0, 160, 0, 160);
    r_per = EB_W;
    ebene_bauen(4, 100, male_wolken_fern);
    ebene_bauen(0, 101, male_berge);
    ebene_bauen(1, 102, male_waldhuegel);
    ebene_bauen(2, 103, male_dorf);
    ebene_bauen(3, 104, male_wiese);
    r_per = 0;
    ebene_zeichnen(4, kam * 0.08f + tick_nr * 0.05f, 0);
    sonne_hell(266, 30, 11);
    ebene_zeichnen(0, kam * 0.12f, 0);
    ebene_zeichnen(1, kam * 0.3f, 0);
    ebene_zeichnen(2, kam * 0.6f, 0);
    {   /* Muehlenfluegel drehen sich */
        int o = (int)(kam * 0.6f) % EB_W, k;
        for (k = -1; k <= 1; k++) { int X = 318 - o + k * EB_W; if (X > -30 && X < W + 30) muehle_fluegel(X, 163 - 32, tick_nr * 0.03f); }
    }
    ebene_zeichnen(3, kam * 1.0f, 0);
}

/* ======================= hoch in den Wolken ======================= */
static void wolken_farben(void)
{
    himmel_farben3(14, 6, 16, 44, 22, 40, 62, 46, 56, 63);
    verlauf(P_WOLKE, 16, 22, 26, 42, 63, 63, 63);
}
static void male_cirrus(int wx0)
{
    int x, y;
    for (y = 8; y < 70; y++)
        for (x = 0; x < W; x++) {
            int wx = wx0 + x, n = fbm(wx, y * 5, 5, 4), s = rausch(wx / 3, y * 9, 3);
            int d = n + s / 3 - 190 + (y < 30 ? 0 : (y - 30));
            if (d > 0 && (int)BAYER(x, y) * 3 < d) px(x, y, rampe(P_WOLKE, 16, 210 + d, x, y));
        }
}
static void male_wolkentuerme(int wx0)
{
    int i, k;
    for (i = 0; i < 6; i++) {
        int wx = i * 107 + 20, cy = 118 - (i % 3) * 8, rx = 34 + (i * 17) % 20, ry = 30 + (i * 11) % 14;
        for (k = -1; k <= 1; k++) {
            int X = wx - wx0 + k * EB_W;
            if (X < -rx || X > W + rx) continue;
            wolke_voll(X, cy, rx, ry, i * 313 + 50, 175);
            wolke_voll(X - rx / 2, cy + ry / 2, rx * 2 / 3, ry / 2, i * 51 + 9, 160);
            wolke_voll(X + rx / 2, cy + ry / 2, rx * 2 / 3, ry / 2, i * 77 + 3, 165);
        }
    }
}
static void wolkenmeer(int wx0, int top, int amp, int seed, int hell)
{
    int x, y;
    for (x = 0; x < W; x++) {
        int wx = wx0 + x, grund = top - (fbm(wx + seed, seed, 6, 2) - 128) * amp / 128;
        int per = 26 + (seed % 3) * 6, ph = ((wx + seed) % per + per) % per, rr = per / 2 + 2, dx = ph - per / 2;
        int bausch = (int)sqrtf((float)(rr * rr - dx * dx > 0 ? rr * rr - dx * dx : 0)), t = grund - bausch / 2;
        for (y = t < 0 ? 0 : t; y < H; y++) {
            int v = hell + 20 - (y - t) * 3 - dx * 30 / rr - (y - t < 3 ? -25 : 0);
            if (abs(dx) > rr - 3 && y - t < 8) v -= 40;                   /* Fuge zwischen den Bauschen */
            px(x, y, rampe(P_WOLKE, 16, v, x, y));
        }
    }
}
static void male_meer1(int wx0) { wolkenmeer(wx0, 150, 14, 3131, 235); }
static void male_meer2(int wx0) { wolkenmeer(wx0, 180, 10, 717, 250); }
static void wolken_hg(float kam)
{
    wolken_farben();
    himmel_band(0, 170, 0, H);
    sonne_hell(46, 30, 12);
    r_per = EB_W;
    ebene_bauen(4, 200, male_cirrus);
    ebene_bauen(0, 201, male_wolkentuerme);
    ebene_bauen(1, 202, male_meer1);
    ebene_bauen(2, 203, male_meer2);
    r_per = 0;
    ebene_zeichnen(4, kam * 0.05f + tick_nr * 0.1f, 0);
    ebene_zeichnen(0, kam * 0.22f, 0);
    ebene_zeichnen(1, kam * 0.5f, 0);
    ebene_zeichnen(2, kam * 0.9f, 0);
}
/* Wolken als Bildchen (Gewitter und normale), fuer Hindernisse und Bilder */
static Spr wspr[24];
/* a = Groesse (0..2) + 3 * dunkel + 6 * Form (0..3) */
static void male_wspr(int cx, int cy, int a)
{
    int g = a % 3, w = g == 0 ? 76 : g == 1 ? 56 : 38, dunkel = (a / 3) & 1, f = a / 6, b = dunkel ? 70 : 205;
    switch (f) {
    case 0:   /* drei Buckel */
        wolke_voll(cx, cy + 2, w / 2, w / 5 + 2, a * 97 + 11, b);
        wolke_voll(cx - w / 5, cy - w / 10, w / 4, w / 6 + 1, a * 41 + 5, b + 15);
        wolke_voll(cx + w / 6, cy - w / 8, w / 4, w / 5 + 1, a * 13 + 7, b + 20);
        break;
    case 1:   /* hoher Turm */
        wolke_voll(cx, cy + 4, w / 2, w / 7 + 2, a * 7 + 3, b);
        wolke_voll(cx - 2, cy - w / 8, w / 3, w / 4, a * 19 + 1, b + 15);
        wolke_voll(cx + 3, cy - w / 4, w / 5, w / 6, a * 23 + 9, b + 25);
        break;
    case 2:   /* lange flache Bank */
        wolke_voll(cx, cy + 3, w / 2, w / 8 + 2, a * 31 + 2, b);
        wolke_voll(cx - w / 4, cy, w / 5, w / 8 + 1, a * 5 + 8, b + 15);
        wolke_voll(cx + w / 5, cy - 1, w / 4, w / 7 + 1, a * 11 + 4, b + 20);
        wolke_voll(cx, cy - 2, w / 6, w / 8 + 1, a * 3 + 6, b + 25);
        break;
    default:  /* Schaefchen: viele kleine Kugeln */
        { int i; for (i = 0; i < 5; i++) wolke_voll(cx - w / 2 + w / 8 + i * w / 5, cy + (i & 1) * 3 - 2, w / 8 + 2, w / 9 + 2, a * 17 + i * 5, b + i * 6); }
        break;
    }
}
static void wolke_var(int cx, int cy, int w, int dunkel, int form)
{
    int a = (w >= 66 ? 0 : w >= 46 ? 1 : 2) + (dunkel ? 3 : 0) + 6 * (form & 3);
    spr_bauen(&wspr[a], a % 3 == 0 ? 96 : a % 3 == 1 ? 74 : 54, a % 3 == 0 ? 72 : a % 3 == 1 ? 58 : 44, male_wspr, a);
    spr_zeichnen(&wspr[a], cx, cy, (form >> 2) & 1);
}
static void wolke_zeichnen(int cx, int cy, int w, int dunkel) { wolke_var(cx, cy, w, dunkel, (cx * 0 + w) & 3); }
static void blitz_zeichnen(int x, int y)
{
    int i, xx = x;
    licht_pruefen();
    tab_bild(L_HELL, 16);                  /* kurzer heller Blitz, ohne Schachbrett */
    leuchten(x, y + 14, 26, L_HELL, 2);
    for (i = 0; i < 6; i++) {
        int nx = xx + (i & 1 ? -6 : 5) + (i == 3 ? 3 : 0);
        dlinie(xx, y + i * 6, nx, y + i * 6 + 6, F_WEISS);
        linie(xx + 1, y + i * 6, nx + 1, y + i * 6 + 6, F_GELB);
        if (i == 2) linie(nx, y + i * 6 + 6, nx + 7, y + i * 6 + 14, F_GELB);
        xx = nx;
    }
}

/* ======================= Raketenberg ======================= */
static void berg_farben(void)
{
    himmel_farben3(16, 10, 24, 54, 30, 44, 63, 54, 58, 62);
    verlauf(P_SZ, 8, 18, 22, 32, 46, 50, 58);         /* Fels */
    verlauf(P_SZ + 8, 8, 3, 12, 8, 22, 40, 16);       /* Wald */
    verlauf(P_SZ + 16, 8, 30, 18, 4, 63, 52, 24);     /* Lampen */
    verlauf(P_WOLKE, 16, 26, 30, 44, 63, 63, 63);
    verlauf(P_HUEGEL, 8, 6, 22, 6, 34, 54, 18);
}
static void male_fernberge(int wx0)
{
    int x, y;
    rg_fuellen(wx0, 140, 90, 1234);
    for (x = 0; x < W; x++) {
        int wx = wx0 + x, top = ridge(wx, 140, 90, 1234);
        for (y = top < 0 ? 0 : top; y < H; y++) {
            int tex = fbm(wx * 2, y * 3, 3, 3), v = fels(wx, y, flanke(x, y - top)) + 20 - (y - top) / 3;
            int schnee = y < top + 10 + (tex - 110) / 10 && top < 110;
            if (y > 140) v += (y - 140) * 2;
            px(x, y, schnee ? rampe(P_WOLKE, 16, v + 50, x, y) : rampe(P_SZ, 8, v, x, y));
        }
    }
}
/* der Startberg: breiter Fels mit flachem Gipfel bei x = gx (Weltkoordinate) */
static int startberg_top(int wx, int gx)
{
    int d = abs(wx - gx), t = d < 44 ? 122 : 122 + (d - 44) * 3 / 4;
    return t + (fbm(wx + 55, 9, 4, 3) - 128) / 12 * (d > 44);
}
static int sb_gx;
static void male_startberg(int wx0)
{
    int x, y;
    for (x = 0; x < W; x++) {
        int wx = wx0 + x, top = startberg_top(wx, sb_gx), hang = startberg_top(wx - 2, sb_gx) - startberg_top(wx + 2, sb_gx);
        if (wx > 640 - 80 && sb_gx < 320) top = 300;
        for (y = top; y < H; y++) {
            int tex = fbm(wx * 2 + 9, y * 2, 3, 3), tex2 = fbm(wx * 2 + 12, y * 2 + 3, 3, 3);
            int lr = wx < sb_gx ? 30 : -30, v = 150 + lr + (tex2 - tex) / 2 + (tex - 128) / 12 - (y - top) / 2 + ((y - top) < 3 ? 30 : 0);
            (void)hang;
            if (abs(wx - sb_gx) < 44 && y < 126) v = 200 - (y - top) * 20;       /* Betonplatte */
            px(x, y, (abs(wx - sb_gx) < 44 && y < 126) ? rampe(P_SZ, 8, v, x, y) : rampe(P_SZ, 8, v - 40, x, y));
        }
        if (abs(wx - sb_gx) < 44) px(x, top, F_LINIE);
        /* Wald unten */
        for (y = 176 - (fbm(wx * 3, 1, 3, 2) - 128) / 10; y < H; y++)
            if (y < H) px(x, y, rampe(P_SZ + 8, 8, 120 + (fbm(wx * 3, y * 4, 2, 2) - 128) - (y - 176) * 3, x, y));
    }
}
/* Startturm mit Gittermast, Leitern, Lampen */
static void startturm(int x, int gy)
{
    int y;
    for (y = gy - 96; y < gy; y += 6) {
        linie(x - 20, y, x - 10, y + 6, P_ROT + 4); linie(x - 10, y, x - 20, y + 6, P_ROT + 4);
        rechteck(x - 20, y, 11, 1, P_ROT + 2);
    }
    vlinie(x - 20, gy - 96, gy, F_LINIE); vlinie(x - 10, gy - 96, gy, F_LINIE);
    vlinie(x - 19, gy - 96, gy, P_ROT + 6); vlinie(x - 11, gy - 96, gy, P_ROT + 3);
    rechteck(x - 24, gy - 98, 20, 3, F_GRAU2); rechteck(x - 24, gy - 98, 20, 1, F_GRAU);
    rechteck(x - 10, gy - 64, 12, 2, F_GRAU2);                         /* Arm zur Rakete */
    rechteck(x - 10, gy - 40, 12, 2, F_GRAU2);
    rechteck(x - 36, gy, 72, 5, F_GRAU2); rechteck(x - 36, gy, 72, 1, F_GRAU);
    rechteck(x - 36, gy + 4, 72, 1, F_LINIE);
    {   /* Warnlampe oben */
        int an = (tick_nr / 20) & 1;
        fkreis(x - 15, gy - 101, 2, an ? F_ROT : P_ROT + 1);
        if (an) leuchten(x - 15, gy - 101, 9, L_WARM, 1);
    }
}
static void berg_hg_dy(int turm_x, int dy)
{
    berg_farben();
    himmel_band(-dy, 170 - dy, 0, H);
    sonne_hell(52, 34 + dy / 3, 10);
    r_per = EB_W;
    ebene_bauen(0, 300, male_fernberge);
    if (sb_gx != (turm_x ? turm_x : 170)) { sb_gx = turm_x ? turm_x : 170; eb_key[1] = -1; }
    ebene_bauen(1, 301, male_startberg);
    r_per = 0;
    ebene_zeichnen(0, 0, dy / 3);
    ebene_zeichnen(1, 0, dy);
    if (turm_x) startturm(turm_x, 122 + dy);
    {   /* Halle und Tanks auf dem Plateau */
        int gx = sb_gx, y0 = 122 + dy;
        if (y0 < H + 20) {
            rechteck(gx - 40, y0 - 14, 18, 14, F_GRAU); rechteck(gx - 40, y0 - 14, 18, 2, F_WEISS);
            rahmen(gx - 41, y0 - 15, 20, 15, F_LINIE);
            rechteck(gx - 37, y0 - 10, 4, 3, (tick_nr / 30) & 1 ? F_GELB : F_HELM2); rechteck(gx - 30, y0 - 10, 4, 3, F_GELB);
            fkreis(gx + 32, y0 - 8, 7, F_WEISS); kreislinie(gx + 32, y0 - 8, 8, F_LINIE);
            kugel_licht(gx + 32, y0 - 8, 7, 1);
            rechteck(gx + 26, y0 - 2, 12, 2, F_GRAU2);
        }
    }
}
static void berg_hg(int turm_x) { berg_hg_dy(turm_x, 0); }

/* ======================= Weltall ======================= */
static void weltall_farben(void)
{
    himmel_farben(0, 0, 3, 3, 2, 10);
    verlauf(P_NEBEL, 8, 3, 1, 8, 38, 14, 40);
    verlauf(P_NEBEL + 8, 8, 1, 4, 11, 14, 32, 50);
    verlauf(P_SZ + 16, 8, 10, 8, 7, 48, 40, 32);       /* Asteroidengestein */
}
static void male_nebel(int wx0)
{
    int x, y;
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++) {
            int wx = wx0 + x, a = fbm(wx, y * 2, 6, 3), b = fbm(wx + 400, y * 2 + 90, 6, 3), s = fbm(wx + 70, y * 2, 5, 2);
            int va = (a - 128) * 2 - (s > 140 ? (s - 140) * 3 : 0) - y / 4, vb = (b - 136) * 2 - (s < 110 ? (110 - s) * 2 : 0);
            int c = P_HIMMEL + y * 31 / H;
            if (va > 20 && va >= vb) c = rampe(P_NEBEL, 8, va * 3 / 2 - 30, x, y);
            else if (vb > 20) c = rampe(P_NEBEL + 8, 8, vb * 3 / 2 - 30, x, y);
            /* viele feine Sterne fest eingebrannt */
            {
                int h = rperm[(rperm[wx & 255] + y * 3) & 255] ^ rperm[(wx >> 8) + 7];
                if (h == 3 || h == 77) c = F_SCHNEE3;
                else if (h == 151) c = F_SCHNEE2;
                else if (h == 200 && (wx & 1)) c = P_GOLD + 6;
                else if (h == 222 && (y & 1)) c = P_ROT + 6;
            }
            px(x, y, c);
        }
    /* zwei ferne Galaxien */
    for (y = 0; y < 2; y++) {
        int gx = (y ? 470 : 140) - wx0, gy = y ? 40 : 150, k;
        for (k = -1; k <= 1; k++) {
            int X = gx + k * EB_W, i;
            if (X < -30 || X > W + 30) continue;
            for (i = 0; i < 260; i++) {
                float a = i * 0.11f, r = i * 0.07f;
                int px1 = X + (int)(cosf(a) * r * 2), py1 = gy + (int)(sinf(a) * r * 0.8f);
                px(px1, py1, i < 40 ? F_WEISS : i & 1 ? P_NEBEL + 6 : P_NEBEL + 13);
                px(X - (int)(cosf(a) * r * 2), gy - (int)(sinf(a) * r * 0.8f), i < 40 ? F_SCHNEE2 : P_NEBEL + 12);
            }
        }
    }
}
static void weltraum_hg(float versatz)
{
    weltall_farben();
    r_per = EB_W;
    ebene_bauen(0, 400, male_nebel);
    r_per = 0;
    ebene_zeichnen(0, versatz * 0.04f, 0);
    sternenhimmel(versatz, 0, H, 64);
}
/* Nebel-Fleck (fuer die Karte) */
static void nebel(int cx, int cy, int r, int hell)
{
    int x, y;
    for (y = -r; y <= r; y++)
        for (x = -r; x <= r; x++) {
            int d = (x * x + y * y * 4) * 255 / (r * r), n = fbm(x * 2 + 30, y * 4, 3, 3), v = n - d / 2 + hell * 10;
            if (v > 60 && (int)BAYER(cx + x, cy + y) * 6 < v - 50) px(cx + x, cy + y / 2, rampe(P_NEBEL, 8, v * 2 - 100, cx + x, cy + y));
        }
}

/* ---------- Erde (gecached je Radius) ---------- */
static Spr erde_spr[4];
static int erde_r[4];
static void male_erde_px(int cx, int cy, int r)
{
    int x, y;
    for (y = -r - 4; y <= r + 4; y++)
        for (x = -r - 4; x <= r + 4; x++) {
            int d2 = x * x + y * y, xx = cx + x, yy = cy + y;
            if (d2 > (r + 4) * (r + 4)) continue;
            if (d2 > r * r + r) {                                     /* Atmosphaere aussen */
                int t = (int)(sqrtf((float)d2)) - r;
                if (t < 2 && x - y < r / 2) px(xx, yy, t < 1 ? P_BLAU + 5 : P_BLAU + 3);   /* glatter Lufthauch */
                continue;
            }
            {
                float z = sqrtf((float)(r * r + r - d2)), l = (-0.62f * x - 0.45f * y + 0.64f * z) / r;
                int u = x * 96 / r + (int)(x * (r - z) * 40 / (r * r + 1)), v = y * 96 / r;
                int land = fbm(u + 600, v + 300, 5, 4), wolke = fbm(u * 2 + 90, v * 3 + 40, 5, 4), c, hell;
                hell = (int)(l * 255) + (BAYER(xx, yy) - 8) * 4;
                if (abs(y) > r * 8 / 10 && land > 100) c = rampe(P_WOLKE, 16, 140 + hell / 2, xx, yy);      /* Eis */
                else if (land > 146) c = land > 175 && (x + y * 3) % 5 == 0 ? rampe(P_SZ + 16, 8, 60 + hell / 2, xx, yy) : rampe(P_ERDE + 8, 8, 40 + hell * 3 / 4, xx, yy);
                else c = rampe(P_ERDE, 8, 30 + hell * 3 / 4 + (land - 100) / 3, xx, yy);
                if (wolke > 160 && hell > -60) c = rampe(P_WOLKE, 16, 120 + hell / 2 + (wolke - 160), xx, yy);
                if (l < -0.18f) c = F_DUNKEL;                                         /* Nachtseite, klare Kante */
                if (z < r * 0.25f && l > 0) c = P_BLAU + 4;                           /* Randschimmer */
                px(xx, yy, c);
            }
        }
}
static void male_erde_spr(int cx, int cy, int r) { male_erde_px(cx, cy, r); }
static void erde_zeichnen(int cx, int cy, int r)
{
    int i;
    if (r > 92) {         /* sehr gross: direkt malen (nur oben sichtbar) */
        if (cy - r < H) { male_erde_px(cx, cy, r); leuchten(cx, cy - r, r / 2, L_KALT, 1); }
        return;
    }
    for (i = 0; i < 4; i++) if (erde_r[i] == r || erde_r[i] == 0) break;
    if (i == 4) { i = 3; free(erde_spr[3].p); erde_spr[3].p = 0; erde_r[3] = 0; }
    if (erde_r[i] != r) { erde_r[i] = r; spr_bauen(&erde_spr[i], 2 * r + 10, 2 * r + 10, male_erde_spr, r); }
    if (r >= 12) leuchten(cx, cy, r + r / 3 + 4, L_KALT, 1);
    spr_zeichnen(&erde_spr[i], cx, cy, 0);
}

/* ======================= Mond ======================= */
static void mond_farben(void)
{
    himmel_farben(0, 0, 2, 2, 3, 10);
    verlauf(P_MOND, 16, 6, 6, 9, 60, 58, 54);
    verlauf(P_SZ, 8, 10, 12, 18, 34, 36, 42);          /* ferne Berge */
    verlauf(P_SZ + 8, 8, 14, 14, 18, 44, 43, 42);
}
static int mond_y(int wx) { return 168 + (int)(fsin(wx * 0.019635f) * 3); }     /* Periode 320: passt in 640 */
static void krater_malen(int cx, int cy, int rx, int ry, int ramp, int n, int boden)
{
    int x, y;
    for (y = -ry - 1; y <= ry + 1; y++)
        for (x = -rx - 2; x <= rx + 2; x++) {
            long d = (long)x * x * ry * ry + (long)y * y * rx * rx, m = (long)rx * rx * ry * ry;
            int xx = cx + x, yy = cy + y, v;
            if (d <= m) {
                v = boden - 40 + x * 90 / rx - (y < 0 ? 20 : 0);                 /* links Schatten, rechts Licht */
                px(xx, yy, rampe(ramp, n, v + (rausch(xx * 6, yy * 6, 2) - 128) / 4, xx, yy));
            } else if (d <= m + m / 2 + (long)rx * ry * 2) {
                v = boden + 40 - x * 40 / rx;                                     /* Wall: links hell */
                px(xx, yy, rampe(ramp, n, v, xx, yy));
            }
        }
}
static void male_mondfern(int wx0)
{
    int x, y;
    rg_fuellen(wx0, 142, 50, 777);
    for (x = 0; x < W; x++) {
        int wx = wx0 + x, top = ridge(wx, 142, 50, 777);
        for (y = top; y < 158; y++) {
            int v = fels(wx, y, flanke(x, y - top)) - 10 - (y - top);
            px(x, y, rampe(P_SZ, 8, v, x, y));
        }
    }
}
static void male_mondmitte(int wx0)
{
    int x, y, i, k;
    for (x = 0; x < W; x++) {
        int wx = wx0 + x, top = 150 + (fbm(wx + 5, 3, 5, 3) - 128) / 16;
        for (y = top; y < 172; y++) {
            int tex = fbm(wx * 3, y * 6, 3, 3), v = 110 + (tex - 128) / 5 + (y - top) * 3 + (y == top ? 50 : 0);
            px(x, y, rampe(P_SZ + 8, 8, v, x, y));
        }
    }
    for (i = 0; i < 9; i++) {
        int wx = i * 71 + (i * 29) % 30, rx = 8 + (i * 7) % 14;
        for (k = -1; k <= 1; k++) { int X = wx - wx0 + k * EB_W; if (X > -30 && X < W + 30) krater_malen(X, 158 + (i * 5) % 8, rx, rx / 4 + 1, P_SZ + 8, 8, 120); }
    }
}
static void male_mondboden(int wx0)
{
    int x, y, i, k;
    for (x = 0; x < W; x++) {
        int wx = wx0 + x, top = mond_y(wx);
        for (y = top; y < H; y++) {
            int tex = fbm(wx * 3, y * 5, 3, 3), tex2 = fbm(wx * 3 + 3, y * 5 + 3, 3, 3);
            int v = 180 + (tex2 - tex) / 2 + (rausch(wx, y * 3, 5) - 128) / 4 - (y - top) * 2 + (y - top < 2 ? 40 : 0);
            px(x, y, rampe(P_MOND, 16, v, x, y));
        }
    }
    for (i = 0; i < 26; i++) {                              /* kleine Krater und Steinchen */
        int wx = (i * 97 + (i * i * 13) % 50) % EB_W, gy = 176 + (i * 11) % 22;
        for (k = -1; k <= 1; k++) {
            int X = wx - wx0 + k * EB_W;
            if (X < -20 || X > W + 20) continue;
            if (i % 3 == 0) { oval(X, gy, 3, 2, P_MOND + 4, P_MOND + 7); px(X - 2, gy - 1, P_MOND + 12); }
            else krater_malen(X, gy, 4 + i % 7, 1 + (i % 7) / 3, P_MOND, 16, 160);
        }
    }
}
static void mond_himmel(float kam)
{
    mond_farben();
    himmel_band(0, 160, 0, 160);
    sternenhimmel(kam, 0, 160, 64);
    erde_zeichnen(250 - (int)(kam * 0.02f) % 400, 40, 17);
    r_per = EB_W;
    ebene_bauen(0, 500, male_mondfern);
    ebene_bauen(1, 501, male_mondmitte);
    ebene_bauen(2, 502, male_mondboden);
    r_per = 0;
    ebene_zeichnen(0, kam * 0.1f, 0);
    ebene_zeichnen(1, kam * 0.35f, 0);
}
static int mond_boden_y(float wx);
static void mond_hg(float kam)
{
    mond_himmel(kam);
    ebene_zeichnen(2, kam, 0);
}
/* grosser Mond von oben (Anflug) als Ebene */
static void male_mondkugel(int wx0)
{
    int x, y, r = 230, cx = 160 - wx0, cy = 345;
    if (wx0) return;
    for (y = 110; y < H; y++)
        for (x = 0; x < W; x++) {
            int dx = x - cx, dy = y - cy, d2 = dx * dx + dy * dy, tex, tex2, v;
            if (d2 > r * r) continue;
            tex = fbm(x * 2, y * 4, 4, 4); tex2 = fbm(x * 2 + 3, y * 4 + 3, 4, 4);
            v = 175 + (tex2 - tex) / 2 + (tex - 128) / 8 - dx / 3 - (d2 > (r - 6) * (r - 6) ? 50 : 0);
            if (rausch(x, y * 3, 6) > 180) v -= 60;            /* dunkle Meere */
            px(x, y, rampe(P_MOND, 16, v, x, y));
        }
    for (x = 0; x < 16; x++) { int g = 3 + rperm[(x * 13 + 5) & 255] % 14; krater_malen(rperm[(x * 29 + 1) & 255] * 320 / 256, 122 + rperm[(x * 41 + 7) & 255] % 76, g, 1 + g / 4, P_MOND, 16, 150); }
}
static void mondnah_hg(float t)
{
    weltraum_hg(t);
    mond_farben();
    weltall_farben();
    ebene_bauen(3, 510, male_mondkugel);
    ebene_zeichnen(3, 0, 0);
    leuchten(160, 120, 40, L_KALT, 1);
}

/* ======================= Raumstation (Raetsel) ======================= */
/* gekritzeltes Kinderbild auf Papier: 0 = Haus mit Sonne, 1 = Rakete mit Herz */
static void station_bild(int x0, int y0, int art)
{
    int x, y, i;
    for (y = 0; y < 30; y++) for (x = 0; x < 34; x++) px(x0 + x, y0 + y + (x > 30 && y < 3 ? 0 : 0), x == 0 || y == 0 || x == 33 || y == 29 ? F_SCHNEE3 : F_WEISS);
    rechteck(x0 + 12, y0 - 2, 10, 4, F_GELB);                       /* Klebeband */
    if (art == 0) {
        for (i = 0; i < 12; i++) linie(x0 + 4 + i, y0 + 26 - (i & 1), x0 + 5 + i, y0 + 25, F_GRUEN);
        for (y = 15; y < 25; y++) for (x = 7; x < 19; x++) px(x0 + x, y0 + y, (x == 7 || x == 18 || y == 15 || y == 24) ? F_LINIE : F_PINK);
        for (i = 0; i <= 7; i++) { px(x0 + 6 + i, y0 + 14 - i, F_ROT); px(x0 + 19 - i, y0 + 14 - i, F_ROT); }
        rechteck(x0 + 11, y0 + 19, 4, 5, F_HAAR2);
        fkreis(x0 + 27, y0 + 7, 3, F_GELB);
        for (i = 0; i < 8; i++) { float a = i * 0.785f; px(x0 + 27 + (int)(cosf(a) * 5), y0 + 7 + (int)(sinf(a) * 5), F_GELB); }
        for (x = 0; x < 34; x += 3) px(x0 + x, y0 + 27, F_GRUEN);
    } else {
        for (y = 6; y < 23; y++) for (x = 12; x < 20; x++) px(x0 + x, y0 + y, x == 12 || x == 19 ? F_LINIE : F_WEISS);
        for (i = 0; i < 5; i++) linie(x0 + 12 + i, y0 + 6 - i, x0 + 19 - i, y0 + 6 - i, F_ROT);
        fkreis(x0 + 16, y0 + 12, 2, F_BLAU);
        linie(x0 + 12, y0 + 22, x0 + 9, y0 + 25, F_ROT); linie(x0 + 19, y0 + 22, x0 + 22, y0 + 25, F_ROT);
        for (i = 0; i < 4; i++) px(x0 + 15 + (i & 1), y0 + 24 + i, i < 2 ? F_GELB : F_KAROTTE);
        bild(&D_HERZ, x0 + 23, y0 + 5);
        for (i = 0; i < 5; i++) px(x0 + 3 + (i * 7) % 9, y0 + 4 + (i * 5) % 20, F_GELB);
    }
}
static void male_station(int wx0)
{
    int x, y, i;
    if (wx0) return;
    for (y = 0; y < 176; y++)
        for (x = 0; x < W; x++) {
            int py = y % 32, pxx = (x + (y / 32 & 1) * 24) % 48, n = rausch(x * 4, y * 4, 3), v = 120 + (n - 128) / 5;
            if (py == 0 || pxx == 0) v = 40;
            else if (py == 1 || pxx == 1) v = 210;
            else if (py == 31 || pxx == 47) v = 70;
            if ((py == 4 || py == 27) && (pxx == 4 || pxx == 43)) v = 230;            /* Nieten */
            if ((py == 5 || py == 28) && (pxx == 5 || pxx == 44)) v = 50;
            px(x, y, rampe(P_SZ, 8, v, x, y));
        }
    /* Rohre links */
    for (y = 0; y < 176; y++) for (x = 0; x < 10; x++) { int v = 220 - abs(x - 3) * 40; px(4 + x, y, rampe(P_SZ + 8, 8, (y % 40 < 3) ? 60 : v, 4 + x, y)); }
    /* Warnstreifen und Boden */
    for (x = 0; x < W; x++) for (y = 168; y < 176; y++) px(x, y, ((x + y) / 6) & 1 ? F_LINIE : F_GELB);
    for (y = 176; y < H; y++)
        for (x = 0; x < W; x++) {
            int g = ((x & 7) == 0 || (y & 3) == 0), v = 150 - (y - 176) * 3 + (g ? -70 : 0);
            px(x, y, rampe(P_SZ, 8, v, x, y));
        }
    rechteck(0, 176, W, 1, F_LINIE);
    /* Lueftungsgitter */
    for (i = 0; i < 2; i++) { int gx = 120 + i * 120; rechteck(gx, 150, 30, 12, F_LINIE); for (x = 0; x < 30; x += 3) vlinie(gx + x + 1, 151, 160, P_SZ + 2); }
    /* Bullauge: Loch (TRANSP) mit dickem Ring */
    for (y = -34; y <= 34; y++)
        for (x = -34; x <= 34; x++) {
            int d = x * x + y * y;
            if (d <= 26 * 26) px(278 + x, 40 + y, TRANSP);
            else if (d <= 33 * 33) { int v = 170 - (x + y) * 2 - (d > 31 * 31 ? 90 : 0); px(278 + x, 40 + y, rampe(P_SZ, 8, v, 278 + x, 40 + y)); }
        }
    for (i = 0; i < 8; i++) { float a = i * 0.785f; fkreis(278 + (int)(cosf(a) * 30), 40 + (int)(sinf(a) * 30), 1, P_SZ + 7); }
}
static void station_hg(void)
{
    rampen_standard();
    weltall_farben();
    verlauf(P_SZ, 8, 10, 13, 20, 40, 44, 52);
    /* Blick ins All hinter dem Bullauge */
    rechteck(240, 0, 80, 80, P_HIMMEL + 2);
    {
        int i;
        for (i = 0; i < 30; i++) {
            int x = 244 + (int)((i * 53 + tick_nr / 4) % 72), y = 8 + (i * 37) % 64;
            px(x, y, i % 3 ? F_SCHNEE3 : F_WEISS);
        }
    }
    erde_zeichnen(290, 52, 13);
    ebene_bauen(3, 600, male_station);
    ebene_zeichnen(3, 0, 0);
    tab_ellipse(278, 40, 26, 26, L_KALT, 3);               /* Glas */
    /* Merles Bilder an der Wand (mit Klebeband) */
    station_bild(18, 58, 0);
    station_bild(252, 92, 1);
    /* Blumentopf in der Ecke */
    {
        int bx = 250, x, y, i;
        for (y = 150; y < 168; y++) for (x = -7 + (168 - y) / 6; x <= 7 - (168 - y) / 6; x++) px(bx + x, y, abs(x) >= 6 - (168 - y) / 6 ? F_LINIE : F_ROT);
        rechteck(bx - 9, 148, 18, 3, F_LINIE); rechteck(bx - 8, 149, 16, 1, F_ROT);
        for (i = 0; i < 5; i++) { int ex = bx - 8 + i * 4, ey = 132 + abs(i - 2) * 4; linie(bx, 148, ex, ey, F_GRUEN); oval(ex, ey, 3, 2, F_LINIE, F_HELLGRUEN); }
        oval(bx, 126, 4, 4, F_LINIE, F_GELB); px(bx, 126, F_ROT);
    }

    px(262, 26, F_WEISS); px(263, 25, F_WEISS); px(264, 24, F_WEISS);
    {   /* Lichterkette */
        int i;
        static const int farb[4] = {F_ROT, F_GELB, F_HELLGRUEN, F_PINK};
        for (i = 0; i < 12; i++) {
            int x = 20 + i * 18, y = 16 + (int)(sinf((i % 4) * 0.785f) * 5);
            int an = ((tick_nr / 20) + i) % 4 != 0;
            px(x, y - 2, F_LINIE); px(x - 9, y - 3 + ((i & 1) ? 1 : 0), F_LINIE);
            fellipse(x, y, 1, 2, an ? farb[i & 3] : F_GRAU2);
            if (an) leuchten(x, y, 5, (i & 1) ? L_WARM : L_KALT, 1);
        }
    }
    {   /* blinkende Lampen */
        static const int lx[4] = {30, 60, 200, 230};
        int i;
        for (i = 0; i < 4; i++) {
            int an = ((tick_nr / 16) + i * 3) % 5 < 2, c = i & 1 ? F_HELLGRUEN : F_ROT;
            fkreis(lx[i], 6, 2, an ? c : F_DUNKEL);
            if (an) leuchten(lx[i], 6, 8, i & 1 ? L_KALT : L_WARM, 1);
        }
    }
}

/* ======================= Sternwarte ======================= */
static void male_sternwarte(int wx0)
{
    int x, y;
    if (wx0) return;
    for (y = 0; y < 150; y++)
        for (x = 0; x < W; x++) {
            int sl = abs(x - 160) - (60 + (90 - y) / 3) / 2;
            int rippe = (x + 4) % 40 < 3, v = 70 + y / 3 + (rausch(x * 3, y * 3, 3) - 128) / 24 - abs(x - 160) / 5 + (rippe ? 40 : 0);
            if (y < 92 && sl < 0) { px(x, y, TRANSP); continue; }        /* Schlitz in der Kuppel */
            if (y < 92 && sl < 3) v = 30;
            px(x, y, rampe(P_SZ, 8, v, x, y));
        }
    for (y = 150; y < H; y++)                                                    /* Holzboden */
        for (x = 0; x < W; x++) {
            int brett = (y - 150) / 6, fuge = (y - 150) % 6 == 0 || ((x + brett * 37) % 70) == 0;
            int v = 150 + (rausch(x / 2 + brett * 100, y * 8, 2) - 128) / 3 + (brett & 1) * 20 + (fuge ? -100 : 0);
            px(x, y, rampe(P_SZ + 16, 8, v, x, y));
        }
    /* Teppich */
    fellipse(160, 176, 70, 14, P_ROT + 2); fellipse(160, 176, 64, 11, P_ROT + 4); fellipse(160, 176, 50, 7, P_GOLD + 3);
}
static void sternwarte_hg(void)
{
    int x;
    verlauf(P_SZ, 8, 6, 8, 16, 30, 32, 46);
    verlauf(P_SZ + 16, 8, 16, 8, 2, 46, 30, 14);
    weltraum_hg(tick_nr * 0.05f);
    verlauf(P_SZ, 8, 6, 8, 16, 30, 32, 46);
    verlauf(P_SZ + 16, 8, 16, 8, 2, 46, 30, 14);
    ebene_bauen(3, 700, male_sternwarte);
    ebene_zeichnen(3, 0, 0);
    /* Fernrohr (Messing, schattiert) */
    for (x = 0; x < 56; x++) {      /* Rohr: Umriss, Messing mit heller Oberkante und dunkler Unterseite */
        int y0 = 124 - x * 7 / 10;
        rechteck(146 + x, y0 - 1, 1, 10, F_LINIE);
        if (x >= 2 && x <= 53) { rechteck(146 + x, y0 + 1, 1, 6, x > 50 ? F_GRAU : P_GOLD + 5); px(146 + x, y0 + 1, x > 50 ? F_GRAU2 : P_GOLD + 7); rechteck(146 + x, y0 + 6, 1, 2, x > 50 ? F_GRAU2 : P_GOLD + 2); }
    }
    for (x = 14; x < 50; x += 14) rechteck(146 + x, 124 - x * 7 / 10, 2, 8, P_GOLD + 2);
    rechteck(158, 122, 6, 32, F_GRAU2); rechteck(158, 122, 2, 32, F_GRAU);
    rechteck(146, 152, 30, 3, F_GRAU2);
    /* Bildschirm (Funk) */
    rechteck(20, 80, 80, 56, F_LINIE);
    rechteck(23, 83, 74, 50, P_HIMMEL + 1);
    rechteck(48, 136, 24, 10, F_GRAU2);
    leuchten(60, 108, 50, L_KALT, 1);
    for (x = 0; x < 6; x++) fkreis(110 + x * 6, 144, 1, ((tick_nr / 10) + x) % 4 ? F_DUNKEL : x & 1 ? F_HELLGRUEN : F_ROT);
}

/* ======================= Lunos Hoehle ======================= */
static void male_hoehle(int wx0)
{
    int x, y;
    if (wx0) return;
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++) {
            int n = fbm(x * 2, y * 2, 5, 4), n2 = fbm(x * 2 + 4, y * 2 + 4, 5, 4);
            int decke = 26 + (int)(fsin(x * 0.08f) * 8 + fsin(x * 0.21f) * 5) + ((x % 23) < 4 ? 10 - (x % 23) * 2 : 0);
            int wand = 22 + (int)(fsin(y * 0.1f) * 7);
            int innen = y > decke && x > wand && x < W - wand && y < 172;
            int v;
            if (innen) {
                v = 40 + (n - 128) / 20 + y / 6;            /* hinten dunkle Hoehlenwand */
                px(x, y, rampe(P_MOND, 16, v, x, y));
            } else {
                v = 150 + (n2 - n) / 2 + (n - 128) / 6 - (y > 172 ? (y - 172) * 2 : 0);
                if (y >= 172) v = 170 + (n2 - n) * 2 - (y - 172) * 2;
                px(x, y, rampe(P_MOND, 16, v, x, y));
            }
        }
    for (x = 0; x < 9; x++) {                           /* Kristalle */
        int cx = 30 + x * 34 + (x * 13) % 10, cy = x & 1 ? 20 + (x % 3) * 6 : 176 - (x % 3) * 3, i;
        for (i = 0; i < 7; i++) linie(cx, cy, cx + (i - 3) * 2, cy + (x & 1 ? 9 : -9) - abs(i - 3), i < 3 ? P_EIS + 7 : P_EIS + 4);
    }
}
static void hoehle_hg(int ringe_da)
{
    int i;
    rampen_standard();
    himmel_farben(2, 2, 6, 8, 8, 16);
    verlauf(P_MOND, 16, 4, 4, 8, 46, 44, 46);
    ebene_bauen(3, 800, male_hoehle);
    ebene_zeichnen(3, 0, 0);
    for (i = 0; i < 9; i++) {
        int cx = 30 + i * 34 + (i * 13) % 10, cy = i & 1 ? 26 + (i % 3) * 6 : 172 - (i % 3) * 3;
        if (((tick_nr / 12) + i) % 7 < 4) leuchten(cx, cy, 12, L_KALT, 1);
    }
    if (ringe_da) {     /* die geklauten Ringe glitzern an der Wand */
        for (i = 0; i < 3; i++) {
            int cx = 90 + i * 70, cy = 100 + (i & 1) * 12, k;
            for (k = 0; k < 4; k++) kreislinie(cx, cy, 22 - k, k == 1 ? P_EIS + 7 : k == 3 ? P_SATURN + 10 : P_EIS + 4);
            kreislinie(cx, cy, 23, F_LINIE);
            if ((tick_nr / 8 + i * 3) % 12 == 0) glitzer(cx + 20, cy - 4, 3);
        }
    }
    /* Lunos Moehren-Vorrat und Bettchen */
    {   /* Moehrenkorb auf dem Boden */
        int kx = 232, ky = 176;
        schatten_weich(kx, ky + 1, 18, 3);
        moehre_zeichnen(kx - 4, ky - 14); moehre_zeichnen(kx + 6, ky - 17); moehre_zeichnen(kx - 2, ky - 19);
        rechteck(kx - 15, ky - 13, 30, 13, F_LINIE);
        rechteck(kx - 14, ky - 12, 28, 11, F_HOLZ2);
        for (i = 0; i < 3; i++) rechteck(kx - 14, ky - 10 + i * 4, 28, 1, F_HOLZ);
        for (i = 0; i < 5; i++) rechteck(kx - 12 + i * 6, ky - 12, 1, 11, F_HOLZ);
        rechteck(kx - 16, ky - 14, 32, 2, F_HOLZ);
    }
    {   /* Lunos Bettchen: Holzrahmen, Kissen, Decke */
        int bx = 286, by = 176;
        schatten_weich(bx, by + 1, 24, 3);
        rechteck(bx - 24, by - 18, 4, 18, F_LINIE); rechteck(bx - 23, by - 17, 2, 16, F_HOLZ2);   /* Kopfteil */
        rechteck(bx + 20, by - 11, 4, 11, F_LINIE); rechteck(bx + 21, by - 10, 2, 9, F_HOLZ2);    /* Fussteil */
        rechteck(bx - 21, by - 7, 42, 5, F_LINIE); rechteck(bx - 20, by - 6, 40, 3, F_HOLZ2);     /* Rahmen */
        fellipse(bx - 13, by - 10, 6, 3, F_LINIE); fellipse(bx - 13, by - 10, 5, 2, F_WEISS);    /* Kissen */
        rechteck(bx - 6, by - 12, 26, 6, F_LINIE); rechteck(bx - 5, by - 11, 24, 4, F_PINK);       /* Decke */
        for (i = 0; i < 4; i++) px(bx - 2 + i * 6, by - 10, F_WEISS);                             /* Puenktchen */
    }
}
