/* Was die Regeln ohne Worte zeigt: Sandbett (hier darf es hinfallen), Absperrband (darin bleibt der Schutt), Rahmen im Auftakt. */
#include "welt.h"
#include "kleid.h"
#include "level.h"
#include "bilder.h"
#include "ablauf.h"
const LvLevel *haus_level(int nr);
/* Kachelecken: a = nach rechts, b = nach hinten. Rand und Ecke sind einmal gemalt und werden gedreht */
static u32 sand_uv(int links, int rechts, int vorn, int hinten, int a, int b) {
    int u, v, x = 0; if (rechts) a ^= 1; if (vorn) b ^= 1;     /* gespiegelt */
    if ((links || rechts) && (vorn || hinten)) { x = 64; u = a; v = b ^ 1; } else if (links || rechts) { x = 32; u = b; v = a; } else if (vorn || hinten) { x = 32; u = a; v = b ^ 1; } else { u = a; v = b ^ 1; }
    return (u32)(x + u * 31) | (u32)(72 + v * 31) << 8;
}
void NI sand_malen(u32 *o, u32 farbe) { farbe = toenen(farbe, kl->sand);
    const LvLevel *l = haus_level((int)plan_nr); if (!l) return;
    for (int s = 0; s < l->sand_n; s++) { const LvSand *q = &l->sand[s]; int bx = q->x1 - q->x0 + 1, bz = q->z1 - q->z0 + 1, nx = (bx + 1) / 2, nz = (bz + 1) / 2; if (nx < 2) nx = 2; if (nz < 2) nz = 2; if (nx > 11) nx = 11;
        static u32 xy[2][12]; static u16 tz[2][12];
        for (int j = 0; j <= nz; j++) { u32 *n = xy[j & 1], *v = xy[(j & 1) ^ 1]; u16 *tn = tz[j & 1], *tv = tz[(j & 1) ^ 1]; s32 z = (q->z0 - MZ) * B + bz * B * j / nz;
            for (int i = 0; i <= nx; i++) tn[i] = (u16)punkt((q->x0 - MX) * B + bx * B * i / nx, 0, z, &n[i]); if (!j) continue;
            for (int i = 0; i < nx; i++) { if (tn[i] < 170 || tn[i + 1] < 170 || tv[i] < 170 || tv[i + 1] < 170) continue; if ((s16)n[i + 1] < -4 && (s16)v[i + 1] < -4) continue; if ((s16)n[i] > 324 && (s16)v[i] > 324) continue; if ((s32)v[i] >> 16 < -4 && (s32)n[i] >> 16 < -4) continue; if ((s32)n[i] >> 16 > 244 && (s32)n[i + 1] >> 16 > 244) continue;
                int li = i == 0, re = i == nx - 1, vo = j == 1, hi = j == nz; u32 *p = frei; p[1] = 0x2c000000 | farbe; p[2] = n[i]; p[3] = sand_uv(li, re, vo, hi, 0, 1) | (u32)PALA(PA_SAND) << 16; p[4] = n[i + 1]; p[5] = sand_uv(li, re, vo, hi, 1, 1) | (u32)VS_T << 16; p[6] = v[i]; p[7] = sand_uv(li, re, vo, hi, 0, 0); p[8] = v[i + 1]; p[9] = sand_uv(li, re, vo, hi, 1, 0); ein(o, p, 9); frei += 10; } } }
}
/* --- Absperrband: laeuft genau um die Flaeche, in der der Schutt liegen darf (lv_baustelle), Pfosten alle hoechstens 4 Bloecke. Ist der dritte Stern weg, reisst es
   dort, wo er verloren ging: Die losen Enden fallen zu Boden und flattern aus. Vorbild: N64 --- */
