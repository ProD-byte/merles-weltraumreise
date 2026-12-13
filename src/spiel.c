/* Merles Weltraumreise – das Spiel (plattformunabhaengig).
   Teil 2 von "Merles Winterflitzer": Merle fliegt mit dem Ballon, dann mit der Rakete durch den Weltraum
   zum Saturn und landet auf dem Mond. Dort findet sie heraus, wer die Saturnringe geklaut hat.
   Alles steckt in einer Uebersetzungseinheit: die anderen .c-Dateien werden unten eingebunden. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "spiel.h"
#include "gen_font.h"
#include "gen_sprites.h"
#include "gen_sfx.h"
#include "gen_texte.h"

/* Sinus aus der Tabelle: die FPU-Emulation mancher DOSBox-Fassungen ist langsam */
static float sintab[1024];
static float fsin(float x)
{
    int i = (int)(x * (1024.0f / 6.2831853f));
    return sintab[i & 1023];
}
#define sinf(x) fsin(x)
#define cosf(x) fsin((x) + 1.5707963f)

unsigned char fb[W * H];
unsigned char pal[768];
int pal_hell = 64;
int spiel_auto = 0;
int spiel_zustand_nr = 0;
int spiel_etappe_nr = 0;
int spiel_treffer = 0;

/* ---------- Zufall ---------- */
static unsigned long zz = 12345;
static int zuf(int n) { zz = zz * 1103515245UL + 12345UL; return (int)((zz >> 8) % (unsigned long)n); }
static float zuff(void) { return zuf(10000) / 10000.0f; }

/* ---------- Palette ----------
   0..55 feste Farben (sprites.py), 64..127 Himmelsverlauf (je Etappe), danach feste Verlaeufe */
#define P_HIMMEL 64      /* 32 Stufen: oben -> unten (mit Raster dazwischen) */
#define P_SZ 96          /* 3 x 8 Stufen, setzt jede Szene selbst (Berge, Wald, Felder, Gestein ...) */
#define P_ROT 120        /* 8 Stufen Rot */
#define P_SATURN 128     /* 16 Stufen Saturnbaender dunkel -> hell */
#define P_MOND 144       /* 16 Stufen Mondgrau */
#define P_FEUER 160      /* 16 Stufen Flamme rot -> weissgelb */
#define P_ERDE 176       /* 8 Stufen Meerblau, 8 Stufen Landgruen */
#define P_NEBEL 192      /* 16 Stufen Nebel (im Weltall), sonst setzt die Szene sie selbst */
#define P_GOLD 208       /* 8 Stufen Gold */
#define P_EIS 216        /* 8 Stufen Ringeis */
#define P_WOLKE 224      /* 8 Stufen Wolke dunkel -> hell */
#define P_GEWITTER 232   /* 8 Stufen Gewitterwolke */
#define P_HUEGEL 240     /* 8 Stufen Huegelgruen */
#define P_BLAU 248       /* 7 Stufen Blau (255 ist TRANSP) */
#define TRANSP 255
#define F_KARTE 62
#define F_KARTE2 63

static void farbe(int i, int r, int g, int b) { pal[i * 3] = (unsigned char)r; pal[i * 3 + 1] = (unsigned char)g; pal[i * 3 + 2] = (unsigned char)b; }
static void verlauf(int i0, int n, int r0, int g0, int b0, int r1, int g1, int b1)
{
    int i;
    for (i = 0; i < n; i++) {
        float t = n > 1 ? (float)i / (n - 1) : 0;
        farbe(i0 + i, (int)(r0 + (r1 - r0) * t), (int)(g0 + (g1 - g0) * t), (int)(b0 + (b1 - b0) * t));
    }
}
/* Himmel: oben/unten-Farbe */
static void himmel_farben(int r0, int g0, int b0, int r1, int g1, int b1) { verlauf(P_HIMMEL, 32, r0, g0, b0, r1, g1, b1); }
/* Himmel mit drei Farben (oben, Mitte bei m/31, unten) */
static void himmel_farben3(int m, int r0, int g0, int b0, int r1, int g1, int b1, int r2, int g2, int b2)
{
    verlauf(P_HIMMEL, m + 1, r0, g0, b0, r1, g1, b1);
    verlauf(P_HIMMEL + m, 32 - m, r1, g1, b1, r2, g2, b2);
}
static void paletten_grund(void)
{
    int i;
    memset(pal, 0, sizeof pal);
    for (i = 0; i < F_ANZAHL; i++) farbe(i, feste_farben[i * 3], feste_farben[i * 3 + 1], feste_farben[i * 3 + 2]);
    himmel_farben(14, 30, 58, 40, 54, 63);
    verlauf(P_SATURN, 16, 26, 16, 6, 63, 56, 38);
    verlauf(P_MOND, 16, 10, 10, 12, 58, 58, 56);
    verlauf(P_FEUER, 8, 44, 4, 2, 63, 40, 4);
    verlauf(P_FEUER + 8, 8, 63, 44, 6, 63, 63, 50);
    verlauf(P_ERDE, 8, 6, 14, 40, 20, 42, 63);
    verlauf(P_ERDE + 8, 8, 8, 30, 10, 30, 54, 24);
    verlauf(P_NEBEL, 16, 10, 2, 18, 22, 20, 46);
    verlauf(P_GOLD, 8, 30, 18, 2, 63, 60, 30);
    verlauf(P_EIS, 8, 20, 30, 46, 60, 63, 63);
    verlauf(P_WOLKE, 8, 40, 46, 58, 63, 63, 63);
    verlauf(P_GEWITTER, 8, 12, 12, 20, 34, 34, 42);
    verlauf(P_HUEGEL, 8, 10, 30, 12, 34, 56, 22);
    verlauf(P_ROT, 8, 22, 2, 6, 63, 36, 30);
    verlauf(P_BLAU, 7, 4, 10, 30, 40, 54, 63);
    verlauf(P_SZ, 8, 14, 20, 34, 44, 50, 58);
    verlauf(P_SZ + 8, 8, 6, 18, 10, 28, 46, 18);
    verlauf(P_SZ + 16, 8, 30, 22, 10, 62, 54, 30);
    farbe(TRANSP, 63, 0, 63);
    farbe(F_KARTE, 62, 60, 48);              /* Kartengrund fuer Schatten-Raetsel (sonst nirgends benutzt) */
    farbe(F_KARTE2, 40, 52, 63);
}

