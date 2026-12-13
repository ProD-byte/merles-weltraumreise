/* Merles Weltraumreise – Pseudo-3D: Sternenflug, drehende Erdkugel, Boden in Perspektive,
   Rakete von hinten, Zoomen von Figuren. Wird in spiel.c eingebunden (nach hintergrund.c). */

/* ---------- Sternenflug: Sterne kommen aus der Tiefe auf uns zu ---------- */
#define S3_N 140
static float s3_x[S3_N], s3_y[S3_N], s3_z[S3_N];
static int s3_da;
static unsigned long s3_tick;
static float s3_zuf(unsigned *s) { *s = *s * 1103515245u + 12345u; return ((*s >> 8) & 0xFFFF) / 65535.0f; }
/* vx/vy: Fluchtpunkt, tempo: Tiefe pro Tick, schweif 1 = Lichtstreifen */
static void sterne3d(int vx, int vy, float tempo, int schweif)
{
    static unsigned saat = 7;
    int i, schritte;
    if (!s3_da) { for (i = 0; i < S3_N; i++) { s3_x[i] = s3_zuf(&saat) * 2 - 1; s3_y[i] = s3_zuf(&saat) * 2 - 1; s3_z[i] = 0.05f + s3_zuf(&saat); } s3_da = 1; s3_tick = tick_nr; }
    schritte = (int)(tick_nr - s3_tick);
    if (schritte < 0 || schritte > 30) schritte = 1;
    s3_tick = tick_nr;
    for (i = 0; i < S3_N; i++) {
        float z0 = s3_z[i], z1 = z0 - tempo * schritte;
        int x0, y0, x1, y1, c;
        if (z1 < 0.04f) { s3_x[i] = s3_zuf(&saat) * 2 - 1; s3_y[i] = s3_zuf(&saat) * 2 - 1; s3_z[i] = 1.0f; continue; }
        s3_z[i] = z1;
        x1 = vx + (int)(s3_x[i] / z1 * 90); y1 = vy + (int)(s3_y[i] / z1 * 90);
        if (x1 < 0 || x1 >= W || y1 < 0 || y1 >= H) { s3_z[i] = 1.0f; s3_x[i] = s3_zuf(&saat) * 2 - 1; s3_y[i] = s3_zuf(&saat) * 2 - 1; continue; }
        c = z1 < 0.25f ? F_WEISS : z1 < 0.55f ? F_SCHNEE2 : F_SCHNEE3;
        if (schweif) {
            float zl = z1 + tempo * 6;
            x0 = vx + (int)(s3_x[i] / zl * 90); y0 = vy + (int)(s3_y[i] / zl * 90);
            linie(x0, y0, x1, y1, z1 < 0.4f ? F_SCHNEE2 : F_SCHNEE3);
        }
        px(x1, y1, c);
        if (z1 < 0.18f) { px(x1 + 1, y1, c); px(x1, y1 + 1, c); px(x1 + 1, y1 + 1, c); }
    }
}

