/* Alles ums Haus herum: Himmel, Horizont, Mond, ferne Haeuser, Baeume, Autos, fliessendes Wasser, Regen, Voegel. Was wo steht, sagt kleid_tab.c.
   Farben der Tageszeit stecken in den Paletten (kleid.c), deshalb wird hier fast alles ohne Toenung gemalt. */
#include "kleid.h"
#include "modi.h"
#include "ablauf.h"
#include "klang.h"
extern volatile u32 mess_gpu, laden_nr;
static int schirm_x(s32 x, s32 y, s32 z) { u32 a; return punkt(x, y, z, &a) < 170 ? 160 : (s16)a; }
static const u32 SW_[] = {SW_LAUB, SW_TANNE, SW_PALME, SW_SCHIRM, SW_BOOT, SW_KRAN, SW_GRAB, SW_FASS, SW_GLOCKE, SW_BUSCH, SW_LAMPE};
/* Fassaden: Lage auf der Seite, Punkte breit und hoch, Bloecke je Bild */
static const struct { u8 u, v, g; } FA_[] = {{0, 96, 63}, {64, 96, 63}, {128, 96, 63}, {192, 96, 63}, {0, 160, 63}, {64, 160, 63}, {128, 160, 31}, {160, 160, 31}, {192, 160, 31}, {224, 160, 31}, {128, 192, 31}, {160, 192, 31}, {192, 192, 31}, {224, 192, 31}};

static void g4(u32 *o, int y0, int y1, u32 a, u32 b) { if (y1 < 0 || y0 > 240) return; u32 *p = frei; p[1] = 0x38000000 | a; p[2] = XY(-8, y0); p[3] = a; p[4] = XY(328, y0); p[5] = b; p[6] = XY(-8, y1); p[7] = b; p[8] = XY(328, y1); ein(o, p, 8); frei += 9; }
/* Band mit 256 Texeln Umfang, auf 'breit' Punkte gestreckt */
static void band(u32 *o, int ver, int breit, int y, int h, int v, int vh, int pal, u32 f, int misch, int seite) {
    ver %= breit; if (ver < 0) ver += breit; int x = -ver;
    for (; x < 328; x += breit) for (int s = 0; s < 4; s++) { int a = x + breit * s / 4, e = x + breit * (s + 1) / 4; if (e < -8 || a > 328) continue; sprite(o, a, y, e - a, h, (u32)s * 64, v, 64, vh, pal, f, misch, seite); }
}
static void scheibe(u32 *o, int x, int y, int r, u32 f) { static const s8 E_[8][2] = {{24, 10}, {10, 24}, {-10, 24}, {-24, 10}, {-24, -10}, {-10, -24}, {10, -24}, {24, -10}}; for (int i = 0; i < 6; i += 2) { u32 *p = frei; p[1] = 0x28000000 | f; for (int k = 0; k < 4; k++) { static const u8 R_[3][4] = {{0, 1, 7, 2}, {7, 2, 6, 3}, {6, 3, 5, 4}}; const s8 *e = E_[R_[i >> 1][k]]; p[2 + k] = XY(x + e[0] * r / 26, y + e[1] * r / 26); } ein(o, p, 5); frei += 6; } }
/* Verlauf unter dem Horizont mit dem Fuellbefehl: kostet fast keine GPU-Zeit. Er kennt weder Versatz noch Ausschnitt, deshalb Bildpuffer und Wackeln hier einrechnen */
static void fuell(u32 *o, int oy, int y0, int y1, u32 a, u32 b) {
    for (int y = y0; y < y1; y += 4) { int u = y + 4 > y1 ? y1 : y + 4, v = y, k = (y - y0) * 256 / (y1 - y0); if (v < 0) v = 0; if (u > 240) u = 240; if (u <= v) continue;
        u32 f = ((((a & 0xff00ff) * (u32)(256 - k) + (b & 0xff00ff) * (u32)k) >> 8) & 0xff00ff) | ((((a & 0xff00) * (u32)(256 - k) + (b & 0xff00) * (u32)k) >> 8) & 0xff00), *p = frei; p[1] = 0x02000000 | f; p[2] = (u32)(oy + v) << 16; p[3] = (u32)(u - v) << 16 | 320; ein(o, p, 3); frei += 4; }
}
void NI himmel_malen(u32 *o, int b, int wx, int wy) {
    s32 hy = 120 - sinus(neig) * 320 / kosinus(neig), hb = hy + wy, ob = b ? 256 : 0, dreh = winkel * 2011 >> 12; const u32 *c = kl->himmel;
    band(o, dreh, 384, hy - 70, 74, (kl->hori & 3) * 64, 64, PALU(H_STADT_ + kl->hori), 0x808080, -1, VS_U0 + (kl->hori >> 2));
    if (kl->wolke) band(o, dreh + (s32)(bild_nr * (kl->wolkentempo + 1u) >> 4), 640, hy - 144, 96, 128, 64, PALD(P_WOLKEN), 0x808080, 1, VS_K);
    if (kl->fx & (FX_MOND | FX_SONNE)) { int x = 160 + (((kl->mond_w - winkel) & 4095) << 20 >> 20) * 2011 / 4096, y = hy - kl->mond_h; if (x > -60 && x < 380 && y > -60) { int s = kl->fx & FX_SONNE;
        if (s) { sprite(o, x - 15, y - 15, 30, 30, 64, 64, 64, 64, PALD(P_SCHEIN), 0xffffff, 1, VS_K); sprite(o, x - 48, y - 48, 96, 96, 64, 64, 64, 64, PALD(P_SCHEIN), 0x507090, 1, VS_K); } else { scheibe(o, x + 3, y + 3, 2, 0xa8c8d0); scheibe(o, x - 4, y + 1, 3, 0xb0d0d8); scheibe(o, x + 1, y - 5, 2, 0xb0d0d8); scheibe(o, x, y, 11, 0xd0ecf4); sprite(o, x - 34, y - 34, 68, 68, 64, 64, 64, 64, PALD(P_SCHEIN), 0x604030, 1, VS_K); } } }
    if (kl->fx & FX_STERNE) { u32 h = 77; for (int i = 0; i < 34; i++) { h = h * 1664525u + 1013904223u; int x = (int)((h >> 8 & 1023) - (dreh & 2047)) & 1023, y = hy - 60 - (int)(h >> 20 & 127); if (x > 319 || y < 0) continue; u32 g = 90 + (h >> 27) * 4 + ((bild_nr + (u32)i * 9 & 63) < 5 ? 50 : 0), *p = frei; p[1] = 0x68000000 | g | g << 8 | (g + 24 > 255 ? 255 : g + 24) << 16; p[2] = XY(x, y); ein(o, p, 2); frei += 3; } }
    /* Steil von oben gesehen endet der Kachelboden vor dem Horizont: Farbe bis dorthin, wo sicher Kacheln liegen */
    s32 y1; { u32 a; s32 s = sinus(winkel), c_ = kosinus(winkel); punkt(fokus_x - (s * 400 >> 12), 0, fokus_z + (c_ * 400 >> 12), &a); y1 = ((s32)a >> 16) + (neig > 240 ? 60 : 6); if (regie_an()) fuell(o, ob, (y1 > hy + 92 ? y1 : hy + 92) + wy, 240, c[6], c[6]); if (y1 > hy + 92) fuell(o, ob, hb + 91, y1 + wy, c[6], c[6]); }
    fuell(o, ob, hb, hb + 54, c[4], c[5]); if (regie_an() || y1 > hy + 54) fuell(o, ob, hb + 54, hb + 92, c[5], c[6]); g4(o, hy - 44, hy + 1, c[2], c[3]); g4(o, hy - 120, hy - 43, c[1], c[2]); if (hy > 100) g4(o, -10, hy - 119, c[0], c[1]);
#ifdef LUECKEN
    { u32 *q = frei; q[1] = 0x60ff00ff; q[2] = XY(-8, -8); q[3] = 340 | 260 << 16; ein(o, q, 3); frei += 4; }
#endif
    u32 *p = frei, oy = b ? 256 : 0; p[1] = 0xe3000000 | oy << 10; p[2] = 0xe4000000 | 319 | (oy + 239) << 10; p[3] = 0xe5000000 | (wx & 0x7ff) | ((oy + wy) & 0x7ff) << 11; p[4] = 0xe1000200; p[5] = 0xe2000000; p[6] = 0xe6000000; ein(o, p, 6); frei += 7;
}

