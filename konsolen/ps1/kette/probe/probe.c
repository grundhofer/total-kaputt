/* Kettenprobe: drehbares Blockhaus. Links/Rechts dreht, Hoch/Runter aendert den Abstand, Kreuz bricht einen Block heraus.
   Zeichnen und Rechnen laufen hier absichtlich NACHEINANDER, damit beide Zeiten einzeln messbar sind. */
#include "ps1.h"
#include "daten.h"

enum { BX = 8, BY = 6, BZ = 6, B = 64, OT = 1024, MAX_TRUEMMER = 24, MAX_STAUB = 24 };

/* Ergebnisse fuer den Testlauf. Namen stehen in test/probe.json. */
volatile u32 bild_nr, bloecke, vierecke, taste, mess_cpu, mess_gpu, mess_bild, mess_pad, einschlaege;
volatile s32 winkel, abstand;

typedef struct { s32 x, y, z, vx, vy, vz; s32 leben; } Teil;
static u8 haus[BY][BZ][BX];                  /* 0 leer, 1 Ziegel, 2 Beton, 3 Fenster */
static Teil truemmer[MAX_TRUEMMER], staub[MAX_STAUB];
static u32 ot[2][OT + 1], pakete[2][16384], *frei;
static u32 zufall_z = 12345;

static s32 zufall(s32 n) { zufall_z = zufall_z * 1664525u + 1013904223u; return (s32)((zufall_z >> 16) % (u32)n); }

static void haus_bauen(void) {
    bloecke = 0;
    for (int y = 0; y < BY; y++) for (int z = 0; z < BZ; z++) for (int x = 0; x < BX; x++) {
        int rand = x == 0 || z == 0 || x == BX - 1 || z == BZ - 1, art = 0;
        if (y == 2 || y == BY - 1) art = 2;
        else if (rand) art = ((x + z) % 3 == 1 && (y == 1 || y == 4)) ? 3 : 1;
        haus[y][z][x] = art;
        bloecke += art != 0;
    }
}

static void bumm(void) {
    volatile u16 *s = (volatile u16 *)0x1f801c00;
    s[0] = 0x3fff; s[1] = 0x3fff;            /* laut links/rechts */
    s[2] = 0x1000; s[3] = 0x1000 >> 3;
    s[4] = 0x00ff; s[5] = 0xc000 | (13 << 8);   /* sofort laut, dann exponentiell leiser */
    R16(0x1f801d94) = 1;                     /* Stimme 0 rauscht */
    R16(0x1f801daa) = 0xc000 | (0x1c << 8);
    R16(0x1f801d88) = 1;
}

static void block_brechen(void) {
    int n = zufall((s32)bloecke ? (s32)bloecke : 1);
    if (!bloecke) return;
    for (int y = 0; y < BY; y++) for (int z = 0; z < BZ; z++) for (int x = 0; x < BX; x++) {
        if (!haus[y][z][x] || n--) continue;
        haus[y][z][x] = 0; bloecke--; einschlaege++;
        s32 mx = (x - BX / 2) * B + B / 2, my = -(y * B) - B / 2, mz = (z - BZ / 2) * B + B / 2;
        for (int k = 0; k < 6; k++) {
            Teil *t = &truemmer[(einschlaege * 6 + k) % MAX_TRUEMMER], *s = &staub[(einschlaege * 6 + k) % MAX_STAUB];
            *t = (Teil){mx + zufall(48) - 24, my + zufall(48) - 24, mz + zufall(48) - 24,
                        zufall(17) - 8, -zufall(14), zufall(17) - 8, 150};
            *s = (Teil){t->x, t->y, t->z, zufall(7) - 3, -zufall(5), zufall(7) - 3, 48};
        }
        bumm();
        return;
    }
}

/* Haengt ein texturiertes Viereck ein. v: 4 Ecken, Reihenfolge wie die GPU sie will. */
static inline void viereck(u32 *fach0, const SVek *v, u32 farbe, u32 u, u32 vv, u32 pal) {
    lwc2(0, &v[0].x); lwc2(1, &v[0].z); lwc2(2, &v[1].x); lwc2(3, &v[1].z); lwc2(4, &v[2].x); lwc2(5, &v[2].z);
    gte_rtpt();
    gte_nclip();
    if ((s32)mfc2(24) <= 0) return;
    u32 *p = frei;
    swc2(12, &p[2]); swc2(13, &p[4]); swc2(14, &p[6]);
    lwc2(0, &v[3].x); lwc2(1, &v[3].z);
    gte_rtps();
    gte_avsz4();
    u32 tiefe = mfc2(7);
    swc2(14, &p[8]);
    if (tiefe == 0 || tiefe >= OT) return;
    p[1] = 0x2c000000 | farbe;
    p[3] = UV(u, vv, pal);
    p[5] = UV(u + 15, vv, SEITE(320, 0, 0, 0));
    p[7] = UV(u, vv + 15, 0);
    p[9] = UV(u + 15, vv + 15, 0);
    ot_haengen(&fach0[tiefe], p, 9);
    frei += 10; vierecke++;
}