/* ---------- drehende Erdkugel ---------- */
static unsigned char glob_land[128][256], glob_wolke[128][256];
static int glob_da;
static void glob_bauen(void)
{
    int u, v;
    r_per = 512;
    for (v = 0; v < 128; v++)
        for (u = 0; u < 256; u++) {
            glob_land[v][u] = (unsigned char)fbm(u * 2 + 600, v * 2 + 300, 5, 4);
            glob_wolke[v][u] = (unsigned char)fbm(u * 2 + 90, v * 3 + 40, 5, 4);
        }
    r_per = 0;
    glob_da = 1;
}
/* rot: Drehung (0..1 = einmal herum), gesicht 0..1 = lachendes Gesicht erscheint */
static void globus(int cx, int cy, int r, float rot, float gesicht)
{
    int x, y, du = (int)(rot * 256);
    if (!glob_da) glob_bauen();
    licht_pruefen();
    for (y = -r - 3; y <= r + 3; y++) {
        int yy = cy + y;
        if (yy < 0 || yy >= H) continue;
        for (x = -r - 3; x <= r + 3; x++) {
            int xx = cx + x, d2 = x * x + y * y;
            if (xx < 0 || xx >= W) continue;
            if (d2 > r * r) {
                int tt = (int)sqrtf((float)d2) - r;
                if (tt < 3 && (int)BAYER(xx, yy) > tt * 5 + 2 && x - y < r / 2) px(xx, yy, tt < 2 ? P_BLAU + 5 : P_BLAU + 3);
                continue;
            }
            {
                float nx = (float)x / r, ny = (float)y / r, nz = sqrtf(1.0f - nx * nx - ny * ny + 0.0001f);
                float l = -0.62f * nx - 0.45f * ny + 0.64f * nz;
                int u = ((int)(atan2f(nx, nz) * 40.74f) + du) & 255, v = (int)((asinf(ny > 1 ? 1 : ny < -1 ? -1 : ny) / 3.1416f + 0.5f) * 127);
                int land = glob_land[v][u], wolke = glob_wolke[v][(u + du / 3) & 255], hell = (int)(l * 255), c;
                if (abs(y) > r * 8 / 10 && land > 100) c = rampe(P_WOLKE, 16, 140 + hell / 2, xx, yy);
                else if (land > 146) c = rampe(P_ERDE + 8, 8, 40 + hell * 3 / 4, xx, yy);
                else c = rampe(P_ERDE, 8, 30 + hell * 3 / 4 + (land - 100) / 3, xx, yy);
                if (wolke > 165 && hell > -60) c = rampe(P_WOLKE, 16, 120 + hell / 2 + (wolke - 165), xx, yy);
                if (l < -0.1f) c = (int)BAYER(xx, yy) > 6 ? F_DUNKEL : c;
                if (l < -0.3f) c = F_DUNKEL;
                if (nz < 0.22f && l > 0) c = P_BLAU + 4;
                px(xx, yy, c);
            }
        }
    }
    if (r >= 12) leuchten(cx, cy, r + r / 3 + 4, L_KALT, 1);
    if (gesicht > 0) {
        int k = r / 9 + 1, i;
        fellipse(cx - r / 3, cy - r / 5, k, k + 1, F_LINIE); fellipse(cx + r / 3, cy - r / 5, k, k + 1, F_LINIE);
        px(cx - r / 3, cy - r / 5 - k / 2, F_WEISS); px(cx + r / 3, cy - r / 5 - k / 2, F_WEISS);
        for (i = -r / 3; i <= r / 3; i++) { int yy = cy + r / 6 + (int)((r * r / 9 - i * i) * gesicht / (r + 1)) / 3; px(cx + i, yy, F_LINIE); px(cx + i, yy + 1, F_LINIE); }
        fkreis(cx - r / 2, cy + r / 8, k, F_WANGE); fkreis(cx + r / 2, cy + r / 8, k, F_WANGE);
    }
}

/* ---------- Boden in Perspektive (wie in alten Rennspielen) ---------- */
static unsigned char b3_tex[256][256];
static int b3_art = -1;
static void b3_bauen(int art)
{
    int u, v, i;
    for (v = 0; v < 256; v++)
        for (u = 0; u < 256; u++) {
            int n = fbm(u * 2, v * 2, 5, 3);
            b3_tex[v][u] = (unsigned char)(art == 0 ? 150 + (n - 128) / 3 : 120 + (n - 128) / 2);
        }
    if (art == 0)          /* Krater */
        for (i = 0; i < 40; i++) {
            int kx = rperm[(i * 37 + 3) & 255], ky = rperm[(i * 91 + 11) & 255], kr = 4 + rperm[(i * 13 + 7) & 255] % 14, x, y;
            for (y = -kr - 2; y <= kr + 2; y++)
                for (x = -kr - 2; x <= kr + 2; x++) {
                    int d = x * x + y * y, uu = (kx + x) & 255, vv = (ky + y) & 255, w = b3_tex[vv][uu];
                    if (d <= kr * kr) w = 95 + (x + y) * 30 / kr;
                    else if (d <= (kr + 2) * (kr + 2)) w = 205 - (x + y) * 10 / kr;
                    b3_tex[vv][uu] = (unsigned char)(w < 0 ? 0 : w > 255 ? 255 : w);
                }
        }
    b3_art = art;
}
/* art 0 = Mond, 1 = Wolkendecke; horizont: Bildzeile, kx/kz: Kamera (seitlich / vorwaerts) */
static void boden3d(int art, int horizont, int unten, float kx, float kz)
{
    int x, y;
    if (b3_art != art) b3_bauen(art);
    for (y = horizont + 1; y < unten && y < H; y++) {
        float tiefe = 1800.0f / (float)(y - horizont), schritt = tiefe / 90.0f;
        int nebel = (int)(tiefe / 9), vz = (int)(kz + tiefe) & 255;
        float wx = kx - 160 * schritt;
        for (x = 0; x < W; x++, wx += schritt) {
            int v = b3_tex[vz][(int)wx & 255] - nebel;
            px(x, y, art == 0 ? rampe(P_MOND, 16, v, x, y) : rampe(P_WOLKE, 16, v + 60, x, y));
        }
    }
}

