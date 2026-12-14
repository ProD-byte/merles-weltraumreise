/* Merles Weltraumreise – die sieben Etappen (wird in spiel.c eingebunden).
   Ballon und Weltall: Seitenansicht, die Welt zieht von rechts nach links.
   Raketenstart: senkrecht nach oben. Mondlandung: sanft aufsetzen. Mond: zu Fuss mit Mondspruengen. */

enum { O_STERN, O_HERZ, O_VOGEL, O_DRACHE, O_GEWITTER, O_REGENBOGEN, O_PFOTEN, O_FLUGZEUG, O_SATELLIT, O_TANK,
       O_ASTEROID, O_KOMET, O_MOEHRE, O_RING, O_WOLKE, O_KRATER, O_FELS, O_SPUREN, O_HOEHLE };
typedef struct { int typ; float x, y, vx, vy; int weg, t, r; } Obj;
#define MAXO 300
static Obj ob[MAXO];
static int no;
static float kam, laenge, tempo;
static float sx, sy, svx, svy;            /* Merle: Bildschirmposition (Mond: Weltposition sx) */
static int unverw, flamm_t, e_fertig, e_t, ringstuecke, spur_gesagt;
static int countdown, lande_versuche, landung_ok, hoppla_t, pad_x, ruf_halb, ruf_fast, ruf_sterne;
static int e_hilfe;                        /* Ziffer fuer den Countdown */
static float s3h;                          /* Saturn in 3D: Hoehe der Rakete */

static int obj(int typ, float x, float y)
{
    if (no >= MAXO) return -1;
    memset(&ob[no], 0, sizeof ob[no]);
    ob[no].typ = typ; ob[no].x = x; ob[no].y = y; ob[no].t = zuf(1000);
    return no++;
}
/* Sternenbogen: n Sterne in einer Welle */
static void sternbogen(float x, float y, int n, int senkrecht)
{
    int i;
    for (i = 0; i < n; i++) {
        if (senkrecht) obj(O_STERN, x + sinf(i * 0.7f) * 16, y + i * 16);
        else obj(O_STERN, x + i * 16, y - sinf(i * 0.8f) * 12);
    }
}
/* Ballon: Steuerung und Trefferzonen (auch vom Ausweich-Test benutzt) */
#define BAL_HOCH 0.09f          /* Flamme: so stark steigt er */
#define BAL_FALL 0.045f         /* ohne Flamme sinkt er */
#define BAL_VMAX_HOCH 1.5f
#define BAL_VMAX_RUNTER 1.3f
#define BAL_Y_OBEN 42
#define BAL_Y_UNTEN 128
#define VOGEL_WIPP 5.0f         /* so weit schaukeln Voegel auf und ab */
static float bal_trefferradius(int typ) { return typ == O_GEWITTER ? 24.0f : typ == O_DRACHE ? 20.0f : 18.0f; }
static int bal_korb_trifft(int typ, float dx, float oy, float y, float rand)
{
    return typ != O_GEWITTER && fabsf(dx) < 10 + rand && oy > y + 32 - rand && oy < y + 48 + rand;
}
/* Hoehe fuer ein Ballon-Hindernis: oben oder unten, damit immer eine breite Luecke bleibt;
   nur auf "Schwer" manchmal auch in der Mitte */
static float bal_hindernis_y(void)
{
    int z = zuf(stufe == 2 ? 5 : 4);
    if (z == 4) return 78 + zuf(16);
    return z & 1 ? 34 + zuf(20) : 118 + zuf(20);
}
static int ist_hindernis(int t) { return t == O_VOGEL || t == O_DRACHE || t == O_GEWITTER || t == O_FLUGZEUG || t == O_SATELLIT || t == O_ASTEROID || t == O_KOMET; }

/* ---------- Strecken bauen ---------- */
static void etappe_bauen(int n)
{
    float x;
    int i, abst = stufe == 0 ? 150 : stufe == 1 ? 120 : 95;
    int babst = stufe == 0 ? 210 : stufe == 1 ? 170 : 135;   /* Ballon: mehr Platz zum Ausweichen, er ist gross und traege */
    no = 0;
    zz = 777 + n * 131 + stufe * 17;
    switch (n) {
    case E_BALLON:
        laenge = 4300;
        for (x = 400; x < laenge - 200; x += babst + zuf(50)) {
            int z = zuf(10);
            if (z < 5) { int k = obj(O_VOGEL, x, bal_hindernis_y()); if (k >= 0) ob[k].vx = -0.15f - zuff() * 0.1f; }
            else if (z < 7) obj(O_DRACHE, x, bal_hindernis_y());
            else if (z < 9) sternbogen(x, 40 + zuf(80), 4, 0);
            else obj(O_HERZ, x, 40 + zuf(90));
            if (zuf(2)) obj(O_STERN, x + babst / 2, 40 + zuf(100));
        }
        break;
    case E_WOLKEN:
        laenge = 4600;
        for (x = 400; x < laenge - 200; x += babst + 20 + zuf(50)) {
            int z = zuf(10);
            if (z < 4) obj(O_GEWITTER, x, bal_hindernis_y());
            else if (z < 6) { int k = obj(O_VOGEL, x, bal_hindernis_y()); if (k >= 0) ob[k].vx = -0.15f; }
            else sternbogen(x, 40 + zuf(90), 5, 0);
            if (zuf(3) == 0) obj(O_STERN, x + babst / 2, 40 + zuf(100));
        }
        obj(O_REGENBOGEN, 1500, 100);
        obj(O_REGENBOGEN, 3500, 90);
        obj(O_PFOTEN, 1900, 152);          /* tief genug, dass Kosmos Sprechblase die Spuren nicht verdeckt */
        for (i = 0; i < 4; i++) obj(O_STERN, 1890 + i * 14, 56);
        break;
    case E_RAKETE:      /* y = Hoehe */
        laenge = 5200;
        for (x = 300; x < laenge - 200; x += abst - 10 + zuf(50)) {
            float h = x / laenge;
            int z = zuf(10);
            if (z < 5) {
                if (h < 0.3f) { int k = obj(O_VOGEL, 20 + zuf(280), x); if (k >= 0) ob[k].vx = zuf(2) ? 0.5f : -0.5f; }
                else if (h < 0.6f) { int k = obj(O_FLUGZEUG, zuf(2) ? -30 : 350, x); if (k >= 0) ob[k].vx = ob[k].x < 0 ? 0.9f : -0.9f; }
                else obj(O_SATELLIT, 40 + zuf(240), x);
            } else if (z < 8) sternbogen(40 + zuf(220), x, 4, 1);
            else obj(O_TANK, 40 + zuf(240), x);
            if (h < 0.35f && zuf(2)) obj(O_WOLKE, zuf(320), x + 60);
        }
        break;
    case E_WELTALL:
        laenge = 4800;
        for (x = 360; x < laenge - 200; x += abst - 10 + zuf(50)) {
            int z = zuf(10);
            if (z < 6) { int k = obj(O_ASTEROID, x, 30 + zuf(150)); if (k >= 0) { ob[k].r = 7 + zuf(stufe == 0 ? 6 : 10); ob[k].vy = (zuff() - 0.5f) * 0.4f; ob[k].vx = -0.2f; } }
            else if (z < 7) { int k = obj(O_KOMET, x + 300, 20 + zuf(100)); if (k >= 0) { ob[k].vx = -2.2f; ob[k].vy = 0.6f; } }
            else sternbogen(x, 40 + zuf(120), 5, 0);
            if (zuf(2)) obj(O_STERN, x + abst / 2, 30 + zuf(150));
        }
        obj(O_MOEHRE, laenge * 0.45f, 128);
        obj(O_HERZ, laenge * 0.6f, 60);
        break;
    case E_SATURN:
        laenge = 4600;
        for (x = 360; x < laenge - 200; x += abst - 20 + zuf(40)) {
            int z = zuf(10);
            if (z < 4) { int k = obj(O_ASTEROID, x, 30 + zuf(150)); if (k >= 0) { ob[k].r = 6 + zuf(8); ob[k].vy = (zuff() - 0.5f) * 0.6f; ob[k].vx = -0.3f; } }
            else if (z < 8) { int k; for (k = 0; k < 3; k++) obj(O_RING, x + k * 22, 40 + zuf(120)); }
            else sternbogen(x, 40 + zuf(120), 4, 0);
        }
        for (i = 0; i < no; i++)        /* 3D: was zusammen gehoert, fliegt auf gleicher Hoehe */
            if (ob[i].typ != O_ASTEROID) ob[i].t = ob[i].t / 200 * 200 + ((int)(ob[i].x / 120) * 67) % 200;
        break;
    case E_LANDUNG:
        laenge = 1;
        pad_x = 70 + zuf(180);
        for (i = 0; i < 6; i++) obj(O_STERN, 40 + zuf(240), 40 + zuf(90));
        break;
    default:            /* Mond zu Fuss: x = Weltposition */
        laenge = 3200;
        for (x = 300; x < laenge - 250; x += 120 + zuf(80) + (2 - stufe) * 20) {
            int z = zuf(10);
            if (z < 4) { int k = obj(O_KRATER, x, 0); if (k >= 0) ob[k].r = 16 + zuf(stufe == 0 ? 6 : 14); }
            else if (z < 7) { int k = obj(O_FELS, x, 0); if (k >= 0) ob[k].r = 9 + zuf(6); }
            else obj(O_RING, x, 120 + zuf(30));
            if (zuf(2)) obj(O_STERN, x + 60, 110 + zuf(40));
            if (zuf(3) == 0) obj(O_SPUREN, x + 30, 0);
        }
        obj(O_HOEHLE, laenge, 0);
        break;
    }
}