/* ---------- Zeichnen ---------- */
static void px(int x, int y, int c) { if ((unsigned)x < W && (unsigned)y < H) fb[y * W + x] = (unsigned char)c; }
static void rechteck(int x, int y, int w, int h, int c)
{
    int j;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > W) w = W - x;
    if (y + h > H) h = H - y;
    if (w <= 0 || h <= 0) return;
    for (j = y; j < y + h; j++) memset(fb + j * W + x, c, (size_t)w);
}
static void rahmen(int x, int y, int w, int h, int c)
{
    rechteck(x, y, w, 1, c); rechteck(x, y + h - 1, w, 1, c);
    rechteck(x, y, 1, h, c); rechteck(x + w - 1, y, 1, h, c);
}
static void vlinie(int x, int y0, int y1, int c) { int y; if (y0 > y1) { y = y0; y0 = y1; y1 = y; } for (y = y0; y <= y1; y++) px(x, y, c); }
static void linie(int x0, int y0, int x1, int y1, int c)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        int e2 = 2 * e;
        px(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static void dlinie(int x0, int y0, int x1, int y1, int c)   /* 2 Pixel dick */
{
    linie(x0, y0, x1, y1, c); linie(x0 + 1, y0, x1 + 1, y1, c); linie(x0, y0 + 1, x1, y1 + 1, c);
}
/* schneller gefuellter Kreis */
static void fkreis(int cx, int cy, int r, int c)
{
    int y, w, x0, x1, rr = r * r + r;
    if (r < 0) return;
    for (y = -r; y <= r; y++) {
        int yy = cy + y;
        if ((unsigned)yy >= H) continue;
        w = 0;
        while ((w + 1) * (w + 1) + y * y <= rr) w++;
        x0 = cx - w; x1 = cx + w;
        if (x0 < 0) x0 = 0;
        if (x1 > W - 1) x1 = W - 1;
        if (x1 >= x0) memset(fb + yy * W + x0, c, (size_t)(x1 - x0 + 1));
    }
}
static void kreislinie(int cx, int cy, int r, int c)
{
    int x = r, y = 0, e = 1 - r;
    while (x >= y) {
        px(cx + x, cy + y, c); px(cx - x, cy + y, c); px(cx + x, cy - y, c); px(cx - x, cy - y, c);
        px(cx + y, cy + x, c); px(cx - y, cy + x, c); px(cx + y, cy - x, c); px(cx - y, cy - x, c);
        y++;
        if (e < 0) e += 2 * y + 1; else { x--; e += 2 * (y - x) + 1; }
    }
}
/* gefuellte Ellipse (zeilenweise) */
static void fellipse(int cx, int cy, int rx, int ry, int c)
{
    int y;
    if (rx < 1) rx = 1;
    if (ry < 1) ry = 1;
    for (y = -ry; y <= ry; y++) {
        float t = 1.0f - (float)(y * y) / (float)(ry * ry);
        int w = t > 0 ? (int)(rx * sqrtf(t) + 0.5f) : 0;
        rechteck(cx - w, cy + y, 2 * w + 1, 1, c);
    }
}
/* gefuellte Ellipse mit Rand */
static void oval(int cx, int cy, int rx, int ry, int rand, int innen)
{
    fellipse(cx, cy, rx, ry, rand);
    if (rx > 1 && ry > 1) fellipse(cx, cy, rx - 1, ry - 1, innen);
}
static void schatten_ellipse(int cx, int cy, int rx, int ry);
static void bild(const Bild *b, int x, int y)
{
    int i, j;
    for (j = 0; j < b->h; j++) {
        int yy = y + j;
        if ((unsigned)yy >= H) continue;
        for (i = 0; i < b->w; i++) {
            int v = b->p[j * b->w + i];
            if (v && (unsigned)(x + i) < W) fb[yy * W + x + i] = (unsigned char)(v - 1);
        }
    }
}
static void bild_spiegel(const Bild *b, int x, int y)
{
    int i, j;
    for (j = 0; j < b->h; j++)
        for (i = 0; i < b->w; i++) {
            int v = b->p[j * b->w + (b->w - 1 - i)];
            if (v) px(x + i, y + j, v - 1);
        }
}
static void bild_gross(const Bild *b, int x, int y, int s)
{
    int i, j;
    for (j = 0; j < b->h; j++)
        for (i = 0; i < b->w; i++) {
            int v = b->p[j * b->w + i];
            if (v) rechteck(x + i * s, y + j * s, s, s, v - 1);
        }
}
static void bild_farbe(const Bild *b, int x, int y, int c)
{
    int i, j;
    for (j = 0; j < b->h; j++)
        for (i = 0; i < b->w; i++)
            if (b->p[j * b->w + i]) px(x + i, y + j, c);
}
/* ein Teil eines Bildes (Zeilen y0..y1) */
static void bild_zeilen(const Bild *b, int x, int y, int z0, int z1)
{
    int i, j;
    for (j = z0; j < z1 && j < b->h; j++)
        for (i = 0; i < b->w; i++) {
            int v = b->p[j * b->w + i];
            if (v) px(x + i, y + j - z0, v - 1);
        }
}

/* ---------- Schrift (VGA 8x16, Codepage 437) ---------- */
static int zeichen(const char **s)
{
    unsigned char c = (unsigned char)**s;
    unsigned u;
    (*s)++;
    if (c < 0x80) return c;
    if ((c & 0xE0) == 0xC0) { u = ((c & 0x1F) << 6) | ((unsigned char)**s & 0x3F); (*s)++; }
    else if ((c & 0xF0) == 0xE0) {
        u = ((c & 0x0F) << 12) | (((unsigned char)(*s)[0] & 0x3F) << 6) | ((unsigned char)(*s)[1] & 0x3F);
        (*s) += 2;
    } else return '?';
    switch (u) {
    case 0xE4: return 0x84; case 0xF6: return 0x94; case 0xFC: return 0x81;
    case 0xC4: return 0x8E; case 0xD6: return 0x99; case 0xDC: return 0x9A; case 0xDF: return 0xE1;
    case 0x2191: return 0x18; case 0x2193: return 0x19; case 0x2192: return 0x1A; case 0x2190: return 0x1B;
    case 0x2665: return 3; case 0x263A: return 1; case 0x266A: return 13; case 0x2013: return '-';
    }
    return '?';
}
static int textbreite(const char *s, int sk) { int n = 0; while (*s) { zeichen(&s); n++; } return n * 8 * sk; }
static void text_roh(int x, int y, const char *s, int c, int sk)
{
    while (*s) {
        int ch = zeichen(&s), r, b;
        for (r = 0; r < 16; r++) {
            int bits = font16[ch * 16 + r];
            for (b = 0; b < 8; b++)
                if (bits & (0x80 >> b)) {
                    if (sk == 1) px(x + b, y + r, c);
                    else rechteck(x + b * sk, y + r * sk, sk, sk, c);
                }
        }
        x += 8 * sk;
    }
}
static void text(int x, int y, const char *s, int c, int sk)
{
    int d;
    for (d = 1; d <= sk; d++) text_roh(x + d, y + d, s, F_LINIE, sk);
    text_roh(x - 1, y, s, F_LINIE, sk); text_roh(x, y - 1, s, F_LINIE, sk);
    text_roh(x, y, s, c, sk);
}
static void text_mitte(int y, const char *s, int c, int sk) { text((W - textbreite(s, sk)) / 2, y, s, c, sk); }
static void text_bei(int cx, int y, const char *s, int c, int sk) { text(cx - textbreite(s, sk) / 2, y, s, c, sk); }

#include "grafik.c"

/* ---------- Teilchen (Glitzer, Funken, Konfetti) ---------- */
#define TN 200
typedef struct { float x, y, vx, vy; int c, leben, art; } Teilchen;
static Teilchen tl[TN];
static void teilchen(float x, float y, float vx, float vy, int c, int leben, int art)
{
    int i;
    for (i = 0; i < TN; i++)
        if (tl[i].leben <= 0) {
            tl[i].x = x; tl[i].y = y; tl[i].vx = vx; tl[i].vy = vy; tl[i].c = c; tl[i].leben = leben; tl[i].art = art;
            return;
        }
}
static void teilchen_tick(void)
{
    int i;
    for (i = 0; i < TN; i++)
        if (tl[i].leben > 0) {
            tl[i].leben--;
            tl[i].x += tl[i].vx; tl[i].y += tl[i].vy;
            tl[i].vy += tl[i].art == 1 ? 0.0f : tl[i].art == 4 ? 0.02f : tl[i].art == 5 ? -0.004f : tl[i].art == 6 ? 0.03f : 0.06f;
            if (tl[i].art == 5) { tl[i].vx *= 0.97f; tl[i].vy *= 0.97f; }
        }
}
static void teilchen_zeichnen(void)
{
    int i;
    for (i = 0; i < TN; i++)
        if (tl[i].leben > 0) {
            int x = (int)tl[i].x, y = (int)tl[i].y, c = tl[i].c;
            if (tl[i].art == 2) { px(x, y, c); px(x + 1, y, c); px(x, y + 1, c); px(x + 1, y + 1, c); }
            else if (tl[i].art == 5) {         /* Rauchwolke: waechst und wird duenner */
                int r = 3 + (90 - (tl[i].leben > 90 ? 90 : tl[i].leben)) / 7, yy, xx;
                for (yy = -r; yy <= r; yy++) for (xx = -r; xx <= r; xx++) {
                    int d = xx * xx + yy * yy, v;
                    if (d > r * r || (unsigned)(x + xx) >= W || (unsigned)(y + yy) >= H) continue;
                    if (tl[i].leben < 40 && (int)BAYER(x + xx, y + yy) > tl[i].leben / 3) continue;
                    v = 230 - (xx + yy) * 60 / (r + 1) - d * 60 / (r * r + 1);
                    fb[(y + yy) * W + x + xx] = (unsigned char)rampe(P_WOLKE, 16, v, x + xx, y + yy);
                }
            }
            else if (tl[i].art == 3 && tl[i].leben > 4) { px(x, y, c); px(x - 1, y, c); px(x + 1, y, c); px(x, y - 1, c); px(x, y + 1, c); }
            else px(x, y, c);
        }
}
static void teilchen_weg(void) { int i; for (i = 0; i < TN; i++) tl[i].leben = 0; }
static void glitzer(int x, int y, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        float a = zuff() * 6.283f, v = 0.6f + zuff() * 1.6f;
        teilchen((float)x, (float)y, cosf(a) * v, sinf(a) * v - 0.8f, zuf(2) ? F_GELB : F_WEISS, 20 + zuf(15), 3);
    }
}
static void konfetti(int n)
{
    static const int cs[] = {F_GELB, F_PINK, F_TUERKIS, F_HELLGRUEN, F_ORANGE, F_WEISS, F_LILA};
    int i;
    for (i = 0; i < n; i++)
        teilchen((float)zuf(W), (float)-zuf(40), (zuff() - 0.5f) * 0.8f, 0.3f + zuff(), cs[zuf(7)], 160 + zuf(80), 2);
}
static void feuerwerk_rakete(int x, int y)
{
    static const int cs[] = {F_GELB, F_PINK, F_TUERKIS, F_HELLGRUEN, F_ORANGE, F_WEISS};
    int i, c = cs[zuf(6)];
    for (i = 0; i < 36; i++) {
        float a = i * 0.1745f, v = 1.2f + zuff() * 0.6f;
        teilchen((float)x, (float)y, cosf(a) * v, sinf(a) * v, i & 1 ? c : F_WEISS, 40 + zuf(20), 4);
    }
}