/* Steht die Kamera, bleiben Haeuser, Autos und Bilder ringsum dieselben Pakete: einmal je Bildpuffer rechnen, danach nur noch einhaengen */
enum { DP_W = 3000, DP_N = 330 }; static u32 dp[2][DP_W]; static struct { u32 *o, *p; } dl[2][DP_N]; static int dl_n[2], dl_gut[2], dl_b;
/* ein und sprite, die sich den Platz in der Liste merken */
static void ein_m(u32 *o, u32 *p, u32 w) { ein(o, p, w); if (dl_n[dl_b] < DP_N) { dl[dl_b][dl_n[dl_b]].o = o; dl[dl_b][dl_n[dl_b]++].p = p; } }
static void sprite_m(u32 *o, int x, int y, int w, int h, u32 u, u32 v, int uw, int vh, int pal, u32 farbe, int misch, int seite) { sprite(o, x, y, w, h, u, v, uw, vh, pal, farbe, misch, seite); if (dl_n[dl_b] < DP_N) { dl[dl_b][dl_n[dl_b]].o = o; dl[dl_b][dl_n[dl_b]++].p = frei - 10; } }
#define ein ein_m
#define sprite sprite_m
static void plakat(const KlDing *d) {
    u32 a, sw = SW_[d->bild]; int t = punkt(d->x, 0, d->z, &a); if (t < 1150) return; s32 px = (s16)a, py = (s32)a >> 16, b = d->w * 320 / t, l = d->h * 320 / t; if (px < -b || px > 320 + b) return;
    sprite(fach(d->x, 0, d->z, 0), px - b / 2, py - l, b, l, sw & 255, sw >> 8 & 255, (int)(sw >> 16 & 255) + 1, (int)(sw >> 24) * 8, PALU(S_LAUB_ + d->bild), d->farbe ? d->farbe : 0x808080, -1, VS_U3);
    if (d->bild == S_LAMPE_ - S_LAUB_) { s32 r = (kl->fx & FX_LATERNEN ? 150 : 60) * 320 / t; int y = py - l * 57 / 64; if (kl->fx & FX_LATERNEN) { sprite(fach(d->x, -300, d->z, 1), px - r, y - r, 2 * r, 2 * r, 64, 64, 64, 64, PALD(P_SCHEIN), 0x707070, 1, VS_K); sprite(SPAD_KOEPFE + OTN - 2, px - r, py - r / 4, 2 * r, r / 2, 64, 64, 64, 64, PALD(P_SCHEIN), 0x484848, 1, VS_K); } }
}
static void viereck(u32 *o, const u32 *e, int a, int b, int c, int d, int fa, int nu, int nv, u32 f) {      /* a oben links, b oben rechts, c unten links, d unten rechts */
    u32 *p = frei, u = FA_[fa].u, v = FA_[fa].v, g = FA_[fa].g, w = g * (u32)nu / 4, h = g * (u32)nv / 4; p[1] = 0x2c000000 | f; p[2] = e[a]; p[3] = UV(u, v + g - h, PALU(F_MINT_ + fa)); p[4] = e[b]; p[5] = UV(u + w, v + g - h, VS_U2); p[6] = e[c]; p[7] = UV(u, v + g, 0); p[8] = e[d]; p[9] = UV(u + w, v + g, 0); ein(o, p, 9); frei += 10;
}
/* Haus im Hintergrund: hoechstens zwei Waende und das Dach. Lange Waende in Stuecken zu einem Bild, sonst verzieht sich die Textur */
static void NI fernhaus(const KlDing *d) {
    u32 a; int t = punkt(d->x, 0, d->z, &a); s32 r = (d->w + d->t) * 160 / (t > 200 ? t : 200); if (t < 1180 || (s16)a < -r - 20 || (s16)a > 340 + r) return;
    s32 x0 = d->x - d->w / 2, x1 = d->x + d->w / 2, z0 = d->z - d->t / 2, z1 = d->z + d->t / 2, h = d->h, da = d->dach ? (d->dach == 1 || d->dach == 3 ? d->t : d->w) * 3 / 8 : 0; u32 *o = fach(d->x, 0, d->z, 0); int fa = d->bild, klein = FA_[fa].g < 40;
    for (int s = 0; s < 2; s++) { int vorn = s ? cam[0] < x0 || cam[0] > x1 : cam[2] < z0 || cam[2] > z1; if (!vorn) continue; s32 l = s ? z1 - z0 : x1 - x0, q = klein ? 220 : 300, n = (l + q / 2) / q; if (n < 1) n = 1; if (n > 4) n = 4; int nv = klein ? 4 : h > 300 ? 4 : h > 200 ? 3 : 2; u32 e[4], vor[2] = {0, 0}; u32 f = s ? (cam[0] < x0 ? 0x787878 : 0x484c58) : cam[2] < z0 ? 0x686868 : 0x404450; if (d->farbe) f = toenen(d->farbe, f);
        s32 fx = cam[0] < x0 ? x0 : x1, fz = cam[2] < z0 ? z0 : z1; for (int i = 0; i <= n; i++) { s32 w = l * i / n, x = s ? fx : x0 + w, z = s ? z0 + w : fz; punkt(x, -h, z, &e[1]); punkt(x, 0, z, &e[3]); if (i) { e[0] = vor[0]; e[2] = vor[1]; viereck(o, e, 0, 1, 2, 3, fa, 4, nv, f); } vor[0] = e[1]; vor[1] = e[3]; }
        if (d->dach == (s ? 1 : 2)) { u32 g[3]; punkt(s ? fx : x0, -h, s ? z0 : fz, &g[0]); punkt(s ? fx : x1, -h, s ? z1 : fz, &g[1]); punkt(s ? fx : d->x, -h - da, s ? d->z : fz, &g[2]); u32 *p = frei, u = FA_[fa].u, v = FA_[fa].v; p[1] = 0x24000000 | f; p[2] = g[0]; p[3] = UV(u, v + 3, PALU(F_MINT_ + fa)); p[4] = g[1]; p[5] = UV(u + 3, v + 3, VS_U2); p[6] = g[2]; p[7] = UV(u + 1, v, 0); ein(o, p, 7); frei += 8; } }
    if (!d->dach) { if (-cam[1] <= h) return; u32 e[4]; punkt(x0, -h, z1, &e[0]); punkt(x1, -h, z1, &e[1]); punkt(x0, -h, z0, &e[2]); punkt(x1, -h, z0, &e[3]); viereck(o, e, 0, 1, 2, 3, d->dachbild, 4, 4, 0x606468); return; }
    s32 ue = 18; x0 -= ue; x1 += ue; z0 -= ue; z1 += ue; h -= 10; u32 e[6]; int walm = d->dach == 3, quer = d->dach == 2; s32 ein_ = walm ? (z1 - z0) / 2 : 0;
    punkt(x0, -h, z0, &e[0]); punkt(x1, -h, z0, &e[1]); punkt(x0, -h, z1, &e[2]); punkt(x1, -h, z1, &e[3]); if (quer) { punkt(d->x, -h - da, z0, &e[4]); punkt(d->x, -h - da, z1, &e[5]); } else { punkt(x0 + ein_, -h - da, d->z, &e[4]); punkt(x1 - ein_, -h - da, d->z, &e[5]); }
#define VORN(p, q, r) (((s16)e[q] - (s16)e[p]) * (((s32)e[r] >> 16) - ((s32)e[p] >> 16)) - (((s32)e[q] >> 16) - ((s32)e[p] >> 16)) * ((s16)e[r] - (s16)e[p]) > 0)
    if (quer) { if (VORN(5, 4, 0)) viereck(o, e, 5, 4, 2, 0, d->dachbild, 4, 4, 0x787878); if (VORN(4, 5, 3)) viereck(o, e, 4, 5, 1, 3, d->dachbild, 4, 4, 0x505460); }
    else { if (VORN(4, 5, 1)) viereck(o, e, 4, 5, 0, 1, d->dachbild, 4, 4, 0x707070); if (VORN(5, 4, 2)) viereck(o, e, 5, 4, 3, 2, d->dachbild, 4, 4, 0x505460); if (walm) { if (VORN(4, 0, 2)) viereck(o, e, 4, 4, 2, 0, d->dachbild, 4, 4, 0x808080); if (VORN(5, 3, 1)) viereck(o, e, 5, 5, 1, 3, d->dachbild, 4, 4, 0x484c58); } }
}
/* Einfarbiger Kasten: Autos, Stege, Buden. Farbe in kl_ton getoent */
static void NI klotz(u32 *o, s32 x0, s32 x1, s32 y0, s32 y1, s32 z0, s32 z1, u32 f) {
    u32 e[8]; for (int i = 0; i < 8; i++) if (punkt(i & 1 ? x1 : x0, i & 2 ? -y1 : -y0, i & 4 ? z1 : z0, &e[i]) < 300) return; f = toenen(f, kl_ton);
#define F4(a, b, c, d, g) { u32 *p = frei; p[1] = 0x28000000 | toenen(f, g); p[2] = e[a]; p[3] = e[b]; p[4] = e[c]; p[5] = e[d]; ein(o, p, 5); frei += 6; }
    if (cam[0] < x0) F4(6, 2, 4, 0, 0x707070) else if (cam[0] > x1) F4(3, 7, 1, 5, 0x484c54) if (cam[2] < z0) F4(2, 3, 0, 1, 0x606060) else if (cam[2] > z1) F4(7, 6, 5, 4, 0x404450) if (-cam[1] > y1) F4(6, 7, 2, 3, 0x909090)
}
static void auto_(const KlDing *d) {
    u32 a; int t = punkt(d->x, 0, d->z, &a); if (t < 900 || (s16)a < -40 || (s16)a > 360) return; u32 *o = fach(d->x, 0, d->z, 0); s32 l = d->bild ? 34 : 78, b = d->bild ? 78 : 34;
    klotz(o, d->x - l * 6 / 10, d->x + l * 6 / 10, 46, 76, d->z - b * 6 / 10, d->z + b * 6 / 10, 0x483828); klotz(o, d->x - l, d->x + l, 14, 48, d->z - b, d->z + b, d->farbe);
    for (int i = 0; i < 2; i++) { s32 v = i ? 46 : -46; klotz(o, d->x + (d->bild ? -36 : v - 12), d->x + (d->bild ? 36 : v + 12), 0, 24, d->z + (d->bild ? v - 12 : -36), d->z + (d->bild ? v + 12 : 36), 0x181818); }
    if (kl->fenster) for (int i = -1; i < 2; i += 2) { u32 q; s32 x = d->x + (d->bild ? i * 22 : l), z = d->z + (d->bild ? -b : i * 22); int w = punkt(x, -32, z, &q); s32 r = 30 * 320 / w; if (w > 300) sprite(fach(x, -30, z, 1), (s16)q - r, ((s32)q >> 16) - r, 2 * r, 2 * r, 64, 64, 64, 64, PALD(P_SCHEIN), 0x70b0c0, 1, VS_K); }
}
static void effekte_malen(void);
#undef ein
#undef sprite
void NI dinge_malen(int b) {
    effekte_malen(); if (kam_ruht && dl_gut[b]) { for (int i = 0; i < dl_n[b]; i++) { u32 *o = dl[b][i].o, *p = dl[b][i].p; p[0] = (p[0] & 0xff000000) | *o; *o = (u32)p & 0xffffff; } }
    else { u32 *alt = frei; dl_b = b; dl_n[b] = 0; frei = dp[b];
    const KlDing *d = kl->d; for (int i = kl->dn; i; i--, d++) { if (frei > dp[b] + DP_W - 340) break; switch (d->typ) { case D_BILD: plakat(d); break; case D_HAUS: fernhaus(d); break; case D_AUTO: auto_(d); break;
        case D_KASTEN: { u32 a; int t = punkt(d->x, 0, d->z, &a); if (t < 700) break; klotz(fach(d->x, 0, d->z, 0), d->x - d->w / 2, d->x + d->w / 2, d->dach * 4, d->h, d->z - d->t / 2, d->z + d->t / 2, d->farbe); } break; } }
    dl_gut[b] = dl_n[b] < DP_N; frei = alt; }
    if (kl->fx & FX_VOEGEL && !einsturz) for (int i = 0; i < 5; i++) { s32 w = (s32)bild_nr * 5 + i * 170, x = (sinus(w) * (900 + i * 60)) >> 12, z = 300 + ((kosinus(w) * 700) >> 12), y = -900 - i * 34; u32 a; int t = punkt(x, y, z, &a); if (t < 500) continue; int f = sinus((s32)bild_nr * 260 + i * 900) * 3 >> 12, l = 26 * 320 / t; s32 px = (s16)a, py = (s32)a >> 16; linie(SPAD_KOEPFE + 90, XY(px - l, py - f), XY(px, py), toenen(0x606060, kl_ton)); linie(SPAD_KOEPFE + 90, XY(px + l, py - f), XY(px, py), toenen(0x606060, kl_ton)); }
}
/* Ueber der Szene: Regen */
void NI wetter_malen(u32 *o) {
    if (!(kl->fx & FX_REGEN) || (innen_an && innen_drin)) return; int n = knapp ? 20 : mess_gpu > 900000 ? 30 : 56; u32 h = 99; for (int i = 0; i < n; i++) { h = h * 1664525u + 1013904223u; int v = 9 + (int)(h >> 28), y = (int)((h >> 8 & 255) + bild_nr * (u32)v) & 255, x = (int)((h >> 16 & 511) - y / 5 - winkel / 8) & 511; if (x > 330) continue; u32 *p = frei; p[1] = 0x42000000 | (0x3c3630 + (h >> 30) * 0x101010); p[2] = XY(x, y - 8); p[3] = XY(x - 2 - v / 8, y + v); ein(o, p, 3); frei += 4; }
    u32 *p = frei; p[1] = 0xe1000200 | M_ADD; ein(o, p, 1); frei += 2;
}
/* Wasser fliesst: Die Kachel wird im VRAM um eine Zeile gerollt */