static int mond_boden_y(float wx)
{
    int i, y = mond_y((int)wx);
    for (i = 0; i < no; i++)
        if (ob[i].typ == O_KRATER && wx > ob[i].x - ob[i].r && wx < ob[i].x + ob[i].r) return 230;
    return y;
}

static void etappe_start(int n)
{
    etappe = n; spiel_etappe_nr = n;
    sterne_start = sterne;
    herzen = stufe == 0 ? 5 : stufe == 1 ? 4 : 3;
    kam = 0; e_fertig = 0; e_t = 0; unverw = 0; flamm_t = 0; ringstuecke = 0; spur_gesagt = 0;
    countdown = n == E_RAKETE ? 10 * 50 + 49 : 0;
    lande_versuche = 0; landung_ok = 0; hoppla_t = 0;
    ruf_halb = ruf_fast = 0; ruf_sterne = 0; kosmo_satz = -1;
    tempo = (n == E_RAKETE ? 1.3f : n >= E_WELTALL ? 1.5f : 1.1f) + stufe * 0.25f;
    svx = svy = 0;
    if (n == E_RAKETE) { sx = 272; sy = 92; }
    else if (n == E_LANDUNG) { sx = 160; sy = 30; }
    else if (n == E_MOND) { sx = 60; sy = 168; }
    else { sx = 80; sy = 100; }
    s3h = 0;
    if (n == E_SATURN) sy = 105;
    etappe_bauen(n);
    teilchen_weg();
    musik_wahl(n <= E_BALLON ? 1 : n == E_WOLKEN ? 2 : n == E_RAKETE ? 3 : n == E_SATURN ? 5 : n == E_MOND ? 6 : 4);
    musik_lautstaerke(n == E_RAKETE ? 60 : 85);
    pal_hell = 64;
    wechsel(Z_ETAPPE);
}

static float etappe_fortschritt(void)
{
    if (etappe == E_LANDUNG) return landung_ok ? 1.0f : 0.5f;
    if (etappe == E_MOND) return sx / laenge;
    return kam / laenge;
}
static void autsch_merle(void)
{
    if (unverw > 0 || e_fertig) return;
    herzen--; autsch++; spiel_treffer++;
    if (spiel_auto && herzen < 1) herzen = 1;          /* Autopilot (nur Tests) faellt nicht heraus */
    unverw = 110;
    ton(T_AUTSCH);
    glitzer((int)sx, (int)sy, 8);
    if (herzen <= 0) { ton(T_SCHADE); wechsel(Z_SCHADE); musik_lautstaerke(40); return; }
    if (kosmo_satz < 0) kosmo_sagt(SZ_MUT_AUTSCH);
}
static void einsammeln(Obj *o, int px_, int py_)
{
    o->weg = 1;
    switch (o->typ) {
    case O_STERN: sterne++; ton(T_STERN); glitzer(px_, py_, 4); break;
    case O_HERZ: if (herzen < 6) herzen++; ton(T_HERZ); glitzer(px_, py_, 8); break;
    case O_TANK: sterne += 3; ton(T_OK); glitzer(px_, py_, 8); break;
    case O_RING: sterne += 2; ringstuecke++; ton(T_RING); glitzer(px_, py_, 10); break;
    case O_MOEHRE: sterne += 3; ton(T_OK); break;
    case O_REGENBOGEN: sterne += 5; ton(T_TRUHE); konfetti(30); break;
    default: break;
    }
}
/* Kosmo feuert an */
static void ruf_regie(void)
{
    float f = etappe_fortschritt();
    if (e_t == 50 && kosmo_satz < 0) kosmo_sagt(SZ_MUT_START);
    if (!ruf_halb && f > 0.5f && kosmo_satz < 0 && etappe != E_LANDUNG) { ruf_halb = 1; kosmo_sagt(SZ_MUT_HAELFTE); }
    if (!ruf_fast && f > 0.85f && kosmo_satz < 0 && etappe != E_LANDUNG) { ruf_fast = 1; kosmo_sagt(SZ_MUT_FAST); }
    if (sterne - sterne_start >= ruf_sterne + 15 && kosmo_satz < 0) { ruf_sterne = sterne - sterne_start; kosmo_sagt(SZ_MUT_SUPER); }
}