/* ---------- Sternenhimmel mit Parallaxe ---------- */
#define SN 110
static short st_x[SN], st_y[SN];
static unsigned char st_e[SN];
static void sterne_init(void)
{
    int i;
    for (i = 0; i < SN; i++) { st_x[i] = (short)zuf(1024); st_y[i] = (short)zuf(H); st_e[i] = (unsigned char)zuf(3); }
}
/* versatz: Kamera in Pixeln; hoch: senkrechte Kamera (Raketenstart) */
static void sternenhimmel(float versatz, float hoch, int bis_y, int hell)
{
    int i;
    for (i = 0; i < SN; i++) {
        float f = st_e[i] == 0 ? 0.08f : st_e[i] == 1 ? 0.2f : 0.45f;
        int x = (int)(st_x[i] - versatz * f) % 1024, y = (int)(st_y[i] + hoch * f) % H, c;
        if (x < 0) x += 1024;
        if (y < 0) y += H;
        if (x >= W || y >= bis_y) continue;
        c = st_e[i] == 2 ? F_WEISS : st_e[i] == 1 ? F_SCHNEE2 : F_SCHNEE3;
        if (hell < 64 && st_e[i] < 2) continue;
        px(x, y, c);
        if (st_e[i] == 2 && ((i * 7 + (int)(versatz * 0.1f)) % 40 == 0 || i % 23 == 0)) { px(x - 1, y, F_SCHNEE3); px(x + 1, y, F_SCHNEE3); px(x, y - 1, F_SCHNEE3); px(x, y + 1, F_SCHNEE3); }
    }
}
/* Himmelsverlauf mit Raster: von y0 bis y1 laeuft der ganze Verlauf (32 Stufen) */
static void himmel_band(int y0, int y1, int von, int bis)
{
    int y, x;
    for (y = von < 0 ? 0 : von; y < bis && y < H; y++) {
        int t = (y - y0) * 31 * 16 / (y1 - y0 > 0 ? y1 - y0 : 1), lo, f;
        unsigned char *z = fb + y * W;
        if (t < 0) t = 0;
        if (t > 31 * 16) t = 31 * 16;
        lo = t >> 4; f = t & 15;
        if (f == 0 || lo >= 31) { memset(z, P_HIMMEL + lo, W); continue; }
        for (x = 0; x < W; x++) z[x] = (unsigned char)(P_HIMMEL + lo + (BAYER(x, y) < f));
    }
}
static void himmel_zeichnen(int bis) { himmel_band(0, H - 1, 0, bis); }

