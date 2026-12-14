/* Merles Weltraumreise – Reisekarte zwischen den Etappen (wird in spiel.c eingebunden).
   Unten die Erde, oben das Weltall; eine gestrichelte Route fuehrt vom Dorf ueber Wolken und Raketenberg
   ins Weltall, am Saturn vorbei zum Mond. Das Fahrzeug wandert zum naechsten Ziel. */

static const short KARTE_P[ETAPPEN + 1][2] = {
    {34, 172}, {78, 132}, {120, 112}, {150, 70}, {188, 62}, {262, 86}, {262, 128}, {292, 156},
};
static int k_nach;
static float k_t;

static void karte_start(int nach)
{
    k_nach = nach; k_t = 0;
    teilchen_weg();
    musik_wahl(10);
    musik_lautstaerke(80);
    wechsel(Z_KARTE);
    ton(T_FUNK);
}
static int karte_tick(const Eingabe *e)
{
    if (k_t < 1.0f) k_t += 0.008f;
    if (k_t >= 1.0f && ztimer % 50 == 0) glitzer(KARTE_P[k_nach + 1][0], KARTE_P[k_nach + 1][1], 6);
    if (ztimer > 60 && (gedrueckt(e->ok, alt.ok) || klick)) { ton(T_OK); return 1; }
    if (ztimer > 60 * 12) return 1;
    return 0;
}
static void karte_route(int von, int bis, int c, int gestrichelt)
{
    int i;
    for (i = von; i < bis; i++) {
        int x0 = KARTE_P[i][0], y0 = KARTE_P[i][1], x1 = KARTE_P[i + 1][0], y1 = KARTE_P[i + 1][1], k, n = abs(x1 - x0) + abs(y1 - y0);
        for (k = 0; k < n; k++) {
            if (gestrichelt && (k / 3) & 1) continue;
            px(x0 + (x1 - x0) * k / n, y0 + (y1 - y0) * k / n, c);
            px(x0 + (x1 - x0) * k / n + 1, y0 + (y1 - y0) * k / n, c);
        }
    }
}
static void male_karte(int wx0)
{
    int x, y;
    if (wx0) return;
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++) {
            int dx = x - 160, dy = y - 560, d = (int)sqrtf((float)(dx * dx + dy * dy)), c;
            if (d < 392) {                                              /* Erdboden */
                int n = fbm(x * 2, y * 4, 4, 3), n2 = fbm(x * 2 + 3, y * 4 + 3, 4, 3);
                c = rampe(P_HUEGEL, 8, 150 + (n2 - n) * 5 + (n - 128) / 3 - (392 - d) * 3, x, y);
                if (d > 389) c = P_HUEGEL + 7;
            } else {
                int a = fbm(x, y * 2, 6, 2), v = (a - 128) * 2 - y / 2 + 20;
                c = P_HIMMEL + (y * 31 / 175 > 31 ? 31 : y * 31 / 175);
                if (v > 10 && y < 110) c = rampe(P_NEBEL, 8, v * 2, x, y);
                if (((rperm[(x * 7 + y * 13) & 255] ^ rperm[(y * 5 + x / 3) & 255]) == 9) && y < 120) c = F_SCHNEE2;
            }
            px(x, y, c);
        }
    /* Raketenberg */
    for (x = 50; x < 200; x++) {     /* Berg mit flachen Haengen, der in die Erdkruemmung uebergeht */
        int ax = abs(x - 124), top = 120 + ax * ax / 90 + (rausch(x * 6, 3, 3) - 128) / 30;
        int dx = x - 160, boden = 560 - (int)sqrtf((float)(392 * 392 - dx * dx)) + 2;
        for (y = top; y < boden; y++) {
            int c = rampe(P_SZ, 8, 150 - (x - 124) * 2 + (fbm(x * 3, y * 3, 3, 2) - 128) / 2 - (y - top) / 2, x, y);
            if (y < 128 + (rausch(x * 9, 2, 2) - 128) / 40 && ax < 14) c = F_SCHNEE2;   /* Schneekappe */
            if (y == top) c = F_LINIE;
            px(x, y, c);
        }
    }
    haus(10, 184, 12, 8, F_ROT, 0); haus(28, 186, 16, 10, F_ROT, 1); haus(50, 185, 10, 7, F_HOLZ, 0);
    baum(66, 186, 14); baum(4, 186, 12);
    nebel(80, 34, 26, 2);
}
static void karte_zeichnen(void)
{
    int i;
    char s[48];
    float t = (float)tick_nr;
    himmel_farben3(16, 1, 1, 6, 10, 6, 22, 38, 52, 63);
    verlauf(P_SZ, 8, 18, 22, 32, 50, 52, 58);
    ebene_bauen(3, 900, male_karte);
    ebene_zeichnen(3, 0, 0);
    sternenhimmel(t * 0.05f, 0, 90, 64);
    wolke_zeichnen(78, 136, 50, 0);
    startturm(124, 120);
    saturn_zeichnen(214, 40, 14, 0.0f, -1, 0);
    mond_klein(272, 140, 26);
    fellipse(282, 128, 5, 3, P_MOND + 6);           /* Krater ganz auf dem Mond */
    sonne_zeichnen(300, 20, 6);
    /* Route: geschafft durchgezogen, kommend gestrichelt */
    karte_route(0, ETAPPEN, F_WEISS, 1);
    karte_route(0, k_nach, F_GELB, 0);
    for (i = 0; i <= ETAPPEN; i++) {
        int c = i <= k_nach ? F_GELB : F_WEISS;
        fkreis(KARTE_P[i][0], KARTE_P[i][1], 3, F_LINIE);
        fkreis(KARTE_P[i][0], KARTE_P[i][1], 2, c);
    }
    /* Fahrzeug zwischen Punkt k_nach und k_nach+1 */
    {
        float tt = k_t < 1 ? k_t : 1;
        int x = KARTE_P[k_nach][0] + (int)((KARTE_P[k_nach + 1][0] - KARTE_P[k_nach][0]) * tt * 0.5f);
        int yy = KARTE_P[k_nach][1] + (int)((KARTE_P[k_nach + 1][1] - KARTE_P[k_nach][1]) * tt * 0.5f);
        if (k_nach <= E_WOLKEN) {
            int y;
            for (y = 0; y < 14; y++) { int w = y < 10 ? 6 - abs(y - 5) / 2 : 2; rechteck(x - w, yy - 22 + y, 2 * w + 1, 1, (y / 3) & 1 ? F_GELB : F_ROT); }
            rechteck(x - 2, yy - 6, 5, 4, F_HOLZ);
        } else if (k_nach == E_MOND) merle_astronaut(x - 10, yy + 4, (tick_nr / 12) & 1, 0);
        else rakete_zeichnen(x, yy - 6, k_nach == E_RAKETE || k_nach == E_LANDUNG ? 0 : 1, 1, 0);
    }
    /* Beschriftung */
    rechteck(0, 0, W, 18, F_LINIE);
    sprintf(s, "Etappe %d von %d: %s", k_nach + 1, ETAPPEN, ETAPPEN_NAME[k_nach]);
    text_mitte(1, s, F_GELB, 1);
    if (ztimer > 60) text(W - 104, 186, "Enter = los!", (tick_nr / 20) & 1 ? F_WEISS : F_GELB, 1);
}