/* ---------- Spielerbewegung ---------- */
static void ballon_bewegen(const Eingabe *e)
{
    if (e->hoch || e->ok) {
        svy -= BAL_HOCH;
        if (flamm_t <= 0) { ton(T_FLAMME); flamm_t = 26; }
    } else svy += BAL_FALL;
    if (flamm_t > 0) flamm_t--;
    if (svy < -BAL_VMAX_HOCH) svy = -BAL_VMAX_HOCH;
    if (svy > BAL_VMAX_RUNTER) svy = BAL_VMAX_RUNTER;
    if (e->runter) svy += 0.04f;
    sy += svy;
    if (sy < BAL_Y_OBEN) { sy = BAL_Y_OBEN; svy = 0; }      /* Ballon bleibt ganz unter der Anzeige */
    if (sy > BAL_Y_UNTEN) { sy = BAL_Y_UNTEN; svy = 0; }
    if (e->links) sx -= 1.2f;
    if (e->rechts) sx += 1.2f;
    if (sx < 30) sx = 30;
    if (sx > 230) sx = 230;
}
static void rakete_bewegen(const Eingabe *e, float v, float x0, float x1, float y0, float y1)
{
    if (e->links) sx -= v;
    if (e->rechts) sx += v;
    if (e->hoch) sy -= v;
    if (e->runter) sy += v;
    if (sx < x0) sx = x0;
    if (sx > x1) sx = x1;
    if (sy < y0) sy = y0;
    if (sy > y1) sy = y1;
}

/* ---------- Saturn-Etappe in 3D: hinter der Rakete her ----------
   Die Strecke ist dieselbe wie in der Seitenansicht: o->x ist die Tiefe, o->y die Seite links/rechts,
   die Hoehe kommt aus o->t. Merle steuert mit allen vier Pfeilen (sy = seitlich, s3h = Hoehe). */
#define D3_VORN 40.0f                      /* so weit vor der Kamera fliegt die Rakete */
#define D3_D0 70.0f
static float d3_seite(float y) { return (y - 105) / 75.0f; }
static float d3_hoehe(const Obj *o) { return ((o->t % 200) - 100) / 125.0f; }
static int d3_bx(float seite, float z) { return 160 + (int)(seite * 120 / z); }
static int d3_by(float hoehe, float z) { return 104 + (int)(hoehe * 64 / z); }
static void saturn3d_tick(const Eingabe *e)
{
    int i;
    float ps = d3_seite(sy), ph = s3h;
    kam += tempo;
    if (e->links) sy -= 1.7f;
    if (e->rechts) sy += 1.7f;
    if (e->hoch) s3h -= 0.022f;
    if (e->runter) s3h += 0.022f;
    if (sy < 30) sy = 30;
    if (sy > 180) sy = 180;
    if (s3h < -0.8f) s3h = -0.8f;
    if (s3h > 0.8f) s3h = 0.8f;
    for (i = 0; i < no; i++) {
        Obj *o = &ob[i];
        float d, ds, dh;
        if (o->weg) continue;
        o->y += o->vy * 0.5f;
        if (o->y < 30 || o->y > 180) o->vy = -o->vy;
        d = o->x - kam - D3_VORN;
        if (d > tempo * 0.5f || d < -tempo * 0.5f - 0.01f) continue;       /* nur im Moment des Vorbeiflugs */
        ds = d3_seite(o->y) - ps; dh = d3_hoehe(o) - ph;
        if (ist_hindernis(o->typ)) { float rr = (o->r + 4) / 70.0f; if (ds * ds + dh * dh < rr * rr) autsch_merle(); }
        else if (ds * ds + dh * dh < 0.26f * 0.26f) einsammeln(o, d3_bx(d3_seite(o->y), 1), d3_by(d3_hoehe(o), 1));
    }
    if (!spur_gesagt && kam > laenge * 0.88f) { spur_gesagt = 1; kosmo_sagt(SZ_SPUR_MOND); }
    if (kam >= laenge) { e_fertig = 1; ton(T_ZIEL); }
}
static void saturn3d_zeichnen(int blink)
{
    int i;
    float f = kam / laenge;
    weltraum_hg(kam * 0.2f);
    sterne3d(160, 104, tempo * 0.004f, 1);
    saturn_zeichnen(160, 92, 10 + (int)(f * f * 60), 0.0f, -1, 0);          /* das Ziel wird immer groesser */
    for (i = no - 1; i >= 0; i--) {                                         /* von hinten nach vorn malen */
        Obj *o = &ob[i];
        float d = o->x - kam - D3_VORN, z, sk;
        int x, y;
        if (o->weg || d < -D3_D0 * 0.7f || d > 700) continue;
        z = (d + D3_D0) / D3_D0; sk = 1.0f / z;
        x = d3_bx(d3_seite(o->y), z); y = d3_by(d3_hoehe(o), z);
        switch (o->typ) {
        case O_ASTEROID: asteroid_zeichnen(x, y, (int)(o->r * 1.6f * sk), (int)tick_nr + o->t); break;
        case O_RING: {
            int rx = (int)(14 * sk) + 1, ry = (int)(6 * sk) + 1;
            fellipse(x, y, rx + 1, ry + 1, F_LINIE); fellipse(x, y, rx, ry, P_EIS + 4);
            if (rx > 3) { fellipse(x, y, rx - 2, ry - 2 > 0 ? ry - 2 : 1, P_EIS + 7); fellipse(x, y, rx * 2 / 3, ry / 2, F_DUNKEL); }
            if (((tick_nr + o->t) % 30) < 6) leuchten(x, y, rx + 4, L_HELL, 1);
            break;
        }
        case O_STERN: {
            int k = (int)(7 * sk) + 1;
            linie(x - k, y, x + k, y, F_GELB); linie(x, y - k, x, y + k, F_GELB);
            fkreis(x, y, k / 2, F_GELB); px(x, y, F_WEISS);
            if (k > 3) leuchten(x, y, k + 3, L_WARM, 1);
            break;
        }
        default: break;
        }
    }
    if (!blink) {
        int bx = d3_bx(d3_seite(sy), 1), by = d3_by(s3h, 1);
        schatten_weich(bx, by + 30, 10, 2);
        rakete_hinten(bx, by, 12, 1);
    }
}