enum { BANDN = 48, RISSZEIT = 55 }; volatile u32 band_ab; static struct { s16 x, z; s8 nx, nz; u8 riss, zu; } bp[BANDN]; static int bp_n, riss_zeit;     /* Stueck i laeuft von Pfosten i zu i + 1; n zeigt nach draussen */
static int drinnen(int x, int z) { const LvLevel *l = haus_level((int)plan_nr); return x >= -KOE_RAND && z >= -KOE_RAND && x < KOE_NX + KOE_RAND && z < KOE_NZ + KOE_RAND && lv_baustelle(l, (s16)x, (s16)z); }
void band_legen(void) {                      /* einmal um den Rand laufen, die Flaeche bleibt links */
    static const s8 R[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}}, L[4][2] = {{0, 0}, {-1, 0}, {-1, -1}, {0, -1}}, A[4][2] = {{0, -1}, {0, 0}, {-1, 0}, {-1, -1}};     /* Zelle vorn links und vorn rechts der Ecke */
    bp_n = riss_zeit = 0; band_ab = 0; if (!haus_level((int)plan_nr)) return; int x0 = 0, z0 = -KOE_RAND; for (; z0 < KOE_NZ + KOE_RAND; z0++) { for (x0 = -KOE_RAND; x0 < KOE_NX + KOE_RAND && !drinnen(x0, z0); x0++) {} if (x0 < KOE_NX + KOE_RAND) break; } if (z0 == KOE_NZ + KOE_RAND) return;
    int x = x0, z = z0, r = 0, ax = x, az = z, g = 400;
    do { x += R[r][0]; z += R[r][1]; int n = r; if (drinnen(x + A[r][0], z + A[r][1])) n = (r + 3) & 3; else if (!drinnen(x + L[r][0], z + L[r][1])) n = (r + 1) & 3;
        if (n != r || (x == x0 && z == z0)) { int dx = x - ax, dz = z - az, m = ((dx < 0 ? -dx : dx) + (dz < 0 ? -dz : dz) + 3) / 4; for (int i = 0; i < m && bp_n < BANDN; i++) { bp[bp_n].x = (s16)((ax - MX) * B + dx * B * i / m); bp[bp_n].z = (s16)((az - MZ) * B + dz * B * i / m); bp[bp_n].nx = R[(r + 3) & 3][0]; bp[bp_n].nz = R[(r + 3) & 3][1]; bp[bp_n].riss = 0; bp[bp_n++].zu = 0; } ax = x; az = z; r = n; }
    } while ((x != x0 || z != z0) && --g);
}
static int hoch_bei(s32 x, s32 z) { return koe_schutt((s16)((x >> 6) + MX), (s16)((z >> 6) + MZ)); }
static int verschuettet(int i) {             /* liegt hier Schutt oder ein Bruchstueck auf dem Band? */
    int j = (i + 1) % bp_n; for (int k = 1; k < 4; k++) { s32 x = bp[i].x + (bp[j].x - bp[i].x) * k / 4, z = bp[i].z + (bp[j].z - bp[i].z) * k / 4; if (hoch_bei(x - bp[i].nx * 32, z - bp[i].nz * 32) > 9 || hoch_bei(x + bp[i].nx * 32, z + bp[i].nz * 32) > 9) return 1; }
    s32 mx = (bp[i].x + bp[j].x) / 2, mz = (bp[i].z + bp[j].z) / 2; for (int k = 1; k < MAXK; k++) { const K *q = &koerper[k]; if (!q->da) continue; s32 hx, hz, dx = (q->pos[0] >> 8) - mx, dz = (q->pos[2] >> 8) - mz; umriss(q, &hx, &hz); if ((dx < 0 ? -dx : dx) < hx + 50 && (dz < 0 ? -dz : dz) < hz + 50) return 1; } return 0;
}
static void reissen(s32 x, s32 z) {          /* Dort liegt meist schon ein Haufen darueber: Darum reisst alles Verschuettete und auf beiden Seiten noch das erste freie Stueck, die losen Enden sind also immer zu sehen */
    if (band_ab || !bp_n) return; band_ab = 1; riss_zeit = 1; int b = 0; s32 best = 0x7fffffff; for (int i = 0; i < bp_n; i++) { int j = (i + 1) % bp_n; s32 dx = (bp[i].x + bp[j].x) / 2 - x, dz = (bp[i].z + bp[j].z) / 2 - z, d = dx * dx + dz * dz; if (d < best) { best = d; b = i; } }
    bp[b].riss = 1; for (int d = -1; d < 2; d += 2) for (int i = 1, frei_ = 0; i < 9 && !frei_; i++) { int k = (b + d * i + bp_n * 9) % bp_n; bp[k].riss = 1; frei_ = !verschuettet(k); }
    splitter_neu(bp[b].x, -56, bp[b].z, bp[b].nx * 40, -40, bp[b].nz * 40, 0x4060d0, 6);
}
/* Unterwegs reisst es, wenn der dritte Stern sicher weg ist: Nachbar beschaedigt, oder draussen liegt schon mehr, als selbst dann erlaubt waere, wenn der Rest des Hauses
   drinnen landet. Viermal hintereinander, damit nicht zaehlt, was gerade darueber hinwegfliegt */
