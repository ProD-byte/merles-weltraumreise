/* Merles Weltraumreise – Ausmalbild (wird in spiel.c eingebunden).
   Drei Bilder zur Wahl (Rakete, Saturn, Luno). Farbe anklicken, dann in eine Flaeche klicken: sie wird gefuellt.
   Ohne Maus: Pfeile bewegen den Pinsel, Enter fuellt bzw. waehlt die Farbe.
   "Fertig" speichert das Bild als MALBILDn.BMP (zum Ausdrucken). */

#define MAL_W 232
#define MAL_Y 20
#define MAL_H 178
static unsigned char mal[W * H];
static int m_bild = -1, m_farbe, m_px = 120, m_py = 100, m_tempo, m_gefuellt, m_fertig_t, m_wahl;
static const int MAL_FARBEN[16] = {F_ROT, F_ORANGE, F_GELB, F_HELLGRUEN, F_GRUEN2, F_TUERKIS, F_HIMMELBLAU, F_BLAU,
                                   F_LILA, F_PINK, F_ROSA, F_HELLBRAUN, F_BRAUN, F_GRAU, F_WEISS, F_DUNKEL};
static char m_datei[16];

/* Umrisse: erst schwarz, dann innen weiss (spaetere Formen liegen oben) */
static void u_oval(int cx, int cy, int rx, int ry) { fellipse(cx, cy, rx, ry, F_LINIE); fellipse(cx, cy, rx - 2, ry - 2, F_WEISS); }
static void u_kreis(int cx, int cy, int r) { fkreis(cx, cy, r, F_LINIE); fkreis(cx, cy, r - 2, F_WEISS); }
static void u_rechteck(int x, int y, int w, int h) { rechteck(x, y, w, h, F_LINIE); rechteck(x + 2, y + 2, w - 4, h - 4, F_WEISS); }
static void u_dreieck(int x0, int y0, int x1, int y1, int x2, int y2)
{
    int y, ymin = y0 < y1 ? (y0 < y2 ? y0 : y2) : (y1 < y2 ? y1 : y2), ymax = y0 > y1 ? (y0 > y2 ? y0 : y2) : (y1 > y2 ? y1 : y2);
    for (y = ymin; y <= ymax; y++) {   /* gefuellt weiss, dann Kanten */
        int xs[3], n = 0, i;
        int ax[3] = {x0, x1, x2}, ay[3] = {y0, y1, y2};
        for (i = 0; i < 3; i++) {
            int j = (i + 1) % 3;
            if ((ay[i] <= y && ay[j] > y) || (ay[j] <= y && ay[i] > y)) xs[n++] = ax[i] + (y - ay[i]) * (ax[j] - ax[i]) / (ay[j] - ay[i]);
        }
        if (n >= 2) { int a = xs[0] < xs[1] ? xs[0] : xs[1], b = xs[0] < xs[1] ? xs[1] : xs[0]; rechteck(a, y, b - a + 1, 1, F_WEISS); }
    }
    dlinie(x0, y0, x1, y1, F_LINIE); dlinie(x1, y1, x2, y2, F_LINIE); dlinie(x2, y2, x0, y0, F_LINIE);
}
static void u_stern(int cx, int cy, int r)
{
    int i;
    int x[10], y[10];
    for (i = 0; i < 10; i++) { float a = -1.5708f + i * 0.6283f, rr = i & 1 ? r * 0.45f : (float)r; x[i] = cx + (int)(cosf(a) * rr); y[i] = cy + (int)(sinf(a) * rr); }
    for (i = 0; i < 10; i += 2) u_dreieck(cx, cy, x[i], y[i], x[(i + 9) % 10], y[(i + 9) % 10]), u_dreieck(cx, cy, x[i], y[i], x[(i + 1) % 10], y[(i + 1) % 10]);
    for (i = 0; i < 10; i++) { int a = cx + (x[i] - cx) * 5 / 10, b = cy + (y[i] - cy) * 5 / 10; (void)a; (void)b; }
    fkreis(cx, cy, r / 3, F_WEISS);
    for (i = 0; i < 10; i++) dlinie(x[i], y[i], x[(i + 1) % 10], y[(i + 1) % 10], F_LINIE);
}
static void linienbild(int b)
{
    int i;
    rechteck(0, 0, W, H, F_WEISS);
    if (b == 0) {           /* Rakete fliegt zum Mond */
        u_kreis(180, 60, 34);
        u_kreis(168, 50, 8); u_kreis(194, 74, 10); u_kreis(196, 44, 5);
        u_stern(30, 32, 15); u_stern(128, 24, 12); u_stern(206, 146, 15); u_stern(36, 128, 12);   /* gross genug zum Ausmalen */
        /* Rakete passt ganz aufs Malblatt (178 hoch), mit Flamme */
        u_dreieck(66, 120, 48, 150, 66, 150); u_dreieck(110, 120, 128, 150, 110, 150);   /* Flossen */
        u_rechteck(66, 56, 44, 94);
        u_dreieck(64, 58, 112, 58, 88, 14);         /* Spitze */
        u_kreis(88, 84, 14); u_kreis(88, 84, 9);     /* Fenster */
        u_rechteck(66, 118, 44, 12);
        u_dreieck(72, 152, 104, 152, 88, 174);       /* Flamme */
        u_dreieck(80, 152, 96, 152, 88, 166);
    } else if (b == 1) {    /* Saturn mit Ringen */
        u_oval(116, 96, 104, 26); u_oval(116, 96, 86, 18);
        rechteck(36, 92, 160, 6, F_WEISS);          /* Ring hinten offen lassen ist zu fein: Planet drueber */
        u_kreis(116, 90, 52);
        fellipse(116, 70, 48, 2, F_LINIE); fellipse(116, 112, 46, 2, F_LINIE);
        u_kreis(98, 82, 8); u_kreis(134, 82, 8);
        fkreis(98, 82, 3, F_LINIE); fkreis(134, 82, 3, F_LINIE);
        for (i = -12; i <= 12; i++) { int dy = (144 - i * i) / 24; rechteck(116 + i, 98 + dy, 1, 2, F_LINIE); }
        /* vorderer Ring ueber dem Planeten */
        for (i = -104; i <= 104; i++) {
            float t = 1.0f - (float)(i * i) / (104.0f * 104.0f), t2 = 1.0f - (float)(i * i) / (86.0f * 86.0f);
            int y1 = 96 + (int)(26 * sqrtf(t > 0 ? t : 0)), y2 = t2 > 0 ? 96 + (int)(18 * sqrtf(t2)) : 96;
            if (abs(i) < 50) { rechteck(116 + i, y2 + 2, 1, y1 - y2 - 3, F_WEISS); px(116 + i, y1, F_LINIE); px(116 + i, y1 - 1, F_LINIE); px(116 + i, y2, F_LINIE); px(116 + i, y2 + 1, F_LINIE); }
        }
        u_stern(24, 24, 11); u_stern(206, 30, 13); u_stern(30, 160, 10); u_stern(200, 160, 9);
        u_kreis(110, 164, 10);
    } else {                /* Luno auf dem Mond */
        u_oval(116, 236, 170, 80);
        u_oval(40, 170, 16, 5); u_oval(190, 176, 20, 6); u_oval(120, 186, 12, 4);
        u_kreis(196, 40, 22);
        fellipse(188, 34, 8, 5, F_LINIE); fellipse(188, 34, 6, 3, F_WEISS); fellipse(204, 48, 7, 4, F_LINIE); fellipse(204, 48, 5, 2, F_WEISS);
        u_oval(98, 58, 9, 28); u_oval(132, 58, 9, 28);
        u_oval(98, 58, 4, 20); u_oval(132, 58, 4, 20);
        u_oval(116, 140, 32, 28);
        u_oval(116, 98, 30, 24);
        u_kreis(104, 94, 6); u_kreis(128, 94, 6);
        fkreis(104, 95, 2, F_LINIE); fkreis(128, 95, 2, F_LINIE);
        u_oval(116, 106, 4, 3);
        for (i = -6; i <= 6; i++) px(116 + i, 113 + (36 - i * i) / 12, F_LINIE);
        u_oval(94, 166, 12, 6); u_oval(138, 166, 12, 6);
        vlinie(40, 100, 168, F_LINIE); vlinie(41, 100, 168, F_LINIE);
        u_rechteck(42, 100, 30, 20);
        u_stern(30, 30, 10); u_stern(150, 24, 8);
    }
}
static void malbild_neu(int b)
{
    int y;
    m_bild = b;
    linienbild(b);
    memset(mal, F_WEISS, sizeof mal);
    for (y = 0; y < MAL_H; y++) memcpy(mal + (y + MAL_Y) * W, fb + y * W, MAL_W);
    m_gefuellt = 0;
}
static void malen_start(void)
{
    m_bild = -1; m_farbe = 2; m_px = 120; m_py = 100; m_fertig_t = 0; m_wahl = 0; m_gefuellt = 0;
}
/* Flaeche fuellen (Zeilen-Fuellung mit eigenem Stapel) */
static void fuellen(int x, int y, int neu)
{
    static short stx[8000], sty[8000];
    int n = 0, alt_f;
    if (x < 0 || x >= MAL_W || y < MAL_Y || y >= MAL_Y + MAL_H) return;
    alt_f = mal[y * W + x];
    if (alt_f == neu || alt_f == F_LINIE) return;
    stx[n] = (short)x; sty[n] = (short)y; n++;
    while (n > 0) {
        int xl, xr, i, yy;
        n--; x = stx[n]; y = sty[n];
        if (mal[y * W + x] != alt_f) continue;
        xl = x; while (xl > 0 && mal[y * W + xl - 1] == alt_f) xl--;
        xr = x; while (xr < MAL_W - 1 && mal[y * W + xr + 1] == alt_f) xr++;
        memset(mal + y * W + xl, neu, (size_t)(xr - xl + 1));
        for (yy = y - 1; yy <= y + 1; yy += 2) {
            int oben = 0;
            if (yy < MAL_Y || yy >= MAL_Y + MAL_H) continue;
            for (i = xl; i <= xr; i++) {
                if (mal[yy * W + i] == alt_f) { if (!oben && n < 8000) { stx[n] = (short)i; sty[n] = (short)yy; n++; oben = 1; } }
                else oben = 0;
            }
        }
    }
    m_gefuellt++;
    ton(T_STERN);
}
static void bild_speichern_bmp(void)
{
    FILE *f;
    int i, y, nr;
    for (nr = 1; nr < 100; nr++) { sprintf(m_datei, "MALBILD%d.BMP", nr); f = fopen(m_datei, "rb"); if (!f) break; fclose(f); }
    f = fopen(m_datei, "wb");
    if (!f) { m_datei[0] = 0; return; }
    {
        long groesse = 14 + 40 + 1024 + (long)MAL_W * MAL_H;
        unsigned char kopf[54];
        memset(kopf, 0, sizeof kopf);
        kopf[0] = 'B'; kopf[1] = 'M';
        kopf[2] = (unsigned char)groesse; kopf[3] = (unsigned char)(groesse >> 8); kopf[4] = (unsigned char)(groesse >> 16);
        kopf[10] = 54; kopf[11] = 4;                 /* 1078 */
        kopf[14] = 40; kopf[18] = (unsigned char)MAL_W; kopf[22] = (unsigned char)MAL_H;
        kopf[26] = 1; kopf[28] = 8;
        kopf[46] = 0; kopf[47] = 1;                  /* 256 Farben */
        fwrite(kopf, 1, 54, f);
    }
    for (i = 0; i < 256; i++) { fputc(pal[i * 3 + 2] * 255 / 63, f); fputc(pal[i * 3 + 1] * 255 / 63, f); fputc(pal[i * 3] * 255 / 63, f); fputc(0, f); }
    for (y = MAL_Y + MAL_H - 1; y >= MAL_Y; y--) fwrite(mal + y * W, 1, MAL_W, f);   /* 232 ist durch 4 teilbar */
    fclose(f);
}
/* Knoepfe rechts */
static int farbe_x(int i) { return 240 + (i & 1) * 38; }
static int farbe_y(int i) { return 22 + (i / 2) * 18; }
#define KNOPF_NEU_Y 166
#define KNOPF_FERTIG_Y 182