/* ---------- Takt ---------- */
static int etappe_tick(const Eingabe *e)
{
    int i;
    e_t++;
    if (unverw > 0) unverw--;
    kosmo_tick();
    ruf_regie();
    if (e_fertig) {
        if (++e_fertig > 100) { wechsel(Z_GESCHAFFT); ton(T_TRUHE); musik_lautstaerke(70); }
        if (etappe != E_LANDUNG && etappe != E_MOND) sx += 2;
        return 0;
    }
    switch (etappe) {
    case E_BALLON: case E_WOLKEN:
        kam += tempo;
        ballon_bewegen(e);
        for (i = 0; i < no; i++) {
            Obj *o = &ob[i];
            float ox, oy, dx, dy;
            if (o->weg) continue;
            o->x += o->vx;
            ox = o->x - kam; oy = o->y;
            if (o->typ == O_VOGEL) oy += sinf((e_t + o->t) * 0.05f) * VOGEL_WIPP;
            if (o->typ == O_DRACHE) oy += sinf((e_t + o->t) * 0.03f) * 8;
            if (ox < -80 || ox > W + 40) continue;
            dx = ox - sx; dy = oy - sy;
            if (o->typ == O_PFOTEN && !spur_gesagt && ox < 240) { spur_gesagt = 1; kosmo_sagt(SZ_SPUR_PFOTEN); }
            if (o->typ == O_MOEHRE && !spur_gesagt && ox < 290) { spur_gesagt = 1; kosmo_sagt(SZ_SPUR_MOEHRE); }   /* sagen, solange man sie noch sieht */
            if (ist_hindernis(o->typ)) {
                float r = bal_trefferradius(o->typ);
                if (dx * dx + dy * dy < r * r || bal_korb_trifft(o->typ, dx, oy, sy, 0)) autsch_merle();
            } else if (o->typ == O_REGENBOGEN) {
                if (fabsf(dx) < 6 && dy < 40 && dy > -60) einsammeln(o, (int)sx, (int)sy);
            } else if (o->typ != O_PFOTEN && o->typ != O_WOLKE) {
                if ((dx * dx + dy * dy < 24 * 24) || (fabsf(dx) < 14 && oy > sy + 28 && oy < sy + 54)) einsammeln(o, (int)ox, (int)oy);
            }
        }
        if (kam >= laenge) { e_fertig = 1; ton(T_ZIEL); }
        break;

    case E_RAKETE:
        if (countdown > 0) {
            if (countdown == 10 * 50 + 49) kosmo_sagt(SZ_COUNTDOWN);
            countdown--;
            if (countdown % 50 == 49 && countdown > 49) ton(T_PIEP);
            if (countdown == 0) { ton(T_START); kam = 0; }
            if (countdown < 160 && (countdown & 1)) { float a = zuff() * 3.1416f; teilchen(272 + cosf(a) * 20, 118, cosf(a) * (1.2f + zuff()), -0.3f - zuff() * 0.6f, P_WOLKE + 12, 70 + zuf(40), 5); }
            if (countdown < 100) { int k; for (k = 0; k < 3; k++) teilchen(sx - 8 + zuf(16), sy + 20, (zuff() - 0.5f) * 2, 0.5f + zuff(), P_FEUER + 8 + zuf(8), 30, 1); }
            break;
        }
        kam += tempo * (e_t < 200 ? 1.0f : 1.0f);
        rakete_bewegen(e, 1.6f, 20, 300, 60, 170);
        if (e_t % 40 == 0) ton(T_DUESE);
        for (i = 0; i < no; i++) {
            Obj *o = &ob[i];
            float oy, dx, dy;
            if (o->weg) continue;
            o->x += o->vx;
            if (o->x < -40) o->x += 380; else if (o->x > 360) o->x -= 380;
            oy = 150 - (o->y - kam);
            if (oy < -40 || oy > H + 40) continue;
            dx = o->x - sx; dy = oy - sy;
            if (ist_hindernis(o->typ)) { float r = o->typ == O_SATELLIT ? 22 : o->typ == O_FLUGZEUG ? 18 : 12; if (dx * dx * 0.6f + dy * dy < r * r) autsch_merle(); }
            else if (o->typ != O_WOLKE && dx * dx + dy * dy < 16 * 16) einsammeln(o, (int)o->x, (int)oy);
        }
        if (kam >= laenge) { e_fertig = 1; ton(T_ZIEL); }
        break;

    case E_SATURN:
        saturn3d_tick(e);
        break;
    case E_WELTALL:
        kam += tempo;
        rakete_bewegen(e, 1.6f, 24, 250, 26, 184);
        for (i = 0; i < no; i++) {
            Obj *o = &ob[i];
            float ox, dx, dy;
            if (o->weg) continue;
            o->x += o->vx; o->y += o->vy;
            if (o->y < 20 || o->y > 190) o->vy = -o->vy;
            ox = o->x - kam;
            if (ox < -60 || ox > W + 60) continue;
            dx = ox - sx; dy = o->y - sy;
            if (ist_hindernis(o->typ)) { float r = o->typ == O_KOMET ? 9 : o->r + 6; if (dx * dx * 0.5f + dy * dy < r * r) autsch_merle(); }
            else if (dx * dx * 0.5f + dy * dy < 15 * 15) einsammeln(o, (int)ox, (int)o->y);
        }
        if (etappe == E_SATURN && !spur_gesagt && kam > laenge * 0.88f) { spur_gesagt = 1; kosmo_sagt(SZ_SPUR_MOND); }
        if (kam >= laenge) { e_fertig = 1; ton(T_ZIEL); }
        break;

    case E_LANDUNG: {
        float g = (stufe == 0 ? 0.008f : 0.010f) * (lande_versuche >= 2 ? 0.7f : 1.0f), grenze = stufe == 0 ? 1.1f : stufe == 1 ? 0.95f : 0.8f;
        int gy;
        if (hoppla_t > 0) { if (--hoppla_t == 0) { sx = 160; sy = 30; svx = svy = 0; } break; }
        if (landung_ok) { if (++landung_ok > 90) e_fertig = 1; break; }
        svy += g;
        if (e->hoch || e->ok) { svy -= 0.028f; if (e_t % 20 == 0) ton(T_DUESE); teilchen(sx + (zuff() - 0.5f) * 4, sy + 18, (zuff() - 0.5f), 1.5f, P_FEUER + 8 + zuf(8), 14, 1);
            if (sy > 110 && (e_t & 1)) { float d = zuf(2) ? 1.0f : -1.0f; teilchen(sx + d * 6, 168, d * (0.8f + zuff() * 1.5f), -0.4f - zuff() * 0.6f, P_MOND + 9 + zuf(5), 40, 6); } }
        if (e->links) svx -= 0.02f;
        if (e->rechts) svx += 0.02f;
        svx *= 0.985f;
        if (svy < -1.2f) svy = -1.2f;
        sx += svx; sy += svy;
        if (sx < 16) { sx = 16; svx = 0; }
        if (sx > 304) { sx = 304; svx = 0; }
        if (sy < 14) { sy = 14; svy = 0; }
        for (i = 0; i < no; i++) {
            Obj *o = &ob[i];
            float dx = o->x - sx, dy = o->y - sy;
            if (!o->weg && dx * dx + dy * dy < 14 * 14) einsammeln(o, (int)o->x, (int)o->y);
        }
        gy = 170;
        if (sy + 16 >= gy) {
            sy = (float)(gy - 16);
            if (svy <= grenze && fabsf(sx - pad_x) < 24) {
                landung_ok = 1; ton(T_ZIEL); kosmo_sagt(SZ_LANDUNG_GUT); sterne += 5; konfetti(20);
            } else {
                int k;
                lande_versuche++; hoppla_t = 120; ton(T_PUFF);
                for (k = 0; k < 30; k++) teilchen(sx, sy + 14, (zuff() - 0.5f) * 3, -zuff() * 2, P_MOND + 8 + zuf(6), 40, 0);
                kosmo_sagt(SZ_LANDUNG_HOPPLA);
            }
            svy = 0; svx = 0;
        }
        break;
    }

    default: {          /* Mond zu Fuss */
        float v = stufe == 0 ? 1.1f : 1.3f, alt_x = sx;
        int gy, auf_boden;
        if (e->links) sx -= v;
        if (e->rechts) sx += v;
        if (sx < 20) sx = 20;
        gy = mond_boden_y(sx);
        /* Felsen: von der Seite blockieren, oben kann man stehen */
        for (i = 0; i < no; i++) {
            Obj *o = &ob[i];
            if (o->typ != O_FELS) continue;
            if (sx > o->x - o->r - 4 && sx < o->x + o->r + 4) {
                int top = 168 - o->r - 4;
                if (sy <= top + 1) { if (gy > top) gy = top; }
                else sx = alt_x;
            }
        }
        auf_boden = sy >= gy - 0.5f && svy >= 0;
        if ((gedrueckt(e->hoch, alt.hoch) || gedrueckt(e->ok, alt.ok)) && auf_boden && sy < 175) { svy = -3.0f; ton(T_SPRUNG); }
        svy += 0.075f;
        sy += svy;
        if (sy >= gy && gy < 200) { sy = (float)gy; svy = 0; }
        if (sy > 205) {     /* in den Krater geplumpst */
            for (i = 0; i < no; i++) if (ob[i].typ == O_KRATER && sx > ob[i].x - ob[i].r - 2 && sx < ob[i].x + ob[i].r + 2) sx = ob[i].x - ob[i].r - 14;
            sy = 168; svy = 0;
            autsch_merle();
        }
        kam = sx - 100;
        if (kam < 0) kam = 0;
        if (kam > laenge - 180) kam = laenge - 180;
        for (i = 0; i < no; i++) {
            Obj *o = &ob[i];
            float dx, dy;
            if (o->weg || (o->typ != O_RING && o->typ != O_STERN)) continue;
            dx = o->x - sx; dy = o->y - (sy - 16);
            if (dx * dx + dy * dy < 16 * 16) einsammeln(o, (int)(o->x - kam), (int)o->y);
        }
        if (sx >= laenge - 10) { e_fertig = 1; ton(T_ZIEL); }
        if (e_t % 60 == 0 && e_t > 600 && !spur_gesagt && sx > laenge * 0.7f) spur_gesagt = 1;
        break;
    }
    }
    return 0;
}

