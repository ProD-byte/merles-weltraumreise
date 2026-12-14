/* Merles Weltraumreise – Grafik-Werkzeuge (wird in spiel.c eingebunden).
   - Rauschen (fuer Wolken, Nebel, Gestein, Wiesen) und Bayer-Raster fuer weiche Verlaeufe
   - Ebenen: grosse Hintergrundbilder (640 Pixel breit), einmal gemalt, dann mit Parallaxe kopiert
   - Licht-Tabellen: zu jeder Farbe die naechste dunklere/hellere/waermere Farbe der aktuellen Palette.
     Damit lassen sich Kugeln und Zylinder schattieren, Leuchten und Blitze ueber alles legen. */



/* ---------- Rauschen ---------- */
static unsigned char rperm[512];
static unsigned char glatt[256];
static int r_per;                /* > 0: Rauschen wiederholt sich waagrecht nach so vielen Pixeln */
static void rausch_init(void)
{
    unsigned long s = 77;
    int i;
    for (i = 0; i < 256; i++) rperm[i] = (unsigned char)i;
    for (i = 255; i > 0; i--) {
        int j, t;
        s = s * 1103515245UL + 12345UL;
        j = (int)((s >> 8) % (unsigned long)(i + 1));
        t = rperm[i]; rperm[i] = rperm[j]; rperm[j] = (unsigned char)t;
    }
    for (i = 0; i < 256; i++) rperm[256 + i] = rperm[i];
    for (i = 0; i < 256; i++) { float t = i / 255.0f; glatt[i] = (unsigned char)(255 * t * t * (3 - 2 * t)); }
}
/* Wertrauschen 0..255, Zellgroesse 2^sh Pixel */
static int rausch(int x, int y, int sh)
{
    int m = (1 << sh) - 1, gx = x >> sh, gy = y >> sh, gx1 = gx + 1, fx, fy, a, b, c, d, ab, cd;
    if (r_per > 0) {
        int n = r_per >> sh;
        if (n < 1) n = 1;
        gx %= n; if (gx < 0) gx += n;
        gx1 = gx + 1 == n ? 0 : gx + 1;
    }
    fx = glatt[((x & m) << 8) >> sh];
    fy = glatt[((y & m) << 8) >> sh];
    a = rperm[(rperm[gx & 255] + gy) & 255];
    b = rperm[(rperm[gx1 & 255] + gy) & 255];
    c = rperm[(rperm[gx & 255] + gy + 1) & 255];
    d = rperm[(rperm[gx1 & 255] + gy + 1) & 255];
    ab = a + (((b - a) * fx) >> 8);
    cd = c + (((d - c) * fx) >> 8);
    return ab + (((cd - ab) * fy) >> 8);
}
/* mehrere Lagen: grob + fein */
static int fbm(int x, int y, int sh, int lagen)
{
    int s = 0, amp = 128, tot = 0, o;
    for (o = 0; o < lagen && sh >= 0; o++, sh--, amp >>= 1) {
        s += rausch(x + o * 1013, y + o * 577, sh) * amp;
        tot += amp;
    }
    return tot ? s / tot : 0;
}

/* ---------- Raster ---------- */
static const unsigned char bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
#define BAYER(x, y) bayer[(((y) & 3) << 2) | ((x) & 3)]
/* Wert 0..255 auf n Farben ab base, mit Raster dazwischen */
static int malstil_flach;      /* 1 = Bilderbuch: wenige glatte Farbflaechen, kein Raster */
static int rampe(int base, int n, int v, int x, int y)
{
    int t, i;
    if (v < 0) v = 0;
    if (v > 255) v = 255;
    if (malstil_flach) {
        int k = n <= 8 ? 3 : 4, b = v * k / 256;               /* Band 0..k-1 */
        return base + (b * (n - 1) + (k - 1) / 2) / (k - 1) - (b == k - 1 ? 0 : 0);
    }
    t = v * (n - 1) * 16 / 255;
    i = (t + BAYER(x, y)) >> 4;
    if (i > n - 1) i = n - 1;
    return base + i;
}