static void ecken(SVek *e, s32 x, s32 y, s32 z, s32 g) {
    for (int i = 0; i < 8; i++) { e[i].x = x + (i & 1 ? g : 0); e[i].y = y + (i & 2 ? g : 0); e[i].z = z + (i & 4 ? g : 0); }
}

static const u8 seite[6][4] = {{0, 1, 2, 3}, {5, 4, 7, 6}, {4, 0, 6, 2}, {1, 5, 3, 7}, {4, 5, 0, 1}, {2, 3, 6, 7}};
static const u32 licht[6] = {0x808080, 0x606068, 0x707078, 0x909088, 0xb0b0a8, 0x404048};

static void wuerfel(u32 *o, s32 x, s32 y, s32 z, s32 g, int art, u32 offen) {
    SVek e[8], v[4];
    static const u32 pal[4] = {0, PALETTE(0, 496), PALETTE(16, 496), PALETTE(32, 496)};
    ecken(e, x, y, z, g);
    for (int f = 0; f < 6; f++) if (offen >> f & 1) {
        for (int i = 0; i < 4; i++) v[i] = e[seite[f][i]];
        viereck(o, v, licht[f], (u32)(art - 1) * 16, 0, pal[art]);
    }
}

void __attribute__((noinline)) szene_bauen(u32 *o) {
    static Mat m;
    s32 s = sinus(winkel), c = kosinus(winkel), ns = 700, nc = 4035;       /* rund 10 Grad von oben */
    m = (Mat){{{c, 0, s}, {(s16)(-(ns * s) >> 12), nc, (s16)((ns * c) >> 12)}, {(s16)(-(nc * s) >> 12), -ns, (s16)((nc * c) >> 12)}}};
    gte_matrix(&m);
    gte_versatz(0, 130, abstand);
    vierecke = 0;
    for (int y = 0; y < BY; y++) for (int z = 0; z < BZ; z++) for (int x = 0; x < BX; x++) {
        int art = haus[y][z][x];
        if (!art) continue;
        u32 offen = 0;
        if (z == 0 || !haus[y][z - 1][x]) offen |= 1;
        if (z == BZ - 1 || !haus[y][z + 1][x]) offen |= 2;
        if (x == 0 || !haus[y][z][x - 1]) offen |= 4;
        if (x == BX - 1 || !haus[y][z][x + 1]) offen |= 8;
        if (y == BY - 1 || !haus[y + 1][z][x]) offen |= 16;
        if (y == 0 || !haus[y - 1][z][x]) offen |= 32;
        if (offen) wuerfel(o, (x - BX / 2) * B, -(y + 1) * B, (z - BZ / 2) * B, B, art, offen);
    }
    for (int i = 0; i < MAX_TRUEMMER; i++) {
        Teil *t = &truemmer[i];
        if (t->leben <= 0) continue;
        t->leben--; t->vy += 1; t->x += t->vx; t->y += t->vy; t->z += t->vz;
        if (t->y > -20) { t->y = -20; t->vy = -t->vy / 3; t->vx = t->vx * 3 / 4; t->vz = t->vz * 3 / 4; }
        wuerfel(o, t->x, t->y, t->z, 20, 1, 0x3f);
    }
    for (int i = 0; i < MAX_STAUB; i++) {
        Teil *t = &staub[i];
        if (t->leben <= 0) continue;
        t->leben--; t->x += t->vx; t->y += t->vy; t->z += t->vz;
        SVek v = {t->x, t->y, t->z, 0};
        lwc2(0, &v.x); lwc2(1, &v.z);
        gte_rtps();
        u32 xy = mfc2(14), tz = mfc2(19) >> 2;
        if (tz < 20 || tz >= OT) continue;
        s32 px = (s16)xy, py = (s16)(xy >> 16), r = (s32)((40 + (48 - t->leben) * 2) * 80 / (s32)tz);
        u32 h = (u32)(t->leben * 3), *p = frei;
        p[1] = 0x2e000000 | h | h << 8 | h << 16;
        p[2] = XY(px - r, py - r); p[3] = UV(48, 0, PALETTE(48, 496));
        p[4] = XY(px + r, py - r); p[5] = UV(63, 0, SEITE(320, 0, 0, 1));  /* B + F */
        p[6] = XY(px - r, py + r); p[7] = UV(48, 15, 0);
        p[8] = XY(px + r, py + r); p[9] = UV(63, 15, 0);
        ot_haengen(&o[tz > 12 ? tz - 12 : 0], p, 9);
        frei += 10; vierecke++;
    }
}

