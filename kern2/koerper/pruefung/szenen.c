#include "szenen.h"
#include "stoffe.h"
#ifndef PR_LUPE
#define PR_LUPE 0
#endif
u32 pr_tick, pr_gesamt; u8 pr_weich = 1; static u32 nr, h, z, ende; static u16 energie[KOE_ZELLEN];
const char *const PR_NAME[] = {"wand", "ecke", "schornstein", "haus", "platte", "stapel", "block", "dach", "balken", "ganz",
  "turm", "loch", "kante", "bruecke", "viele", "schuss", "geschoss", "schutthang", "auflage", "kippt", "nachbar"}; const u32 PR_ANZAHL = 21;
static u32 zuf(u32 n) { z = z * 1664525u + 1013904223u; return (z >> 16) % n; }
static void b(int x, int y, int zz, int st) { if ((u32)x < KOE_NX && (u32)y < KOE_NY && (u32)zz < KOE_NZ && !koe_wem((u16)KOE_IDX(x, y, zz))) { koe_steht((u16)KOE_IDX(x, y, zz), (u8)st); pr_gesamt++; } }
static void kasten(int x0, int x1, int y0, int y1, int z0, int z1, int st) { for (int y = y0; y <= y1; y++) for (int q = z0; q <= z1; q++) for (int x = x0; x <= x1; x++) b(x, y, q, st); }
static void rohr(int x0, int x1, int y0, int y1, int z0, int z1, int st) { for (int y = y0; y <= y1; y++) for (int q = z0; q <= z1; q++) for (int x = x0; x <= x1; x++) if (x == x0 || x == x1 || q == z0 || q == z1) b(x, y, q, st); }
static void luft(int x0, int x1, int y0, int y1, int z0, int z1) { for (int y = y0; y <= y1; y++) for (int q = z0; q <= z1; q++) for (int x = x0; x <= x1; x++) if (koe_wem((u16)KOE_IDX(x, y, q)) == 1) { koe_weg((u16)KOE_IDX(x, y, q)); pr_gesamt--; } }
/* zusammenhaengendes Stueck ab einem Block, nur Lagen y0..y1 und Kasten */
static u16 schl[KOE_ZELLEN];
static u8 stueck(int x0, int x1, int y0, int y1, int z0, int z1, int kx, int kz, int kippt) {
  u8 k = koe_neu(); int a = 0, e = 0; if (k == 255) return k;
  for (int y = y0; y <= y1 && !e; y++) for (int q = z0; q <= z1 && !e; q++) for (int x = x0; x <= x1; x++) if ((u32)x < KOE_NX && (u32)y < KOE_NY && (u32)q < KOE_NZ && koe_wem((u16)KOE_IDX(x, y, q)) == 1) { schl[e++] = (u16)KOE_IDX(x, y, q); koe_neu_block(schl[0]); break; }
  while (a < e) { int c = schl[a++], y = c / KOE_LAGE, r = c % KOE_LAGE, q = r / KOE_NX, x = r % KOE_NX; static const s8 D[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    for (int i = 0; i < 6; i++) { int X = x + D[i][0], Y = y + D[i][1], Q = q + D[i][2]; if (X < x0 || X > x1 || Y < y0 || Y > y1 || Q < z0 || Q > z1 || (u32)X >= KOE_NX || (u32)Y >= KOE_NY || (u32)Q >= KOE_NZ) continue;
      c = KOE_IDX(X, Y, Q); if (koe_wem((u16)c) == 1) { koe_neu_block((u16)c); schl[e++] = (u16)c; } } }
  koe_neu_fertig((s8)kx, (s8)kz, (u8)kippt); return k;
}
/* Stuecke, die auf einen freien Platz warten (PS1: 16 Plaetze). Sie stehen erst im Raster, wenn sie dran sind. */
static struct { u8 x0, x1, y0, y1, z0, z1, st; s32 v[3], w[3]; } wart[40]; static int wn, wa;
static void warte(int x0, int x1, int y0, int y1, int z0, int z1, int st, s32 v0, s32 v1, s32 v2, s32 w0, s32 w2) {
  wart[wn].x0 = (u8)x0; wart[wn].x1 = (u8)x1; wart[wn].y0 = (u8)y0; wart[wn].y1 = (u8)y1; wart[wn].z0 = (u8)z0; wart[wn].z1 = (u8)z1; wart[wn].st = (u8)st;
  wart[wn].v[0] = v0; wart[wn].v[1] = v1; wart[wn].v[2] = v2; wart[wn].w[0] = w0; wart[wn].w[1] = 0; wart[wn++].w[2] = w2;
}
static void nachschub(void) {
  while (wa < wn) { int q = wa, voll = 1; u8 k; for (int i = 0; i < KOE_KOERPER; i++) if (koe_koerper((u8)i)->zustand == KOE_FREI) voll = 0; if (voll) return;
    for (int y = wart[q].y0; y <= wart[q].y1; y++) for (int z_ = wart[q].z0; z_ <= wart[q].z1; z_++) for (int x = wart[q].x0; x <= wart[q].x1; x++) if (koe_wem((u16)KOE_IDX(x, y, z_))) return;      /* Zellen noch vergeben */
    kasten(wart[q].x0, wart[q].x1, wart[q].y0, wart[q].y1, wart[q].z0, wart[q].z1, wart[q].st); k = stueck(wart[q].x0, wart[q].x1, wart[q].y0, wart[q].y1, wart[q].z0, wart[q].z1, 0, 0, 0); koe_anstoss(k, wart[q].v, wart[q].w); wa++; }
}
static void haus(int x0, int z0, int w, int t) {       /* zwei Geschosse, Holzdecken, Stufendach, Innenwand */
  int x1 = x0 + w - 1, z1 = z0 + t - 1; rohr(x0, x1, 0, 3, z0, z1, ST_ZIEGEL); kasten(x0 + w / 2, x0 + w / 2, 0, 3, z0 + 1, z1 - 1, ST_ZIEGEL); kasten(x0, x1, 4, 4, z0, z1, ST_HOLZ); rohr(x0, x1, 5, 7, z0, z1, ST_ZIEGEL); kasten(x0, x1, 8, 8, z0, z1, ST_HOLZ); kasten(x0 + 1, x1 - 1, 9, 9, z0 + 1, z1 - 1, ST_HOLZ); if (w > 5 && t > 5) kasten(x0 + 2, x1 - 2, 10, 10, z0 + 2, z1 - 2, ST_HOLZ);
}
void pr_start(u32 n) {
  nr = n; pr_tick = pr_gesamt = 0; h = 2166136261u; z = n * 7919u + 13; wn = wa = 0; koe_start(); for (u32 i = 0; i < KOE_ZELLEN; i++) energie[i] = 0; ende = 500;
  if (n >= 1000) {                              /* Zufall: Mauern stehen, 1 bis 8 Stuecke fallen darauf */
    int i, w = (int)zuf(5), m = 1 + (int)zuf(8); for (i = 0; i < w; i++) { int x = (int)zuf(KOE_NX - 1), q = (int)zuf(KOE_NZ - 1), l = 1 + (int)zuf(6), y = (int)zuf(5); if (zuf(2)) kasten(x, x + l, 0, y, q, q, 1 + (int)zuf(3)); else kasten(x, x, 0, y, q, q + l, 1 + (int)zuf(3)); }
    for (i = 0; i < m; i++) { int x = (int)zuf(KOE_NX - 2), q = (int)zuf(KOE_NZ - 2), a = 1 + (int)zuf(5), t = 1 + (int)zuf(5), y = 5 + (int)zuf(KOE_NY - 6), hh = (int)zuf(4), st = 1 + (int)zuf(4), art = (int)zuf(4), y1 = y + hh > KOE_NY - 1 ? KOE_NY - 1 : y + hh; s32 v[3], o[3]; u8 k;
      if (art == 0) kasten(x, x + a, y, y1, q, q, st); else if (art == 1) { kasten(x, x + a, y, y1, q, q, st); kasten(x, x, y, y1, q, q + t, st); } else if (art == 2) kasten(x, x + a, y, y, q, q + t, st); else rohr(x, x + a, y, y1, q, q + t, st);
      k = stueck(x, x + a, y, y1, q, q + t, 0, 0, 0); if (k == 255) continue; for (int j = 0; j < 3; j++) { v[j] = (s32)zuf(20000) - 10000; o[j] = (s32)zuf(30000) - 15000; } koe_anstoss(k, v, o); }
    ende = 1200; return;
  }
  if (n == 0) { static const s32 V[3] = {0, 0, -4300}, W[3] = {-5200, 0, 0}; kasten(4, 13, 0, 6, 6, 6, ST_ZIEGEL); koe_anstoss(stueck(4, 13, 1, 6, 6, 6, 0, -127, 1), V, W); }
  if (n == 1) { kasten(8, 13, 0, 7, 4, 4, ST_ZIEGEL); kasten(8, 8, 0, 7, 5, 9, ST_ZIEGEL); kasten(9, 12, 4, 4, 5, 8, ST_HOLZ); luft(8, 9, 0, 1, 4, 5); luft(8, 8, 0, 1, 6, 7); luft(10, 11, 0, 1, 4, 4); stueck(0, 23, 2, 7, 0, 11, -90, -90, 1); }
  if (n == 2) { rohr(10, 13, 0, 11, 4, 7, ST_ZIEGEL); luft(11, 13, 1, 2, 4, 7); stueck(0, 23, 3, 11, 0, 11, 127, 0, 1); }
  if (n == 3) { haus(1, 2, 11, 9); haus(15, 2, 8, 9); luft(5, 11, 0, 2, 2, 10); stueck(1, 11, 3, 10, 2, 10, 127, 0, 1); ende = 700; }
  if (n == 4) { kasten(8, 8, 0, 3, 6, 6, ST_BETON); kasten(5, 12, 7, 7, 3, 9, ST_BETON); stueck(0, 23, 7, 7, 0, 11, 0, 0, 0); }
  if (n == 5) { kasten(4, 9, 3, 3, 3, 8, ST_BETON); stueck(4, 9, 3, 3, 3, 8, 0, 0, 0); kasten(6, 11, 5, 5, 4, 7, ST_ZIEGEL); stueck(6, 11, 5, 5, 4, 7, 0, 0, 0); kasten(5, 8, 7, 8, 5, 5, ST_ZIEGEL); stueck(5, 8, 7, 8, 5, 5, 0, 0, 0); kasten(8, 8, 7, 9, 3, 8, ST_HOLZ); stueck(8, 8, 7, 9, 3, 8, 0, 0, 0); kasten(5, 7, 10, 11, 4, 6, ST_BETON); stueck(5, 7, 10, 11, 4, 6, 0, 0, 0); }
  if (n == 6) { static const s32 V[3] = {3000, 0, 2000}, W[3] = {9000, 4000, 15000}; b(8, 8, 6, ST_ZIEGEL); koe_anstoss(stueck(8, 8, 8, 8, 6, 6, 0, 0, 0), V, W); ende = 200; }
  if (n == 7) { rohr(5, 14, 0, 3, 2, 9, ST_ZIEGEL); kasten(4, 15, 6, 6, 1, 10, ST_HOLZ); kasten(5, 14, 7, 7, 2, 9, ST_HOLZ); kasten(6, 13, 8, 8, 3, 8, ST_HOLZ); stueck(0, 23, 6, 8, 0, 11, 0, 0, 0); }
  if (n == 8) { kasten(4, 5, 0, 4, 5, 6, ST_BETON); kasten(3, 14, 8, 8, 5, 5, ST_HOLZ); stueck(0, 23, 8, 8, 0, 11, 0, 0, 0); }
  if (n == 9) { haus(1, 0, 14, 11); luft(1, 14, 0, 2, 0, 5); stueck(1, 14, 3, 10, 0, 10, 0, -127, 1); ende = 700; }
  if (n == 10) for (int i = 0; i < 5; i++) { kasten(4, 8, i, i, 4, 8, i & 1 ? ST_HOLZ : ST_BETON); stueck(4, 8, i, i, 4, 8, 0, 0, 0); }      /* genau aufeinander, ohne Hoehe: muss liegen bleiben */
  if (n == 11) { rohr(4, 13, 0, 3, 2, 10, ST_ZIEGEL); kasten(4, 13, 4, 4, 2, 10, ST_BETON); luft(7, 10, 4, 4, 4, 7); kasten(8, 9, 7, 8, 5, 6, ST_BETON); stueck(8, 9, 7, 8, 5, 6, 0, 0, 0); kasten(6, 11, 10, 10, 3, 8, ST_BETON); stueck(6, 11, 10, 10, 3, 8, 0, 0, 0); }      /* ein Klotz faellt durchs Loch, die Platte danach deckt es zu */
  if (n == 12) { static const s32 V[3] = {0, 0, 0}, W[3] = {900, 0, 0}; kasten(3, 10, 3, 10, 3, 3, ST_BETON); stueck(3, 10, 3, 10, 3, 3, 0, 0, 0); kasten(13, 18, 2, 7, 8, 8, ST_ZIEGEL); koe_anstoss(stueck(13, 18, 2, 7, 8, 8, 0, 0, 0), V, W); }
  if (n == 13) { kasten(4, 4, 0, 3, 5, 6, ST_BETON); kasten(13, 13, 0, 3, 5, 6, ST_BETON); kasten(4, 13, 4, 4, 5, 6, ST_BETON); stueck(4, 13, 4, 4, 5, 6, 0, 0, 0); kasten(17, 17, 0, 3, 5, 6, ST_BETON); kasten(22, 22, 0, 3, 5, 6, ST_BETON); kasten(17, 22, 5, 5, 5, 6, ST_ZIEGEL); stueck(17, 22, 5, 5, 5, 6, 0, 0, 0); }
  if (n == 14) for (int i = 0; i < 30; i++) { int x = i % 6, q = i / 6 % 5; warte(1 + x * 3, 2 + x * 3 + (i & 1), 3 + (i * 5) % 7, 4 + (i * 5) % 7, 1 + q * 2, 1 + q * 2, 1 + i % 3, (s32)zuf(6000) - 3000, 0, (s32)zuf(6000) - 3000, (s32)zuf(9000) - 4500, (s32)zuf(9000) - 4500); }
  if (n == 15) { static const s32 V[3] = {60000, 0, 0}, W[3] = {0, 0, 0}; kasten(12, 12, 0, 6, 3, 8, ST_BETON); stueck(12, 12, 0, 6, 3, 8, 0, 0, 0); kasten(3, 5, 2, 4, 5, 7, ST_ZIEGEL); koe_anstoss(stueck(3, 5, 2, 4, 5, 7, 0, 0, 0), V, W); }
  if (n == 16) { static const s32 V[3] = {60000, 0, 0}, W[3] = {0, 0, 0}; kasten(12, 12, 0, 7, 2, 9, ST_BETON); kasten(3, 5, 3, 5, 4, 6, ST_ZIEGEL); koe_anstoss(stueck(3, 5, 3, 5, 4, 6, 0, 0, 0), V, W); }
  if (n == 17) { kasten(3, 8, 3, 8, 3, 8, ST_ZIEGEL); koe_zerbroeseln(stueck(3, 8, 3, 8, 3, 8, 0, 0, 0)); ende = 900; }
  if (n == 18) { rohr(3, 12, 0, 3, 3, 8, ST_BETON); kasten(3, 12, 6, 6, 3, 8, ST_BETON); stueck(3, 12, 6, 6, 3, 8, 0, 0, 0); kasten(5, 10, 9, 9, 4, 7, ST_ZIEGEL); stueck(5, 10, 9, 9, 4, 7, 0, 0, 0); ende = 300; }      /* zwei Stuecke uebereinander auf stehenden Mauern */
  if (n == 19 || n == 20) {                     /* Hotel aus Level 8: vorn oder rechts fehlen die Pfeiler, es dreht sich um die uebrigen. 20: gegen den Nachbarn */
    int seite = n == 20, x, y, q; u8 k; kasten(0, 2, 0, 2, 9, 10, ST_ZIEGEL); if (!seite) kasten(7, 9, 0, 2, 9, 10, ST_ZIEGEL); else { kasten(0, 2, 0, 2, 0, 1, ST_ZIEGEL); kasten(0, 2, 0, 2, 3, 4, ST_ZIEGEL); }
    kasten(0, 9, 3, 3, 0, 11, ST_BETON); rohr(0, 9, 4, 5, 0, 11, ST_ZIEGEL); rohr(0, 9, 6, 6, 0, 11, ST_BETON); kasten(0, 9, 7, 7, 0, 11, ST_HOLZ); rohr(0, 9, 8, 9, 0, 11, ST_ZIEGEL); kasten(0, 9, 10, 10, 0, 11, ST_HOLZ);
    rohr(13, 19, 0, 6, 3, 11, ST_ZIEGEL); kasten(13, 19, 7, 7, 3, 11, ST_HOLZ); k = stueck(0, 9, 0, 10, 0, 11, seite ? 127 : 0, seite ? 0 : -127, 1);
    for (y = 0, q = 0; q < 12; q++) for (x = 0; x < 10; x++) if (koe_wem((u16)KOE_IDX(x, y, q)) == k + 2) koe_fuss(k, (u16)KOE_IDX(x, y, q)); ende = 1000; }
  nachschub();
}
static void misch(u32 v) { h = (h ^ (v & 255)) * 16777619u; h = (h ^ (v >> 8 & 255)) * 16777619u; h = (h ^ (v >> 16)) * 16777619u; }
u32 pr_schritt(void) {
  KoeEreignis e; KoeLast l; if (pr_tick >= ende) return 0; if (wa < wn) nachschub();
  if (nr == 17) { if (pr_tick < 60) for (int i = 0; i < KOE_KOERPER; i++) koe_zerbroeseln((u8)i); if (pr_tick == 120) { kasten(4, 11, 9, 9, 3, 8, ST_BETON); stueck(4, 11, 9, 9, 3, 8, 0, 0, 0); } }      /* Haufen aus 216 Bloecken, dann eine Platte darauf */
#ifdef PR_ZEIT
  mess_vor(); koe_tick(PR_LUPE); mess_nach();
#else
  koe_tick(PR_LUPE);
#endif
  pr_tick++;
  while (koe_ereignis(&e)) {
#ifdef PR_MELDEN
    pr_ereignis(&e);
#endif
    misch(e.art | (u32)e.staerke << 8 | (u32)e.wert << 16); }
  while (koe_last(&l)) {
#ifdef PR_MELDEN
    pr_last(&l);
#endif
    misch(l.zelle | (u32)l.gewicht << 16); if (pr_weich && l.energie && koe_wem(l.zelle) == 1) { u32 s = energie[l.zelle] + (u32)l.energie; energie[l.zelle] = (u16)(s > 65535 ? 65535 : s); if (s > ST_STOFF[koe_stoff(l.zelle)].bruchenergie) { koe_weg(l.zelle); pr_gesamt--; } } }
  for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper((u8)i); if (k->zustand > KOE_BAUT) { misch((u32)k->pos[0]); misch((u32)k->pos[1]); misch((u32)k->pos[2]); misch((u32)k->R[0][0] ^ (u32)k->R[1][1] << 8); } }
  return 1;
}
u32 pr_hash(void) { return h; }
#ifdef PR_FREI
void *memcpy(void *q, const void *p, __SIZE_TYPE__ n) { u32 *a = q; const u32 *b2 = p; if (!(((u32)q | (u32)p) & 3)) while (n >= 4) { *a++ = *b2++; n -= 4; } { u8 *c = (u8 *)a; const u8 *d = (const u8 *)b2; while (n--) *c++ = *d++; } return q; }
void *memset(void *q, int w, __SIZE_TYPE__ n) { u8 *a = q; while (n--) *a++ = (u8)w; return q; }
#endif