/* ================= Spielzustand ================= */
enum { Z_TITEL, Z_GESCHICHTE, Z_KARTE, Z_ETAPPE, Z_GESCHAFFT, Z_SCHADE, Z_PAUSE, Z_STATION, Z_ENDE, Z_NAME, Z_BESTE, Z_MALEN, Z_OUTRO, Z_SCHATZ, Z_VORSPANN };
enum { E_BALLON, E_WOLKEN, E_RAKETE, E_WELTALL, E_SATURN, E_LANDUNG, E_MOND, ETAPPEN };
/* Rätselstationen */
enum { R_RECHNEN, R_WORT, R_PUZZLE, R_STERNBILD, R_LESEN, R_SCHATTEN, R_MALEN, R_ANZAHL };

static int zustand, ztimer, pausiert_von;
static long tick_nr;
static int stufe = 0;            /* 0 leicht, 1 mittel, 2 schwer */
static int etappe;
static int sterne, sterne_start; /* Punkte: gesammelter Sternenstaub */
static int herzen, autsch;
static int erreicht;             /* bis zu welcher Etappe Merle schon gekommen ist (gespeichert) */
static int menue_wahl;
static int nur_malen;            /* Malen direkt aus dem Titel */
static Eingabe alt, jetzt;
static int maus_x = 160, maus_y = 100, maus_sicht, maus_ruhe;   /* Mauszeiger */
static int klick;                /* neuer Mausklick in diesem Tick */
static int maus_unten;
static char name_ein[24];

static int gedrueckt(int j, int v) { return j && !v; }
static void wechsel(int z) { zustand = z; ztimer = 0; spiel_zustand_nr = z; }
static int maus_in(int x, int y, int w, int h) { return maus_x >= x && maus_x < x + w && maus_y >= y && maus_y < y + h; }

static void speichern(void)
{
    FILE *f = fopen("MERLE2.DAT", "wb");
    if (!f) return;
    fprintf(f, "%d %d\n", erreicht, stufe);
    fclose(f);
}
static void laden(void)
{
    FILE *f = fopen("MERLE2.DAT", "rb");
    if (!f) return;
    if (fscanf(f, "%d %d", &erreicht, &stufe) != 2) { erreicht = 0; stufe = 0; }
    if (erreicht < 0 || erreicht >= ETAPPEN) erreicht = 0;
    if (stufe < 0 || stufe > 2) stufe = 0;
    fclose(f);
}

/* Vorwaerts-Deklarationen der eingebundenen Teile */
static void geschichte_start(int szene);
static int geschichte_tick(const Eingabe *e);
static void geschichte_zeichnen(void);
static void geschichte_auto(Eingabe *e);
static void karte_start(int nach);
static int karte_tick(const Eingabe *e);
static void karte_zeichnen(void);
static void etappe_start(int n);
static int etappe_tick(const Eingabe *e);
static void etappe_zeichnen(void);
static void etappe_auto(Eingabe *e);
static void station_start(int art);
static int station_tick(const Eingabe *e);
static void station_zeichnen(void);
static void station_auto(Eingabe *e);
static void beste_laden(void);
static int beste_platz(int s);
static void beste_eintragen(const char *name, int s, int st);
static void name_start(void);
static int name_tick(const Eingabe *e, int ok_neu);
static void name_zeichnen(void);
static void beste_zeichnen(void);
static void weltraum_hg(float versatz);
static void kosmo_zeichnen(int cx, int gy, int s, int mund, int redet, int winkt);
static void rakete_zeichnen(int cx, int cy, int richtung, int flamme, int gross);
static void merle_kopf(int x, int y, int spiegel);
static void saturn_zeichnen(int cx, int cy, int r, float ringe, int mund, int laune);
static void luno_zeichnen(int cx, int gy, int s, int mund, int redet, int froh);
static void mauszeiger(void);

/* ================= Ablauf der Reise =================
   Maerchen -> Anfang -> [Karte -> Szene -> Etappe -> Station] x 7 ...
   nach Etappe 7: Hoehle -> Rueckgabe -> Party -> Malen -> Schluss -> Ende */
enum { A_MAERCHEN, A_ANFANG, A_KARTE, A_SZENE, A_ETAPPE, A_STATION, A_HOEHLE, A_RUECKGABE, A_PARTY, A_MALEN, A_SCHATZ, A_SCHLUSS, A_ENDE };
static int ablauf;
static const int SZENE_VOR[ETAPPEN] = {SZ_BALLON, SZ_WOLKEN, SZ_RAKETE, SZ_WELTALL, SZ_SATURN, SZ_LANDUNG, SZ_MOND};
static const int STATION_NACH[ETAPPEN] = {R_RECHNEN, R_WORT, R_PUZZLE, R_STERNBILD, R_LESEN, R_SCHATTEN, -1};
static const char *const ETAPPEN_NAME[ETAPPEN] = {"Über das Dorf", "Hoch in die Wolken", "Raketenstart", "Im Weltall", "Beim Saturn", "Mondlandung", "Auf dem Mond"};