static int malen_tick(const Eingabe *e)
{
    int ok = gedrueckt(e->ok, alt.ok), klickt = 0, i;
    int mx = maus_sicht ? maus_x : m_px, my = maus_sicht ? maus_y : m_py;
    if (kosmo_satz >= 0 && (ok || klick) && kosmo_timer > 15) { stimme_stop(); kosmo_satz = -1; return 0; }
    if (kosmo_satz >= 0 && m_bild < 0) return 0;
    if (m_fertig_t) { if (++m_fertig_t > 150) return 1; return 0; }
    if (m_bild < 0) {   /* Bild aussuchen */
        if (gedrueckt(e->links, alt.links) && m_wahl > 0) { m_wahl--; ton(T_KLICK); }
        if (gedrueckt(e->rechts, alt.rechts) && m_wahl < 2) { m_wahl++; ton(T_KLICK); }
        for (i = 0; i < 3; i++) if (klick && maus_in(16 + i * 100, 60, 88, 80)) { m_wahl = i; ok = 1; }
        if (ok) { ton(T_OK); malbild_neu(m_wahl); }
        return 0;
    }
    /* Pinsel mit Pfeilen (wird schneller, wenn man die Taste haelt) */
    if (e->links || e->rechts || e->hoch || e->runter) {
        int v = m_tempo < 10 ? 1 : m_tempo < 30 ? 2 : 4;
        m_tempo++;
        if (e->links) m_px -= v;
        if (e->rechts) m_px += v;
        if (e->hoch) m_py -= v;
        if (e->runter) m_py += v;
        if (m_px < 0) m_px = 0;
        if (m_px > W - 1) m_px = W - 1;
        if (m_py < 0) m_py = 0;
        if (m_py > H - 1) m_py = H - 1;
        maus_sicht = 0; mx = m_px; my = m_py;
    } else m_tempo = 0;
    if (klick) { klickt = 1; m_px = maus_x; m_py = maus_y; }
    if (ok) klickt = 1;
    /* Farbtasten 1-9 als Abkuerzung */
    if (e->zeichen >= '1' && e->zeichen <= '9') { m_farbe = e->zeichen - '1'; ton(T_KLICK); }
    if (!klickt) return 0;
    for (i = 0; i < 16; i++) if (mx >= farbe_x(i) && mx < farbe_x(i) + 34 && my >= farbe_y(i) && my < farbe_y(i) + 16) { m_farbe = i; ton(T_KLICK); return 0; }
    if (mx >= 240 && my >= KNOPF_NEU_Y && my < KNOPF_NEU_Y + 14) { ton(T_PUFF); malbild_neu(m_bild); return 0; }
    if (mx >= 240 && my >= KNOPF_FERTIG_Y) {
        bild_speichern_bmp();
        m_fertig_t = 1; ton(T_TRUHE); sterne += 5 + (m_gefuellt > 20 ? 5 : m_gefuellt / 4); konfetti(60);
        return 0;                       /* das Lob steht im Kasten; "Richtig!" passt beim Malen nicht */
    }
    if (mx < MAL_W) fuellen(mx, my, MAL_FARBEN[m_farbe]);
    return 0;
}