/* ---------- Licht-Tabellen ---------- */
enum { L_DUNKEL, L_DUNKEL2, L_HELL, L_HELL2, L_WARM, L_KALT, L_ARTEN };
static unsigned char ltab[L_ARTEN][256];
static unsigned long l_summe = 1;
static void licht_bauen(void)
{
    static unsigned char kand[256];
    int nk = 0, a, i, k;
    for (i = 0; i < 255; i++) if (i < P_HIMMEL || i >= P_HIMMEL + 32) kand[nk++] = (unsigned char)i;
    for (a = 0; a < L_ARTEN; a++)
        for (i = 0; i < 256; i++) {
            int r = pal[i * 3], g = pal[i * 3 + 1], b = pal[i * 3 + 2], bi = i;
            long best = 1L << 30;
            if (i >= P_HIMMEL && i < P_HIMMEL + 32) {        /* Himmel: im Verlauf verschieben */
                int d = a == L_DUNKEL ? -5 : a == L_DUNKEL2 ? -10 : a == L_HELL2 ? 10 : 5, j = i - P_HIMMEL + d;
                ltab[a][i] = (unsigned char)(P_HIMMEL + (j < 0 ? 0 : j > 31 ? 31 : j));
                continue;
            }
            if (i == TRANSP) { ltab[a][i] = TRANSP; continue; }
            switch (a) {
            case L_DUNKEL: r = r * 66 / 100; g = g * 68 / 100 + 1; b = b * 72 / 100 + 3; break;
            case L_DUNKEL2: r = r * 42 / 100; g = g * 45 / 100 + 1; b = b * 52 / 100 + 4; break;
            case L_HELL: r += (63 - r) * 30 / 100 + 1; g += (63 - g) * 28 / 100 + 1; b += (63 - b) * 24 / 100; break;
            case L_HELL2: r += (63 - r) * 58 / 100 + 2; g += (63 - g) * 56 / 100 + 2; b += (63 - b) * 50 / 100 + 1; break;
            case L_WARM: r += (63 - r) * 45 / 100 + 3; g += (44 - g) * 35 / 100 + 1; b += (10 - b) * 35 / 100; break;
            default: r += (28 - r) * 35 / 100; g += (52 - g) * 35 / 100 + 1; b += (63 - b) * 45 / 100 + 2; break;
            }
            for (k = 0; k < nk; k++) {
                int c = kand[k];
                long dr = pal[c * 3] - r, dg = pal[c * 3 + 1] - g, db = pal[c * 3 + 2] - b;
                long d = dr * dr * 3 + dg * dg * 4 + db * db * 2;
                if (c == i) d += 6;          /* lieber eine echte neue Farbe nehmen */
                if (d < best) { best = d; bi = c; if (d == 0) break; }
            }
            ltab[a][i] = (unsigned char)bi;
        }
}
static void licht_pruefen(void)
{
    unsigned long s = 7;
    int i;
    for (i = 0; i < 768; i++) {
        if (i == P_HIMMEL * 3) { i = (P_HIMMEL + 32) * 3 - 1; continue; }
        s = s * 31 + pal[i];
    }
    if (s != l_summe) { l_summe = s; licht_bauen(); }
}

/* Tabelle auf ein Stueck einer Zeile anwenden */
static void tab_zeile(int y, int x0, int x1, const unsigned char *t)
{
    unsigned char *z;
    int x;
    if ((unsigned)y >= H) return;
    if (x0 < 0) x0 = 0;
    if (x1 > W - 1) x1 = W - 1;
    z = fb + y * W;
    for (x = x0; x <= x1; x++) z[x] = t[z[x]];
}
static void tab_zeile_raster(int y, int x0, int x1, const unsigned char *t, int dichte /*0..16*/)
{
    unsigned char *z;
    int x;
    if ((unsigned)y >= H) return;
    if (x0 < 0) x0 = 0;
    if (x1 > W - 1) x1 = W - 1;
    z = fb + y * W;
    for (x = x0; x <= x1; x++) if (BAYER(x, y) < dichte) z[x] = t[z[x]];
}
static void tab_rechteck(int x, int y, int w, int h, int art, int dichte)
{
    int j;
    licht_pruefen();
    for (j = y; j < y + h; j++)
        if (dichte >= 16) tab_zeile(j, x, x + w - 1, ltab[art]);
        else tab_zeile_raster(j, x, x + w - 1, ltab[art], dichte);
}
static void tab_ellipse(int cx, int cy, int rx, int ry, int art, int dichte)
{
    int y;
    licht_pruefen();
    if (rx < 1 || ry < 1) return;
    for (y = -ry; y <= ry; y++) {
        float t = 1.0f - (float)(y * y) / (float)(ry * ry);
        int w = t > 0 ? (int)(rx * sqrtf(t) + 0.5f) : 0;
        if (dichte >= 16) tab_zeile(cy + y, cx - w, cx + w, ltab[art]);
        else tab_zeile_raster(cy + y, cx - w, cx + w, ltab[art], dichte);
    }
}
/* weicher Lichtschein: innen zweimal, aussen gerastert auslaufend.
   art: L_HELL / L_WARM / L_KALT; staerke 1 oder 2 */