static void outro_start(void);
static void schatz_start(void);
static void ablauf_setzen(int a)
{
    ablauf = a;
    switch (a) {
    case A_MAERCHEN: geschichte_start(SZ_MAERCHEN); break;
    case A_ANFANG: geschichte_start(SZ_ANFANG); break;
    case A_KARTE: karte_start(etappe); break;
    case A_SZENE: geschichte_start(SZENE_VOR[etappe]); break;
    case A_ETAPPE: etappe_start(etappe); break;
    case A_STATION: station_start(STATION_NACH[etappe]); break;
    case A_HOEHLE: geschichte_start(SZ_HOEHLE); break;
    case A_RUECKGABE: geschichte_start(SZ_RUECKGABE); break;
    case A_PARTY: geschichte_start(SZ_PARTY); break;
    case A_MALEN: station_start(R_MALEN); break;
    case A_SCHATZ: schatz_start(); break;
    case A_SCHLUSS: geschichte_start(SZ_SCHLUSS); break;
    default:
        outro_start();
        break;
    }
}
static void ende_zeigen(void)
{
    teilchen_weg();
    musik_lautstaerke(100);
    wechsel(Z_ENDE); musik_wahl(9);
    konfetti(80);
}
static void ablauf_weiter(void)
{
    switch (ablauf) {
    case A_MAERCHEN: ablauf_setzen(A_ANFANG); break;
    case A_ANFANG: etappe = 0; ablauf_setzen(A_KARTE); break;
    case A_KARTE: ablauf_setzen(A_SZENE); break;
    case A_SZENE: ablauf_setzen(A_ETAPPE); break;
    case A_ETAPPE:
        if (etappe + 1 > erreicht && etappe + 1 < ETAPPEN) { erreicht = etappe + 1; speichern(); }
        ablauf_setzen(etappe == E_MOND ? A_HOEHLE : A_STATION);
        break;
    case A_STATION: etappe++; ablauf_setzen(A_KARTE); break;
    default: ablauf_setzen(ablauf + 1); break;
    }
}

#include "figuren.c"
#include "hintergrund.c"
#include "drei_d.c"
#include "geschichte.c"
#include "karte.c"
#include "etappen.c"
#include "raetsel.c"
#include "malen.c"
#include "beste.c"
#include "outro.c"
#include "vorspann.c"

/* ================= Titel ================= */
#define MENUE_N 6
static const char *const MENUE[MENUE_N] = {"Los geht's!", "Weiter", "", "Ausmalbild", "Bestenliste", "Ende"};
static int menue_da(int i) { return i != 1 || erreicht > 0; }
static int menue_y(int i) { return 96 + i * 16; }

static void spiel_neu(void)
{
    sterne = 0; nur_malen = 0;
    teilchen_weg();
    ablauf_setzen(A_MAERCHEN);
}

void spiel_init(void)
{
    int i;
    for (i = 0; i < 1024; i++) sintab[i] = (float)sin(i * 6.2831853 / 1024);
    paletten_grund();
    rausch_init();
    drei_d_vorbereiten();
    sterne_init();
    laden();
    beste_laden();
    menue_wahl = 0;
    vorspann_start();                   /* erst der kleine Film, dann das Titelbild */
}

static void titel_tick(const Eingabe *e)
{
    int ok = gedrueckt(e->ok, alt.ok), i;
    if (gedrueckt(e->hoch, alt.hoch)) { do menue_wahl = (menue_wahl + MENUE_N - 1) % MENUE_N; while (!menue_da(menue_wahl)); ton(T_KLICK); }
    if (gedrueckt(e->runter, alt.runter)) { do menue_wahl = (menue_wahl + 1) % MENUE_N; while (!menue_da(menue_wahl)); ton(T_KLICK); }
    if (menue_wahl == 2 && (gedrueckt(e->links, alt.links) || gedrueckt(e->rechts, alt.rechts))) {
        stufe = (stufe + (e->rechts ? 1 : 2)) % 3; ton(T_KLICK); speichern();
    }
    if (maus_sicht)
        for (i = 0; i < MENUE_N; i++)
            if (menue_da(i) && maus_in(100, menue_y(i) - 2, 120, 16)) {
                if (menue_wahl != i && !maus_unten) { menue_wahl = i; }
                if (klick) { menue_wahl = i; ok = 1; }
            }
    if (!ok || ztimer < 20) return;
    ton(T_OK);
    switch (menue_wahl) {
    case 0: spiel_neu(); break;
    case 1: sterne = 0; nur_malen = 0; teilchen_weg(); etappe = erreicht; ablauf_setzen(A_KARTE); break;
    case 2: stufe = (stufe + 1) % 3; speichern(); break;
    case 3: nur_malen = 1; ablauf = A_ENDE; station_start(R_MALEN); break;
    case 4: wechsel(Z_BESTE); break;
    default: wechsel(-1); break;
    }
}

static void titel_zeichnen(void)
{
    static const char *const stufen[3] = {"Stufe: Leicht", "Stufe: Mittel", "Stufe: Schwer"};
    int i;
    float t = (float)tick_nr;
    weltraum_hg(t * 0.3f);
    sterne3d(160, 90, 0.003f, 0);                          /* Sterne kommen langsam aus der Tiefe */
    {   /* rechts unten: Saturn ohne Ringe, die Rakete kreist suchend um ihn */
        float w = t * 0.02f;
        int rx = 272 + (int)(cosf(w) * 40), ry = 140 + (int)(sinf(w) * 14), hinten = sinf(w) < 0;
        if (hinten) rakete_zeichnen(rx, ry, cosf(w + 1.57f) > 0 ? 1 : -1, 1, 0);
        saturn_zeichnen(272, 140, 22, 0.0f, 0, 1);
        if (!hinten) rakete_zeichnen(rx, ry, cosf(w + 1.57f) > 0 ? 1 : -1, 1, 0);
    }
    globus(30, 210, 56, t / 1500.0f, 0);                   /* die Erde dreht sich */
    {   /* Mond mit Luno-Ohren */
        fkreis(44, 120, 16, P_MOND + 11);
        fkreis(38, 116, 3, P_MOND + 8); fkreis(50, 126, 4, P_MOND + 8); fkreis(48, 111, 2, P_MOND + 8);
        if ((tick_nr / 120) % 3 == 1) { fellipse(54, 100, 2, 6, F_WEISS); fellipse(59, 101, 2, 6, F_WEISS); px(54, 100, F_ROSA); px(59, 101, F_ROSA); }
    }
    text_mitte(8, "Merles", F_PINK, 2);
    text_mitte(36, "Weltraumreise", F_GELB, 3);
    text_mitte(80, "Wer hat die Saturnringe geklaut?", F_HELM, 1);
    for (i = 0; i < MENUE_N; i++) {
        const char *s = i == 2 ? stufen[stufe] : MENUE[i];
        int y = menue_y(i), an = i == menue_wahl;
        if (!menue_da(i)) continue;
        if (an) { rechteck(100, y - 2, 120, 16, F_LINIE); rahmen(100, y - 2, 120, 16, F_GELB); }
        text_bei(160, y, s, an ? F_GELB : F_WEISS, 1);
        if (an && i == 2) { text(104, y, "\x1b", F_GELB, 1); text(208, y, "\x1a", F_GELB, 1); }
    }
    teilchen_zeichnen();
}