/* ---------- Zeichnen ---------- */
static void hud(void)
{
    char s[24];
    int i, bw = 120, f;
    rechteck(0, 0, W, 17, F_LINIE);
    bild(&D_STERN, 4, 4);
    sprintf(s, "%d", sterne);
    text_roh(16, 1, s, F_GELB, 1);
    for (i = 0; i < herzen && i < 6; i++) bild(&D_HERZ, 56 + i * 11, 5);
    if (etappe == E_SATURN || etappe == E_MOND) {
        ringstueck_zeichnen(276, 9);
        sprintf(s, "%d", ringstuecke);
        text_roh(286, 1, s, P_EIS + 7, 1);
    }
    f = (int)(etappe_fortschritt() * bw);
    if (f > bw) f = bw;
    rechteck(130, 6, bw + 2, 6, F_GRAU2);
    rechteck(131, 7, f, 4, F_HELLGRUEN);
    bild(&D_KOPF, 126 + f, 4);
}
static void obj_zeichnen_seite(void)
{
    int i;
    for (i = 0; i < no; i++) {
        Obj *o = &ob[i];
        int x = (int)(o->x - kam), y = (int)o->y;
        if (o->weg || x < -90 || x > W + 90) continue;
        switch (o->typ) {
        case O_STERN: {
            int yy = y + (int)(sinf((tick_nr + o->t) * 0.08f) * 2);
            if (((tick_nr + o->t) % 50) < 8) leuchten(x, yy, 7, L_HELL, 1);
            bild(&D_STERN, x - 4, yy - 5);
            break;
        }
        case O_HERZ: bild(&D_HERZ, x - 4, y - 4 + (int)(sinf((tick_nr + o->t) * 0.08f) * 2)); break;
        case O_VOGEL: vogel_zeichnen(x, y + (int)(sinf((e_t + o->t) * 0.05f) * VOGEL_WIPP), 1); break;
        case O_DRACHE: drache_zeichnen(x, y + (int)(sinf((e_t + o->t) * 0.03f) * 8), 200); break;
        case O_GEWITTER:
            wolke_var(x, y, 64, 1, o->t);
            if (((tick_nr + o->t) % 90) < 8) blitz_zeichnen(x - 4, y + 12);
            break;
        case O_REGENBOGEN: {
            static const int rb[6] = {F_ROT, F_ORANGE, F_GELB, F_HELLGRUEN, F_BLAU, F_LILA};
            int k, a;
            for (a = -56; a <= 56; a++) for (k = 0; k <= 56; k++) {   /* jedes Pixel: geschlossene Farbbaender */
                int d = (int)sqrtf((float)(a * a + k * k)), band = (56 - d) / 3;
                if (d <= 56 && band >= 0 && band < 6) px(x + a, y + 40 - k, rb[band]);
            }
            break;
        }
        case O_PFOTEN: {
            int k;
            wolke_zeichnen(x, y, 80, 0);
            for (k = 0; k < 4; k++) {   /* grosse Hasenpfoten: Ballen und drei Zehen */
                int fx = x - 27 + k * 18, fy = y - 8 + (k & 1) * 6;
                fellipse(fx, fy + 2, 4, 5, F_GRAU2); fellipse(fx, fy + 3, 3, 3, F_GRAU);
                fkreis(fx - 4, fy - 5, 2, F_GRAU2); fkreis(fx, fy - 7, 2, F_GRAU2); fkreis(fx + 4, fy - 5, 2, F_GRAU2);
            }
            break;
        }
        case O_ASTEROID: asteroid_zeichnen(x, y, o->r, (int)tick_nr + o->t); break;
        case O_KOMET: komet_zeichnen(x, y); break;
        case O_MOEHRE: moehre_zeichnen(x, y + (int)(sinf(tick_nr * 0.05f) * 3)); break;
        case O_RING: ringstueck_zeichnen(x, y + (int)(sinf((tick_nr + o->t) * 0.06f) * 2)); break;
        default: break;
        }
    }
}
static void obj_zeichnen_senkrecht(void)
{
    int i;
    for (i = 0; i < no; i++) {
        Obj *o = &ob[i];
        int x = (int)o->x, y = (int)(150 - (o->y - kam));
        if (o->weg || y < -40 || y > H + 40) continue;
        switch (o->typ) {
        case O_STERN: bild(&D_STERN, x - 4, y - 5); break;
        case O_VOGEL: vogel_zeichnen(x, y, o->vx > 0 ? 0 : 1); break;
        case O_FLUGZEUG: flugzeug_zeichnen(x, y, o->vx < 0); break;
        case O_SATELLIT: satellit_zeichnen(x, y); break;
        case O_TANK: rechteck(x - 5, y - 7, 10, 14, F_LINIE); rechteck(x - 4, y - 6, 8, 12, F_ROT); rechteck(x - 2, y - 9, 4, 3, F_GRAU); text_roh(x - 3, y - 7, "+", F_WEISS, 1); break;
        case O_WOLKE: wolke_var(x, y, 40 + (o->t & 3) * 10, 0, o->t >> 2); break;
        default: break;
        }
    }
}
static void mond_boden_zeichnen(void)
{
    int x, i;
    for (i = 0; i < no; i++) {
        Obj *o = &ob[i];
        int cx = (int)(o->x - kam);
        if (cx < -80 || cx > W + 80) continue;
        if (o->typ == O_KRATER) {          /* Spalte im Mondboden: helle linke Wand, dunkle rechte, schwarze Tiefe */
            int r = o->r, y;
            for (x = -r - 6; x <= r + 6; x++) {
                int top = mond_y((int)o->x + x), ax = abs(x);
                if (ax <= r) {
                    for (y = top; y < H; y++) {
                        int tief = y - top, c, rand = r - tief / 3;
                        if (rand < 3) rand = 3;
                        if (ax > rand) c = x < 0 ? P_MOND + 7 : P_MOND + 3;        /* Waende */
                        else if (tief < 4) c = P_MOND + 2;
                        else c = F_LINIE;
                        if (ax == rand || ax == rand + 1) c = x < 0 ? P_MOND + 5 : F_LINIE;
                        px(cx + x, y, c);
                    }
                    px(cx + x, top, F_LINIE);
                } else {                                    /* aufgeworfener Rand */
                    int h = 3 - (ax - r) / 2;
                    for (y = top - h; y < top + 1; y++) px(cx + x, y, x < 0 ? P_MOND + 13 : P_MOND + 9);
                    px(cx + x, top - h - 1, F_LINIE);
                }
            }
        } else if (o->typ == O_FELS) {
            int r = o->r;
            oval(cx, 168 - r / 2, r + 2, r, F_LINIE, P_MOND + 9);
            fellipse(cx - 2, 168 - r / 2 - 3, r - 3, r / 2, P_MOND + 11);
            px(cx - r / 2, 168 - r, P_MOND + 14); px(cx + 2, 168 - r / 2, P_MOND + 7);
            ellipse_licht(cx, 168 - r / 2, r + 2, r);
            schatten_weich(cx + r / 2, 170, r + 4, 3);
        } else if (o->typ == O_SPUREN) {
            int k;
            for (k = 0; k < 4; k++) { fellipse(cx + k * 12, 172 + (k & 1) * 3, 3, 1, P_MOND + 5); fellipse(cx + k * 12 + 5, 171 + (k & 1) * 3, 1, 1, P_MOND + 5); }
        } else if (o->typ == O_HOEHLE) {
            fellipse(cx + 30, 168, 50, 46, P_MOND + 6);
            fellipse(cx + 30, 160, 44, 38, P_MOND + 8);
            ellipse_licht(cx + 30, 160, 50, 44);
            fellipse(cx + 10, 160, 16, 22, F_LINIE);
            leuchten(cx + 10, 156, 14, L_WARM, 1);
            rechteck(cx - 6, 160, 33, 9, F_LINIE);
            {   /* Luno lugt mit den Ohren heraus */
                int o2 = (int)(fabsf(sinf(tick_nr * 0.04f)) * 4);
                fellipse(cx + 6, 142 - o2, 2, 7, F_WEISS); fellipse(cx + 14, 143 - o2, 2, 7, F_WEISS);
                px(cx + 6, 140 - o2, F_ROSA); px(cx + 14, 141 - o2, F_ROSA);
            }
            if ((tick_nr / 10) % 6 == 0) glitzer(cx + 10, 150, 2);
        }
    }
}