static void leuchten(int cx, int cy, int r, int art, int staerke)
{
    int y;
    const unsigned char *t;
    licht_pruefen();
    t = ltab[art];
    if (r < 2) return;
    for (y = -r; y <= r; y++) {
        int yy = cy + y, x;
        unsigned char *z;
        long r2 = (long)r * r;
        if ((unsigned)yy >= H) continue;
        z = fb + yy * W;
        for (x = -r; x <= r; x++) {
            long d = (long)x * x + (long)y * y;
            int xx = cx + x, s;
            if (d > r2 || (unsigned)xx >= W) continue;
            s = (int)(16 - d * 16 / r2);        /* 16 innen .. 0 aussen */
            s = s * staerke;
            /* innen klar, nur ein schmaler Rand laeuft weich aus (kein grosses Punkteraster) */
            if (r < 20) {       /* kleine Lichter (Flammen, Lampen): weich gerastert, sonst wirken sie wie Scheiben */
                if (s + (int)BAYER(xx, yy) >= 16) z[xx] = t[z[xx]];
                if (s - 12 + (int)BAYER(xx, yy) >= 16) z[xx] = t[z[xx]];
                continue;
            }
            if (s >= 9 || (s >= 5 && (int)BAYER(xx, yy) < (s - 4) * 3)) z[xx] = t[z[xx]];
            if (s >= 24 || (s >= 20 && (int)BAYER(xx, yy) < (s - 19) * 3)) z[xx] = t[z[xx]];
        }
    }
}
/* dunkler weicher Schatten (z. B. unter Figuren) */
static void schatten_weich(int cx, int cy, int rx, int ry)
{
    int y;
    licht_pruefen();
    for (y = -ry; y <= ry; y++) {
        int yy = cy + y, x;
        if ((unsigned)yy >= H) continue;
        for (x = -rx; x <= rx; x++) {
            long d = (long)x * x * ry * ry + (long)y * y * rx * rx, m = (long)rx * rx * ry * ry;
            int xx = cx + x, s;
            if (d > m || (unsigned)xx >= W) continue;
            s = (int)(20 - d * 20 / m);
            if (s + (int)BAYER(xx, yy) >= 14) fb[yy * W + xx] = ltab[L_DUNKEL][fb[yy * W + xx]];
        }
    }
}
/* ganzer Bildschirm (Blitz, Daemmerung) */
static void tab_bild(int art, int dichte) { tab_rechteck(0, 0, W, H, art, dichte); }
/* Raender dunkler (Vignette) */
static void vignette(int staerke)
{
    int y;
    licht_pruefen();
    for (y = 0; y < H; y++) {
        int dy = abs(y - H / 2) * 160 / (H / 2), x;
        unsigned char *z = fb + y * W;
        for (x = 0; x < W; x++) {
            int dx = abs(x - W / 2), d = (dx * dx + dy * dy) >> 7, s = d - 120 + staerke * 30;
            if (s <= 0) continue;
            if (s > 16 + BAYER(x, y)) z[x] = ltab[L_DUNKEL][z[x]];
            if (s > 40 + BAYER(x, y) * 2) z[x] = ltab[L_DUNKEL][z[x]];
        }
    }
}

/* ---------- Kugel- und Zylinder-Schattierung ----------
   Licht kommt von links oben vorne. Masken je Radius werden einmal ausgerechnet und behalten. */