/* ================= Ende ================= */
static void ende_zeichnen(void)
{
    char s[48];
    weltraum_hg((float)tick_nr * 0.2f);
    saturn_zeichnen(250, 70, 26, 1.0f, 0, 2);
    {   /* Mond mit kleinem Ring und Luno */
        fkreis(80, 130, 34, P_MOND + 11);
        fkreis(70, 120, 6, P_MOND + 8); fkreis(96, 140, 8, P_MOND + 8);
        luno_zeichnen(80, 100, 1, 0, 0, 1);
    }
    /* Merle und Kosmo schweben jubelnd im All */
    merle_astronaut(196, 160 - ((tick_nr / 12) & 1) * 3, (tick_nr / 12) & 1 ? 2 : 4, 0);
    kosmo_zeichnen(250, 160 - ((tick_nr / 12 + 1) & 1) * 3, 1, 2, 0, 1);
    teilchen_zeichnen();
    text_mitte(8, "Geschafft!", F_GELB, 3);
    sprintf(s, "Du hast %d Sterne gesammelt!", sterne);
    text_mitte(170, s, F_WEISS, 1);
    if (ztimer > 120) text_mitte(186, "Enter = weiter", F_SCHNEE2, 1);
}

/* ================= Pause / Schade / Geschafft ================= */
static void kasten(int x, int y, int w, int h)
{
    rechteck(x + 3, y + 3, w, h, F_LINIE);
    rechteck(x, y, w, h, F_DUNKEL);
    rahmen(x, y, w, h, F_HELM);
    rahmen(x + 1, y + 1, w - 2, h - 2, F_HELM2);
}

static void mauszeiger(void)
{
    static const char *const pfeil[12] = {
        "k.........", "kk........", "kWk.......", "kWWk......", "kWWWk.....", "kWWWWk....",
        "kWWWWWk...", "kWWWWWWk..", "kWWWWkkkk.", "kWkkWk....", "kk..kWk...", "k...kk....",
    };
    int i, j;
    if (!maus_sicht) return;
    for (j = 0; j < 12; j++)
        for (i = 0; pfeil[j][i]; i++)
            if (pfeil[j][i] != '.') px(maus_x + i, maus_y + j, pfeil[j][i] == 'k' ? F_LINIE : F_WEISS);
}

/* ================= Schatzsuche auf dem Mond: drei Truhen ================= */
/* Inhalte: 0 Stueck vom Saturnring (Hauptgewinn), 1 Sternenberg, 2 Kuschel-Luno, 3 Kosmos Lieblingsmoehre */
static int truhe_wahl, truhe_offen, truhe_inhalt[3];
static const int TRUHE_BONUS[4] = {100, 50, 30, 20};
#define TRUHE_X(i) (84 + (i) * 86)
#define TRUHE_Y 118
static void schatz_start(void)
{
    int i, haupt = zuf(3), j = 1 + zuf(3);
    teilchen_weg();
    wechsel(Z_SCHATZ); truhe_wahl = 1; truhe_offen = -1;
    for (i = 0; i < 3; i++) if (i == haupt) truhe_inhalt[i] = 0; else { truhe_inhalt[i] = j; j = j % 3 + 1; }
}
static void schatz_oeffnen(void)
{
    truhe_offen = truhe_wahl; ztimer = 0; ton(T_TRUHE);
    glitzer(TRUHE_X(truhe_wahl), TRUHE_Y + 10, 30);
}
/* 1 = fertig */
static int schatz_tick(const Eingabe *e)
{
    int i;
    if (truhe_offen < 0) {
        if (gedrueckt(e->links, alt.links) && truhe_wahl > 0) { truhe_wahl--; ton(T_KLICK); }
        if (gedrueckt(e->rechts, alt.rechts) && truhe_wahl < 2) { truhe_wahl++; ton(T_KLICK); }
        for (i = 0; i < 3; i++)
            if (maus_sicht && maus_in(TRUHE_X(i) - 36, TRUHE_Y - 10, 72, 56)) { if (truhe_wahl != i) truhe_wahl = i; if (klick && ztimer > 20) schatz_oeffnen(); }
        if ((gedrueckt(e->ok, alt.ok) || gedrueckt(e->hoch, alt.hoch)) && ztimer > 20 && truhe_offen < 0) schatz_oeffnen();
    } else {
        if (ztimer < 60 && ztimer % 6 == 0) glitzer(TRUHE_X(truhe_offen), TRUHE_Y + 4, 4);
        if (ztimer == 90) { sterne += TRUHE_BONUS[truhe_inhalt[truhe_offen]]; konfetti(60); ton(T_STERN); }
        if (ztimer > 150 && (gedrueckt(e->ok, alt.ok) || klick)) { ton(T_OK); return 1; }
    }
    return 0;
}
/* was in der Truhe liegt; hub = wie weit es herausschwebt */
static void schatz_inhalt(int art, int cx, int cy)
{
    int i;
    switch (art) {
    case 0: {   /* ein Stueck vom Saturnring: goldener Bogen, funkelt */
        for (i = -22; i <= 22; i++) {
            int y = cy - (int)(sqrtf((float)(26 * 26 - i * i)) * 0.45f);
            fkreis(cx + i, y, 4, F_LINIE);
        }
        for (i = -21; i <= 21; i++) {
            int y = cy - (int)(sqrtf((float)(26 * 26 - i * i)) * 0.45f);
            fkreis(cx + i, y, 3, (i + 40) % 10 < 5 ? F_GOLD : F_GELB);
            px(cx + i, y - 2, F_WEISS);
        }
        if ((tick_nr / 6) % 4 == 0) glitzer(cx - 10 + zuf(20), cy - 12, 1);
        break;
    }
    case 1:     /* Sternenberg */
        bild_gross(&D_STERN, cx - 22, cy - 12, 2); bild_gross(&D_STERN, cx + 4, cy - 14, 2); bild_gross(&D_STERN, cx - 9, cy - 30, 2);
        break;
    case 2:     /* Kuschel-Luno */
        luno_zeichnen(cx, cy + 8, 1, 0, 0, 1);
        break;
    default:    /* Kosmos Lieblingsmoehre */
        moehre_zeichnen(cx, cy - 4);
        break;
    }
}
static void schatz_zeichnen(void)
{
    static const char *const NAMEN[4] = {"Ein Stück vom Saturnring!", "Ein Sternenberg!", "Ein Kuschel-Luno!", "Kosmos Lieblingsmöhre!"};
    char s[48];
    int i;
    weltraum_hg(tick_nr * 0.05f);
    globus(272, 40, 18, tick_nr / 3000.0f, 0);
    boden3d(0, 100, H, 128.0f, 0.0f);
    text_mitte(8, "Mond-Schatz!", F_GELB, 2);
    if (truhe_offen < 0) text_mitte(36, "Welche Truhe nimmst du?", F_WEISS, 1);
    for (i = 0; i < 3; i++) {
        int x = TRUHE_X(i), auf = truhe_offen >= 0 && (i == truhe_offen || ztimer > 200);
        schatten_weich(x, TRUHE_Y + 46, 34, 4);
        if (auf) {
            int hub = i == truhe_offen ? (ztimer < 40 ? ztimer / 2 : 20) : 10;
            bild_gross(&D_TRUHE_AUF, x - 36, TRUHE_Y, 3);
            schatz_inhalt(truhe_inhalt[i], x, TRUHE_Y - hub + 4);
            if (i == truhe_offen) leuchten(x, TRUHE_Y + 4, 40, L_WARM, 1);
        } else {
            int wack = truhe_offen < 0 && i == truhe_wahl ? (int)(sinf(tick_nr * 0.3f) * 1.5f) : 0;
            bild_gross(&D_TRUHE, x - 36 + wack, TRUHE_Y, 3);
        }
        if (truhe_offen < 0 && i == truhe_wahl) {
            int hy = TRUHE_Y - 26 + (int)(3 * sinf(tick_nr * 0.2f));
            text(x - 6, hy, "\x19", F_GELB, 2);
        }
    }
    merle_astronaut(10, 186, truhe_offen >= 0 && ztimer > 90 ? ((tick_nr / 12) & 1 ? 2 : 4) : 4, 0);
    if (truhe_offen >= 0 && ztimer > 50) {
        text_mitte(36, NAMEN[truhe_inhalt[truhe_offen]], F_WEISS, 1);
        sprintf(s, "+%d Sterne", TRUHE_BONUS[truhe_inhalt[truhe_offen]]);
        text_mitte(52, s, F_GELB, 1);
    }
    if (truhe_offen < 0) text_mitte(186, "\x1b \x1a aussuchen   Enter = öffnen", F_WEISS, 1);
    else if (ztimer > 150) text_mitte(186, "Enter = weiter", F_WEISS, 1);
    teilchen_zeichnen();
}

