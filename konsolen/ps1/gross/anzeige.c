/* Schrift, Zeichen, Platten und Zeiger ueber dem Bild. Rechtecke mit eigener Seite (GP0 64h): 5 Worte je Zeichen, keine Ecken.
   Reihenfolge: Jede Liste waechst vorn, also liegt oben, was zuerst gemalt wird. */
#include "welt.h"
#include "bilder.h"
volatile u32 sprache;
static void seite(u32 *o, u32 s) { u32 *p = frei; p[1] = 0xe1000200 | s; ein(o, p, 1); frei += 2; }
static void teil(u32 *o, int x, int y, int w, int h, u32 u, u32 v, int pal, u32 f) { u32 *p = frei; p[1] = 0x64000000 | f; p[2] = XY(x, y); p[3] = UV(u, v, PALA(pal)); p[4] = XY(w, h); ein(o, p, 4); frei += 5; }
void tafel(u32 *o, int x, int y, int w, int h, u32 u, u32 v, int pal, int s, u32 f) { teil(o, x, y, w, h, u, v, pal, f); seite(o, (u32)s); }
void zeichen(u32 *o, int x, int y, int z, u32 f) { const u8 *q = &z_ort[3 * z]; tafel(o, x, y, q[2], 9, q[0], q[1], PA_ZEICHEN, VS_Z, f); }
static int weite(int z) { return z == Z_LEER ? 5 : z == Z_PUNKT ? 4 : z_ort[3 * z + 2] > 7 ? z_ort[3 * z + 2] + 1 : 7; }
static int ziffern(u32 n, u8 *z) { u8 r[10]; int k = 0; do { r[k++] = (u8)(Z_NULL + n % 10); n /= 10; } while (n); for (int i = 0; i < k; i++) z[i] = r[k - 1 - i]; return k; }
int breite(const char *t, u32 n) { int b = 0; for (const u8 *q = (const u8 *)t; *q; q++) { if (*q == Z_ZAHL) { u8 z[10]; b += 7 * ziffern(n, z); } else b += weite(*q); } return b; }
void schreibe(u32 *o, int x, int y, const char *t, u32 n, u32 f) {
    for (const u8 *q = (const u8 *)t; *q; q++) { u8 z[10]; int k = 1; z[0] = *q; if (*q == Z_ZAHL) k = ziffern(n, z);
        for (int i = 0; i < k; i++) { if (z[i] != Z_LEER) { const u8 *g = &z_ort[3 * z[i]]; teil(o, x, y, g[2], 9, g[0], g[1], PA_ZEICHEN, g[2] > 7 ? 0x808080 : f); } x += weite(z[i]); } }
    seite(o, VS_Z);
}
char *geld_text(u32 g, char *z, int plus) {      /* g in 100 Euro: 16986 -> 1.698.600 und Eurozeichen; z: 16 Zeichen */
    char *a = z; u8 r[10]; int k = 2; r[0] = r[1] = (u8)Z_NULL; if (!g) k = 1; else for (; g; g /= 10) r[k++] = (u8)(Z_NULL + g % 10); if (plus) *z++ = (char)Z_PLUS; while (k) { *z++ = (char)r[--k]; if (k && k % 3 == 0) *z++ = (char)Z_PUNKT; } *z++ = (char)Z_LEER; *z++ = (char)Z_EURO; *z = 0; return a;
}
void mittig(u32 *o, int x, int y, const char *t, u32 n, u32 f) { schreibe(o, x - breite(t, n) / 2, y, t, n, f); }
int gross_breite(const char *t) { int b = 0; for (; *t; t++) b += (u8)*t == Z_LEER || (u8)*t == Z_PUNKT ? 9 : 16; return b; }
void gross(u32 *o, int x, int y, const char *t, int kuehl, u32 f) {
    x -= gross_breite(t) / 2; for (const u8 *q = (const u8 *)t; *q; q++) { if (*q == Z_LEER) { x += 9; continue; } u32 g = *q < sizeof gross_nr ? gross_nr[*q] : 255; if (g != 255) teil(o, x, y, 16, 22, (g & 7) * 16, 78 + (g >> 3) * 22, kuehl ? PA_KUEHL : PA_WARM, f); x += *q == Z_PUNKT ? 9 : 16; }
    seite(o, VS_Z);
}
void platte(u32 *o, int x, int y, int w, int h) {   /* halb durchsichtig dunkel, helle Oberkante */
    kasten(o, x, y, w, 1, 0x7090b8); u32 *p = frei; p[1] = 0x62000000 | 0x281418; p[2] = XY(x, y); p[3] = XY(w, h); ein(o, p, 3); frei += 4; seite(o, 0);
}
void dunkel(u32 *o, int x, int y, int w, int h, u32 f) { u32 *p = frei; p[1] = 0x62000000 | f; p[2] = XY(x, y); p[3] = XY(w, h); ein(o, p, 3); frei += 4; seite(o, M_SUB); }
void schriftzug(u32 *o, int x, int y, u32 f) { teil(o, x, y, 128, 72, 0, 0, PA_TITEL, f); teil(o, x + 128, y, 128, 72, 128, 0, PA_TITEL, f); seite(o, VS_T); }
/* Stempelabdruck: grosse Schrift in Rot, schraeg gedrueckt, mit doppeltem Rahmen */
void stempel(u32 *o, int mx, int my, const char *t) {
    enum { C = 4046, S = -640, W = 11, H = 15 }; int b = 0; for (const u8 *z = (const u8 *)t; *z; z++) b += *z == Z_LEER ? 6 : W; int x = -b / 2, w = b / 2 + 7; static const s8 q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}; u32 e[2][4];
#define DREH(a, c) XY(mx + (((a) * C - (c) * S) >> 12), my + (((a) * S + (c) * C) >> 12))
    for (int k = 0; k < 2; k++) for (int i = 0; i < 4; i++) e[k][i] = DREH(q[i][0] * (w + 3 * k), q[i][1] * (10 + 3 * k));
    for (int k = 0; k < 2; k++) for (int i = 0; i < 4; i++) { linie(o, e[k][i], e[k][(i + 1) & 3], 0x3838f0); if (k) linie(o, e[k][i] + 0x10000, e[k][(i + 1) & 3] + 0x10000, 0x3838f0); }
    for (const u8 *z = (const u8 *)t; *z; z++) { u32 g = *z < sizeof gross_nr ? gross_nr[*z] : 255; if (g != 255) { u32 *p = frei, u = (g & 7) * 16, v = 78 + (g >> 3) * 22; p[1] = 0x2c3434ff; for (int i = 0; i < 4; i++) { p[2 + 2 * i] = DREH(x + (i & 1 ? W : 0), i >> 1 ? H / 2 + 1 : -H / 2); p[3 + 2 * i] = UV(u + (i & 1 ? 15 : 0), v + (i >> 1 ? 21 : 0), i == 0 ? PALA(PA_KUEHL) : i == 1 ? VS_Z : 0); } ein(o, p, 9); frei += 10; } x += *z == Z_LEER ? 6 : W; }
    u32 *p = frei; p[1] = 0x2a281418; p[2] = e[1][0]; p[3] = e[1][1]; p[4] = e[1][3]; p[5] = e[1][2]; ein(o, p, 5); frei += 6; seite(o, 0);     /* dunkler Grund, sonst liest man Rot auf Ziegelrot nicht */
}