/* Sandbett: ebenso. Alle seine Pakete haengen in einem Fach, also genuegen Anfang und Ende der Kette */
static u32 sp_[2][1400], *sp_ende[2], sp_farbe[2]; static int sp_gut[2];
void sand_gemerkt(u32 *o, u32 farbe, int b) {
    if (!kam_ruht || !sp_gut[b] || sp_farbe[b] != farbe) { u32 *alt = frei, v = *o; frei = sp_[b]; sand_malen(o, farbe); frei = alt; sp_ende[b] = *o == v ? 0 : (u32 *)*o; sp_farbe[b] = farbe; sp_gut[b] = 1; return; }
    if (sp_ende[b]) { sp_[b][0] = 9u << 24 | *o; *o = (u32)sp_ende[b]; }
}
/* --- Was beim Einsturz frei wird: Wasser aus dem Tank, Korn aus der Zelle, die Glocke aus dem Turm. Nur Bild und Ton, die Statik weiss nichts davon --- */
static struct { s16 da; s16 rest, r, h; s32 x, z; } nass, korn;      /* da: 0 noch nicht, sonst Bilder seither */
static struct { s32 x, y, z, vx, vy, vz; u8 frei, ruht, drall; } gl; static u32 lade_alt, laeut, ereig_alt; static int strom_soll, strom_ist, strom_t;
void umgebung_start(void) { dl_gut[0] = dl_gut[1] = sp_gut[0] = sp_gut[1] = 0; nass.da = nass.rest = nass.r = korn.da = korn.rest = korn.r = korn.h = 0; gl.frei = gl.ruht = 0; strom_soll = strom_ist = 1; strom_t = 0; laeut = 0; }
/* Ist aus diesem Kasten etwas herausgebrochen oder schlaegt er unten auf? Dann der Ort */
static int NI austritt(int x0, int x1, int y0, int y1, int z0, int z1, s32 *o) {
    for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) { int c = PI(x, y, z), b = bes[c]; if (!heil[c]) continue; if (stoff[c] && (!b || koerper[b].pos[1] < -300 << 8)) continue;
        if (b) for (int i = 0; i < 3; i++) o[i] = koerper[b].pos[i] >> 8; else { o[0] = (x - 8) * 64 + 32; o[1] = -y * 64 - 32; o[2] = (z - 6) * 64 + 32; for (int i = 1; i < MAXK; i++) if (koerper[i].da && koerper[i].nz > 100) for (int j = 0; j < 3; j++) o[j] = koerper[i].pos[j] >> 8; } return 1; }
    return 0;
}
void nass_los(s32 x, s32 z) { if (nass.da) return; nass.da = 1; nass.rest = 210; nass.x = x; nass.z = z; wackel = 18; klang(TON_RIESELN, 127, schirm_x(x, 0, z), -8); for (int i = 0; i < 9; i++) staub_neu(x + zufall(360) - 180, -30 - zufall(120), z + zufall(360) - 180, zufall(90) - 45, 20 + zufall(30), zufall(90) - 45, 44, 3); }
static int wasser_bei(s32 x, s32 z) { int i = (x + 1024) >> 7, j = (z + 1024) >> 7, b = -1; if (i < 0 || j < 0 || i > 15 || j > 15) return 0; for (int n = 0; n < kl->bn; n++) { const KlBoden *w = &kl->b[n]; if (i >= w->i0 && i <= w->i1 && j >= w->j0 && j <= w->j1) b = w->bild; } return b == B_FLUSS_ || b == B_MEER_ || b == B_HAFEN_; }
void umgebung_schritt(void) {
    s32 o[3]; if (lade_alt != laden_nr) { lade_alt = laden_nr; umgebung_start(); strom_ist = 0; }
    if (kl->fx & FX_TANK || nass.da) {
        if (!nass.da && bild_nr & 1) for (int i = 1; i < MAXK; i++) if (koerper[i].da && koerper[i].nz > 60 && koerper[i].pos[1] < -300 << 8) splitter_neu((koerper[i].pos[0] >> 8) + zufall(200) - 100, (koerper[i].pos[1] >> 8) + 90, (koerper[i].pos[2] >> 8) + zufall(200) - 100, 0, 60, 0, 0xe8c8a0, 2);      /* schon im Kippen laeuft es aus */
        if (!nass.da && !(bild_nr & 3) && n_eingriffe && austritt(8, 15, 7, 9, 3, 10, o)) { nass.da = 1; nass.rest = 210; nass.x = o[0]; nass.z = o[2]; wackel = 18; klang(TON_RIESELN, 127, schirm_x(o[0], 0, o[2]), -8); for (int i = 0; i < 9; i++) staub_neu(o[0] + zufall(360) - 180, -30 - zufall(120), o[2] + zufall(360) - 180, zufall(90) - 45, 20 + zufall(30), zufall(90) - 45, 44, 3); splitter_neu(o[0], -160, o[2], 0, -120, 0, 0xf0d8b0, 24); }
        if (nass.da) { nass.da += nass.da < 999; if (nass.rest) { nass.rest--; int s = nass.rest > 120 ? 3 : 1; splitter_neu(nass.x + zufall(300) - 150, -60, nass.z + zufall(300) - 150, zufall(200) - 100, -40 - nass.rest / 2, zufall(200) - 100, nass.rest & 1 ? 0xf0dcc0 : 0xc89860, s); if (nass.rest % 60 == 0) klang(TON_RIESELN, nass.rest / 2 + 20, schirm_x(nass.x, 0, nass.z), -10); } if (nass.r < 620) nass.r += (s16)(1 + (620 - nass.r) / 26); } }
    if (kl->fx & FX_KORN) {
        if (!korn.da && !(bild_nr & 3) && n_eingriffe && austritt(8, 9, 4, 10, 5, 8, o)) { korn.da = 1; korn.rest = 260; korn.x = o[0]; korn.z = o[2]; }
        if (korn.da) { korn.da += korn.da < 999; if (korn.rest) { korn.rest--; if (korn.r < 330) korn.r += (s16)(1 + (330 - korn.r) / 40); if (korn.h < 170 && korn.rest & 1) korn.h++; for (int i = 0; i < 2; i++) splitter_neu(korn.x + zufall(40) - 20, -korn.h - 60 - zufall(260), korn.z + zufall(40) - 20, 0, 60, 0, i ? 0x58b8e8 : 0x3890c8, 1); if (korn.rest % 14 == 0) staub_neu(korn.x + zufall(120) - 60, -korn.h - 20, korn.z + zufall(120) - 60, zufall(50) - 25, 10, zufall(50) - 25, 30, 1); if (korn.rest % 52 == 51) klang(TON_RIESELN, 90, schirm_x(korn.x, 0, korn.z), 0); } } }
    if (kl->fx & FX_GLOCKE) {
        u32 e = 0; for (int i = 0; i < 8; i++) e += n_ereignisse[i]; if (laeut) laeut--;
        if (!gl.frei && e != ereig_alt && n_eingriffe && !laeut) { laeut = 70; klang(TON_STERN, 74, schirm_x(-192, -550, -64), -24); klang(TON_STERN, 40, schirm_x(-192, -550, -64), -17); }      /* der Turm bebt: die Glocke schlaegt leise an */
        ereig_alt = e; if (!gl.frei && !(bild_nr & 3) && n_eingriffe && austritt(3, 6, 8, 9, 3, 6, o)) { gl.frei = 1; gl.x = o[0] << 4; gl.y = (o[1] < -120 ? o[1] : -120) << 4; gl.z = o[2] << 4; gl.vx = zufall(120) - 60; gl.vz = -150; gl.vy = -60; }
        if (gl.frei && !gl.ruht) { gl.vy += 20; gl.x += gl.vx; gl.y += gl.vy; gl.z += gl.vz; if (gl.y > 0) { int v = gl.vy; gl.y = 0; gl.vy = -v * 9 / 20; gl.vx = gl.vx * 3 / 4; gl.vz = gl.vz * 3 / 4; gl.drall ^= 1; if (v < 60) gl.ruht = 1; else { s32 x = gl.x >> 4, z = gl.z >> 4; int s = schirm_x(x, 0, z); klang(TON_STERN, klemme(v / 2 + 50, 50, 127), s, -26); klang(TON_STERN, klemme(v / 3 + 40, 40, 120), s, -19); splitter_neu(x, -10, z, 0, -80, 0, 0x60d0ff, klemme(v / 24, 2, 12)); if (wackel < 6) wackel = 6; } } } }
    if (kl->fx & FX_WASSER) for (int i = 1 + (int)(bild_nr % 3); i < MAXK; i += 3) { K *k = &koerper[i]; if (!k->da || k->ruht || !k->nz) continue; s32 x = k->pos[0] >> 8, z = k->pos[2] >> 8, u = -(k->pos[1] >> 8) - klemme(k->halb[1], 0, 300); if (u > 40 || !wasser_bei(x, z)) continue; s32 hx = k->halb[0], hz = k->halb[2]; x += zufall(2 * hx + 2) - hx; z += zufall(2 * hz + 2) - hz; splitter_neu(x, -8, z, 0, -110, 0, zufall(2) ? 0xf8f0e0 : 0xd0b080, 2); if (zufall(5) == 0) staub_neu(x, -20, z, 0, 40, 0, 26, 3); }
    if (kl->fenster && gefallen >= 12 && strom_t < 60) { strom_t++; static const u8 M[8] = {1, 0, 1, 1, 0, 1, 0, 0}; strom_soll = strom_t < 48 ? M[strom_t / 6] : 0; if (strom_t == 1) splitter_neu(0, -300, -100, 0, 0, 0, 0xffd080, 6); }      /* erst flackert das Licht, dann ist es aus */
}
static void NI kegel_malen(s32 x, s32 z, s32 r, s32 h) {
    u32 e[10], t; int w = punkt(x, -h, z, &t); if (w < 300) return; u32 *o = fach(x, -h / 3, z, 0); for (int i = 0; i < 10; i++) { s32 q = r * (15 + (i * 7 & 3)) >> 4; if (punkt(x + (kosinus(i * 410) * q >> 12), -1, z + (sinus(i * 410) * q >> 12), &e[i]) < 200) return; }
    u32 bild = art_bild[W_KORN], uv = (bild & 7) * 32 | (bild >> 3) * 32 << 8;
    for (int i = 0; i < 10; i++) { int j = i == 9 ? 0 : i + 1; if (((s16)e[i] - (s16)t) * (((s32)e[j] >> 16) - ((s32)t >> 16)) - (((s32)e[i] >> 16) - ((s32)t >> 16)) * ((s16)e[j] - (s16)t) >= 0) continue; int l = 118 + (sinus(i * 410 + 2900) * 44 >> 12); u32 f = toenen((u32)l * 0x10101, kl_ton), *p = frei; p[1] = 0x34000000 | toenen(f, 0xa0a0a0); p[2] = t; p[3] = (uv + 15) | (u32)PALW(W_KORN, 0) << 16; p[4] = f; p[5] = e[i]; p[6] = (uv + 0x1f00) | (u32)VS_FERN << 16; p[7] = f; p[8] = e[j]; p[9] = uv + 0x1f1f; ein(o, p, 9); frei += 10; }
}
static void NI pfuetze_malen(void) {
    u32 e[12], m, *o = SPAD_KOEPFE + OTN - 2; if (punkt(nass.x, 0, nass.z, &m) < 300) return; for (int i = 0; i < 12; i++) { s32 q = nass.r * (13 + (i * 5 & 3)) >> 4; if (punkt(nass.x + (kosinus(i * 341) * q >> 12), 0, nass.z + (sinus(i * 341) * q >> 12), &e[i]) < 200) return; }
    for (int i = 0; i < 12; i++) { int j = i == 11 ? 0 : i + 1; u32 *p = frei; p[1] = 0xe1000200; p[2] = 0x32c89860; p[3] = m; p[4] = 0xb89868; p[5] = e[i]; p[6] = 0xb89868; p[7] = e[j]; ein(o, p, 7); frei += 8; }
}
/* Schwall: zwei Kraenze aus Wasser laufen nach aussen, oben durchsichtig */
static void NI schwall_malen(int t) {
    if (t < 1 || t > 44) return; s32 r = 90 + t * 13 - t * t / 8, h = 250 * sinus(200 + t * 38) >> 12; u32 a = 0, b = 0, hell = (u32)(200 - t * 4); hell = hell / 2 | hell * 7 / 8 << 8 | hell << 16;
    for (int i = 0; i < 13; i++) { int w = (i % 12) * 341; s32 x = nass.x + (kosinus(w) * r >> 12), z = nass.z + (sinus(w) * r >> 12), k = h * (10 + (i % 12 * 5 & 7)) / 14; u32 c, d; if (punkt(x, 0, z, &c) < 260) { a = 0; continue; } punkt(x + (kosinus(w) * h >> 14), -k, z + (sinus(w) * h >> 14), &d);
        if (a) { u32 *p = frei; p[1] = 0xe1000200 | M_ADD; p[2] = 0x3a000000 | hell; p[3] = a; p[4] = hell; p[5] = c; p[6] = 0x180c04; p[7] = b; p[8] = 0x180c04; p[9] = d; ein(fach(x, -30, z, 1), p, 9); frei += 10; } a = c; b = d; }
}
static void NI effekte_malen(void) {
    if (nass.da) { pfuetze_malen(); schwall_malen(nass.da); schwall_malen(nass.da - 13); } if (korn.da) kegel_malen(korn.x, korn.z, korn.r, korn.h);
    if (gl.frei) { u32 a; s32 x = gl.x >> 4, y = gl.y >> 4, z = gl.z >> 4; int t = punkt(x, y, z, &a); if (t > 300) { s32 b = 144 * 320 / t; if (gl.drall && !gl.ruht) sprite(fach(x, y - 40, z, 1), (s16)a + b / 2, ((s32)a >> 16) - b, -b, b, SW_GLOCKE & 255, SW_GLOCKE >> 8 & 255, (int)(SW_GLOCKE >> 16 & 255) + 1, (int)(SW_GLOCKE >> 24) * 8, PALU(S_GLOCKE_), 0x808080, -1, VS_U3); else sprite(fach(x, y - 40, z, 1), (s16)a - b / 2, ((s32)a >> 16) - b, b, b, SW_GLOCKE & 255, SW_GLOCKE >> 8 & 255, (int)(SW_GLOCKE >> 16 & 255) + 1, (int)(SW_GLOCKE >> 24) * 8, PALU(S_GLOCKE_), 0x808080, -1, VS_U3); } }
    if (kl->fx & FX_RAUCH && !knapp) { const KlDing *d = kl->d; for (int n = kl->dn; n; n--, d++) if (d->typ == D_KASTEN && d->h > 600) for (int i = 0; i < 5; i++) { u32 al = (bild_nr + (u32)i * 48) % 240, a; s32 x = d->x + (s32)al * 5 / 4, y = -d->h - (s32)al * 6 / 5; int t = punkt(x, y, d->z, &a); if (t < 600) continue; s32 r = (26 + (s32)al / 3) * 320 / t, X = (s16)a, Y = (s32)a >> 16; if (X < -r || X > 320 + r) continue; u32 *p = frei, u = (u32)(i & 1) * 64, v = (u32)(i >> 1 & 1) * 64; p[1] = 0x2e000000 | toenen(0x707070, kl_ton); p[2] = XY(X - r, Y - r); p[3] = UV(u, v, PALS(3, (al >> 4) + 1)); p[4] = XY(X + r, Y - r); p[5] = UV(u + 63, v, VS_D); p[6] = XY(X - r, Y + r); p[7] = UV(u, v + 63, 0); p[8] = XY(X + r, Y + r); p[9] = UV(u + 63, v + 63, 0); ein(fach(d->x, -300, d->z, 0), p, 9); frei += 10; } }
}
/* Wasser fliesst: Die Kachel wird im VRAM um eine Zeile gerollt. Hier geht auch der Strom aus. Beides braucht eine stehende GPU */
void umgebung_bild(void) {
    if (strom_ist != strom_soll) { gpu_warten(); strom_ist = strom_soll; if (kl->fenster) kleid_strom(strom_ist); }
    if (!(kl->fx & FX_WASSER) || bild_nr & 3) return; static const u8 W[4] = {B_MEER_, B_HAFEN_, B_FLUSS_, 255}; gpu_warten();
    for (int i = 0; W[i] != 255; i++) { int x = 768 + (W[i] & 7) * 8, y = 256 + (W[i] >> 3) * 32; GP0 = 0x80000000; GP0 = XY(x, y + 31); GP0 = XY(832 + 56, 256 + 255); GP0 = XY(8, 1); for (int z = 30; z >= 0; z--) { GP0 = 0x80000000; GP0 = XY(x, y + z); GP0 = XY(x, y + z + 1); GP0 = XY(8, 1); } GP0 = 0x80000000; GP0 = XY(832 + 56, 256 + 255); GP0 = XY(x, y); GP0 = XY(8, 1); }
    GP0 = 0x01000000;
}