/* ---------- Rakete von hinten (fliegt in die Tiefe) ---------- */
static void rakete_hinten(int cx, int cy, int r, int flamme)
{
    int i;
    licht_pruefen();
    if (flamme) {
        int fr = r / 2 + (int)(tick_nr % 3);
        fkreis(cx, cy, fr + 3, F_ORANGE); fkreis(cx, cy, fr, F_GELB); fkreis(cx, cy, fr / 2, F_WEISS);
        leuchten(cx, cy, r * 2, L_WARM, 2);
    }
    for (i = 0; i < 3; i++) {                     /* drei Flossen */
        float a = i * 2.094f - 1.5708f + 3.1416f;
        int fx = cx + (int)(cosf(a) * r * 1.9f), fy = cy + (int)(sinf(a) * r * 1.9f);
        dlinie(cx + (int)(cosf(a + 0.5f) * r * 0.8f), cy + (int)(sinf(a + 0.5f) * r * 0.8f), fx, fy, F_LINIE);
        dlinie(cx + (int)(cosf(a - 0.5f) * r * 0.8f), cy + (int)(sinf(a - 0.5f) * r * 0.8f), fx, fy, F_LINIE);
        dlinie(cx, cy, fx, fy, F_ROT);
    }
    {   /* Spitze nach vorn (oben) - man sieht sie leicht von unten */
        int y, h = r * 2;
        for (y = 0; y < h; y++) { int w = (r - 1) * (h - y) / h; rechteck(cx - w, cy - y, 2 * w + 1, 1, y > h - h / 3 ? F_ROT : F_WEISS); px(cx - w - 1, cy - y, F_LINIE); px(cx + w + 1, cy - y, F_LINIE); }
        px(cx, cy - h, F_LINIE);
        rechteck(cx - r / 2, cy - h / 2, r / 3 + 1, r / 3 + 1, P_BLAU + 3);           /* Fenster */
    }
    kreislinie(cx, cy, r, F_LINIE);
    fkreis(cx, cy, r - 1, F_WEISS);
    kreislinie(cx, cy, r * 2 / 3, F_ROT);
    fkreis(cx, cy, r / 3 + 1, F_GRAU2);
    fkreis(cx, cy, r / 4, flamme ? F_GELB : F_LINIE);
    kugel_licht(cx, cy, r, 0);
}

/* ---------- Figuren zoomen: erst auf leerem Bild malen, einfangen, dann gross zeichnen ---------- */
static unsigned char z3_buf[W * H];
static int z3_x0, z3_y0, z3_w, z3_h;
static unsigned char z3_rette[W * H];
static void zoom_anfang(void) { memcpy(z3_rette, fb, sizeof z3_rette); memset(fb, TRANSP, (size_t)(W * H)); }
static void zoom_ende(int x0, int y0, int w, int h)
{
    int y;
    z3_x0 = x0; z3_y0 = y0; z3_w = w; z3_h = h;
    for (y = 0; y < h; y++) memcpy(z3_buf + y * w, fb + (y0 + y) * W + x0, (size_t)w);
    memcpy(fb, z3_rette, sizeof z3_rette);
}
/* das Eingefangene mit Faktor s (z.B. 2.5) um cx/cy zeichnen */
static void zoom_zeichnen(int cx, int cy, float s)
{
    int x, y, w = (int)(z3_w * s), h = (int)(z3_h * s), x0 = cx - w / 2, y0 = cy - h / 2;
    if (s <= 0.05f) return;
    for (y = 0; y < h; y++) {
        int yy = y0 + y, sy = (int)(y / s);
        if (yy < 0 || yy >= H || sy >= z3_h) continue;
        for (x = 0; x < w; x++) {
            int xx = x0 + x, sx = (int)(x / s), c;
            if (xx < 0 || xx >= W || sx >= z3_w) continue;
            c = z3_buf[sy * z3_w + sx];
            if (c != TRANSP) fb[yy * W + xx] = (unsigned char)c;
        }
    }
}