#define KM_MAX 96
static signed char *kmaske[KM_MAX + 1];
static const signed char *kugel_maske(int r)
{
    int x, y, d = 2 * r + 1;
    signed char *m;
    if (r < 1) r = 1;
    if (r > KM_MAX) r = KM_MAX;
    if (kmaske[r]) return kmaske[r];
    d = 2 * r + 1;
    m = (signed char *)malloc((size_t)(d * d));
    if (!m) return 0;
    for (y = -r; y <= r; y++)
        for (x = -r; x <= r; x++) {
            float z2 = (float)(r * r + r - x * x - y * y), l, z;
            signed char v;
            if (z2 < 0) { m[(y + r) * d + x + r] = -100; continue; }
            z = sqrtf(z2);
            l = (-0.55f * x - 0.62f * y + 0.56f * z) / (float)r;
            l += (BAYER(x + r, y + r) - 7.5f) / 16.0f * 0.22f;
            v = l < -0.32f ? -2 : l < 0.12f ? -1 : l < 0.62f ? 0 : l < 0.86f ? 1 : 2;
            if (z < r * 0.28f && v > -2) v--;           /* Rand etwas dunkler */
            m[(y + r) * d + x + r] = v;
        }
    kmaske[r] = m;
    return m;
}
/* bereits gemalte Kugel schattieren; nur Pixel, die nicht 'ausser' sind */
static void kugel_licht(int cx, int cy, int r, int stark)
{
    const signed char *m;
    int x, y, d;
    licht_pruefen();
    m = kugel_maske(r);
    if (!m) return;
    if (r > KM_MAX) r = KM_MAX;
    d = 2 * r + 1;
    for (y = -r; y <= r; y++) {
        int yy = cy + y;
        unsigned char *z;
        if ((unsigned)yy >= H) continue;
        z = fb + yy * W;
        for (x = -r; x <= r; x++) {
            int xx = cx + x, v = m[(y + r) * d + x + r], c;
            if (v == -100 || (unsigned)xx >= W) continue;
            c = z[xx];
            if (c == F_LINIE) continue;
            if (v <= -2) c = ltab[stark ? L_DUNKEL2 : L_DUNKEL][c];
            else if (v == -1) c = ltab[L_DUNKEL][c];
            else if (v == 1) c = ltab[L_HELL][c];
            else if (v >= 2) c = ltab[stark ? L_HELL2 : L_HELL][c];
            z[xx] = (unsigned char)c;
        }
    }
}
/* Ellipse wie Kugel schattieren (gestaucht) */
static void ellipse_licht(int cx, int cy, int rx, int ry)
{
    const signed char *m;
    int x, y, r = rx > ry ? rx : ry, d;
    licht_pruefen();
    if (r > KM_MAX) r = KM_MAX;
    m = kugel_maske(r);
    if (!m) return;
    d = 2 * r + 1;
    for (y = -ry; y <= ry; y++) {
        int yy = cy + y, my = y * r / (ry ? ry : 1);
        if ((unsigned)yy >= H) continue;
        for (x = -rx; x <= rx; x++) {
            int xx = cx + x, mx = x * r / (rx ? rx : 1), v, c;
            if ((unsigned)xx >= W) continue;
            v = m[(my + r) * d + mx + r];
            if (v == -100) continue;
            c = fb[yy * W + xx];
            if (c == F_LINIE) continue;
            if (v <= -2) c = ltab[L_DUNKEL2][c];
            else if (v == -1) c = ltab[L_DUNKEL][c];
            else if (v >= 1) c = ltab[L_HELL][c];
            fb[yy * W + xx] = (unsigned char)c;
        }
    }
}
/* senkrechter Zylinder (x0..x0+w-1): links hell, rechts dunkel */
static void zylinder_licht(int x0, int y0, int w, int h, int senkrecht)
{
    int i, j;
    licht_pruefen();
    for (i = 0; i < (senkrecht ? w : h); i++) {
        float u = (i + 0.5f) / (senkrecht ? w : h) * 2 - 1, l = -0.62f * u + 0.75f * sqrtf(1 - u * u > 0 ? 1 - u * u : 0);
        for (j = 0; j < (senkrecht ? h : w); j++) {
            int x = senkrecht ? x0 + i : x0 + j, y = senkrecht ? y0 + j : y0 + i, c;
            float ll = l + (BAYER(x, y) - 7.5f) / 16.0f * 0.2f;
            if ((unsigned)x >= W || (unsigned)y >= H) continue;
            c = fb[y * W + x];
            if (c == F_LINIE || c == TRANSP) continue;
            if (ll < -0.25f) c = ltab[L_DUNKEL2][c];
            else if (ll < 0.25f) c = ltab[L_DUNKEL][c];
            else if (ll > 0.85f) c = ltab[L_HELL2][c];
            else if (ll > 0.62f) c = ltab[L_HELL][c];
            fb[y * W + x] = (unsigned char)c;
        }
    }
}