static void etappe_zeichnen(void)
{
    int blink = unverw > 0 && (unverw / 4) & 1;
    float t = (float)tick_nr;
    switch (etappe) {
    case E_BALLON: case E_WOLKEN:
        if (etappe == E_BALLON) dorf_hg(kam); else wolken_hg(kam);
        obj_zeichnen_seite();
        if (!blink) ballon_zeichnen((int)sx, (int)sy, flamm_t > 12, 0);
        break;
    case E_RAKETE: {
        float h = kam / laenge;
        if (countdown > 0) {
            char s[16];
            berg_hg(266);
            rakete_zeichnen(272, 92, 0, countdown < 100 ? 2 : 0, 1);
            teilchen_zeichnen();
            if (countdown >= 50) sprintf(s, "%d", countdown / 50); else strcpy(s, "Start!");
            text_mitte(110, s, (tick_nr / 6) & 1 ? F_GELB : F_WEISS, countdown >= 50 ? 4 : 3);
            hud();
            ruf_sx = 272; ruf_sy = 92;      /* beide sitzen schon in der Rakete */
            kosmo_ruf_zeichnen();
            return;
        }
        if (h > 1) h = 1;
        if (kam < 330) berg_hg_dy(266, (int)(kam * 0.8f));
        else { weltall_farben(); himmel_farben((int)(10 * (1 - h)), (int)(22 * (1 - h)) + 1, (int)(50 * (1 - h)) + 3, (int)(40 * (1 - h)) + 3, (int)(52 * (1 - h)) + 3, (int)(63 * (1 - h)) + 10 > 63 ? 63 : (int)(63 * (1 - h)) + 10); himmel_zeichnen(H); }
        if (h > 0.3f) sternenhimmel(0, kam, H, h > 0.6f ? 64 : 32);
        if (kam > 200 && kam < 1400) { int i; for (i = 0; i < 5; i++) { int y = (int)(kam * 0.5f + i * 97) % 300 - 60; wolke_var((i * 83 + 40) % 360 - 20, y, i & 1 ? 84 : 60, 0, i * 3 + 1); } }
        if (h > 0.8f) erde_zeichnen(160, 300 - (int)((h - 0.8f) * 300), 120);
        obj_zeichnen_senkrecht();
        if (!blink) rakete_zeichnen((int)sx, (int)sy, 0, 2, 0);
        break;
    }
    case E_SATURN:
        saturn3d_zeichnen(blink);
        break;
    case E_WELTALL:
        weltraum_hg(kam);
        sterne3d(330, 104, 0.004f, 0);                       /* Sterne kommen aus der Tiefe vorne rechts */
        erde_zeichnen(300 - (int)(kam * 0.02f), 170, 60);
        obj_zeichnen_seite();
        if (!blink) rakete_zeichnen((int)sx, (int)sy, 1, 1, 0);
        break;
    case E_LANDUNG: {
        int x;
        mond_himmel(0);
        ebene_zeichnen(2, 0, 0);
        for (x = pad_x - 30; x <= pad_x + 30; x++) { int y; for (y = 168; y < 174; y++) px(x, y, rampe(P_MOND, 16, 150 - (y - 168) * 10, x, y)); }
        rechteck(pad_x - 24, 168, 49, 3, F_GELB);
        rechteck(pad_x - 24, 171, 49, 2, F_LINIE);
        vlinie(pad_x - 24, 150, 168, F_GRAU); vlinie(pad_x + 24, 150, 168, F_GRAU);
        rechteck(pad_x - 23, 150, 8, 5, (tick_nr / 15) & 1 ? F_ROT : F_WEISS); rechteck(pad_x + 25, 150, 8, 5, (tick_nr / 15) & 1 ? F_WEISS : F_ROT);
        if (!landung_ok) for (x = 0; x < 3; x++) { int yy = 120 + (int)((tick_nr * 0.5f + x * 12)) % 40; text_roh(pad_x - 4, yy, "\x19", F_GELB, 1); }
        obj_zeichnen_seite();
        if (landung_ok) {      /* gelandet: grosse Rakete, Merle und Kosmo sind ausgestiegen */
            rk_fenster_leer = 1; rakete_zeichnen((int)sx, (int)sy - 16, 0, 0, 1); rk_fenster_leer = 0;
            kosmo_zeichnen((int)sx - 34, 170, 1, 2, 0, 1);
        } else if (hoppla_t == 0 || hoppla_t > 100) rakete_zeichnen((int)sx, (int)sy, 0, (jetzt.hoch || jetzt.ok) ? 2 : 0, 0);
        if (hoppla_t > 0 && hoppla_t <= 100) text_mitte(80, "Hoppla! Nochmal!", F_ORANGE, 2);
        if (landung_ok) { merle_astronaut((int)sx + 22, 170, 4, 0); text_mitte(80, "Gelandet!", F_GELB, 2); }
        {   /* Tempo-Anzeige */
            float grenze = stufe == 0 ? 1.1f : stufe == 1 ? 0.95f : 0.8f;
            int v = (int)(svy * 30), gz = (int)(grenze * 30);
            /* unterhalb von Kosmos Sprechblase */
            rechteck(6, 62, 14, 92, F_LINIE);
            rechteck(7, 63, 12, 90, F_GRAU2);
            rechteck(7, 63 + 45, 12, gz, F_GRUEN);
            rechteck(7, 63 + 45 + gz, 12, 45 - gz, F_ROT);
            if (v > 44) v = 44;
            if (v < -44) v = -44;
            rechteck(4, 63 + 45 + v, 18, 2, F_WEISS);
            text_roh(4, 156, "Tempo", F_WEISS, 1);
        }
        break;
    }
    default:
        mond_hg(kam);
        mond_boden_zeichnen();
        {   /* Merles Fahne mit Herz am Start, weht im Mondwind */
            int fx = 150 - (int)kam, fy = mond_y(150), k;
            if (fx > -30 && fx < W + 10) {
                vlinie(fx, fy - 40, fy, F_LINIE); vlinie(fx + 1, fy - 40, fy, F_GRAU);
                for (k = 0; k < 24; k++) { int w = (int)(sinf(t * 0.12f + k * 0.35f) * 2); vlinie(fx + 2 + k, fy - 40 + w, fy - 24 + w, k == 23 ? F_LINIE : F_PINK); px(fx + 2 + k, fy - 40 + w, F_LINIE); px(fx + 2 + k, fy - 24 + w, F_LINIE); }
                bild(&D_HERZ, fx + 10, fy - 36 + (int)(sinf(t * 0.12f + 3) * 2));
                fkreis(fx + 1, fy - 41, 1, F_GELB);
            }
        }
        {   /* Fussspuren hinter Merle */
            static int spur_x[24], spur_n;
            int k;
            if (sy >= 167 && (jetzt.links || jetzt.rechts) && (int)t % 14 == 0) { spur_x[spur_n % 24] = (int)sx - 10 + (spur_n & 1) * 4; spur_n++; }
            if (e_t < 2) spur_n = 0;
            for (k = 0; k < 24 && k < spur_n; k++) { int x = spur_x[k] - (int)kam; if (x > -4 && x < W + 4) fellipse(x, mond_y(spur_x[k]) + 2 + (k & 1), 2, 1, P_MOND + 4); }
        }
        obj_zeichnen_seite();
        schatten_weich((int)(sx - kam), mond_y((int)sx) + 1, sy < 160 ? 6 : 9, 2);
        schatten_weich((int)(sx - kam) - 26, mond_y((int)sx - 26) + 1, 8, 2);
        if (!blink) merle_astronaut((int)(sx - kam) - 10, (int)sy, sy < 167 ? 2 : (jetzt.links || jetzt.rechts) ? (int)(t / 8) & 1 : 0, jetzt.links && !jetzt.rechts);
        if (!blink) {
            kosmo_schritt = (jetzt.links || jetzt.rechts) && sy >= 167 ? (int)(t / 6) & 3 : -1;
            kosmo_zeichnen((int)(sx - kam) - 26, (int)sy, 1, 0, 0, 0);
            kosmo_schritt = -1;
        }
        break;
    }
    teilchen_zeichnen();
    hud();
    ruf_sx = etappe == E_MOND ? 60 : (int)sx; ruf_sy = etappe == E_MOND ? 150 : (int)sy;
    kosmo_ruf_zeichnen();
    if (e_t < 150 && etappe != E_LANDUNG) {
        static const char *const hilfe[ETAPPEN] = {
            "\x18 = Feuer: der Ballon steigt", "Gewitterwolken ausweichen!", "", "\x18\x19\x1b\x1a = fliegen",
            "\x18\x19\x1b\x1a fliegen: Ringstücke einsammeln!", "", "\x1b\x1a laufen   \x18 = Mondsprung"};
        text_mitte(186, hilfe[etappe], F_WEISS, 1);
    }
    if (etappe == E_LANDUNG && e_t < 300 && !landung_ok) text_mitte(186, "\x18 = bremsen  \x1b\x1a = lenken  Ganz sanft!", F_WEISS, 1);
    if (etappe == E_RAKETE && e_t < 250 && countdown == 0) text_mitte(186, "\x1b\x1a\x18\x19 = ausweichen", F_WEISS, 1);
    (void)e_hilfe;
}

