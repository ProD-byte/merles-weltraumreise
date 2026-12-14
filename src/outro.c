/* Merles Weltraumreise – Outro wie im Kino: das Lied "Merle fliegt zu den Sternen" (MUSIK11.RAW)
   mit Bildern aus der Reise, Grossaufnahmen von Merle (sie singt mit), Kinobalken, Untertiteln
   und Abspann. Wird in spiel.c eingebunden. Alles richtet sich nach der Musik-Zeit. */

#include "gen_outro.h"

#define OUTRO_MUSIK 11
#define OUTRO_LAENGE 269500L          /* ms */
#define BALKEN 22                     /* Kinobalken oben */
#define BALKEN_U 166                  /* unterer Balken ab hier */

enum {
    T_TITEL, T_ANFLUG, T_RAMPE, T_COUNT_NAH, T_KNOPF, T_AUFSTIEG, T_HIMMEL_STILL, T_WOLKEN, T_WOLKENMEER,
    T_FENSTER, T_BLAU, T_ERDE_POV, T_FERNGLAS, T_KOSMO_NAH, T_FUNKELN, T_TUNNEL, T_TACHO,
    T_KO1_FLUG, T_PSST, T_MURMEL, T_ERDE_LACHT, T_SATURN_TRAURIG, T_ROUTE, T_PLANETEN, T_FREUNDE,
    T_LOOPING, T_KOMET_KOMMT, T_SCHWEIF, T_STEUER, T_STEIF, T_KRUEMEL, T_STRAHLEN, T_RAETSELN, T_ACHSEL,
    T_KOSMO_LACHT, T_BALD_DA, T_MOND_WARTET, T_ANFLUG3D, T_LANDUNG, T_HUEPFEN, T_SCHLEICHEN,
    T_MURMEL_HAND, T_ERDAUFGANG, T_HOEHLE_RINGE, T_RINGE_TRAGEN, T_RINGE, T_HOEHLE, T_GAEHNEN, T_MOND_SITZ,
    T_PROFIL, T_ERDE_ZOOM, T_BETT, T_MOND_NETT, T_PICKNICK, T_NAH_JUBEL, T_FEUERWERK_RUECKEN, T_PARTY, T_ERDE_HUT,
    T_SATURN_TANZ, T_POLONAISE, T_GRUPPE, T_FOTO_WAND, T_GUTE_NACHT, T_WEGFLUG, T_HERZ_STERNE, T_ABSPANN, T_ENDE
};
static const long O_SZ[][2] = {
    {0, T_TITEL}, {7000, T_ANFLUG}, {12000, T_RAMPE}, {16800, T_COUNT_NAH}, {19500, T_KNOPF},
    {21900, T_AUFSTIEG}, {27400, T_WOLKENMEER},
    {32780, T_FENSTER}, {38840, T_ERDE_POV}, {45080, T_KOSMO_NAH}, {50000, T_TUNNEL},
    {57060, T_PROFIL}, {66900, T_MURMEL}, {73360, T_ERDE_LACHT},
    {78180, T_SATURN_TRAURIG}, {89500, T_PLANETEN}, {93980, T_FREUNDE},
    {99620, T_LOOPING}, {102980, T_SCHWEIF}, {109340, T_STEUER}, {112500, T_STEIF},
    {114920, T_KRUEMEL}, {120400, T_RAETSELN}, {123620, T_ACHSEL},
    {126720, T_KOSMO_LACHT}, {131660, T_MOND_WARTET}, {134660, T_ANFLUG3D}, {137160, T_LANDUNG},
    {138579, T_PROFIL}, {148420, T_ERDAUFGANG}, {159600, T_HOEHLE_RINGE}, {170820, T_HOEHLE},
    {182200, T_GAEHNEN}, {188160, T_ERDE_ZOOM}, {189720, T_BETT}, {191180, T_PICKNICK},
    {197600, T_PROFIL}, {207120, T_ERDE_HUT}, {218220, T_SATURN_TANZ}, {223320, T_POLONAISE},
    {229460, T_GRUPPE}, {239640, T_FOTO_WAND},
    {241380, T_GUTE_NACHT}, {244820, T_WEGFLUG}, {249740, T_HERZ_STERNE}, {253000, T_ABSPANN}, {OUTRO_LAENGE, T_ENDE}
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
    if ((typ == T_PARTY || typ == T_POLONAISE) && ztimer % 35 == 0) feuerwerk_rakete(40 + zuf(240), 30 + zuf(60));
    if ((typ == T_GRUPPE || (typ == T_PROFIL && o_ms > 197000) || typ == T_NAH_JUBEL || typ == T_FEUERWERK_RUECKEN) && ztimer % (typ == T_PROFIL ? 22 : 40) == 0) { if (typ == T_PROFIL) feuerwerk_rakete(190 + zuf(90), 50 + zuf(40)); else feuerwerk_rakete(40 + zuf(240), 30 + zuf(50)); }
    if ((typ == T_RINGE || typ == T_SATURN_TANZ) && ztimer % 20 == 0) glitzer(80 + zuf(160), 50 + zuf(100), 3);
    if (typ == T_ERDE_LACHT && ztimer % 15 == 0) glitzer(160 + zuf(80) - 40, 94 + zuf(80) - 40, 2);
    if (typ == T_ERDE_HUT && ztimer % 30 == 0) konfetti(8);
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
static int merle_haende;            /* 0 keine, 2 Schulterzucken, 3 Fernglas, 4 Wangen */
/* Sternschnuppe, alle paar Sekunden an anderer Stelle */
/* grosser Komet: heller Kopf, langer Schweif nach rechts oben, ohne Punktraster */
static void o_komet_gross(int x, int y)
{
    int k, j;
    static const unsigned char SCHWEIF[5] = {F_WEISS, F_SCHNEE2, F_SCHNEE3, F_HELM2, F_BLAU};
    for (k = 70; k >= 0; k--) {             /* Schweif: von hinten nach vorn, nach hinten duenner und dunkler */
        int bx = x + k * 2, by = y - k, b = 6 - k / 14, c = SCHWEIF[k / 15 > 4 ? 4 : k / 15];
        for (j = -b; j <= b; j++) px(bx + j / 2, by + j, abs(j) == b ? SCHWEIF[(k / 15 + 1) > 4 ? 4 : k / 15 + 1] : c);
    }
    fkreis(x, y, 8, F_SCHNEE3); fkreis(x, y, 7, F_SCHNEE2); fkreis(x, y, 5, F_WEISS);
    px(x - 2, y - 2, F_GELB); px(x - 1, y - 3, F_GELB);
    for (k = 0; k < 4; k++) { int sx = x - 12 + ((o_ms / 90 + k * 7) % 24), sy = y + 10 - ((o_ms / 70 + k * 5) % 20); px(sx, sy, F_WEISS); }
}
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
}
/* ein Moehrenkruemel, gross und sauber gezeichnet (kein vergroessertes Pixelbild) */
static void o_kruemel(int cx, int cy, int r, float rot)
{
    int x, y;
    float cr = cosf(rot), sr = sinf(rot);
    for (y = -r - 2; y <= r + 2; y++)
        for (x = -r - 2; x <= r + 2; x++) {
            float u = x * cr + y * sr, v = -x * sr + y * cr;           /* gedrehte Koordinaten */
            float ang = atan2f(v, u), rr = r * (0.82f + 0.12f * sinf(ang * 3.0f + 1.0f) + 0.06f * sinf(ang * 7.0f));
            float d = sqrtf(u * u + v * v * 1.6f);
            int c;
            if (d > rr + 1.5f) continue;
            if (d > rr) c = F_LINIE;
            else {
                c = (u + v) < -r * 0.5f ? F_ORANGE : F_KAROTTE;
                if (((int)(v + 100) % 7) == 0 && fabsf(u) < rr * 0.8f) c = F_HOLZ;           /* Rillen der Moehre */
                if (d < rr * 0.35f && (u + v) < 0) c = F_GELB;                                /* heller Kern */
            }
            px(cx + x, cy + y, c);
        }
    for (x = 0; x < 3; x++) {               /* ein Stueckchen Gruen dran */
        float a = rot + 3.6f + x * 0.35f;
        int x1 = cx + (int)(cosf(a) * (r + 10)), y1 = cy + (int)(sinf(a) * (r + 10));
        dlinie(cx + (int)(cosf(rot + 3.9f) * r * 0.8f), cy + (int)(sinf(rot + 3.9f) * r * 0.8f), x1, y1, x == 1 ? F_GRUEN2 : F_GRUEN);
    }
    tab_ellipse(cx - r / 3, cy - r / 3, r / 3, r / 5, L_HELL2, 1);
}
/* Innenraum hinter Merle */
static void o_innen(void)
{
    int x;
    rechteck(0, 0, W, H, F_DUNKEL);
    for (x = 0; x < W; x += 40) vlinie(x, 0, H - 1, F_LINIE);
    linie(0, 52, W - 1, 52, F_LINIE);                                  /* Wandplatten */
}