/* ================= Haupttakt ================= */
static void autopilot_titel(Eingabe *e)
{
    if (ztimer > 40 && ztimer % 20 == 0) e->ok = 1;
}

int spiel_tick(const Eingabe *ein)
{
    Eingabe e = *ein;
    tick_nr++;
    ztimer++;
    if (spiel_auto) {
        e.maus = 0;
        switch (zustand) {
        case Z_TITEL: autopilot_titel(&e); break;
        case Z_GESCHICHTE: geschichte_auto(&e); break;
        case Z_KARTE: if (ztimer > 150) e.ok = (ztimer / 10) & 1; break;
        case Z_ETAPPE: etappe_auto(&e); break;
        case Z_STATION: case Z_MALEN: station_auto(&e); break;
        case Z_OUTRO: case Z_VORSPANN: break;                                  /* Autopilot schaut das Video ganz */
        default: if (ztimer > 150) e.ok = (ztimer / 10) & 1; break;
        }
    }
    /* Maus */
    klick = 0;
    if (e.maus) {
        if (e.mx != jetzt.mx || e.my != jetzt.my) { maus_sicht = 1; maus_ruhe = 0; }
        else if (++maus_ruhe > 60 * 20 && zustand == Z_ETAPPE) maus_sicht = 0;
        maus_x = e.mx; maus_y = e.my;
        if (e.mknopf && !maus_unten) { klick = 1; maus_sicht = 1; }
        maus_unten = e.mknopf;
    } else maus_unten = 0;
    jetzt = e;
    teilchen_tick();
    switch (zustand) {
    case Z_TITEL: titel_tick(&e); break;
    case Z_GESCHICHTE:
        if (geschichte_tick(&e)) ablauf_weiter();
        break;
    case Z_KARTE: if (karte_tick(&e)) ablauf_weiter(); break;
    case Z_ETAPPE:
        if (gedrueckt(e.zurueck, alt.zurueck)) { pausiert_von = Z_ETAPPE; wechsel(Z_PAUSE); menue_wahl = 0; break; }
        etappe_tick(&e);
        break;
    case Z_PAUSE: {
        int ok = gedrueckt(e.ok, alt.ok);
        if (gedrueckt(e.hoch, alt.hoch) || gedrueckt(e.runter, alt.runter)) { menue_wahl ^= 1; ton(T_KLICK); }
        if (maus_sicht && maus_in(100, 96, 120, 16)) { menue_wahl = 0; if (klick) ok = 1; }
        if (maus_sicht && maus_in(100, 116, 120, 16)) { menue_wahl = 1; if (klick) ok = 1; }
        if (gedrueckt(e.zurueck, alt.zurueck)) { ok = 1; menue_wahl = 0; }
        if (ok) {
            if (menue_wahl == 0) { zustand = pausiert_von; spiel_zustand_nr = zustand; }
            else { wechsel(Z_TITEL); menue_wahl = 0; musik_wahl(0); stimme_stop(); }
        }
        break;
    }
    case Z_GESCHAFFT:
        if (ztimer > 150 && (gedrueckt(e.ok, alt.ok) || klick || ztimer > 400)) ablauf_weiter();
        break;
    case Z_SCHADE:
        if (ztimer > 90 && (gedrueckt(e.ok, alt.ok) || klick)) { sterne = sterne_start; etappe_start(etappe); }
        break;
    case Z_STATION: case Z_MALEN:
        if (gedrueckt(e.zurueck, alt.zurueck) && !nur_malen) { pausiert_von = zustand; wechsel(Z_PAUSE); menue_wahl = 0; break; }
        if (station_tick(&e)) {
            if (nur_malen) { wechsel(Z_TITEL); menue_wahl = 0; musik_wahl(0); }
            else ablauf_weiter();
        }
        break;
    case Z_ENDE:
        if (ztimer % 40 == 0) feuerwerk_rakete(40 + zuf(240), 30 + zuf(80));
        if (ztimer > 120 && (gedrueckt(e.ok, alt.ok) || klick)) {
            if (beste_platz(sterne)) { name_start(); wechsel(Z_NAME); }
            else { wechsel(Z_BESTE); }
        }
        break;
    case Z_OUTRO:
        if (outro_tick(&e, gedrueckt(e.zurueck, alt.zurueck) || (gedrueckt(e.ok, alt.ok) && o_ms > 1500) || (klick && o_ms > 1500))) ende_zeigen();   /* Enter, Esc oder Klick: Video abbrechen */
        break;
    case Z_SCHATZ:
        if (schatz_tick(&e)) ablauf_weiter();
        break;
    case Z_VORSPANN:
        if (vorspann_tick(gedrueckt(e.ok, alt.ok) || gedrueckt(e.zurueck, alt.zurueck) || klick)) { wechsel(Z_TITEL); menue_wahl = 0; }
        break;
    case Z_NAME:
        if (name_tick(&e, gedrueckt(e.ok, alt.ok))) { beste_eintragen(name_ein, sterne, stufe); erreicht = 0; speichern(); wechsel(Z_BESTE); }
        break;
    case Z_BESTE:
        if (ztimer > 30 && (gedrueckt(e.ok, alt.ok) || klick || gedrueckt(e.zurueck, alt.zurueck))) { wechsel(Z_TITEL); menue_wahl = 0; musik_wahl(0); }
        break;
    default:
        return 0;
    }
    alt = e;
    if (zustand == Z_TITEL && ztimer == 1) musik_wahl(0);
    return zustand >= 0;
}