/* ---------- Autopilot (Tests) ---------- */
static void etappe_auto(Eingabe *e)
{
    int i;
    if (zustand != Z_ETAPPE) return;
    switch (etappe) {
    case E_SATURN: {
        float zs = d3_seite(sy), zh = s3h, beste = 1e9f;
        int gefahr = 0;
        for (i = 0; i < no; i++) {
            Obj *o = &ob[i];
            float d = o->x - kam - D3_VORN;
            if (o->weg || d < 0 || d > 160) continue;
            if (ist_hindernis(o->typ)) {
                float ds = d3_seite(o->y) - d3_seite(sy), dh = d3_hoehe(o) - s3h, rr = (o->r + 10) / 70.0f;
                if (d < 90 && ds * ds + dh * dh < rr * rr) { zs = d3_seite(o->y) > 0 ? d3_seite(o->y) - rr * 1.5f : d3_seite(o->y) + rr * 1.5f; zh = d3_hoehe(o) > 0 ? -0.5f : 0.5f; gefahr = 1; break; }
            } else if (d < beste) { beste = d; zs = d3_seite(o->y); zh = d3_hoehe(o); }
        }
        (void)gefahr;
        if (d3_seite(sy) < zs - 0.03f) e->rechts = 1; else if (d3_seite(sy) > zs + 0.03f) e->links = 1;
        if (s3h < zh - 0.03f) e->runter = 1; else if (s3h > zh + 0.03f) e->hoch = 1;
        break;
    }
    case E_BALLON: case E_WOLKEN: case E_WELTALL: {
        float ziel = 90, beste = 1e9f;
        int ballon = etappe <= E_WOLKEN;
        for (i = 0; i < no; i++) {
            Obj *o = &ob[i];
            float ox = o->x - kam, oy = o->y;
            if (o->weg || ox < sx - 20 || ox > sx + 140) continue;
            if (ist_hindernis(o->typ)) {
                if (fabsf(oy - sy) < 46) { ziel = oy < 100 ? oy + 70 : oy - 70; break; }
            } else if (o->typ != O_PFOTEN && ox - sx < beste) { beste = ox - sx; ziel = ballon ? oy - 10 : oy; }
        }
        if (ziel < 34) ziel = 34;
        if (ziel > 170) ziel = 170;
        if (ballon) { if (sy > ziel + 4 || (svy > 0.6f && sy > ziel - 10)) e->hoch = 1; }
        else { if (sy > ziel + 3) e->hoch = 1; else if (sy < ziel - 3) e->runter = 1; }
        if (sx < 90) e->rechts = 1;
        break;
    }
    case E_RAKETE: {
        float ziel = 160;
        if (countdown > 0) return;
        for (i = 0; i < no; i++) {
            Obj *o = &ob[i];
            float oy = 150 - (o->y - kam);
            if (o->weg || oy > sy + 10 || oy < sy - 130) continue;
            if (ist_hindernis(o->typ) && fabsf(o->x - sx) < 44) { ziel = o->x < 160 ? o->x + 80 : o->x - 80; break; }
        }
        if (sx < ziel - 3) e->rechts = 1; else if (sx > ziel + 3) e->links = 1;
        if (sy < 150) e->runter = 1;
        break;
    }
    case E_LANDUNG: {
        float soll = sy > 120 ? 0.4f : 0.9f;
        if (svy > soll) e->hoch = 1;
        if (sx < pad_x - 4 && svx < 0.6f) e->rechts = 1;
        if (sx > pad_x + 4 && svx > -0.6f) e->links = 1;
        break;
    }
    default:
        e->rechts = 1;
        for (i = 0; i < no; i++) {
            Obj *o = &ob[i];
            float d = (o->x - (o->typ == O_KRATER ? o->r : o->r)) - sx;
            if ((o->typ == O_KRATER || o->typ == O_FELS) && d > 0 && d < 22) { e->hoch = (tick_nr & 1); break; }
        }
        break;
    }
}