/* ---------- Arme und Handschuhe mit Volumen (keine Striche) ---------- */
/* Teile werden in zwei Durchgaengen gemalt: erst alle Umrisse, dann alle Fuellungen -> saubere, runde Formen */
typedef struct { short x0, y0, x1, y1, r, c; } Kapsel;
static Kapsel kp[24];
static int kpn;
static void kp_neu(int x0, int y0, int x1, int y1, int r, int c)
{
    if (kpn < 24) { Kapsel k; k.x0 = (short)x0; k.y0 = (short)y0; k.x1 = (short)x1; k.y1 = (short)y1; k.r = (short)r; k.c = (short)c; kp[kpn++] = k; }
}
static void kp_strich(const Kapsel *k, int r, int c)
{
    int dx = k->x1 - k->x0, dy = k->y1 - k->y0, n = (abs(dx) > abs(dy) ? abs(dx) : abs(dy)) + 1, i;
    for (i = 0; i <= n; i++) fkreis(k->x0 + dx * i / n, k->y0 + dy * i / n, r, c);
}
static void kp_malen(void)
{
    int i;
    for (i = 0; i < kpn; i++) kp_strich(&kp[i], kp[i].r + 1, F_LINIE);
    for (i = 0; i < kpn; i++) {
        kp_strich(&kp[i], kp[i].r, kp[i].c);
        if (kp[i].r >= 4 && (kp[i].c == F_ANZUG || kp[i].c == F_WEISS)) {     /* Schattenseite rechts unten, Glanz links oben */
            Kapsel k = kp[i];
            int o = k.r / 2;
            k.x0 += o; k.x1 += o; k.y0 += o; k.y1 += o;
            kp_strich(&k, k.r / 2, F_SCHNEE3);
            k = kp[i]; k.x0 -= 1; k.x1 -= 1; k.y0 -= 1; k.y1 -= 1;
            kp_strich(&k, k.r / 2, kp[i].c);
        }
    }
    kpn = 0;
}
/* Arm: Schulter -> Ellbogen -> Handgelenk (Anzugaermel) */
static void kp_arm(int sx, int sy, int ex, int ey, int hx, int hy)
{
    kp_neu(sx, sy, ex, ey, 8, F_ANZUG);
    kp_neu(ex, ey, hx, hy, 7, F_ANZUG);
}
/* blaues Buendchen am Handgelenk */
static void kp_buendchen(int ex, int ey, int hx, int hy)
{
    int dx = hx - ex, dy = hy - ey, l = (int)sqrtf((float)(dx * dx + dy * dy)) + 1;
    kp_neu(hx - dx * 4 / l, hy - dy * 4 / l, hx, hy, 7, F_BLAU);
}
/* offene Hand, Finger zeigen in Richtung w (Bogenmass, 0 = nach oben), daumen = -1 links / +1 rechts */
static void kp_hand_offen(int hx, int hy, float w, int daumen)
{
    float ux = sinf(w), uy = -cosf(w), vx = -uy, vy = ux;   /* u = Fingerrichtung, v = quer */
    static const signed char LANG[4] = {6, 8, 8, 6};
    int i;
    kp_neu(hx, hy, hx + (int)(ux * 3), hy + (int)(uy * 3), 7, F_WEISS);           /* Handteller */
    for (i = 0; i < 4; i++) {
        float q = (i - 1.5f) * 3.6f;
        int bx = hx + (int)(ux * 7 + vx * q), by = hy + (int)(uy * 7 + vy * q);
        kp_neu(bx, by, bx + (int)(ux * LANG[i] + vx * (i - 1.5f) * 1.2f), by + (int)(uy * LANG[i] + vy * (i - 1.5f) * 1.2f), 2, F_WEISS);
    }
    {   int tx = hx + (int)(vx * 6 * daumen + ux * 1), ty = hy + (int)(vy * 6 * daumen + uy * 1);
        kp_neu(tx, ty, tx + (int)(vx * 5 * daumen + ux * 4), ty + (int)(vy * 5 * daumen + uy * 4), 2, F_WEISS); }
}
/* Faust (greift), optional mit ausgestrecktem Zeigefinger in Richtung w */
static void kp_faust(int hx, int hy, float w, int zeigefinger)
{
    float ux = sinf(w), uy = -cosf(w), vx = -uy, vy = ux;
    int i;
    kp_neu(hx - (int)(vx * 3), hy - (int)(vy * 3), hx + (int)(vx * 3), hy + (int)(vy * 3), 7, F_WEISS);
    for (i = 0; i < 4; i++) {                               /* Knoechel */
        float q = (i - 1.5f) * 3.5f;
        int bx = hx + (int)(ux * 6 + vx * q), by = hy + (int)(uy * 6 + vy * q);
        if (zeigefinger && i == 0) kp_neu(bx, by, bx + (int)(ux * 12), by + (int)(uy * 12), 2, F_WEISS);
        else kp_neu(bx, by, bx, by, 3, F_WEISS);
    }
}
static int merle_jacke = 0;         /* Merle traegt auf der ganzen Reise den Raumanzug (die Leo-Jacke bleibt zu Hause) */
/* Mit Helm muessen die Haare im Helm bleiben: alles ausserhalb der Glaskugel wird zurueckgesetzt */
static unsigned char mn_rette[W * H];
static void mn_helm_schnitt(int cx, int cy, int r)
{
    int x, y;
    for (y = cy - r - 20; y <= cy + r + 20; y++)
        for (x = cx - r - 30; x <= cx + r + 30; x++) {
            int dx = x - cx, dy = y - cy;
            if ((unsigned)x < W && (unsigned)y < H && dx * dx + dy * dy >= r * r) fb[y * W + x] = mn_rette[y * W + x];
        }
}
/* Leo-Jacke: weinrot, gesteppt, pinke Leo-Flecken */
static void o_jacke(int cx, int y0, int w, int h)
{
    int x, y;
    for (y = 0; y < h; y++) {
        int b = w - (y < 12 ? (12 - y) * (12 - y) / 6 : 0);
        for (x = -b; x <= b; x++) {
            int c = F_JACKE, xx = cx + x, yy = y0 + y;
            int u = (x + 400) % 22, v = (y + (x + 400) / 22 * 9) % 20;
            if (abs(x) == b || y == 0) c = F_LINIE;
            else if (y % 13 == 0) c = F_LINIE;                                   /* Steppnaehte */
            else if ((u - 10) * (u - 10) + (v - 9) * (v - 9) * 2 < 30 && (u - 10) * (u - 10) + (v - 9) * (v - 9) * 2 > 10 && (u + v) % 7 != 0) c = F_JACKEP;   /* Leo-Ringe */
            else if ((u - 10) * (u - 10) + (v - 9) * (v - 9) * 2 <= 10 && (x + y) % 9 == 0) c = F_JACKEP;
            if (abs(x) <= 1 && y > 2) c = x == 0 ? F_ROSA : F_LINIE;              /* Reissverschluss */
            px(xx, yy, c);
        }
    }
    ellipse_licht(cx, y0 + h / 2, w, h / 2 + 4);
}
/* Merle in Grossaufnahme von vorn (nach Foto: lange glatte hellbraune Haare, Pony schraeg, braune Augen).
   bx/by Blick -3..3, mund 0..5 (5 gaehnen), lid 0 offen / 1 halb / 2 zu (laechelnd), frage = Braue hoch, helm = Glashelm */
static void merle_nah(int cx, int cy, int bx, int by, int mund, int lid, int frage, int helm)
{
    int x, y, i, alt = merle_jacke;
    licht_pruefen();
    if (helm) { merle_jacke = 0; memcpy(mn_rette, fb, sizeof mn_rette); }
    /* Haare hinten: oben rund, glatt bis auf die Schultern; Straehnen folgen der Kopfform, Spitzen heller */
    for (y = -46; y <= 62; y++) {
        int b = y < -6 ? (int)sqrtf((float)(42 * 42 - (y + 6) * (y + 6) * 42 * 42 / (40 * 40))) : 42 + (y > 26 ? (y - 26) / 4 : 0);
        for (x = -b; x <= b; x++) {
            int c = F_HAAR, unten = 54 + abs(((x + 64) % 10) - 5);           /* spitz zulaufende Straehnen */
            int st = (x * 44 / (b + 2) + 64) % 8;                           /* Straehne, laeuft oben zusammen */
            int d = x * x + (y + 6) * (y + 6);
            if (y > unten) continue;
            if (abs(x) >= b - 1 || y == unten) c = F_LINIE;
            else if (y > 24 + ((x * 7 + 64 * 7) % 13)) c = st == 0 ? F_HAAR : F_SATURN1;   /* helle Spitzen, jede Straehne anders */
            else if (st == 0 && y > -38) c = F_HAAR2;
            else if (y < -10 && d > 30 * 30 && d < 35 * 35 && x < 6 && x > -34) c = F_SATURN1;   /* Glanzbogen */
            px(cx + x, cy + y, c);
        }
    }
    if (helm) mn_helm_schnitt(cx, cy + 10, 63);
    /* Kleidung */
    if (merle_jacke) o_jacke(cx, cy + 48, 58, 50);
    else { oval(cx, cy + 82, 60, 30, F_LINIE, F_ANZUG); ellipse_licht(cx, cy + 82, 60, 30); rechteck(cx - 18, cy + 50, 36, 6, F_GRAU); rahmen(cx - 18, cy + 50, 36, 6, F_LINIE); fkreis(cx - 30, cy + 66, 5, F_BLAU); }
    rechteck(cx - 8, cy + 32, 16, 18, F_HAUT2); vlinie(cx - 9, cy + 32, cy + 49, F_LINIE); vlinie(cx + 8, cy + 32, cy + 49, F_LINIE);
    /* Gesicht nach Foto: oval, volle Wangen, rundes Kinn */
    {
        int bb[80];
        for (y = -32; y <= 40; y++) {
            float q = y < 8 ? (float)(y - 8) / 40.0f : (float)(y - 8) / 33.0f, w = 1.0f - q * q;
            bb[y + 32] = w > 0 ? (int)(30.0f * sqrtf(w) * (y > 8 ? 1.0f - 0.18f * q : 1.0f) + 0.5f) : 0;
        }
        for (y = -32; y <= 40; y++) {
            int b = bb[y + 32], bn = y < 40 ? bb[y + 33] : 0;
            for (x = -b; x <= b; x++) {
                int c = (abs(x) >= b - 1 || abs(x) > bn - 1) ? F_LINIE : F_HAUT;
                if (c == F_HAUT && x > b - 5 && y > -18 && y < 26) c = F_HAUT2;          /* Schatten rechte Seite */
                px(cx + x, cy + y, c);
            }
        }
    }
    /* Haare vorn ueber den Schultern */
    if (helm) memcpy(mn_rette, fb, sizeof mn_rette);
    for (i = 0; i < 2; i++) {
        int s = i ? 1 : -1;
        for (y = 0; y < 54; y++) {
            int x0 = 27 + y / 7, x1 = 40 + y / 4;
            for (x = x0; x <= x1; x++) {
                /* gleiche Straehnen und Farben wie das Haar dahinter -> keine Naht */
                int X = s * x, Y = y + 8, b = 42 + (Y > 26 ? (Y - 26) / 4 : 0);
                int unten = 54 + abs(((X + 64) % 10) - 5), st = (X * 44 / (b + 2) + 64) % 8, c;
                if (Y > unten) continue;
                if (Y == unten || abs(X) >= b - 1) c = F_LINIE;
                else if (x == x0) {
                    int n = fb[(cy + Y) * W + cx + s * (x0 - 1)];
                    c = (n == F_HAUT || n == F_HAUT2) ? F_LINIE : F_HAAR;          /* Linie nur zur Haut hin */
                }
                else if (Y > 24 + ((X * 7 + 64 * 7) % 13)) c = st == 0 ? F_HAAR : F_SATURN1;
                else c = st == 0 ? F_HAAR2 : F_HAAR;
                px(cx + X, cy + Y, c);
            }
        }
    }
    if (helm) mn_helm_schnitt(cx, cy + 10, 63);
    /* Pony: Scheitel links im Bild, faellt schraeg nach rechts bis zur Braue; schraege Straehnen, spitze Enden */
    for (x = -31; x <= 31; x++) {
        int unten = cy - 30 + (x + 31) * (x + 31) * 26 / (62 * 62) + (x + 31) * 4 / 62 + abs(((x + 40) % 7) - 3) * (x + 31) / 40;
        for (y = cy - 44; y < unten; y++) {
            int c = fb[y * W + cx + x];
            if (c == F_HAUT || c == F_HAUT2 || c == F_LINIE) {
                int st = (x - (y - cy) * 2 + 300) % 10;
                px(cx + x, y, st == 0 ? F_HAAR2 : F_HAAR);
            }
        }
        {   int c = fb[unten * W + cx + x];
            if (c == F_HAUT || c == F_HAUT2) px(cx + x, unten, F_HAAR2); }       /* Kante nur auf der Stirn */
    }
    px(cx - 17, cy - 17, F_HAAR2);                         /* kleines Muttermal auf der Stirn */
    /* Augenbrauen: fein, hellbraun */
    for (i = 0; i < 2; i++) {
        int ex = cx + (i ? 13 : -13), hoch = frage && i == 0 ? 4 : 0;
        for (x = -5; x <= 5; x++) px(ex + x, cy - 8 - hoch + (x * x) / 10 + (i ? 1 : 0), F_HAAR2);
    }
    /* Augen nach Foto: mandelfoermig, beim Lachen von unten zusammengedrueckt, fast schwarzbraun */
    for (i = 0; i < 2; i++) {
        int ex = cx + (i ? 13 : -13), ey = cy + 4, au = i ? 1 : -1;
        if (lid >= 2 || (o_blinzeln() && lid == 0) || (merle_zwinkern && i == 1)) {
            for (x = -6; x <= 6; x++) px(ex + x, ey - (36 - x * x) / 14, F_LINIE);
            px(ex + 7 * au, ey + 1, F_LINIE);
            continue;
        }
        for (x = -7; x <= 7; x++) {
            int ob = ey - 4 + (x * x) / 14, un = ey + 2 - (x * x) / 18;        /* Oberlid gewoelbt, Unterlid hebt sich */
            for (y = ob; y <= un; y++) px(ex + x, y, F_WEISS);
        }
        {   int ix = ex + bx / 2, iy = ey - 1 + by / 3;
            for (y = -4; y <= 4; y++) for (x = -4; x <= 4; x++) {
                int xx = ix + x, yy = iy + y, ob = ey - 4 + ((xx - ex) * (xx - ex)) / 14, un = ey + 2 - ((xx - ex) * (xx - ex)) / 18;
                if (x * x + y * y > 17 || yy < ob || yy > un) continue;
                px(xx, yy, x * x + y * y <= 5 ? F_LINIE : F_HAAR2);
            }
            px(ix - 1, iy - 2, F_WEISS); px(ix - 2, iy - 2, F_WEISS); px(ix + 2, iy + 1, F_WEISS);
        }
        for (x = -8; x <= 8; x++) { px(ex + x, ey - 5 + (x * x) / 14, F_LINIE); if (abs(x) < 7) px(ex + x, ey - 6 + (x * x) / 14, F_LINIE); }   /* Wimpernlinie */
        for (x = -6; x <= 6; x++) px(ex + x, ey + 3 - (x * x) / 18, F_HAUT2);                           /* Unterlid */
        if (lid == 1) for (y = ey - 6; y < ey - 1; y++) for (x = -8; x <= 8; x++) px(ex + x, y, y == ey - 2 ? F_LINIE : F_HAUT);
    }
    /* Nase, Wangen */
    vlinie(cx + 3, cy + 8, cy + 14, F_HAUT2);                                            /* Nasenruecken im Schatten */
    for (x = -4; x <= 4; x++) px(cx + x, cy + 17 - (x * x > 9 ? 1 : 0), F_HAUT2);        /* Nasenspitze rund */
    px(cx - 2, cy + 16, F_HAUT2); px(cx + 2, cy + 16, F_HAUT2); px(cx - 5, cy + 15, F_HAUT2); px(cx + 5, cy + 15, F_HAUT2);
    fellipse(cx - 19, cy + 17, 5, 3, F_WANGE); fellipse(cx + 19, cy + 17, 5, 3, F_WANGE);
    /* Mund */
    {
        int my = cy + 26;
        switch (mund) {
        case 0:
            for (x = -11; x <= 11; x++) { int yy = my + (121 - x * x) / 26 - 3; px(cx + x, yy, F_LINIE); if (abs(x) < 8) px(cx + x, yy + 1, F_MUND); }
            px(cx - 12, my - 4, F_LINIE); px(cx + 12, my - 4, F_LINIE); px(cx - 13, my - 2, F_HAUT2); px(cx + 13, my - 2, F_HAUT2);
            break;
        case 4:
            oval(cx, my, 4, 5, F_LINIE, F_MUND); fellipse(cx, my + 2, 2, 2, F_ROSA);
            break;
        case 5:
            oval(cx, my + 2, 9, 11, F_LINIE, F_MUND); fellipse(cx, my + 7, 6, 4, F_ROSA);
            break;
        default: {
            int w = 6 + mund, h = 1 + mund * 2;
            for (x = -w; x <= w; x++) {
                int ob = my - 2 - (abs(x) > w - 2 ? 1 : 0);
                int un = my - 2 + (int)(h * sqrtf(1.0f - (float)(x * x) / (float)(w * w + 1)));
                for (y = ob; y <= un; y++) px(cx + x, y, y == ob || y == un || abs(x) == w ? F_LINIE : (y == ob + 1 && abs(x) < w - 2) ? F_WEISS : (y > un - 3 && abs(x) < w - 3 && mund >= 2) ? F_ROSA : F_MUND);
            }
            break;
        }
        }
    }
    switch (merle_haende) {
    case 2:     /* Schulterzucken: Ellbogen angewinkelt, offene Haende nach aussen */
        for (i = 0; i < 2; i++) {
            int sx = i ? 1 : -1, hh = o_hopp(4);
            int ax = cx + sx * 46, ay = cy + 72, ex = cx + sx * 68, ey = cy + 68 - hh / 2, hx = cx + sx * 70, hy = cy + 40 - hh;
            kp_arm(ax, ay, ex, ey, hx, hy + 9);
            kp_buendchen(ex, ey, hx, hy + 9);
            kp_hand_offen(hx, hy, sx * 0.35f, -sx);
        }
        kp_malen();
        break;
    case 3:     /* Fernglas */
        for (i = 0; i < 2; i++) {
            int ex = cx + (i ? 13 : -13);
            fkreis(ex, cy + 3, 12, F_LINIE); fkreis(ex, cy + 3, 10, F_GRAU2); fkreis(ex, cy + 3, 7, P_BLAU + 2);
            fkreis(ex - 2, cy + 1, 2, F_WEISS); kreislinie(ex, cy + 3, 8, F_GRAU);
        }
        rechteck(cx - 4, cy - 2, 8, 8, F_LINIE);
        oval(cx - 31, cy + 12, 8, 11, F_LINIE, F_HAUT); oval(cx + 31, cy + 12, 8, 11, F_LINIE, F_HAUT);
        break;
    default: break;
    }
    if (helm) {
        for (i = 64; i < 72; i++) kreislinie(cx, cy + 10, i, i == 64 || i == 71 ? F_LINIE : i < 67 ? F_ANZUG2 : F_ANZUG);
        o_glas(cx, cy + 10, 63);
    }
    merle_jacke = alt;
}