/* ---------- Ebenen ----------
   Eine Ebene ist 640 Pixel breit und so hoch wie der Bildschirm; TRANSP = durchsichtig.
   Gemalt wird mit den normalen Zeichenfunktionen: erst die linke, dann die rechte Haelfte in fb,
   jede Form wird dabei auch um 640 versetzt gemalt, damit die Ebene nahtlos rundherum passt. */
#define EB_W 640
#define EB_N 5
static unsigned char eb_p[EB_N][EB_W * H];
static short eb_top[EB_N][EB_W];
static int eb_key[EB_N] = {-1, -1, -1, -1, -1};
static unsigned char eb_rette[W * H];
static int eb_versatz;         /* beim Malen einer Ebene: linker Rand der gerade gemalten Haelfte */
/* Hilfen zum Malen in Ebenen: Weltkoordinate x wird auf die Haelfte umgerechnet, auch +-640 */
#define EBX(x) ((x) - eb_versatz)
typedef void (*EbeneMaler)(int wx0);   /* malt alles, was in die Haelfte ab wx0 faellt (Koordinaten mit EBX) */
/* Bilderbuch-Glaettung: einzelne Pixel und duenne Fransen verschwinden */
static void flach_glaetten(unsigned char *p, int w, int h, int stride)
{
    static const int dx[8] = {-1, 0, 1, -1, 1, -1, 0, 1}, dy[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
    int x, y, g, i, j;
    for (g = 0; g < 4; g++)
        for (y = 1; y < h - 1; y++)
            for (x = 1; x < w - 1; x++) {
                unsigned char *q = p + y * stride + x, n[8];
                if (*q == TRANSP) continue;
                for (i = 0; i < 8; i++) n[i] = q[dy[i] * stride + dx[i]];
                for (i = 0; i < 8; i++) {
                    int k = 0;
                    if (n[i] == *q || n[i] == TRANSP) continue;
                    for (j = 0; j < 8; j++) k += n[j] == n[i];
                    if (k >= 5) { *q = n[i]; break; }
                }
            }
}
/* Malbuch-Tusche: farbige Umrisslinie, wo eine Form an eine andere Farbfamilie oder ans Leere grenzt */
static int farbfamilie(int c)
{
    if (c == TRANSP) return -1;
    if (c < 64) return 1000 + c;
    if (c < 96) return 8;                    /* Himmel */
    if (c >= 128 && c < 224) return c >> 4;  /* 16er-Rampen */
    if (c >= 224 && c < 240) return 14;      /* Wolken */
    return c >> 3;
}
static void tusche(unsigned char *p, int w, int h, int stride)
{
    static unsigned char m[W * H];
    int x, y;
    licht_pruefen();
    memset(m, 0, sizeof m);
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            int c = p[y * stride + x], f, f2;
            if (c == TRANSP || c < 64) continue;                         /* feste Bildchenfarben haben schon Linien */
            f = farbfamilie(c);
            f2 = y > 0 ? farbfamilie(p[(y - 1) * stride + x]) : f;
            if (f2 != f && !(f2 >= 1000)) { m[y * W + x] = 1; continue; }
            f2 = x > 0 ? farbfamilie(p[y * stride + x - 1]) : f;
            if (f2 != f && !(f2 >= 1000)) { m[y * W + x] = 1; continue; }
            f2 = x < w - 1 ? farbfamilie(p[y * stride + x + 1]) : f;
            if (f2 == -1) m[y * W + x] = 1;
        }
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
            if (m[y * W + x]) { unsigned char *q = &p[y * stride + x]; *q = ltab[L_DUNKEL2][ltab[L_DUNKEL2][*q]]; }
}
static int ebene_bauen(int e, int key, EbeneMaler maler)
{
    int h, x, y;
    if (eb_key[e] == key) return 0;
    eb_key[e] = key;
    memcpy(eb_rette, fb, sizeof eb_rette);
    for (h = 0; h < 2; h++) {
        memset(fb, TRANSP, sizeof eb_rette);
        eb_versatz = h * W;
        malstil_flach = 1;
        maler(h * W);
        malstil_flach = 0;
        flach_glaetten(fb, W, H, W);
        tusche(fb, W, H, W);
        for (y = 0; y < H; y++) memcpy(eb_p[e] + y * EB_W + h * W, fb + y * W, W);
    }
    for (x = 0; x < EB_W; x++) {
        for (y = 0; y < H && eb_p[e][y * EB_W + x] == TRANSP; y++) ;
        eb_top[e][x] = (short)y;
    }
    memcpy(fb, eb_rette, sizeof eb_rette);
    eb_versatz = 0;
    return 1;
}
/* Ebene zeichnen: versatz = waagrechte Kamera (Pixel), dy = senkrechte Verschiebung nach unten */
static void ebene_zeichnen(int e, float versatz, int dy)
{
    int o = (int)versatz % EB_W, x;
    if (o < 0) o += EB_W;
    for (x = 0; x < W; x++) {
        int sx = o + x, y, y0;
        const unsigned char *s;
        if (sx >= EB_W) sx -= EB_W;
        y0 = eb_top[e][sx] + dy;
        if (y0 < 0) y0 = 0;
        s = eb_p[e] + sx;
        for (y = y0; y < H; y++) {
            int sy = y - dy, v;
            if (sy >= H) break;
            v = s[sy * EB_W];
            if (v != TRANSP) fb[y * W + x] = (unsigned char)v;
        }
    }
}
/* in einer Ebene malen: Form zweimal (x und x+-640), damit es an der Naht passt */
#define EB_ZWEIMAL(aufruf_x, aufruf) do { int _x = (aufruf_x); { int X = EBX(_x); aufruf; } { int X = EBX(_x + EB_W); aufruf; } { int X = EBX(_x - EB_W); aufruf; } } while (0)