int band_pruefen(int ende) {
    static u32 alt; static int lang; const LvLevel *l = haus_level((int)plan_nr); if (band_ab || !l || (!ende && alt == zaehlung)) return 0; alt = zaehlung;
    if (nachbar_weg) reissen(((s32)(nb_ort % NX) - MX) * B + 32, ((s32)(nb_ort / NX % NZ) - MZ) * B + 32);
    else { u32 g = schutt_menge, h = l->bloecke * 16u; if (!ende && g < h) g = h; lang = lv_sauber(g, schutt_aussen) ? 0 : lang + 1; if (lang && (ende || lang > 3)) reissen(schutt_ox * 4 - MX * B, schutt_oz * 4 - MZ * B); }
    return band_ab;
}
static int verdeckt(s32 x, s32 y, s32 z, int t) {      /* steht auf den ersten 3 Bloecken zum Auge hin etwas davor? */
    s32 q = 320 * 256 / t, dx = (cam[0] - x) * q * 10 >> 14, dy = (cam[1] - y) * q * 10 >> 14, dz = (cam[2] - z) * q * 10 >> 14; for (int i = 0; i < 4; i++) { x += dx; y += dy; z += dz; if (belegt_bei(x, y, z)) return 1; } return 0;
}
static void band_stueck(const s32 *a, const s32 *wa, const s32 *b, const s32 *wb, int u0, int u1) {     /* ein Streifen zwischen zwei Weltpunkten; w: halbe Breite als Richtung */
    u32 e[4]; if (punkt(a[0] + wa[0], a[1] - wa[1], a[2] + wa[2], &e[0]) < 200 || punkt(b[0] + wb[0], b[1] - wb[1], b[2] + wb[2], &e[1]) < 200) return; punkt(a[0] - wa[0], a[1] + wa[1], a[2] - wa[2], &e[2]); punkt(b[0] - wb[0], b[1] + wb[1], b[2] - wb[2], &e[3]);
    if (((s16)e[0] < -8 && (s16)e[1] < -8) || ((s16)e[0] > 328 && (s16)e[1] > 328)) return; u32 *p = frei; p[1] = 0x2ca0a0a0; p[2] = e[0]; p[3] = UV(u0, 104, PALA(PA_SAND)); p[4] = e[1]; p[5] = UV(u1, 104, VS_T); p[6] = e[2]; p[7] = UV(u0, 111, 0); p[8] = e[3]; p[9] = UV(u1, 111, 0); ein(fach((a[0] + b[0]) >> 1, -20, (a[2] + b[2]) >> 1, 1), p, 9); frei += 10;
}
void NI band_malen(void) {
    if (riss_zeit && riss_zeit < RISSZEIT && !eingefroren) riss_zeit++; s32 f = riss_zeit * 563 / RISSZEIT, wild = (RISSZEIT - riss_zeit) * 29 / RISSZEIT; if (f > 256) f = 256; f = f * f >> 8;     /* faellt immer schneller, die losen Enden flattern danach noch aus */
    static struct { u32 u, o; u32 *f; int t; } q[BANDN + 1]; for (int i = 0; i < bp_n; i++) { int k = bp[i].riss || bp[(i + bp_n - 1) % bp_n].riss; s32 x = bp[i].x, z = bp[i].z, o = k ? f * 35 >> 8 : 0; q[i].t = punkt(x, 0, z, &q[i].u); punkt(x + bp[i].nx * o, -64 + o / 3, z + bp[i].nz * o, &q[i].o); if (q[i].t < 200) continue; q[i].f = fach(x, -20, z, 1);
        if (((u32)i + bild_nr) % 4 < 2) bp[i].zu = (u8)((bp[i].zu & 2) | verdeckt(x, -40, z, q[i].t)); s32 px = (s16)q[i].u, py = (s32)q[i].u >> 16, qx = (s16)q[i].o, oy = (s32)q[i].o >> 16, w = 1 + 900 / q[i].t; if (bp[i].zu & 1 || px < -10 || px > 330 || py <= oy) continue;
        u32 *p = frei; p[1] = 0x2c909090; p[2] = XY(qx - 1, oy); p[3] = UV(2, 112, PALA(PA_SAND)); p[4] = XY(qx - 1 + w, oy); p[5] = UV(5, 112, VS_T); p[6] = XY(px - 1, py); p[7] = UV(2, 143, 0); p[8] = XY(px - 1 + w, py); p[9] = UV(5, 143, 0); ein(q[i].f, p, 9); frei += 10; }     /* am Riss kippt der Pfosten nach draussen */
    for (int i = 0; i < bp_n; i++) { int j = i + 1 < bp_n ? i + 1 : 0; s32 ax = bp[i].x, az = bp[i].z, bx = bp[j].x, bz = bp[j].z;
        if (!bp[i].riss) { if (q[i].t < 200 || q[j].t < 200) continue; s32 x0 = (s16)q[i].u, x1 = (s16)q[j].u; if ((x0 < -8 && x1 < -8) || (x0 > 328 && x1 > 328)) continue; if (((u32)i + bild_nr) % 4 < 2) bp[i].zu = (u8)((bp[i].zu & 1) | verdeckt((ax + bx) >> 1, -40, (az + bz) >> 1, q[i].t) << 1); if (bp[i].zu & 2) continue;
            s32 y0 = (s32)q[i].u >> 16, h0 = y0 - ((s32)q[i].o >> 16), y1 = (s32)q[j].u >> 16, h1 = y1 - ((s32)q[j].o >> 16); if (bp[j].riss || bp[(i + bp_n - 1) % bp_n].riss) { u32 a; if (bp[(i + bp_n - 1) % bp_n].riss) { punkt(ax, -64, az, &a); h0 = y0 - ((s32)a >> 16); } if (bp[j].riss) { punkt(bx, -64, bz, &a); h1 = y1 - ((s32)a >> 16); } }     /* der Nachbarpfosten kippt, dieses Stueck haelt noch */
            u32 *p = frei; p[1] = 0x2ca0a0a0; p[2] = XY(x0, y0 - h0 * 15 / 16); p[3] = UV(0, 104, PALA(PA_SAND)); p[4] = XY(x1, y1 - h1 * 15 / 16); p[5] = UV(31, 104, VS_T); p[6] = XY(x0, y0 - h0 * 11 / 16); p[7] = UV(0, 111, 0); p[8] = XY(x1, y1 - h1 * 11 / 16); p[9] = UV(31, 111, 0); ein(q[i].f > q[j].f ? q[i].f : q[j].f, p, 9); frei += 10; continue; }
        s32 dx = bx - ax, dz = bz - az, l = (dx < 0 ? -dx : dx) + (dz < 0 ? -dz : dz), nx = bp[i].nx, nz = bp[i].nz, sx = dx > 0 ? 1 : dx < 0 ? -1 : 0, sz = dz > 0 ? 1 : dz < 0 ? -1 : 0; static const s32 auf[3] = {0, 8, 0};
        for (int h = 0; h < 2; h++) {        /* zwei Haelften: vom Pfosten zum Boden, dann nach draussen geweht */
            s32 px = h ? bx : ax, pz = h ? bz : az, r = h ? -1 : 1, m = l / 2, w1 = m / 2 + ((14 - m / 2) * f >> 8), w2 = m - ((m * 97 >> 8) * f >> 8), s = sinus((riss_zeit * 360 + i * 1300 + h * 650) & 4095) * wild >> 12, q1 = f * 6 >> 8, q2 = ((22 + (i * 5 + h * 3) % 7 * 7) * f >> 8) + s;
            s32 a[3] = {px, -54, pz}, b[3] = {px + sx * r * w1 + nx * q1, -(53 - (45 * f >> 8) + s / 2), pz + sz * r * w1 + nz * q1}, c[3] = {px + sx * r * w2 + nx * q2, -(52 - (46 * f >> 8) + s), pz + sz * r * w2 + nz * q2}; if (b[1] > -6) b[1] = -6; if (c[1] > -4) c[1] = -4;
            s32 wb[3] = {nx * 8 * f >> 8, (8 * (256 - f) >> 8) + 2, nz * 8 * f >> 8}, wc[3] = {(nx * 8 + sx * 4) * f >> 8, 8 * (256 - f) >> 8, (nz * 8 + sz * 4) * f >> 8}; band_stueck(a, auf, b, wb, 0, 15); band_stueck(b, wb, c, wc, 16, 31); } }
}
/* Kasten um ein Gebaeude: drei sichtbare Seiten leuchten auf, Kanten als Linien. staerke 0..255 */
void NI rahmen_malen(int nr, int st, u32 farbe) {
    const Kasten *q = &kasten_[nr]; s32 x[2] = {(q->x0 - MX) * B - 6, (q->x1 + 1 - MX) * B + 6}, y[2] = {0, -(q->y1 + 1) * B - 6}, z[2] = {(q->z0 - MZ) * B - 6, (q->z1 + 1 - MZ) * B + 6}; u32 e[8]; for (int i = 0; i < 8; i++) if (punkt(x[i & 1], y[i >> 1 & 1], z[i >> 2], &e[i]) < 200) return;
    static const u8 se[5][4] = {{0, 4, 6, 2}, {1, 5, 7, 3}, {0, 1, 3, 2}, {4, 5, 7, 6}, {2, 3, 7, 6}}; int an[5] = {cam[0] < x[0], cam[0] > x[1], cam[2] < z[0], cam[2] > z[1], cam[1] < y[1]}; u32 *o = SPAD_KOEPFE + 2, f = 0; for (int i = 0; i < 24; i += 8) f |= (((farbe >> i & 255) * (u32)st) >> 8) << i;
    for (int s = 0; s < 5; s++) if (an[s]) { const u8 *g = se[s]; for (int i = 0; i < 8; i++) { u32 *p = frei, h = i & 4 ? 0x10000 : 0; p[1] = 0x42000000 | f; p[2] = e[g[i & 3]] + h; p[3] = e[g[(i + 1) & 3]] + h; ein(o, p, 3); frei += 4; } }
    for (int s = 0; s < 5; s++) if (an[s]) { const u8 *g = se[s]; u32 *p = frei; p[1] = 0x2a000000 | (f >> 1 & 0x7f7f7f); p[2] = e[g[0]]; p[3] = e[g[1]]; p[4] = e[g[3]]; p[5] = e[g[2]]; ein(o, p, 5); frei += 6; }
    u32 *p = frei; p[1] = 0xe1000200 | M_ADD; ein(o, p, 1); frei += 2;
}