/* Merle im Profil (schaut nach rechts). Leitbild am Fenster. cy = Hoehe der Augen */
static const signed char MP_DY[] = {-36, -32, -28, -22, -16, -10, -6, -2, 2, 5, 8, 10, 12, 15, 17, 19, 21, 24, 27, 30, 33, 36};
static const signed char MP_FX[] = {  2,  10,  14,  17,  19,  20, 19, 19, 21, 24, 25, 23, 20, 21, 20, 21, 20, 18, 16, 12,  6,  0};
static int merle_profil_x(int dy)
{
    int i, n = (int)sizeof MP_DY;
    if (dy <= MP_DY[0]) return MP_FX[0];
    for (i = 1; i < n; i++)
        if (dy <= MP_DY[i]) return MP_FX[i - 1] + (MP_FX[i] - MP_FX[i - 1]) * (dy - MP_DY[i - 1]) / (MP_DY[i] - MP_DY[i - 1]);
    return MP_FX[n - 1];
}
static void merle_profil(int cx, int cy, int mund, int lid, int helm)
{
    int x, y;
    licht_pruefen();
    /* Jacke / Anzug: Schulter */
    if (merle_jacke) o_jacke(cx - 6, cy + 44, 40, 56);
    else { oval(cx - 6, cy + 74, 44, 32, F_LINIE, F_ANZUG); ellipse_licht(cx - 6, cy + 74, 44, 32); }
    /* Hals: schmal, im Schatten unter dem Kiefer */
    rechteck(cx - 18, cy + 18, 27, 30, F_HAUT2);           /* links verschwindet er unter den Haaren */
    for (y = 26; y <= 47; y++) px(cx + 9, cy + y, F_LINIE);
    /* Gesicht nach Umriss, unten begrenzt von der Kieferlinie (Kinn -> Ohr) */
    for (y = -30; y <= 32; y++) {
        int fx = merle_profil_x(y), bx = -14;
        for (x = bx; x <= fx; x++) {
            int jy = x < -8 ? 18 : 18 + (x + 8) * 13 / 22;
            if (y > jy) continue;
            px(cx + x, cy + y, x >= fx - 1 || (y == jy && x > -6) ? F_LINIE : F_HAUT);
        }
    }
    /* Haare: Kappe, Pony, langer Schopf hinten; Spitzen heller */
    if (helm) memcpy(mn_rette, fb, sizeof mn_rette);
    for (y = -35; y <= 58; y++) {
        int r2 = 32 * 32 - (y + 4) * (y + 4);
        int xb = y < -4 ? (r2 > 0 ? -(int)sqrtf((float)r2) - 3 : -4) : -35 - (y + 4) / 5 + (y > 50 ? (y - 50) * 2 : 0);
        int xe = y < -36 ? merle_profil_x(y) - 4 : y < -10 ? merle_profil_x(y) + 1 - (y > -16 ? y + 16 : 0) : y < 26 ? -10 : -10 - (y - 26) / 2;
        for (x = xb; x <= xe; x++) {
            int c = F_HAAR;
            int spitze = 52 + abs(((x + 64) % 6) - 3) * 2;              /* Spitzen unten, mit Umriss */
            if (y > spitze) continue;
            if (x == xb || (x == xe && y < -10) || y == -35 || y == spitze) c = F_LINIE;
            else if (y > 22 + ((x * 7 + 700) % 13)) c = ((x + 300) % 6 == 0) ? F_HAAR : F_SATURN1;     /* Spitzen straehnenweise heller */
            else if ((x + 300) % 6 == 0) c = F_HAAR2;
            else { int d = x * x + (y + 4) * (y + 4); if (d > 22 * 22 && d < 26 * 26 && x < -4 && y < -10) c = F_SATURN1; }   /* Glanzbogen */
            px(cx + x, cy + y, c);
        }
    }
    for (x = 6; x <= merle_profil_x(-12) + 1; x += 3) { px(cx + x, cy - 10, F_HAAR); px(cx + x + 1, cy - 10, F_HAAR2); }   /* Ponyspitzen */
    if (helm) mn_helm_schnitt(cx + 2, cy + 2, 59);
    /* Ohr guckt durch die Haare */
    oval(cx - 9, cy + 4, 4, 6, F_LINIE, F_HAUT); px(cx - 9, cy + 4, F_HAUT2); px(cx - 9, cy + 5, F_HAUT2);
    /* Wange, Nasenloch */
    fellipse(cx + 10, cy + 12, 5, 3, F_WANGE);
    px(cx + 21, cy + 10, F_HAUT2);
    /* Mund */
    {
        int mx = merle_profil_x(17);
        if (mund > 0) {
            int h = mund >= 5 ? 6 : mund >= 3 ? 4 : 2;
            for (y = 0; y < h; y++) for (x = mx - 5; x <= mx; x++) px(cx + x, cy + 16 + y, x == mx - 5 || y == h - 1 ? F_LINIE : F_MUND);
        } else { px(cx + mx - 1, cy + 17, F_LINIE); px(cx + mx - 2, cy + 17, F_LINIE); px(cx + mx - 3, cy + 16, F_LINIE); }
    }
    /* Auge: dunkle Iris, Wimpern */
    if (lid >= 2) { for (x = 9; x <= 15; x++) px(cx + x, cy + (x - 12) * (x - 12) / 6, F_LINIE); }
    else {
        fellipse(cx + 13, cy, 3, 4, F_WEISS);
        fellipse(cx + 14, cy, 2, 3, F_HAAR2); px(cx + 15, cy - 1, F_WEISS);
        for (x = 9; x <= 16; x++) px(cx + x, cy - 4 + (x - 13) * (x - 13) / 10, F_LINIE);
        px(cx + 17, cy - 5, F_LINIE); px(cx + 18, cy - 6, F_LINIE);
        if (lid == 1) rechteck(cx + 10, cy - 4, 7, 3, F_HAUT);
    }
    for (x = 9; x <= 17; x++) px(cx + x, cy - 9 + (x - 13) * (x - 13) / 14, F_HAAR2);
    if (helm) {
        int i;
        for (i = 60; i < 68; i++) kreislinie(cx + 2, cy + 2, i, i == 60 || i == 67 ? F_LINIE : i < 63 ? F_ANZUG2 : F_ANZUG);
        o_glas(cx + 2, cy + 2, 59);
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

/* Merle von hinten (sitzt oder steht), Helm mit blonden Haaren hinter dem Glas */
static void o_merle_ruecken(int cx, int gy, int sitzt)
{
    int by = gy - (sitzt ? 14 : 22);
    licht_pruefen();
    oval(cx, by, 9, sitzt ? 10 : 13, F_LINIE, F_ANZUG);
    rechteck(cx - 6, by - 8, 12, 12, F_LINIE); rechteck(cx - 5, by - 7, 10, 10, F_GRAU);
    px(cx - 2, by - 4, (tick_nr / 12) & 1 ? F_ROT : F_HELLGRUEN); px(cx + 2, by - 4, F_GELB);
    if (!sitzt) { rechteck(cx - 6, by + 10, 5, 10, F_ANZUG); rechteck(cx + 1, by + 10, 5, 10, F_ANZUG); }
    else { oval(cx - 8, gy - 3, 7, 3, F_LINIE, F_ANZUG); oval(cx + 8, gy - 3, 7, 3, F_LINIE, F_ANZUG); }
    fkreis(cx, by - 17, 10, F_LINIE); fkreis(cx, by - 17, 9, P_BLAU + 1);
    fellipse(cx, by - 16, 7, 7, F_HAAR); fellipse(cx, by - 12, 7, 3, F_HAAR2);
    kugel_licht(cx, by - 17, 9, 0);
    ellipse_licht(cx, by, 9, 12);
}
static void o_kosmo_ruecken(int cx, int gy)
{
    rechteck(cx - 13, gy - 22, 4, 12, F_ANZUG); rechteck(cx + 9, gy - 22, 4, 12, F_ANZUG);      /* Arme */
    fkreis(cx - 11, gy - 9, 3, F_ORANGE); fkreis(cx + 11, gy - 9, 3, F_ORANGE);
    oval(cx, gy - 12, 10, 12, F_LINIE, F_ANZUG);
    rechteck(cx - 7, gy - 22, 14, 12, F_LINIE); rechteck(cx - 6, gy - 21, 12, 10, F_GRAU);       /* Rucksack */
    px(cx - 3, gy - 18, (tick_nr / 10) & 1 ? F_ROT : F_HELLGRUEN); px(cx + 2, gy - 18, F_GELB);
    rechteck(cx - 9, gy - 8, 18, 3, F_ORANGE);                                                    /* Guertel */
    rechteck(cx - 7, gy - 2, 5, 3, F_ORANGE); rechteck(cx + 2, gy - 2, 5, 3, F_ORANGE);          /* Stiefel */
    fkreis(cx, gy - 30, 11, F_LINIE); fkreis(cx, gy - 30, 10, F_ANZUG);
    vlinie(cx + 4, gy - 46, gy - 40, F_GRAU); fkreis(cx + 4, gy - 47, 2, F_ROT);
    kugel_licht(cx, gy - 30, 10, 0); ellipse_licht(cx, gy - 12, 10, 12);
}
static void o_luno_ruecken(int cx, int gy)
{
    oval(cx, gy - 10, 11, 10, F_LINIE, F_WEISS);
    oval(cx, gy - 26, 8, 8, F_LINIE, F_WEISS);
    oval(cx - 4, gy - 40, 3, 9, F_LINIE, F_WEISS); oval(cx + 4, gy - 40, 3, 9, F_LINIE, F_WEISS);
    fkreis(cx, gy - 2, 3, F_WEISS);
    ellipse_licht(cx, gy - 10, 11, 10);
}
/* grosser Mond mit Gesicht */
static void o_mond_gesicht(int cx, int cy, int r, int laecheln)
{
    int x;
    mond_klein(cx, cy, r);
    fellipse(cx - r / 3, cy - r / 6, r / 10 + 1, r / 8 + 1, F_LINIE); fellipse(cx + r / 3, cy - r / 6, r / 10 + 1, r / 8 + 1, F_LINIE);
    px(cx - r / 3, cy - r / 6 - 1, F_WEISS); px(cx + r / 3, cy - r / 6 - 1, F_WEISS);
    for (x = -r / 4; x <= r / 4; x++) { int y = cy + r / 4 + (laecheln ? (r * r / 16 - x * x) / (r + 1) / 2 : 0); px(cx + x, y, F_LINIE); px(cx + x, y + 1, F_LINIE); }
    fkreis(cx - r / 2, cy + r / 8, r / 9 + 1, F_WANGE); fkreis(cx + r / 2, cy + r / 8, r / 9 + 1, F_WANGE);
}
/* Tachometer: wert 0..1 */
static void o_tacho(int cx, int cy, int r, float wert)
{
    int i;
    float w = 3.1416f + wert * 3.1416f;
    fkreis(cx, cy, r + 4, F_LINIE); fkreis(cx, cy, r + 2, F_GRAU2); fkreis(cx, cy, r, F_DUNKEL);
    rechteck(cx - r - 5, cy + 1, 2 * r + 11, r + 6, F_GRAU2);
    for (i = 0; i <= 10; i++) { float a = 3.1416f + i * 0.31416f; linie(cx + (int)(cosf(a) * (r - 6)), cy + (int)(sinf(a) * (r - 6)), cx + (int)(cosf(a) * (r - 1)), cy + (int)(sinf(a) * (r - 1)), i < 3 ? F_HELLGRUEN : i > 7 ? F_ROT : F_GELB); }
    /* Schnecke links, Rakete rechts */
    oval(cx - r + 12, cy - 8, 4, 4, F_LINIE, F_KAROTTE); rechteck(cx - r + 6, cy - 4, 12, 3, F_HELLGRUEN);
    rakete_zeichnen(cx + r - 12, cy - 8, 1, 0, 0);
    dlinie(cx, cy, cx + (int)(cosf(w) * (r - 8)), cy + (int)(sinf(w) * (r - 8)), F_ROT);
    fkreis(cx, cy, 5, F_GRAU); fkreis(cx, cy, 2, F_LINIE);
    tab_ellipse(cx - r / 3, cy - r / 2, r / 3, r / 6, L_HELL, 2);
}
/* Lichtstrahlen schraeg von oben */
static void o_strahlen(int x0)
{
    int y, k;
    for (k = 0; k < 4; k++)
        for (y = BALKEN; y < BALKEN_U; y++) { int x = x0 + k * 54 + (y - BALKEN) / 2, w = 6 + k * 3 + (y - BALKEN) / 10; tab_zeile(y, x, x + w, ltab[L_HELL]); }
}
/* Hand(e) am Steuerknueppel (von vorn) */
static void o_steuer(int cx, int cy, int wack)
{
    int k = cx + wack;
    rechteck(k - 4, cy, 8, BALKEN_U - cy, F_LINIE); rechteck(k - 3, cy, 6, BALKEN_U - cy, F_GRAU);
    oval(k, cy - 2, 9, 12, F_LINIE, F_ROT); ellipse_licht(k, cy - 2, 9, 12);
    fkreis(k + 3, cy - 12, 3, F_GELB);
    /* Arme von den Schultern nach vorn zum Griff, zwei Faeuste umschliessen ihn */
    kp_arm(cx - 52, cy + 14, cx - 38, cy + 12, k - 13, cy + 4);
    kp_arm(cx + 52, cy + 14, cx + 38, cy + 12, k + 13, cy + 4);
    kp_buendchen(cx - 38, cy + 12, k - 13, cy + 4);
    kp_buendchen(cx + 38, cy + 12, k + 13, cy + 4);
    kp_faust(k - 6, cy + 2, 1.57f, 0);
    kp_faust(k + 6, cy + 2, -1.57f, 0);
    kp_malen();
}
static void o_countdown(int x, int y, int gross)
{
    char s[12];
    int n = 10 - (int)((o_ms - 12000) / 950);
    if (o_ms < 12000 || o_ms >= 21500) return;
    sprintf(s, "%d", n < 1 ? 1 : n);
    text_bei(x, y, s, F_WEISS, gross);
}

static void o_bild(void)
{
    float t = o_t(), a = o_anteil();
    int i, m = o_mund();
    switch (o_typ()) {
    case T_TITEL: {     /* Titel: Buchstaben fallen einzeln herein */
        static const char *const WORT = "Weltraumreise";
        int n = (int)strlen(WORT);
        weltraum_hg(o_ms * 0.004f);
        sterne3d(160, 94, 0.004f, 0);
        o_sternschnuppe(0); o_sternschnuppe(3);
        globus(292, 146, 18, o_ms / 20000.0f, 0);
        saturn_zeichnen(48, 50, 12, 0.0f, -1, 0);           /* am Anfang hat Saturn seine Ringe noch nicht */
        mond_klein(30, 140, 8);
        if (o_ms > 2000) { int y = 56 - (o_ms < 2600 ? (int)((2600 - o_ms) / 10) : 0); text_mitte(y, "Merles", F_PINK, 2); }
        for (i = 0; i < n; i++) {
            long t0 = 3200 + i * 140;
            char c[2];
            int y = 84;
            c[0] = WORT[i]; c[1] = 0;
            if (o_ms < t0) continue;
            if (o_ms < t0 + 500) { float q = (o_ms - t0) / 500.0f; y = 84 - (int)((1 - q) * (1 - q) * 80); }
            text_roh(4 + i * 24, y, c, F_GELB, 3);
            if (o_ms < t0 + 120) glitzer(16 + i * 24, y + 24, 2);
        }
        if (o_ms > 6500) text_mitte(134, "Merle fliegt zu den Sternen", F_SCHNEE2, 1);
        break;
    }
    case T_ANFLUG:      /* 3D: wir fliegen durch die Sterne auf die Erde zu */
        rechteck(0, 0, W, H, F_DUNKEL);
        sterne3d(160, 94, 0.02f, 1);
        globus(160, 94, 6 + (int)(a * a * 80), o_ms / 9000.0f, 0);
        break;
    case T_RAMPE:
        berg_hg(266);
        rakete_zeichnen(272, 92, 0, 0, 1);
        if (ztimer & 1) { float w = zuff() * 3.1416f; teilchen(272 + cosf(w) * 20, 118, cosf(w) * (1.2f + zuff()), -0.3f - zuff() * 0.6f, P_WOLKE + 12, 70 + zuf(40), 5); }
        o_countdown(130, 70, 4);
        break;
    case T_COUNT_NAH:   /* Merle im Helm zaehlt mit */
        o_innen();
        merle_nah(160, 80 - o_hopp(2), 0, 0, (o_ms / 950) & 1 ? 3 : 1, 0, 0, 1);
        o_countdown(250, 40, 4);
        break;
    case T_KNOPF: {     /* der Startknopf wird gedrueckt */
        int druck = o_ms > 21000;
        rechteck(0, 0, W, H, F_GRAU2);
        for (i = 0; i < 10; i++) fkreis(20 + i * 32, 40, 4, (tick_nr / 8 + i) % 3 ? F_GELB : F_HELLGRUEN);
        fkreis(160, 120, 34, F_LINIE); fkreis(160, 120, 31, F_GRAU); fkreis(160, 120 + druck * 3, 24, F_ROT); kugel_licht(160, 120 + druck * 3, 24, 0);
        text_mitte(114 + druck * 3, "START", F_WEISS, 1);
        if (druck) { leuchten(160, 120, 60, L_WARM, 2); for (i = 0; i < 8; i++) { float w = i * 0.785f; linie(160 + (int)(cosf(w) * 40), 120 + (int)(sinf(w) * 40), 160 + (int)(cosf(w) * 52), 120 + (int)(sinf(w) * 52), F_GELB); } }
        {   /* Arm im Raumanzug kommt von oben rechts, Zeigefinger drueckt den Knopf */
            int hx = 168, hy = (druck ? 84 : 84 - (int)((21000 - o_ms) / 25));
            if (hy < 30) hy = 30;
            kp_arm(250, BALKEN - 20, 216, hy - 30, hx + 8, hy - 12);
            kp_buendchen(216, hy - 30, hx + 8, hy - 12);
            kp_faust(hx + 2, hy - 4, 3.5f, 1);
            kp_malen();
        }
        o_countdown(28, 60, 4);
        break;
    }
    case T_AUFSTIEG:    /* "Die Rakete brummt" */
        berg_hg_dy(266, (int)(a * 300));
        for (i = 0; i < 3; i++) teilchen(160 + zuf(10) - 5, 140, (zuff() - 0.5f), 1.0f + zuff(), P_FEUER + 8 + zuf(8), 25, 1);
        if (ztimer % 3 == 0) teilchen(150 + zuf(20), 150, (zuff() - 0.5f) * 3, 0.3f, P_WOLKE + 12, 90, 5);
        rakete_zeichnen(160, 110 - (int)(a * 20), 0, 2, 1);
        teilchen_zeichnen(); o_tz = 1;
        o_wackeln(t < 2.0f ? 3 : 2);
        break;
    case T_HIMMEL_STILL: {  /* "der Himmel wird ganz still": Rakete wird klein, Voegel ziehen ruhig */
        float s = 1.0f - a * 0.8f;
        wolken_hg(o_ms * 0.01f);
        for (i = 0; i < 4; i++) vogel_zeichnen(40 + i * 22 - (int)(t * 12), 120 + (i & 1) * 8, 1);
        zoom_anfang(); rakete_zeichnen(60, 60, 0, 1, 1); zoom_ende(20, 0, 80, 120);
        zoom_zeichnen(200, 70 + (int)(a * 10), s);
        break;
    }
    case T_WOLKEN:      /* "die Wolken sind schon weit": Wolken kommen in 3D auf uns zu */
        wolken_hg(o_ms * 0.06f);
        for (i = 0; i < 5; i++) {
            float z = 1.0f - fmodf(t * 0.35f + i * 0.2f, 1.0f);
            int wx = 160 + (int)(((i * 97) % 300 - 150) / (z + 0.15f) * 0.6f), wy = 94 + (int)(((i * 53) % 120 - 60) / (z + 0.15f) * 0.6f);
            zoom_anfang(); wolke_var(60, 50, 60, 0, i); zoom_ende(0, 0, 120, 100);
            zoom_zeichnen(wx, wy, 0.3f / (z + 0.12f));
        }
        rakete_hinten(160, 100, 10, 1);
        break;
    case T_WOLKENMEER:  /* "so weit ich will": ueber einem Meer aus Wolken bis zum Horizont */
        rechteck(0, 0, W, 80, P_HIMMEL + 6);
        sonne_zeichnen(250, 64, 14);
        boden3d(1, 78, BALKEN_U, o_ms * 0.02f, o_ms * 0.08f);
        rakete_zeichnen(90 + (int)(a * 120), 60 - (int)(a * 10), 1, 1, 0);
        break;
    case T_PROFIL: {    /* Leitbild der Refrains: Merle im Profil schaut hinaus; jedes Mal ein Stueck weiter auf der Reise */
        int teil = o_ms < 100000 ? 0 : o_ms < 190000 ? 1 : 2, mx = 104 + (int)(a * 10), fx = 236 - (int)(a * 8);
        if (teil == 1) {                    /* auf dem Mond: am Kraterrand, die Erde im Himmel */
            weltraum_hg(o_ms * 0.002f);
            globus(236 - (int)(a * 12), 58, 24, o_ms / 9000.0f, 0);
            boden3d(0, 112, H, o_ms * 0.004f, o_ms * 0.012f);
            kosmo_zeichnen(226 - (int)(a * 16), 176, 1, 0, 0, t > 4.0f && t < 6.0f);
            merle_profil(mx - 10, 98 - o_hopp(1), m, 0, 1);
            break;
        }
        rechteck(0, 0, W, H, F_DUNKEL);
        if (teil == 0) { sternenhimmel(o_ms * 0.02f, 0, H, 60); globus(fx + 30 - (int)(a * 40), 120, 10, o_ms / 4000.0f, 0); sterne3d(fx + 60, 88, 0.012f, 1); }
        else { sternenhimmel(o_ms * 0.004f, 0, H, 50); teilchen_zeichnen(); o_tz = 1; }
        o_innensicht = 1; o_fenster(fx, 88, 58); o_innensicht = 0;
        o_glas(fx, 88, 58);
        merle_profil(mx, 100 - o_hopp(1), m, 0, 0);
        if (teil == 2 && (o_ms / 300) % 3 == 0) tab_ellipse(mx + 14, 96, 10, 16, L_HELL, 1);    /* Feuerwerk leuchtet auf ihr Gesicht */
        break;
    }
    case T_FENSTER: {   /* "Ich schau durchs runde Fenster" */
        int bx = t < 1.6f ? -3 : t < 3.0f ? 3 : 0;
        o_innen();
        merle_nah(160, 86, bx, t < 3.0f ? 1 : 0, m, 0, 0, 0);
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        break;
    }
    case T_BLAU: {      /* "hinaus ins tiefe Blau": Blick hinaus, der Himmel wird dunkler */
        int y;
        for (y = 0; y < H; y++) rechteck(0, y, W, 1, P_HIMMEL + (y * 20 / H) + (int)(a * 10) > P_HIMMEL + 31 ? P_HIMMEL + 31 : P_HIMMEL + (y * 20 / H) + (int)(a * 10));
        sterne3d(160, 94, 0.003f + a * 0.01f, 0);
        for (i = 0; i < 3; i++) wolke_var(60 + i * 100, 150 + (int)(a * 60) + i * 5, 50, 0, i);
        o_innensicht = 1; o_fenster(160, 94, 70); o_innensicht = 0;
        o_glas(160, 94, 70);
        break;
    }
    case T_ERDE_POV:    /* "da unten liegt die Erde": Blick von innen, die Erde dreht sich */
        rechteck(0, 0, W, H, F_DUNKEL);
        sternenhimmel(o_ms * 0.01f, 0, H, 64);
        globus(160, 120 - (int)(a * 20), 64 - (int)(a * 30), o_ms / 12000.0f, 0);
        satellit_zeichnen(60 + (int)(a * 200), 50 + (int)(a * 30));
        o_innensicht = 1; o_fenster(160, 94, 70); o_innensicht = 0;
        o_glas(160, 94, 70);
        break;
    case T_FERNGLAS:    /* "so klein, ich seh's genau": Merle mit Fernglas */
        o_innen();
        merle_haende = 3;
        merle_nah(160, 86, 0, 0, m, 0, 0, 0);
        merle_haende = 0;
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        break;
    case T_KOSMO_NAH:   /* "Kosmo winkt mir zu": Kosmo sitzt neben Merle und winkt */
        o_innen();
        rechteck(60, 120, 200, 60, F_GRAU2); rahmen(60, 120, 200, 60, F_LINIE);         /* Sitz */
        kosmo_zeichnen(160, 182 - o_hopp(3), 3, m ? 2 : 0, 1, 1);
        break;
    case T_FUNKELN:     /* "die Sterne funkeln hell" */
        rechteck(0, 0, W, H, F_DUNKEL);
        sterne3d(160, 94, 0.002f, 0);
        for (i = 0; i < 7; i++) {
            int sx = 30 + (i * 83) % 260, sy = 40 + (i * 47) % 110, ph = (int)((o_ms / 120 + i * 5) % 14), g = ph < 7 ? ph : 14 - ph;
            linie(sx - g - 2, sy, sx + g + 2, sy, F_WEISS); linie(sx, sy - g - 2, sx, sy + g + 2, F_WEISS);
            px(sx - 1, sy - 1, F_SCHNEE2); px(sx + 1, sy + 1, F_SCHNEE2); px(sx - 1, sy + 1, F_SCHNEE2); px(sx + 1, sy - 1, F_SCHNEE2);
            leuchten(sx, sy, 4 + g, L_HELL, 1);
        }
        break;
    case T_TUNNEL:      /* "wir fliegen durch die Nacht": hinter der Rakete her durch die Sterne */
        rechteck(0, 0, W, H, F_DUNKEL);
        sterne3d(160, 80, 0.015f, 1);
        rakete_zeichnen(160 + (int)(sinf(t * 1.3f) * 30), 104 + (int)(sinf(t * 2.1f) * 8), 0, 1, 1);
        break;
    case T_TACHO:       /* "nicht langsam und nicht schnell": Zeiger genau in der Mitte */
        o_innen();
        rechteck(0, 120, W, 80, F_GRAU2);
        o_tacho(160, 120, 56, 0.5f + sinf(t * 3.0f) * (t < 2.0f ? 0.35f : 0.04f));
        break;
    case T_KO1_FLUG:    /* Refrain: "Merle fliegt zu den Sternen" */
        weltraum_hg(o_ms * 0.08f);
        sterne3d(300, 94, 0.006f, 1);
        rakete_zeichnen(150, 94 + (int)(sinf(t * 1.5f) * 4), 1, 1, 1);
        o_sternschnuppe(1);
        break;
    case T_PSST:        /* "ganz leise durch die Nacht": Finger an den Lippen */
        o_innen();
        /* vertraeumt, wiegt den Kopf, singt ganz leise; kleine Noten schweben hoch */
        merle_nah(160 + (int)(sinf(t * 1.6f) * 4), 86, 0, 0, m > 1 ? 1 : m, 2, 0, 0);
        for (i = 0; i < 3; i++) {
            float q = fmodf(t * 0.5f + i * 0.33f, 1.0f);
            int nx = 196 + i * 10 + (int)(sinf(q * 6.0f + i) * 5), ny = 120 - (int)(q * 80);
            fellipse(nx, ny, 3, 2, F_GELB); vlinie(nx + 3, ny - 9, ny, F_GELB); linie(nx + 3, ny - 9, nx + 7, ny - 6, F_GELB);
        }
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        break;
    case T_MURMEL: {    /* "die Erde wird zur Murmel": die Kugel dreht sich und schrumpft */
        int r = 80 - (int)((a < 0.7f ? a / 0.7f : 1.0f) * 66);
        rechteck(0, 0, W, H, F_DUNKEL);
        sternenhimmel(o_ms * 0.004f, 0, H, 64);
        globus(160, 94, r, o_ms / 5000.0f, 0);
        if (a > 0.7f) { fkreis(160 - r / 2, 94 - r / 2, r / 4 + 1, F_WEISS); }        /* Glanz wie bei einer Glasmurmel */
        break;
    }
    case T_ERDE_LACHT: {    /* "die blau und gruen uns lacht": die Erde lacht, Rakete kreist */
        float wr = t * 0.9f, wm = t * 1.2f + 1.0f;
        int r = 46, rdir = -sinf(wr) >= 0 ? 1 : 2;
        rechteck(0, 0, W, H, F_DUNKEL);
        sternenhimmel(o_ms * 0.004f, 0, H, 64);
        if (sinf(wm) < 0) mond_klein((int)(160 + cosf(wm) * (r + 30)), (int)(94 + sinf(wm) * 14), 5);
        if (sinf(wr) < 0) rakete_zeichnen((int)(160 + cosf(wr) * 110), (int)(94 + sinf(wr) * 40), rdir, 1, 0);
        globus(160, 94 - o_hopp(3), r, o_ms / 5000.0f, t > 1.0f ? 1.0f : t);
        if (sinf(wm) >= 0) mond_klein((int)(160 + cosf(wm) * (r + 30)), (int)(94 + sinf(wm) * 14), 5);
        if (sinf(wr) >= 0) rakete_zeichnen((int)(160 + cosf(wr) * 110), (int)(94 + sinf(wr) * 40), rdir, 1, 0);
        break;
    }
    case T_SATURN_TRAURIG:  /* "Wir finden Saturns Ringe" */
        weltraum_hg(o_ms * 0.01f);
        saturn_zeichnen(220, 96, 46, 0.0f, -1, 0);
        for (i = 0; i < 4; i++) { int sx = 210 + i * 8 - (int)((o_ms / 30 + i * 50) % 160); if (sx > 20) px(sx, 96 + i * 9, P_GOLD + 5); }
        rakete_zeichnen(-20 + (int)(a * 130), 90, 1, 1, 1);
        break;
    case T_ROUTE: {     /* "egal, wie weit es ist": der lange Weg auf der Sternenkarte */
        int x;
        rechteck(0, 0, W, H, P_HIMMEL + 4);
        for (x = 0; x < W; x += 16) vlinie(x, BALKEN, BALKEN_U, P_HIMMEL + 8);
        for (x = BALKEN; x < BALKEN_U; x += 16) rechteck(0, x, W, 1, P_HIMMEL + 8);
        globus(40, 130, 14, o_ms / 6000.0f, 0);
        mond_klein(110, 60, 8);
        saturn_zeichnen(280, 60, 18, 0.0f, -1, 0);
        for (x = 0; x < 40; x++) {
            float q = x / 40.0f;
            int px_ = 40 + (int)(q * 240), py = 130 - (int)(q * 70) - (int)(sinf(q * 6.28f) * 20);
            if ((x & 1) && q < a) fkreis(px_, py, 1, F_WEISS);
        }
        {
            float q = a > 0.95f ? 0.95f : a;
            rakete_zeichnen(40 + (int)(q * 240), 130 - (int)(q * 70) - (int)(sinf(q * 6.28f) * 20), 1, 1, 0);
        }
        break;
    }
    case T_PLANETEN:    /* "weil man auf grossen Reisen": Planeten in drei Tiefen ziehen vorbei */
        rechteck(0, 0, W, H, F_DUNKEL);
        sterne3d(160, 94, 0.003f, 0);
        fkreis(380 - (int)(t * 40), 60, 10, F_ROT); kugel_licht(380 - (int)(t * 40), 60, 10, 0);
        globus(420 - (int)(t * 70), 130, 28, o_ms / 4000.0f, 0);
        mond_klein(500 - (int)(t * 130), 50, 30);
        rakete_zeichnen(110, 100 + (int)(sinf(t * 2.0f) * 5), 1, 1, 1);
        break;
    case T_FREUNDE:     /* "die Freunde nie vergisst": Erinnerung an die Sternwarte */
        sternwarte_hg();
        saturn_zeichnen(60, 106, 20, 0.0f, -1, 1);
        knopf_zeichnen(250, 172 - o_hopp(2), 0, 0, 0);
        kosmo_zeichnen(160, 168 - o_hopp(3), 1, 0, 0, 1);
        merle_astronaut(100, 168 - o_hopp(3), 4, 0);
        o_hoch(10);
        tab_bild(L_WARM, 10);
        for (i = 0; i < 3; i++) { int hy = 120 - (int)((o_ms / 20 + i * 40) % 100); if (hy > BALKEN) bild(&D_HERZ, 130 + i * 30, hy); }
        break;
    case T_LOOPING: {   /* Zwischenspiel: die Rakete macht einen Looping */
        float w = a * 6.2832f - 1.5708f;
        int rx = 160 + (int)(cosf(w) * 70), ry = 94 + (int)(sinf(w) * 46), d;
        float vx = -sinf(w), vy = cosf(w);
        weltraum_hg(o_ms * 0.01f);
        d = fabsf(vx) > fabsf(vy) ? (vx > 0 ? 1 : 2) : (vy < 0 ? 0 : 3);
        if (ztimer % 2 == 0) teilchen((float)rx, (float)ry, 0, 0, zuf(2) ? P_GOLD + 6 : F_PINK, 50, 3);
        teilchen_zeichnen(); o_tz = 1;
        rakete_zeichnen(rx, ry, d, 1, 0);
        break;
    }
    case T_KOMET_KOMMT: {   /* "Ein Komet saust vorbei": er kommt aus der Tiefe auf uns zu */
        float z = 1.0f - a;
        rechteck(0, 0, W, H, F_DUNKEL);
        sterne3d(160, 94, 0.006f, 0);
        zoom_anfang(); komet_zeichnen(60, 40); zoom_ende(0, 0, 140, 80);
        zoom_zeichnen(150 + (int)(a * a * 200), 70 + (int)(a * 40), 0.3f / (z + 0.1f));
        break;
    }
    case T_SCHWEIF:     /* "mit seinem langen Schweif" */
        weltraum_hg(o_ms * 0.05f);
        o_komet_gross(340 - (int)(a * 300), 34 + (int)(a * 70));
        if (ztimer % 2 == 0) teilchen(330 - a * 420 + 10, 30 + a * 100, 1.0f + zuff(), (zuff() - 0.5f), zuf(2) ? P_EIS + 7 : P_GOLD + 6, 60, 3);
        teilchen_zeichnen(); o_tz = 1;
        rakete_zeichnen(100, 120 + (int)(sinf(t * 2.0f) * 6), 1, 1, 1);
        break;
    case T_STEUER: {    /* "ich halt mich gut am Steuer": beide Haende fest am Steuerknueppel */
        int wack = (int)(sinf(t * 9.0f) * 3);
        o_innen();
        merle_nah(160, 64, 0, -1, m, 0, 0, 0);
        rechteck(0, 146, W, 30, F_GRAU2);
        for (i = 0; i < 8; i++) fkreis(30 + i * 38, 154, 3, (tick_nr / 10 + i) % 4 ? F_GELB : F_ROT);
        o_steuer(160, 128, wack);
        o_wackeln(1);
        break;
    }
    case T_STEIF:       /* "ganz ruhig, ganz steif": stocksteif, grosse Augen, ein Schweisstropfen */
        o_innen();
        merle_nah(160, 64, 0, 0, m ? 1 : 0, 0, 0, 0);
        rechteck(0, 146, W, 30, F_GRAU2);
        o_steuer(160, 128, 0);
        fellipse(196, 46 + (int)(fmodf(t * 8, 12)), 2, 3, P_BLAU + 5); px(196, 44 + (int)(fmodf(t * 8, 12)), F_WEISS);
        break;
    case T_KRUEMEL: {   /* "Ein Kruemel einer Moehre": ganz gross im Fenster */
        rechteck(0, 0, W, H, F_DUNKEL);
        sternenhimmel(o_ms * 0.01f, 0, H, 64);
        o_kruemel(140 + (int)(a * 30) + (int)(sinf(t) * 6), 96 + (int)(sinf(t * 1.3f) * 6), 22, t * 0.6f);
        if ((ztimer / 8) % 4 == 0) glitzer(150, 90, 1);
        o_innensicht = 1; o_fenster(160, 94, 70); o_innensicht = 0;
        o_glas(160, 94, 70);
        break;
    }
    case T_STRAHLEN:    /* "schwebt da im Sternenlicht" */
        weltraum_hg(o_ms * 0.01f);
        o_strahlen(40);
        moehre_zeichnen(100 + (int)(a * 120), 94 + (int)(sinf(t * 1.3f) * 8));
        leuchten(100 + (int)(a * 120), 94, 16, L_WARM, 1);
        for (i = 0; i < 6; i++) { int kx = 60 + (int)(a * 120) - i * 14, ky = 100 + (int)(sinf(t + i) * 6); fkreis(kx, ky, 1, F_KAROTTE); }
        break;
    case T_RAETSELN:    /* "wer hat die wohl verloren?" */
        o_innen();
        merle_nah(160, 86, -2, -3, m, 0, 1, 0);
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        for (i = 0; i < 3; i++) if (t > 0.6f + i * 0.8f) text_roh(236 + i * 22, 34 + (i & 1) * 12 + (int)(sinf(t * 3 + i) * 2), "?", F_GELB, 2);
        break;
    case T_ACHSEL:      /* "Ich weiss es noch nicht": Schulterzucken */
        o_innen();
        merle_haende = 2;
        merle_nah(160, 80, 0, 0, m, 0, 1, 0);
        merle_haende = 0;
        break;
    case T_KOSMO_LACHT:     /* "Kosmo lacht und sagt" */
        o_innen();
        kosmo_zeichnen(160, 182 - (int)(fabsf(sinf(t * 7.0f)) * 8), 3, 2 + ((tick_nr / 6) & 1), 1, 0);
        for (i = 0; i < 3; i++) text_roh(210 + i * 26, 56 - (int)(fmodf(t * 20 + i * 15, 28)), "ha", F_GELB, 1);
        break;
    case T_BALD_DA: {   /* "Wir sind bald da!": Kosmo zeigt aus dem Fenster, der Mond wird groesser */
        rechteck(0, 0, W, H, F_DUNKEL);
        sternenhimmel(o_ms * 0.02f, 0, H, 64);
        o_mond_gesicht(200, 90, 14 + (int)(a * 30), 1);
        o_innensicht = 1; o_fenster(200, 90, 56); o_innensicht = 0;
        o_glas(200, 90, 56);
        kosmo_zeichnen(70, 182, 2, 2, 1, 1);
        o_bubble(80, 30, "Bald da!");
        break;
    }
    case T_MOND_WARTET: {   /* "Der Mond, der wartet schon" */
        int oh = t > 1.5f ? ((t - 1.5f) * 8 > 9 ? 9 : (int)((t - 1.5f) * 8)) : 0;
        weltraum_hg(o_ms * 0.004f);
        o_mond_gesicht(160, 120, 70, 1);
        if (oh) { fellipse(212, 54 - oh, 3, oh, F_WEISS); fellipse(222, 56 - oh, 3, oh, F_WEISS); }    /* Lunos Ohren */
        break;
    }
    case T_ANFLUG3D: {  /* "ganz nah, ganz nah": im Tiefflug ueber den Mond */
        int hz = 60;
        weltraum_hg(o_ms * 0.004f);
        globus(250, 40, 12, 0.2f, 0);
        boden3d(0, hz, BALKEN_U, 128 + sinf(t) * 30, o_ms * 0.15f);
        schatten_weich(160 + (int)(sinf(t) * 10), 150, 14, 3);
        rakete_zeichnen(160 + (int)(sinf(t) * 10), 104 - (int)(sinf(t * 2) * 4), 0, 1, 1);
        break;
    }
    case T_LANDUNG:     /* Aufsetzen, Staub */
        mondnah_hg(o_ms * 0.01f);
        rakete_zeichnen(150, 60 + (int)(a * 40), 0, 1, 1);
        if (ztimer % 2 == 0) teilchen(130 + zuf(40), 130, (zuff() - 0.5f) * 3, -0.3f, P_MOND + 12, 50, 6);
        break;
    case T_HUEPFEN: {   /* "Merle fliegt zu den Sternen" (auf dem Mond): riesige Mondspruenge */
        float hp = fabsf(sinf(t * 1.4f));
        mond_hg(t * 10);
        schatten_weich(140, 171, 9 - (int)(hp * 5), 2);
        merle_astronaut(130, 170 - (int)(hp * 70), hp > 0.2f ? 2 : 4, 0);
        kosmo_zeichnen(90, 170 - o_hopp(4), 1, 0, 0, 1);
        o_hoch(10);
        break;
    }
    case T_SCHLEICHEN:  /* "ganz leise durch die Nacht": auf Zehenspitzen */
        mond_hg(t * 14);
        for (i = 0; i < 8; i++) { int fx = 100 - i * 14 + (int)(fmodf(t * 14, 14)); if (fx > 0) fellipse(fx, 173 + (i & 1), 2, 1, P_MOND + 5); }
        merle_astronaut(110, 168 - ((tick_nr / 10) & 1) * 2, (tick_nr / 16) & 1, 0);
        kosmo_schritt = (int)(tick_nr / 10) & 3;
        kosmo_zeichnen(80, 170, 1, 0, 0, 0);
        kosmo_schritt = -1;
        schatten_weich(120, 171, 9, 2); schatten_weich(80, 171, 8, 2);
        o_hoch(10);
        text_roh(140, 60, "pssst ...", F_SCHNEE3, 1);
        break;
    case T_MURMEL_HAND: {   /* "die Erde wird zur Murmel": kleine Erde huepft neben Merle */
        int ex = 222, ey = 66;
        weltraum_hg(o_ms * 0.004f);
        o_sternschnuppe(2);
        rechteck(0, 150, W, 16, P_MOND + 6);
        merle_zwinkern = t > 2.5f && t < 4.0f;
        merle_nah(110, 86 - o_hopp(2), 3, -1, m, 0, 0, 1);
        merle_zwinkern = 0;
        globus(ex + (int)(sinf(t * 1.1f) * 8), ey + 30 - o_hopp(6), 18, o_ms / 3000.0f, 1.0f);
        if ((ztimer / 9) % 6 == 0) glitzer(ex, ey + 30, 1);
        break;
    }
    case T_ERDAUFGANG:  /* "die blau und gruen uns lacht": die Erde geht ueber dem Mond auf */
        rechteck(0, 0, W, H, F_DUNKEL);
        sternenhimmel(0, 0, H, 64);
        globus(160, 130 - (int)(a * 60), 44, o_ms / 6000.0f, a > 0.3f ? 1.0f : 0.0f);
        boden3d(0, 120, BALKEN_U, 128, o_ms * 0.01f);
        o_merle_ruecken(110, 160, 0); o_kosmo_ruecken(200, 160);
        break;
    case T_HOEHLE_RINGE:    /* "Wir finden Saturns Ringe": in Lunos Hoehle */
        hoehle_hg(1);
        luno_zeichnen(200, 172, 1, 0, 0, 0);
        merle_astronaut(100, 172, 2, 0);
        kosmo_zeichnen(140, 172 - o_hopp(3), 1, 0, 0, 1);
        if ((ztimer / 6) % 3 == 0) glitzer(160 + zuf(80) - 40, 90, 1);
        o_hoch(12);
        break;
    case T_RINGE_TRAGEN:    /* "egal, wie weit es ist": die Rakete bringt die Ringe zurueck */
        weltraum_hg(o_ms * 0.06f);
        sterne3d(320, 94, 0.006f, 1);
        rakete_zeichnen(150, 94 + (int)(sinf(t * 1.5f) * 4), 1, 1, 1);
        for (i = 0; i < 6; i++) { int rx = 110 - i * 16, ry = 94 + (int)(sinf(t * 3 + i) * 6); fellipse(rx, ry, 5, 2, P_GOLD + 5); fellipse(rx, ry, 3, 1, F_DUNKEL); }
        break;
    case T_RINGE: {     /* "weil man auf grossen Reisen": Saturn bekommt seine Ringe */
        float r = a * 1.5f;
        weltraum_hg(o_ms * 0.01f);
        saturn_zeichnen(160, 96 - (r > 1.0f ? o_hopp(3) : 0), 48, r > 1.0f ? 1.0f : r, -1, r > 0.6f ? 2 : 1);
        break;
    }
    case T_HOEHLE:      /* "die Freunde nie vergisst" */
        hoehle_hg(0);
        luno_zeichnen(176, 172, 1, 0, 0, 2);
        kosmo_zeichnen(140, 172 - o_hopp(3), 1, 0, 0, 1);
        merle_astronaut(100, 172, 4, 0);
        o_hoch(12);
        for (i = 0; i < 4; i++) { int hy = 120 - (int)((o_ms / 22 + i * 30) % 90); if (hy > BALKEN) bild(&D_HERZ, 120 + i * 16, hy); }
        break;
    case T_GAEHNEN:     /* "Und wenn ich mal ganz muede bin" */
        o_innen();
        merle_nah(160, 86, 0, -1, t > 0.3f && t < 2.6f ? 5 : m, 2, 0, 0);
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        break;
    case T_MOND_SITZ:   /* "dann schau ich zu der Erde hin": Merle sitzt am Mondrand */
        rechteck(0, 0, W, H, F_DUNKEL);
        sternenhimmel(0, 0, H, 64);
        globus(220, 70, 40, o_ms / 8000.0f, 0);
        boden3d(0, 130, BALKEN_U, 128, 40);
        o_merle_ruecken(110, 148, 1);
        break;
    case T_ERDE_ZOOM:   /* "Dort unten schlaeft": wir zoomen auf die Erde */
        rechteck(0, 0, W, H, F_DUNKEL);
        sterne3d(160, 94, 0.02f, 1);
        globus(160, 94, 30 + (int)(a * a * 130), 0.62f, 0);
        break;
    case T_BETT: {      /* "mein Haus, mein Bett": Merles leeres Bett mit Teddy, Nachtlicht */
        rechteck(0, 0, W, H, P_HIMMEL + 2);
        rechteck(0, 120, W, 80, F_HAAR2);
        rechteck(60, 90, 200, 50, F_LINIE); rechteck(62, 92, 196, 46, F_PINK);                        /* Bettdecke */
        for (i = 0; i < 6; i++) fkreis(80 + i * 32, 112, 4, F_WEISS);
        rechteck(62, 76, 50, 18, F_LINIE); rechteck(63, 77, 48, 16, F_WEISS);                          /* Kissen */
        rechteck(56, 60, 6, 90, F_HAAR); rechteck(258, 70, 6, 80, F_HAAR);
        fkreis(140, 78, 10, F_LINIE); fkreis(140, 78, 9, F_KAROTTE); fkreis(132, 70, 4, F_KAROTTE); fkreis(148, 70, 4, F_KAROTTE);  /* Teddy */
        px(137, 76, F_LINIE); px(143, 76, F_LINIE); px(140, 80, F_LINIE);
        fkreis(290, 70, 8, F_GELB); leuchten(290, 70, 30, L_WARM, 2);                                    /* Nachtlicht */
        rechteck(230, 30, 40, 34, F_LINIE); rechteck(232, 32, 36, 30, F_DUNKEL); mond_klein(250, 46, 7);   /* Fenster */
        tab_bild(L_KALT, 6);
        break;
    }
    case T_MOND_NETT:   /* "und hier oben": Merle winkt vom Mond */
        mond_hg(0);
        globus(250, 50, 30, o_ms / 8000.0f, 0);
        merle_astronaut(110, 170, (tick_nr / 12) & 1 ? 1 : 4, 1);
        kosmo_zeichnen(150, 170 - o_hopp(2), 1, 0, 0, 1);
        luno_zeichnen(196, 170, 1, 0, 0, 1);
        o_hoch(10);
        break;
    case T_PICKNICK: {  /* "ist's auch nett": Picknick auf dem Mond */
        int x, y;
        mond_hg(0);
        globus(260, 46, 24, o_ms / 8000.0f, 0);
        for (y = 158; y < 176; y++) for (x = 70 + (176 - y); x < 250 - (176 - y); x++) px(x, y, ((x / 10 + y / 5) & 1) ? F_ROT : F_WEISS);
        merle_astronaut(110, 166, 4, 0);
        luno_zeichnen(200, 166, 1, 1, 0, 1);
        kosmo_zeichnen(150, 166, 1, 0, 0, 0);
        moehre_zeichnen(176, 162);
        o_hoch(10);
        for (i = 0; i < 2; i++) { int hy = 110 - (int)((o_ms / 25 + i * 40) % 60); if (hy > BALKEN) bild(&D_HERZ, 150 + i * 20, hy); }
        break;
    }
    case T_NAH_JUBEL:   /* "Merle fliegt zu den Sternen": Grossaufnahme, Feuerwerk dahinter */
        weltraum_hg(o_ms * 0.004f);
        teilchen_zeichnen(); o_tz = 1;
        rechteck(0, 150, W, 16, P_MOND + 6); linie(0, 150, W, 150, P_MOND + 10);
        merle_nah(160, 80 - o_hopp(3), (int)(sinf(t) * 2), -2, m, 0, 0, 1);
        break;
    case T_FEUERWERK_RUECKEN:   /* "ganz leise durch die Nacht": alle schauen von hinten dem Feuerwerk zu */
        weltraum_hg(o_ms * 0.004f);
        teilchen_zeichnen(); o_tz = 1;
        boden3d(0, 128, BALKEN_U, 128, 80);
        o_merle_ruecken(110, 160, 1); o_kosmo_ruecken(150, 160); o_luno_ruecken(190, 160);
        break;
    case T_PARTY:
        mond_hg(0);
        saturn_zeichnen(140, 64, 18, 1.0f, -1, 2);
        for (i = 0; i < 5; i++) { int x = 30 + i * 70; linie(x, BALKEN + 4, x + 70, BALKEN + 10, F_SCHNEE3); fellipse(x + 35, BALKEN + 9, 3, 4, (i + tick_nr / 20) & 1 ? F_GELB : F_PINK); leuchten(x + 35, BALKEN + 9, 6, L_WARM, 1); }
        for (i = 0; i < 4; i++) {
            int lx = 40 + i * 80, k, art = ((o_ms / 703) + i) & 1 ? L_WARM : L_KALT;
            for (k = BALKEN; k < 176; k++) { int w = (k - BALKEN) / 5 + 1, mx = lx + (int)(sinf(t * 1.5f + i) * (k - BALKEN) / 3); tab_zeile(k, mx - w, mx + w, ltab[art]); }
        }
        o_figuren_reihe(176, 1);
        break;
    case T_ERDE_HUT: {  /* "die blau und gruen uns lacht": die Erde feiert mit Partyhut */
        int r = 50, k;
        weltraum_hg(o_ms * 0.004f);
        globus(160, 104 - o_hopp(6), r, o_ms / 4000.0f, 1.0f);
        for (k = 0; k < 30; k++) { int w = k / 2; linie(160 - w, 104 - o_hopp(6) - r - 30 + k, 160 + w, 104 - o_hopp(6) - r - 30 + k, (k / 5) & 1 ? F_PINK : F_GELB); }
        fkreis(160, 104 - o_hopp(6) - r - 32, 4, F_WEISS);
        break;
    }
    case T_SATURN_TANZ: {   /* "Wir finden Saturns Ringe": Saturn tanzt im Takt */
        weltraum_hg(o_ms * 0.01f);
        saturn_zeichnen(160 + (int)(sinf(o_ms / 702.8f * 3.1416f) * 40), 96 - o_hopp(10), 40, 1.0f, -1, 2);
        break;
    }
    case T_POLONAISE: { /* "egal, wie weit es ist": alle tanzen hintereinander */
        int x0 = 340 - (int)(a * 420);
        mond_hg(0);
        merle_astronaut(x0, 172 - o_hopp(6), (tick_nr / 12) & 1 ? 2 : 4, 1);
        kosmo_zeichnen(x0 + 40, 172 - o_hopp(5), 1, 2, 0, 1);
        luno_zeichnen(x0 + 80, 172 - o_hopp(7), 1, 0, 0, 2);
        o_hoch(10);
        break;
    }
    case T_GRUPPE: {    /* "weil man auf grossen Reisen ... die Freunde nie vergisst": Foto! */
        long foto = 233920;
        mond_hg(0);
        saturn_zeichnen(120, 62, 20, 1.0f, -1, 2);
        o_figuren_reihe(176, 0);
        if (o_ms < foto && ztimer % 30 == 0) konfetti(10);
        if (o_ms >= foto && o_ms < foto + 180) { rechteck(0, BALKEN, W, BALKEN_U - BALKEN, F_WEISS); break; }
        if (o_ms >= foto) {
            rechteck(0, BALKEN, W, 20, F_WEISS); rechteck(0, BALKEN_U - 6, W, 6, F_WEISS);
            rechteck(0, BALKEN, 8, BALKEN_U - BALKEN, F_WEISS); rechteck(W - 8, BALKEN, 8, BALKEN_U - BALKEN, F_WEISS);
            text_mitte(BALKEN + 3, "Freunde für immer", F_LINIE, 1);
            if (o_ms < foto + 1500) text_roh(14, 48, "Klick!", F_ROT, 1);
        }
        break;
    }
    case T_FOTO_WAND:   /* das Foto haengt jetzt in der Rakete */
        zoom_anfang();
        mond_hg(0);
        saturn_zeichnen(120, 62, 20, 1.0f, -1, 2);
        o_figuren_reihe(176, 0);
        zoom_ende(0, BALKEN, W, BALKEN_U - BALKEN);
        o_innen();
        rechteck(86, 36, 148, 96, F_WEISS); rahmen(86, 36, 148, 96, F_SCHNEE3);
        zoom_zeichnen(160, 78, 0.42f);
        text_mitte(116, "Freunde für immer", F_LINIE, 1);
        rechteck(150, 32, 20, 6, F_GELB);
        break;
    case T_GUTE_NACHT:  /* "Gute Nacht, du Erde": Merle winkt aus dem Fenster */
        o_innen();
        merle_nah(150, 86, 3, 2, m, a > 0.75f ? 1 : 0, 0, 0);
        {   /* winkt: Arm von der Schulter hoch, Hand neben dem Gesicht */
            float w = sinf(t * 6.0f) * 0.35f;
            int hx = 208 + (int)(w * 12), hy = 96;
            kp_arm(186, 162, 214, 142, hx, hy + 14);
            kp_buendchen(214, 142, hx, hy + 14);
            kp_hand_offen(hx, hy, w, -1);
            kp_malen();
        }
        o_fenster(160, 94, 70);
        o_glas(160, 94, 70);
        break;
    case T_WEGFLUG:     /* "wir fliegen weiter": die Rakete fliegt von uns weg in die Tiefe */
        rechteck(0, 0, W, H, F_DUNKEL);
        sterne3d(160, 80, 0.01f, 1);
        globus(60, 140, 40 - (int)(a * 20), o_ms / 8000.0f, 0);
        rakete_zeichnen(170 + (int)(a * 40), 140 - (int)(a * 90), 0, 1, a < 0.45f);   /* fliegt aufrecht davon, wird kleiner */
        break;
    case T_HERZ_STERNE: {   /* "zu den Sternen": die Sterne bilden ein Herz */
        int n = (int)(a * 24) + 1, k;
        weltraum_hg(o_ms * 0.004f);
        for (k = 0; k < 24 && k < n; k++) {
            float q = k / 24.0f * 6.2832f;
            int hx = 160 + (int)(16 * powf(sinf(q), 3) * 3.4f), hy = 84 - (int)((13 * cosf(q) - 5 * cosf(2 * q) - 2 * cosf(3 * q) - cosf(4 * q)) * 3.4f);
            if (k > 0) {
                float q0 = (k - 1) / 24.0f * 6.2832f;
                linie(160 + (int)(16 * powf(sinf(q0), 3) * 3.4f), 84 - (int)((13 * cosf(q0) - 5 * cosf(2 * q0) - 2 * cosf(3 * q0) - cosf(4 * q0)) * 3.4f), hx, hy, F_SCHNEE3);
            }
            fkreis(hx, hy, 1, F_WEISS); leuchten(hx, hy, 4, L_HELL, 1);
        }
        break;
    }
    default: {  /* Abspann */
        static const char *const ABSPANN[] = {
            "Merles Weltraumreise", "", "Es spielten mit:", "", "Merle", "Kosmo, der kleine Astronaut", "Kapitän Orion",
            "Luno, der Mondhase", "Saturn", "", "Lied:", "Merle fliegt zu den Sternen", "", "Musik:", "ProDMusicKI", "",
            "Danke fürs Spielen!", NULL
        };
        int y0 = BALKEN_U - (int)(t * 26);
        weltraum_hg(o_ms * 0.004f);
        sterne3d(160, 94, 0.003f, 0);
        {
        int y = y0;
        for (i = 0; ABSPANN[i]; i++) {
            y += i >= 5 && i <= 9 ? 34 : 18;          /* bei den Darstellern mehr Platz, damit sich die Figuren nicht ueberlappen */
            if (y > BALKEN - 50 && y < BALKEN_U + 50) {
                text_mitte(y, ABSPANN[i], i == 0 ? F_GELB : i == 2 || i == 10 || i == 13 ? F_SCHNEE2 : F_WEISS, 1);
                switch (i) {
                case 4: merle_astronaut(270, y + 24, 4, 1); break;
                case 5: kosmo_zeichnen(30, y + 16, 1, 0, 0, 1); break;
                case 6: fkreis(290, y + 7, 7, F_LINIE); fkreis(290, y + 7, 6, F_ANZUG); fellipse(290, y + 7, 4, 3, F_GOLD); px(288, y + 5, F_WEISS); vlinie(290, y - 4, y, F_GRAU); px(290, y - 5, F_ROT); break;
                case 7: luno_zeichnen(30, y + 16, 1, 0, 0, 1); break;
                case 8: saturn_zeichnen(290, y + 8, 7, 1.0f, -1, 2); break;
                case 16: bild(&D_HERZ, 240, y + 4); bild(&D_HERZ, 70, y + 4); break;
                default: break;
                }
            }
        }
        if (y < 70) text_mitte(80, "Ende", F_GELB, 3);
        }
        break;
    }
    }
    if (!o_tz) teilchen_zeichnen();
    o_tz = 0;
}
/* Schnitte: sonst hart im Takt, nur an den grossen Liedteilen eine ruhige, weiche Wischblende */
static const long O_WEICH[] = {21900, 57060, 99620, 138579, 182200, 197600, 241380, 253000};
#define O_WISCH 1100
static unsigned char o_alt[W * H];
static void outro_zeichnen(void)
{
    int i, x, y;
    long seit = -1;
    for (i = 0; i < (int)(sizeof O_WEICH / sizeof O_WEICH[0]); i++)
        if (o_szene > 0 && O_SZ[o_szene][0] == O_WEICH[i] && o_ms < O_WEICH[i] + O_WISCH) seit = o_ms - O_WEICH[i];
    if (seit >= 0) {
        int pos = (int)(seit * (W + 140) / O_WISCH) - 70;
        static int o_alt_szene = -1;
        if (o_alt_szene != o_szene) {           /* altes Bild nur einmal malen, dann stehen lassen */
            o_szene--; o_bild(); o_szene++;
            memcpy(o_alt, fb, sizeof o_alt);
            o_alt_szene = o_szene;
        }
        o_bild();
        for (y = BALKEN; y < BALKEN_U; y++)
            for (x = 0; x < W; x++) {
                int k = x + (y - BALKEN) / 3 - pos;
                if (k > 6) fb[y * W + x] = o_alt[y * W + x];
                else if (k > -6 && (int)BAYER(x, y) * 3 > (k + 6) * 4) fb[y * W + x] = o_alt[y * W + x];
            }
    } else o_bild();
    {   /* Kamera: jede Einstellung schwenkt langsam auf oder ab (die Kinobalken verdecken den Rand) */
        int typ = o_typ(), dy;
        if (typ != T_TITEL && typ != T_ABSPANN && typ != T_STEIF && typ != T_ENDE && seit < 0) {
            float q = o_anteil();
            q = q * q * (3 - 2 * q);                                /* weich anfahren und abbremsen */
            dy = (int)((q - 0.5f) * 14.0f) * ((o_szene & 1) ? 1 : -1);
            if (dy > 0) memmove(fb + dy * W, fb, (size_t)(W * (H - dy)));
            else if (dy < 0) memmove(fb, fb - dy * W, (size_t)(W * (H + dy)));
        }
    }
    /* Kinobalken und Untertitel */
    rechteck(0, 0, W, BALKEN, F_SCHWARZ);
    rechteck(0, BALKEN_U, W, H - BALKEN_U, F_SCHWARZ);
    for (i = 0; i < OUTRO_ZEILEN; i++)
        if (o_ms >= OUTRO_ZEILE[i].von && o_ms < OUTRO_ZEILE[i].bis) {
            text_mitte(BALKEN_U + 1, OUTRO_ZEILE[i].a, F_SCHNEE2, 1);
            text_mitte(BALKEN_U + 17, OUTRO_ZEILE[i].b, F_SCHNEE2, 1);
        }
    if (o_ms < 6000) text_mitte(7, "Enter = überspringen", F_GRAU, 1);
}