static void malen_zeichnen(void)
{
    int i, y;
    if (m_bild < 0) {
        station_hg();
        kosmo_zeichnen(290, 176, 1, kosmo_satz >= 0 ? sprecher_mund : 0, kosmo_satz >= 0, 0);
        text_mitte(3, "Ausmalbild", F_GELB, 2);
        text_mitte(36, "Welches Bild möchtest du malen?", F_WEISS, 1);
        for (i = 0; i < 3; i++) {   /* kleine Vorschau: Linienbild verkleinert */
            int x0 = 16 + i * 100, xx, yy;
            static unsigned char klein[3][80 * 62];
            static int fertig;
            if (!fertig) {
                int k;
                for (k = 0; k < 3; k++) { linienbild(k); for (yy = 0; yy < 62; yy++) for (xx = 0; xx < 80; xx++) { int a = fb[(yy * 3) * W + xx * 3] == F_LINIE || fb[(yy * 3 + 1) * W + xx * 3 + 1] == F_LINIE; klein[k][yy * 80 + xx] = (unsigned char)(a ? F_LINIE : F_WEISS); } }
                fertig = 1;
                station_hg();
                kosmo_zeichnen(290, 176, 1, 0, 0, 0);
                text_mitte(3, "Ausmalbild", F_GELB, 2);
                text_mitte(36, "Welches Bild möchtest du malen?", F_WEISS, 1);
            }
            rechteck(x0 - 2, 58, 88, 84, F_LINIE);
            for (yy = 0; yy < 62; yy++) memcpy(fb + (62 + yy) * W + x0 + 2, klein[i] + yy * 80, 80);
            if (i == m_wahl) auswahl_rahmen(x0 - 2, 58, 88, 84);
            text_bei(x0 + 42, 125, i == 0 ? "Rakete" : i == 1 ? "Saturn" : "Luno", F_WEISS, 1);
        }
        if (kosmo_satz >= 0) sprechblase(saetze[kosmo_satz].text, WER_KOSMO, 290, 138, 0);   /* oben, damit die drei Bilder frei bleiben */
        else text_mitte(186, "Bild anklicken  oder  \x1b\x1a Enter", F_SCHNEE2, 1);
        return;
    }
    station_hg();
    for (y = MAL_Y; y < MAL_Y + MAL_H; y++) memcpy(fb + y * W, mal + y * W, MAL_W);
    rechteck(MAL_W, MAL_Y, 2, MAL_H, F_LINIE);
    text(4, 2, "Ausmalbild", F_GELB, 1);
    text(92, 2, "Farbe wählen, dann ins Bild", F_WEISS, 1);
    for (i = 0; i < 16; i++) {
        rechteck(farbe_x(i), farbe_y(i), 34, 16, F_LINIE);
        rechteck(farbe_x(i) + 1, farbe_y(i) + 1, 32, 14, MAL_FARBEN[i]);
        if (i == m_farbe) { rahmen(farbe_x(i) - 1, farbe_y(i) - 1, 36, 18, F_GELB); rahmen(farbe_x(i), farbe_y(i), 34, 16, F_WEISS); }
    }
    r_karte(240, KNOPF_NEU_Y, 74, 14, F_GRAU2); text_bei(277, KNOPF_NEU_Y - 1, "Neu", F_WEISS, 1);
    r_karte(240, KNOPF_FERTIG_Y, 74, 13, F_GRUEN); text_bei(277, KNOPF_FERTIG_Y - 2, "Fertig", F_WEISS, 1);
    /* Pinsel-Zeiger (auch ohne Maus) */
    if (!maus_sicht) {
        int c = MAL_FARBEN[m_farbe];
        linie(m_px - 6, m_py, m_px - 2, m_py, F_LINIE); linie(m_px + 2, m_py, m_px + 6, m_py, F_LINIE);
        linie(m_px, m_py - 6, m_px, m_py - 2, F_LINIE); linie(m_px, m_py + 2, m_px, m_py + 6, F_LINIE);
        fkreis(m_px + 6, m_py - 6, 3, F_LINIE); fkreis(m_px + 6, m_py - 6, 2, c);
    } else if (maus_x < MAL_W) { fkreis(maus_x + 12, maus_y + 2, 3, F_LINIE); fkreis(maus_x + 12, maus_y + 2, 2, MAL_FARBEN[m_farbe]); }
    teilchen_zeichnen();
    if (m_fertig_t) {
        char s[48];
        r_karte(8, 80, 216, 40, F_GRUEN);
        text_bei(116, 84, "So ein schönes Bild!", F_WEISS, 1);
        if (m_datei[0]) { sprintf(s, "gespeichert: %s", m_datei); text_bei(116, 100, s, F_GELB, 1); }
    }
    if (kosmo_satz >= 0 && m_fertig_t) { int w = textbreite(saetze[kosmo_satz].text, 1) + 10; r_karte(W - 20 - w, 130, w, 20, F_WEISS); text_roh(W - 15 - w, 132, saetze[kosmo_satz].text, F_LINIE, 1); }
}

static void malen_auto(Eingabe *e)
{
    static const short ziele[8][2] = {{88, 60}, {88, 120}, {180, 30}, {88, 104}, {60, 170}, {20, 100}, {200, 120}, {120, 190}};
    if (kosmo_satz >= 0) { if (kosmo_timer > 60 && kosmo_timer % 20 == 0) e->ok = 1; return; }
    if (m_fertig_t || ztimer % 25) return;
    if (m_bild < 0) { if (ztimer > 80) e->ok = 1; return; }
    e->maus = 1; e->mknopf = 1;
    if (m_gefuellt < 8 && ztimer < 1200) {          /* nach 20 s auf jeden Fall "Fertig" */
        if ((ztimer / 25) & 1) { e->mx = farbe_x(m_gefuellt * 5 % 16) + 10; e->my = farbe_y(m_gefuellt * 5 % 16) + 8; }
        else { e->mx = ziele[m_gefuellt][0]; e->my = ziele[m_gefuellt][1]; }
    } else { e->mx = 270; e->my = KNOPF_FERTIG_Y + 6; }
}