/* Die GPU rundet Texturkoordinaten kaufmaennisch: Endwerte deshalb auf dem letzten Texel, nicht dahinter. */
static void text(u32 *fach, int x, int y, const char *t) {
    for (; *t; t++, x += 8) {
        int n = *t >= 'A' ? *t - 55 : *t - 48;
        if (n < 0 || n > 35) continue;
        u32 u = (n % 16) * 4, v = 16 + (n / 16) * 6, *p = frei;
        p[1] = 0x2c808080;
        p[2] = XY(x, y);          p[3] = UV(u, v, PALETTE(64, 496));
        p[4] = XY(x + 8, y);      p[5] = UV(u + 3, v, SEITE(320, 0, 0, 0));
        p[6] = XY(x, y + 12);     p[7] = UV(u, v + 5, 0);
        p[8] = XY(x + 8, y + 12); p[9] = UV(u + 3, v + 5, 0);
        ot_haengen(fach, p, 9);
        frei += 10;
    }
}

static void zahl(u32 *fach, int x, int y, u32 z) {
    char t[11]; int i = 10; t[10] = 0;
    do { t[--i] = '0' + z % 10; z /= 10; } while (z && i);
    text(fach, x, y, t + i);
}

static void hintergrund(u32 *o, int puffer) {
    u32 *p = frei;                           /* zuletzt eingehaengt wird zuerst gezeichnet */
    p[1] = 0x38405038; p[2] = XY(0, 150); p[3] = 0x405038; p[4] = XY(320, 150);
    p[5] = 0x283c30;   p[6] = XY(0, 240); p[7] = 0x283c30; p[8] = XY(320, 240);
    ot_haengen(o, p, 8); p += 9;
    p[1] = 0x38703018; p[2] = XY(0, 0);   p[3] = 0x703018; p[4] = XY(320, 0);
    p[5] = 0x90b0f0;   p[6] = XY(0, 150); p[7] = 0x90b0f0; p[8] = XY(320, 150);
    ot_haengen(o, p, 8); p += 9;
    u32 oy = puffer ? 256 : 0;
    p[1] = 0xe3000000 | (oy << 10);
    p[2] = 0xe4000000 | 319 | ((oy + 239) << 10);
    p[3] = 0xe5000000 | (oy << 11);
    p[4] = 0xe1000200;                       /* Dither an */
    p[5] = 0xe2000000; p[6] = 0xe6000000;
    ot_haengen(o, p, 6);
    frei = p + 7;
}

int main(void) {
    ps1_start();
    vram_laden(320, 0, 16, 64, textur);
    vram_laden(0, 496, 96, 1, paletten);
    spu_laden(0x1000, geraeusch, sizeof geraeusch);
    haus_bauen();
    winkel = 300; abstand = 1100;
    u32 vorher = 0; int b = 1;
    Zeit t_bild = zeit();
    for (;;) {
        Zeit t0 = zeit();
        taste = pad_lesen();
        Zeit t1 = zeit();
        if (taste & P_LINKS) winkel -= 16;
        if (taste & P_RECHTS) winkel += 16;
        if (taste & P_HOCH && abstand > 700) abstand -= 8;
        if (taste & P_RUNTER && abstand < 2000) abstand += 8;
        if (taste & ~vorher & P_KREUZ) block_brechen();
        if (taste & ~vorher & P_START) haus_bauen();
        vorher = taste;

        u32 *o = ot[b];
        frei = pakete[b];
        ot_leeren(o, OT);
        szene_bauen(o);
        text(&o[0], 8, 8, "BRUCHLAST KETTENPROBE");
        text(&o[0], 8, 210, "BLOECKE");  zahl(&o[0], 72, 210, bloecke);
        text(&o[0], 120, 210, "CPU");    zahl(&o[0], 152, 210, mess_cpu);
        text(&o[0], 120, 224, "GPU");    zahl(&o[0], 152, 224, mess_gpu);
        text(&o[0], 8, 224, "FLAECHEN"); zahl(&o[0], 80, 224, vierecke);
        hintergrund(&o[OT - 1], b);
        Zeit t2 = zeit();
        ot_zeichnen(&o[OT - 1]);
        gpu_warten();
        Zeit t3 = zeit();
        mess_pad = takte(t0, t1); mess_cpu = takte(t1, t2); mess_gpu = takte(t2, t3);
        vblank_warten();
        bild_zeigen(b);
        b ^= 1;
        Zeit t4 = zeit();
        mess_bild = takte(t_bild, t4); t_bild = t4;
        bild_nr++;
    }
}