void spiel_zeichnen(void)
{
    rampen_standard();
    switch (zustand) {
    case Z_TITEL: titel_zeichnen(); break;
    case Z_GESCHICHTE: geschichte_zeichnen(); break;
    case Z_KARTE: karte_zeichnen(); break;
    case Z_ETAPPE: case Z_GESCHAFFT: case Z_SCHADE: etappe_zeichnen(); break;
    case Z_PAUSE:
        if (pausiert_von == Z_ETAPPE) etappe_zeichnen(); else station_zeichnen();
        kasten(80, 60, 160, 84);
        text_mitte(68, "Pause", F_GELB, 2);
        text_bei(160, 98, "Weiterspielen", menue_wahl == 0 ? F_GELB : F_WEISS, 1);
        text_bei(160, 118, "Zum Titel", menue_wahl == 1 ? F_GELB : F_WEISS, 1);
        break;
    case Z_STATION: case Z_MALEN: station_zeichnen(); break;
    case Z_ENDE: ende_zeichnen(); break;
    case Z_OUTRO: outro_zeichnen(); break;
    case Z_SCHATZ: schatz_zeichnen(); break;
    case Z_VORSPANN: vorspann_zeichnen(); break;
    case Z_NAME: name_zeichnen(); break;
    case Z_BESTE: beste_zeichnen(); break;
    default: break;
    }
    if (zustand == Z_GESCHAFFT) {
        char s[40];
        kasten(60, 54, 200, 76);
        text_mitte(62, "Geschafft!", F_GELB, 2);
        sprintf(s, "Sterne: %d", sterne);
        text_mitte(94, s, F_WEISS, 1);
        if (ztimer > 150) text_mitte(112, "Enter = weiter", F_SCHNEE2, 1);
    } else if (zustand == Z_SCHADE) {
        kasten(60, 54, 200, 76);
        text_mitte(62, "Schade!", F_ORANGE, 2);
        text_mitte(94, "Keine Herzen mehr.", F_WEISS, 1);
        if (ztimer > 90) text_mitte(112, "Enter = nochmal", F_SCHNEE2, 1);
    }
    if (zustand != Z_ETAPPE) mauszeiger();
}

/* ================= Tests ================= */
void spiel_debug_start(int n)
{
    sterne = 0;
    if (n >= 0 && n < ETAPPEN) { etappe = n; ablauf_setzen(A_KARTE); }
    else if (n >= 10 && n < 10 + R_ANZAHL) { etappe = n - 10 < 6 ? n - 10 : 6; ablauf = n - 10 == R_MALEN ? A_MALEN : A_STATION; station_start(n - 10); }
    else if (n == 20) ablauf_setzen(A_MAERCHEN);
    else if (n == 21) ablauf_setzen(A_ANFANG);
    else if (n == 22) { etappe = 6; ablauf_setzen(A_HOEHLE); }
    else if (n == 23) { etappe = 6; ablauf_setzen(A_RUECKGABE); }
    else if (n == 24) { etappe = 6; ablauf_setzen(A_PARTY); }
    else if (n == 25) { etappe = 6; ablauf_setzen(A_SCHLUSS); }
    else if (n == 30) { sterne = 123; ende_zeigen(); }
    else if (n == 31) { sterne = 123; outro_start(); }
    else if (n == 33) vorspann_start();
    else if (n == 32) { etappe = 6; sterne = 123; ablauf_setzen(A_SCHATZ); }
}

/* ================= Bilder fuer die Dave-Box-Schachtel ================= */
/* Testbild: alle grossen Kartenbilder nebeneinander (nur fuer die Pruefung am PC) */
void spiel_galerie(void)
{
    int i;
    rechteck(0, 0, W, H, F_GRAU2);
    for (i = 0; i < 15 && i + (getenv("SEITE") ? 15 : 0) < B_ANZAHL; i++) {
        int b = i + (getenv("SEITE") ? 15 : 0), x = 4 + (i % 5) * 63, y = 4 + (i / 5) * 64;
        rechteck(x, y, 60, 58, F_KARTE2);
        bildchen_gross(b, x + 30, y + 29);
    }
}
void spiel_cover(void)
{
    tick_nr = 200;
    titel_zeichnen();
}
void spiel_schachtel(void)
{
    int i;
    tick_nr = 300;
    weltraum_hg(60);
    saturn_zeichnen(232, 40, 30, 0.0f, 0, 1);
    fkreis(160, 250, 110, P_MOND + 10);
    for (i = 0; i < 6; i++) fellipse(70 + i * 37, 168 + (i & 1) * 10, 9 + i % 3 * 3, 3, P_MOND + 7);
    rakete_zeichnen(118, 70, 0, 1, 1);
    luno_zeichnen(196, 158, 1, 0, 0, 1);
    kosmo_zeichnen(150, 166, 1, 0, 0, 1);
    for (i = 0; i < 30; i++) px(zuf(W), zuf(120), F_WEISS);
}
void spiel_cover_hoch(void) { spiel_schachtel(); }