/* ---------- Test (nur pcshot): gibt es in den Ballon-Etappen einen Weg ganz ohne Treffer? ----------
   Merle bleibt links (sx = 80), steuert nur hoch/runter. Alle erreichbaren Zustaende (Hoehe, Tempo) werden
   Takt fuer Takt mitgefuehrt; ein Zustand stirbt, wenn er ein Hindernis beruehrt (plus Sicherheitsrand). */
#define AW_N 20000
void spiel_ausweichtest(int rand_px)
{
    static float zy[2][AW_N], zv[2][AW_N];
    static unsigned char belegt[200][100];
    int n, st;
    for (st = 0; st < 3; st++)
        for (n = E_BALLON; n <= E_WOLKEN; n++) {
            int a = 0, cnt = 1, tick = 0, i, k, rp = rand_px >= 0 ? rand_px : 12 - st * 4;   /* -1: Rand je Stufe 12/8/4 */
            stufe = st; etappe_start(n);
            zy[0][0] = sy; zv[0][0] = 0;
            while (kam < laenge && cnt > 0) {
                int nc = 0;
                tick++; kam += tempo;
                memset(belegt, 0, sizeof belegt);
                for (i = 0; i < no; i++) ob[i].x += ob[i].vx;
                for (k = 0; k < cnt; k++) {
                    int in;
                    for (in = 0; in < 3; in++) {          /* 0 nichts, 1 Flamme, 2 runter */
                        float v = zv[a][k], y;
                        int hit = 0, qy, qv;
                        if (in == 1) v -= BAL_HOCH; else v += BAL_FALL;
                        if (v < -BAL_VMAX_HOCH) v = -BAL_VMAX_HOCH;
                        if (v > BAL_VMAX_RUNTER) v = BAL_VMAX_RUNTER;
                        if (in == 2) v += 0.04f;
                        y = zy[a][k] + v;
                        if (y < BAL_Y_OBEN) { y = BAL_Y_OBEN; v = 0; }
                        if (y > BAL_Y_UNTEN) { y = BAL_Y_UNTEN; v = 0; }
                        for (i = 0; i < no && !hit; i++) {
                            Obj *o = &ob[i];
                            float ox = o->x - kam, oy = o->y, dx, dy, r;
                            if (!ist_hindernis(o->typ) || ox < -80 || ox > W + 40) continue;
                            if (o->typ == O_VOGEL) oy += sinf((tick + o->t) * 0.05f) * VOGEL_WIPP;
                            if (o->typ == O_DRACHE) oy += sinf((tick + o->t) * 0.03f) * 8;
                            dx = ox - 80; dy = oy - y;
                            r = bal_trefferradius(o->typ) + rp;
                            if (dx * dx + dy * dy < r * r || bal_korb_trifft(o->typ, dx, oy, y, rp)) hit = 1;
                        }
                        if (hit) continue;
                        qy = (int)((y - 40) * 2); qv = (int)((v + BAL_VMAX_HOCH) * 30);
                        if (qy < 0 || qy >= 200 || qv < 0 || qv >= 100 || belegt[qy][qv] || nc >= AW_N) continue;
                        belegt[qy][qv] = 1; zy[!a][nc] = y; zv[!a][nc] = v; nc++;
                    }
                }
                a = !a; cnt = nc;
                if (!cnt) for (i = 0; i < no; i++) {      /* wer hat den Weg versperrt? */
                    float ox = ob[i].x - kam;
                    if (ist_hindernis(ob[i].typ) && ox > -40 && ox < 200) printf("   Typ %d bei x %.0f y %.0f\n", ob[i].typ, ox, ob[i].y);
                }
            }
            printf("Stufe %d Etappe %d Rand %d: %s (Takt %d von %d, Rest %d Zustaende)\n", st, n, rp, cnt ? "schaffbar" : "UNMOEGLICH", tick, (int)(laenge / tempo), cnt);
        }
}