/* ---------- kleine Bildchen (Sprites) aus Zeichenfunktionen ---------- */
typedef struct { short w, h; unsigned char *p; } Spr;
static unsigned char spr_rette[W * H];
static void spr_bauen(Spr *s, int w, int h, void (*maler)(int cx, int cy, int arg), int arg)
{
    int y;
    if (s->p) return;
    if (w > W) w = W;
    if (h > H) h = H;
    s->p = (unsigned char *)malloc((size_t)(w * h));
    if (!s->p) return;
    s->w = (short)w; s->h = (short)h;
    memcpy(spr_rette, fb, sizeof spr_rette);
    memset(fb, TRANSP, sizeof spr_rette);
    malstil_flach = 1;
    maler(w / 2, h / 2, arg);
    malstil_flach = 0;
    flach_glaetten(fb, w, h, W);
    tusche(fb, w, h, W);
    for (y = 0; y < h; y++) memcpy(s->p + y * w, fb + y * W, (size_t)w);
    memcpy(fb, spr_rette, sizeof spr_rette);
}
/* dreh: 0 normal, 1 gespiegelt, 2 auf dem Kopf, 3 beides */
static void spr_zeichnen(const Spr *s, int cx, int cy, int dreh)
{
    int x0, y0, i, j;
    if (!s->p) return;
    x0 = cx - s->w / 2; y0 = cy - s->h / 2;
    for (j = 0; j < s->h; j++) {
        int yy = y0 + j, sj = (dreh & 2) ? s->h - 1 - j : j;
        const unsigned char *z;
        if ((unsigned)yy >= H) continue;
        z = s->p + sj * s->w;
        for (i = 0; i < s->w; i++) {
            int xx = x0 + i, v = z[(dreh & 1) ? s->w - 1 - i : i];
            if (v != TRANSP && (unsigned)xx < W) fb[yy * W + xx] = (unsigned char)v;
        }
    }
}

