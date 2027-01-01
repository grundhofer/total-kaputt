/* Nur Mac: spielt die Level aus level_*.c mit dem Statikkern und den Starrkoerpern aus koerper/.
   Liest je Zeile einen Lauf von stdin und schreibt eine JSON-Zeile. Aufruf ueber spiele.mjs.
   Zeile: level weg budget streuung saat modell lupe druck ende     z. B.  1 A 3000 0 1 k 0 0 3600
   weg: Buchstabe oder =art,x,y,z,richtung,wert;...   modell: k Koerper, g grob (Kippbogen ohne Trefferpunkte), n wie k, aber der Weg endet, sobald das Ziel gefallen ist, s wie k, Abbruch beim ersten Schaden am Nachbarn */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "level.h"
#include "koerper.h"
#include "uebergabe.h"
#include "stoffe.h"
#if KOE_NX != LV_NX || KOE_NY != LV_NY || KOE_NZ != LV_NZ
#error "Koerperraster und Szene muessen gleich gross sein"
#endif
#define SZ (LV_NX * LV_NY * LV_NZ)
#define WARTEN 120                       /* so viele Ticks muss alles ruhen */
#define NB_IM_KERN (ST_NX == LV_NX && ST_NZ == LV_NZ)   /* N64: der Nachbar steht im Kernraster und hat Statik */

typedef struct { u8 x, y, z, stufe, an; } Ladung;
#include "../schaden/schaden.h"
static int sh_an, sh_knalle; static void sh_ort(u16 c);
static struct {
  const LvLevel *l; LvSchritt weg[255]; int weg_n, budget, streu, grob, lupe, druck; u32 zuf;
  u8 haus[SZ], nb[SZ], nbheil[SZ], nbtouch[SZ]; int nb_e, nb_gew, stopp, eilig; u16 nbe[SZ]; Ladung lad[64]; int nl, zt;
  int tick, m0, kosten, erst, gross, gross_t, stuecke, kippt, ziel_t, nb_t, lupe_bis, knarrt, feuer_ab, stoss_zahl, letzt, bewegt_t, neigt; double weg_x, weg_z; u8 vorher[31]; double treff; char wohin[900];
} P;

static int brenn_n; static u16 seil_c; static int seil_soll, seil_ist, seil_r; static int gerissen, geknickt, anker_los;
static u32 zufall(u32 n) { P.zuf = P.zuf * 1664525u + 1013904223u; return (P.zuf >> 16) % n; }
static int im_kern(int x, int y, int z) { return x >= P.l->kern_x && z >= P.l->kern_z && x < P.l->kern_x + ST_NX && z < P.l->kern_z + ST_NZ && y >= 0 && y < ST_NY; }
static u16 kern(int x, int y, int z) { return ST_IDX(x - P.l->kern_x, y, z - P.l->kern_z); }
static int szene(u16 c) { return LV_IDX(c % ST_NX + P.l->kern_x, c / ST_LAGE, c / ST_NX % ST_NZ + P.l->kern_z); }
static int steht(int s) { int x = s % LV_NX, z = s / LV_NX % LV_NZ, y = s / (LV_NX * LV_NZ); if (P.haus[s] || NB_IM_KERN) return st_zelle(kern(x, y, z)); return P.nb[s]; }
static int masse(void) { int m = 0, s; for (s = 0; s < SZ; s++) if (P.haus[s]) m += ST_STOFF[steht(s)].gewicht; return m; }
static int klotz(void) { int i, n = 0; if (P.grob) return -1; for (i = 0; i < KOE_KOERPER; i++) if (koe_koerper((u8)i)->zustand && koe_koerper((u8)i)->n > n) n = koe_koerper((u8)i)->n; return n * 100 / P.l->bloecke; }   /* groesstes Stueck, das am Ende noch ganz ist, in % des Hauses */
static int nb_weg(void) { int n = 0, s; for (s = 0; s < SZ; s++) if (P.nbheil[s] && !steht(s)) n++; return n; }

/* Nachbar ohne Statik (SNES, PS1): Energie sammelt sich je Block, lose Bloecke fallen */
static void nb_lose(void) {
  static u16 q[SZ]; static u8 da[SZ]; int a = 0, e = 0, s; memset(da, 0, sizeof da);
  for (s = 0; s < LV_NX * LV_NZ; s++) if (P.nb[s]) { q[e++] = (u16)s; da[s] = 1; }
  while (a < e) { static const int D[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}, {0, 1, 0}, {0, -1, 0}}; int c = q[a++], x = c % LV_NX, z = c / LV_NX % LV_NZ, y = c / (LV_NX * LV_NZ), i;
    for (i = 0; i < 6; i++) { int X = x + D[i][0], Y = y + D[i][1], Z = z + D[i][2]; if (X < 0 || Y < 0 || Z < 0 || X >= LV_NX || Y >= LV_NY || Z >= LV_NZ) continue; s = LV_IDX(X, Y, Z); if (P.nb[s] && !da[s]) { da[s] = 1; q[e++] = (u16)s; } } }
  for (s = 0; s < SZ; s++) if (P.nb[s] && !da[s]) { P.nb[s] = 0; koe_weg((u16)s); }
}
static void nb_treffer(int s, u32 e) { if (!P.nb[s] || !e) return; e += P.nbe[s]; P.nbe[s] = (u16)(e > 65535 ? 65535 : e); if (e >= ST_STOFF[P.nb[s]].bruchenergie) { P.nb[s] = 0; koe_weg((u16)s); nb_lose(); } }

static void knall(Ladung *l) {
  int x, y, z, rh = P.l->ladung_radius, je = LV_E_LADUNG / rh; u16 c = kern(l->x, l->y, l->z);
  st_sprengung(c, (u8)rh, LV_E_LADUNG); if (P.l->feuer) lv_feuer_an(c);
  if (!NB_IM_KERN) for (y = 0; y < LV_NY; y++) for (z = 0; z < LV_NZ; z++) for (x = 0; x < LV_NX; x++) { int q = (x - l->x) * (x - l->x) + (y - l->y) * (y - l->y) + (z - l->z) * (z - l->z), a; if (4 * q >= rh * rh) continue; a = (int)(2 * sqrt(q) + .5); if (a >= rh) a = rh - 1; nb_treffer(LV_IDX(x, y, z), (u32)(je * (rh - a))); }
  if (P.druck) { s32 o[3] = {l->x * 65536 + 32768, l->y * 65536 + 32768, l->z * 65536 + 32768}; koe_druck(o, 8, P.druck); }
}

/* grobes Modell: Bogen um die Kippkante, zaehlt beruehrte Nachbarzellen als Treffer; senkrechter Fall stoesst auf Stehendes */
static int trifft(double x, double y, double z) { int a = (int)floor(x), b = (int)floor(y), c = (int)floor(z); return a >= 0 && b >= 0 && c >= 0 && a < LV_NX && b < LV_NY && c < LV_NZ && P.nbheil[LV_IDX(a, b, c)]; }
static void grob_stueck(const StStueck *s, const StBlock *b, int n) {
  double k = hypot(s->kx, s->kz), ex = k ? s->kx / k : 0, ez = k ? s->kz / k : 0, px = s->dx / 256. + P.l->kern_x, py = s->dy / 256., pz = s->dz / 256. + P.l->kern_z; int i, g;
  if (s->kippt && k) { for (i = 0; i < n; i++) { int c = szene(b[i].zelle); double x = c % LV_NX + .5 - px, z = c / LV_NX % LV_NZ + .5 - pz, y = c / (LV_NX * LV_NZ) + .5 - py, a = x * ex + z * ez, q = -x * ez + z * ex;
      for (g = 0; g <= 96; g += 4) { double t = g * M_PI / 180, na = a * cos(t) + y * sin(t), ny = y * cos(t) - a * sin(t) + py; if (ny < 0) break; if (trifft(px + na * ex - q * ez, ny, pz + na * ez + q * ex)) { P.treff += ST_STOFF[b[i].stoff].gewicht / 16.; break; } } }
  } else { static int lo[ST_LAGE]; static u16 kc[ST_LAGE]; int h = 99, kn = 0, c; double m = 0; for (i = 0; i < ST_LAGE; i++) lo[i] = 99;
    for (i = 0; i < n; i++) { int y = b[i].zelle / ST_LAGE; c = b[i].zelle % ST_LAGE; if (y < lo[c]) lo[c] = y; m += ST_STOFF[b[i].stoff].gewicht; }
    for (c = 0; c < ST_LAGE; c++) if (lo[c] < 99) { int y = lo[c] - 1; while (y >= 0 && !st_zelle((u16)(c + ST_LAGE * y))) y--; if (lo[c] - 1 - y < h) h = lo[c] - 1 - y; }
    for (c = 0; c < ST_LAGE; c++) if (lo[c] < 99) { int y = lo[c] - 1 - h; if (y >= 0 && st_zelle((u16)(c + ST_LAGE * y))) kc[kn++] = (u16)(c + ST_LAGE * y); }
    if (kn && h > 0) { double w = m * sqrt(2 * .0218 * h) / (3 * .0218) / kn; for (i = 0; i < kn && i < ST_AUFLASTEN; i++) st_auflast(kc[i], (u16)(w > 60000 ? 60000 : w), 3); } }
}
static void gemeldet(const StStueck *s) {
  int n = s->bloecke; if (P.erst < 0) P.erst = P.tick; P.stuecke++; P.kippt += s->kippt != 0; if (n > P.gross) { P.gross = n; P.gross_t = P.tick; }
  if ((int)s->masse * 5 >= P.m0 && P.lupe_bis < 0) P.lupe_bis = P.tick + 30;
  if (n >= 8 && strlen(P.wohin) < 860) { int ax = abs(s->kx), az = abs(s->kz); sprintf(P.wohin + strlen(P.wohin), "%s%d:%d%s%s%s", *P.wohin ? " " : "", P.tick, n, s->kippt ? "k" : "f", ax * 2 > az ? (s->kx > 0 ? "x+" : s->kx < 0 ? "x-" : "") : "", az * 2 > ax ? (s->kz > 0 ? "z+" : s->kz < 0 ? "z-" : "") : ""); }
}
static void stuecke(void) {
  static StBlock b[ST_ZELLEN]; StStueck s; int n, i; if (!P.grob) { lv_uebergabe(P.l, gemeldet); return; }
  while (st_stueck(&s)) { n = 0; while (st_stueck_block(&b[n])) n++; gemeldet(&s); grob_stueck(&s, b, n); for (i = 0; i < n; i++) koe_weg((u16)szene(b[i].zelle)); }
}
/* Rechenbudget des Kerns wie in den Spielen: N64 (abriss.c) 24.000 bis zum ersten Stueck, dann 16.000, ab 8 wachen Stuecken 9.000.
   PS1 (bruecke.c) 6.700, mit 1 / 2 bis 6 / mehr Stuecken die Haelfte / ein Drittel / ein Viertel. LV_FEST: immer gleich, wie frueher */
static u16 budget(void) {
  s32 b = P.budget;
#ifndef LV_FEST
  int i, w = 0; for (i = 0; i < KOE_KOERPER; i++) w += koe_koerper((u8)i)->zustand == KOE_WACHT;
  if (ST_PROFIL == ST_PROFIL_N64) b = P.erst < 0 ? b * 3 / 2 : w >= 8 ? b * 9 / 16 : b; else b = w > 6 ? b / 4 : w > 1 ? b / 3 : w ? b / 2 : b;
#endif
  return (u16)(b > 65535 ? 65535 : b);
}
static void ansehen(void); static void schritt(void) {
  int i, m; StEreignis e; KoeEreignis ke; KoeLast kl; P.tick++;
  if (P.zt >= 0) for (i = 0; i < P.nl; i++) if (P.lad[i].an && P.tick >= P.zt + LV_STUFE * (P.lad[i].stufe - 1)) { P.lad[i].an = 0; P.letzt = P.tick; knall(&P.lad[i]); }
  if (lv_feuer.n) lv_feuer_tick(); if (sh_an) sh_tick();
  if (seil_soll && P.tick % LV_WINDE_T == 0) {      /* die Winde zieht langsam an, das Seil geht schraeg nach unten zur Winde 12 Bloecke weiter */
    if (!st_seil_fest(0) && seil_ist) seil_soll = 0;
    else { if (seil_ist < seil_soll) { seil_ist += LV_WINDE; if (seil_ist > seil_soll) seil_ist = seil_soll; st_seil(0, seil_c, (s16)(seil_r == 0 ? -seil_ist : seil_r == 1 ? seil_ist : 0), (s16)(seil_r == 2 ? -seil_ist : seil_r == 3 ? seil_ist : 0), (s16)(seil_ist * (seil_c / ST_LAGE) / 12)); } } }
  st_tick(budget()); stuecke(); while (st_ereignis(&e)) { if (e.art == ST_E_KNARREN) P.knarrt++; if (e.art == ST_E_STAB_REISST) gerissen++; if (e.art == ST_E_STAB_KNICKT) geknickt++; if (e.art == ST_E_ANKER) anker_los++;
#ifdef LV_ZEIGE
    if (e.art == ST_E_RUHE && getenv("STAEBE")) for (i = 0; i < ST_STAEBE; i++) { const StStab *t = st_stab_lesen((u8)i); if (t && t->n) fprintf(stderr, "      Stab %d %d/%d/%d-%d/%d/%d Kraft %.1f Last %d%% zu %d\n", i, t->a % ST_NX, t->a / ST_LAGE, t->a / ST_NX % ST_NZ, t->b % ST_NX, t->b / ST_LAGE, t->b / ST_NX % ST_NZ, t->n / 16., t->last * 100 / 128, t->zu); }
    if (e.art != ST_E_KNARREN && e.art != ST_E_RISS) fprintf(stderr, "%d: art %d r %d zelle %d/%d/%d wert %d seil %d\n", P.tick, e.art, e.richtung, e.zelle % ST_NX, e.zelle / ST_LAGE, e.zelle / ST_NX % ST_NZ, e.wert, seil_ist);
#endif
  }
  for (i = 0; i < SZ; i++) if (koe_wem((u16)i) == 1 && !steht(i)) koe_weg((u16)i);
  { u16 c; while ((c = st_aenderung()) != ST_KEINE) if (sh_an && !st_zelle(c)) sh_weg(c); }
  if (!P.grob) { for (i = P.tick < P.lupe_bis && P.lupe ? 2 : 1, m = i > 1; i; i--) koe_tick((u8)m);
    lv_ue_danach();
    while (koe_ereignis(&ke)) { }
    while (koe_last(&kl)) { int x = kl.zelle % LV_NX, z = kl.zelle / LV_NX % LV_NZ, y = kl.zelle / (LV_NX * LV_NZ), e = kl.energie * LV_STOSS; if (e > 65535) e = 65535; P.stoss_zahl++;
      if (P.nbheil[kl.zelle] && kl.dauer && kl.dauer < 5) { P.nbtouch[kl.zelle] = 1; if (e > P.nb_e) P.nb_e = e; if (kl.gewicht > P.nb_gew) P.nb_gew = kl.gewicht; }
      if (P.haus[kl.zelle] || (NB_IM_KERN && im_kern(x, y, z))) { u16 c = kern(x, y, z); if (st_zelle(c)) { if (sh_an && kl.dauer) sh_last(c, kl.gewicht, (u16)e); st_auflast(c, kl.gewicht, kl.dauer); if (e) st_treffer(c, kl.richtung, (u16)e); } } else nb_treffer(kl.zelle, (u32)e); } }
  m = masse(); i = lv_gefallen((u16)P.m0, (u16)m); if (P.ziel_t < 0 && i >= P.l->ziel) P.ziel_t = P.tick;
  if (P.lupe_bis < 0 && i - P.vorher[P.tick % 30] >= 25) P.lupe_bis = P.tick + 30; P.vorher[P.tick % 30] = (u8)i;
  if (P.nb_t < 0 && nb_weg()) P.nb_t = P.tick;
  if (!P.grob) ansehen();
  if (!P.grob) for (i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper((u8)i); if (k->zustand == KOE_WACHT) { P.bewegt_t = P.tick; if (k->masse * 4 >= P.m0) { double c = k->R[1][1] / 16384.; int g = (int)(acos(c > 1 ? 1 : c < -1 ? -1 : c) * 180 / M_PI + .5); if (g > P.neigt) P.neigt = g; } } }
}
/* Wohin ist das Haus gefallen? Mittlere Verschiebung aller Bloecke, die noch in Koerpern stecken */
static void wohin(void) {
  double m = 0, x = 0, z = 0; int c; if (P.grob) return;
  for (c = 0; c < SZ; c++) if (P.haus[c] && koe_wem((u16)c) > 1) { const KoeKoerper *q = koe_koerper((u8)(koe_wem((u16)c) - 2)); double a[3] = {c % LV_NX + .5, c / (LV_NX * LV_NZ) + .5, c / LV_NX % LV_NZ + .5}, w[3]; int i, j, g = ST_STOFF[P.haus[c]].gewicht;
    for (i = 0; i < 3; i++) { w[i] = q->pos[i] / 65536.; for (j = 0; j < 3; j++) w[i] += q->R[i][j] / 16384. * (a[j] - q->cm[j] / 1024.); } m += g; x += g * (w[0] - a[0]); z += g * (w[2] - a[2]); }
  if (m) { P.weg_x = x / m; P.weg_z = z / m; }
}
/* Am Ende: wie viele Blockmitten liegender Stuecke stecken in einem anderen Stueck oder in einer Mauer, und wie gross ist das groesste Stueck? */
static int ineinander(int *groesstes) {
  int c, b, i, j, m = 0; *groesstes = 0; if (P.grob) return 0;
  for (i = 0; i < KOE_KOERPER; i++) if (koe_koerper((u8)i)->zustand == KOE_RUHT && koe_koerper((u8)i)->n > *groesstes) *groesstes = koe_koerper((u8)i)->n;
  for (c = 0; c < SZ; c++) { int w = koe_wem((u16)c), r[3]; double a[3] = {c % LV_NX + .5, c / (LV_NX * LV_NZ) + .5, c / LV_NX % LV_NZ + .5}, p[3]; const KoeKoerper *q; if (w < 2) continue; q = koe_koerper((u8)(w - 2)); if (q->zustand != KOE_RUHT) continue;
    for (i = 0; i < 3; i++) { p[i] = q->pos[i] / 65536.; for (j = 0; j < 3; j++) p[i] += q->R[i][j] / 16384. * (a[j] - q->cm[j] / 1024.); r[i] = (int)floor(p[i]); }
    if (r[0] >= 0 && r[1] >= 0 && r[2] >= 0 && r[0] < LV_NX && r[1] < LV_NY && r[2] < LV_NZ && koe_wem((u16)(r[0] + LV_NX * (r[2] + LV_NZ * r[1]))) == 1) { m++; continue; }
    for (b = 0; b < KOE_KOERPER; b++) { const KoeKoerper *o = koe_koerper((u8)b); if (b == w - 2 || o->zustand != KOE_RUHT) continue; for (j = 0; j < 3; j++) { double v = o->cm[j] / 1024.; for (i = 0; i < 3; i++) v += o->R[i][j] / 16384. * (p[i] - o->pos[i] / 65536.); r[j] = (int)floor(v); if (r[j] < o->lo[j] || r[j] > o->hi[j]) break; }
      if (j == 3 && koe_wem((u16)(r[0] + LV_NX * (r[2] + LV_NZ * r[1]))) == b + 2) { m++; break; } } }
  return m;
}
/* Bildfehler, die ein Mensch sieht. hebt: so weit (1/100 Block) steigt der Schwerpunkt eines grossen Stuecks nach dem Fall wieder an.
   haengt: laengste Zeit in Ticks, die ein grosses Stueck schraeg und fast unbewegt dasteht, bevor es bricht. schwebt: Bloecke ruhender Stuecke ohne etwas darunter */
static int hebt, haengt; static struct { int n, tief, lang; } B[KOE_KOERPER];
static void ansehen(void) {
  int i, j; for (i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper((u8)i); int y = k->pos[1] >> 8, v = 0; if (k->zustand != KOE_WACHT || k->n < 80 || k->n * 5 < P.l->bloecke) { B[i].n = 0; continue; }
    for (j = 0; j < 3; j++) v += abs(k->v[j]) + abs(k->w[j]);
#ifdef LV_SPUR
    { double e = 0; for (j = 0; j < 3; j++) e += pow(k->v[j] / 65536., 2); fprintf(stderr, "%d: %d n %d y %.2f R11 %.0f v %.3f %.3f %.3f w %.3f %.3f gest %d riss %d lager %d E/m %.2f\n", P.tick, i, k->n, k->pos[1] / 65536., acos(k->R[1][1] / 16384. > 1 ? 1 : k->R[1][1] / 16384.) * 57.3, k->v[0] / 65536., k->v[1] / 65536., k->v[2] / 65536., k->w[0] / 262144., k->w[2] / 262144., k->gestuetzt, k->riss, k->lager, e / 2 / .0218 + k->pos[1] / 65536.); }
#endif
    if (!B[i].n || abs(B[i].n - k->n) > k->n / 5) { B[i].n = k->n; B[i].tief = y; B[i].lang = 0; } else if (abs(B[i].n - k->n)) { B[i].n = k->n; }
    if (y < B[i].tief) B[i].tief = y; if ((y - B[i].tief) * 100 / 256 > hebt) hebt = (y - B[i].tief) * 100 / 256;
    if (k->R[1][1] < 16080 && v < 3000) { if (++B[i].lang > haengt) haengt = B[i].lang; } }
}
static int belegt(double x, double y, double z, int ohne) {
  int a = (int)floor(x), b = (int)floor(y), c = (int)floor(z), i, j, q[3], r; double p[3] = {x, y, z}; if (y < koe_schutt((s16)a, (s16)c) / 16. + .1) return 1;
  if (a >= 0 && b >= 0 && c >= 0 && a < LV_NX && b < LV_NY && c < LV_NZ && koe_wem((u16)(a + LV_NX * (c + LV_NZ * b))) == 1) return 1;
  for (i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *o = koe_koerper((u8)i); if (i == ohne || o->zustand < KOE_WACHT) continue; for (j = 0; j < 3; j++) { double v = o->cm[j] / 1024.; for (r = 0; r < 3; r++) v += o->R[r][j] / 16384. * (p[r] - o->pos[r] / 65536.); q[j] = (int)floor(v); if (q[j] < o->lo[j] || q[j] > o->hi[j]) break; } if (j == 3 && koe_wem((u16)(q[0] + LV_NX * (q[2] + LV_NZ * q[1]))) == i + 2) return 1; }
  return 0;
}
static int schwebt(void) {
  int i, c, a, j, n = 0; for (i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper((u8)i); int da = 0; if (k->zustand != KOE_RUHT) continue;
    for (c = 0; c < SZ && !da; c++) if (koe_wem((u16)c) == i + 2) for (a = 0; a < 15 && !da; a++) { static const double E[15][3] = {{0, 0, 0}, {.45, .45, .45}, {-.45, .45, .45}, {.45, -.45, .45}, {-.45, -.45, .45}, {.45, .45, -.45}, {-.45, .45, -.45}, {.45, -.45, -.45}, {-.45, -.45, -.45}, {.45, 0, 0}, {-.45, 0, 0}, {0, .45, 0}, {0, -.45, 0}, {0, 0, .45}, {0, 0, -.45}};
        double b[3] = {c % LV_NX + .5 + E[a][0], c / (LV_NX * LV_NZ) + .5 + E[a][1], c / LV_NX % LV_NZ + .5 + E[a][2]}, w[3]; for (j = 0; j < 3; j++) w[j] = k->pos[j] / 65536. + (k->R[j][0] * (b[0] - k->cm[0] / 1024.) + k->R[j][1] * (b[1] - k->cm[1] / 1024.) + k->R[j][2] * (b[2] - k->cm[2] / 1024.)) / 16384.; da = belegt(w[0], w[1] - .3, w[2], i); }
    if (!da) n += k->n; }
  return n;
}
/* Wo liegt der Schutt? Je Bodenfeld [x, z, Menge in 1/16 Block]: loser Schutt und Bloecke gefallener Stuecke. Felder in Szenenzellen, auch ausserhalb */
static void schuttliste(void) {
  static u16 f[KOE_SX * KOE_SZ]; int x, z, c, i, j, n = 0; memset(f, 0, sizeof f);
  for (z = -KOE_RAND; z < KOE_NZ + KOE_RAND; z++) for (x = -KOE_RAND; x < KOE_NX + KOE_RAND; x++) f[x + KOE_RAND + KOE_SX * (z + KOE_RAND)] = koe_schutt((s16)x, (s16)z);
  for (c = 0; c < SZ; c++) if (koe_wem((u16)c) > 1) { const KoeKoerper *q = koe_koerper((u8)(koe_wem((u16)c) - 2)); double a[3] = {c % LV_NX + .5, c / (LV_NX * LV_NZ) + .5, c / LV_NX % LV_NZ + .5}, w[3];
    for (i = 0; i < 3; i++) { w[i] = q->pos[i] / 65536.; for (j = 0; j < 3; j++) w[i] += q->R[i][j] / 16384. * (a[j] - q->cm[j] / 1024.); } x = (int)floor(w[0]) + KOE_RAND; z = (int)floor(w[2]) + KOE_RAND; if (x >= 0 && z >= 0 && x < KOE_SX && z < KOE_SZ) f[x + KOE_SX * z] += 16; }
  printf("\"schutt\":["); for (i = 0; i < KOE_SX * KOE_SZ; i++) if (f[i] > 3) printf("%s[%d,%d,%d]", n++ ? "," : "", i % KOE_SX - KOE_RAND, i / KOE_SX - KOE_RAND, f[i]); printf("],");
  { u32 g = 0, d = 0; for (i = 0; i < KOE_SX * KOE_SZ; i++) if (f[i] > 3) { g += f[i]; if (!lv_baustelle(P.l, (s16)(i % KOE_SX - KOE_RAND), (s16)(i / KOE_SX - KOE_RAND))) d += f[i]; } printf("\"sauber\":%d,", lv_sauber(g, d)); }
}
static int spitze(void) { int s, m = 0; for (s = 0; s < SZ; s++) if (P.haus[s] && steht(s)) { int v = st_last(kern(s % LV_NX, s / (LV_NX * LV_NZ), s / LV_NX % LV_NZ)); if (v > m) m = v; } return m * 100 / 128; }   /* hoechste Ausnutzung dessen, was noch steht */
static int bewegt(void) { int i; if (P.grob) return 0; for (i = 0; i < KOE_KOERPER; i++) { u8 z = koe_koerper((u8)i)->zustand; if (z == KOE_WACHT || z == KOE_BAUT || z == KOE_ZERFAELLT) return 1; } for (i = 0; i < KOE_BROCKEN; i++) if (koe_brocken((u16)i)->art == 1) return 1; return 0; }
static void sh_ort(u16 c) { sh_knalle++; if (P.l->feuer) lv_feuer_an(c); }
static int arbeitet(void) { int i; if ((sh_an && sh_offen()) || !st_ruht() || lv_feuer.n || bewegt()) return 1; if (P.zt >= 0) for (i = 0; i < P.nl; i++) if (P.lad[i].an) return 1; return 0; }

/* ---- Ablauf als Zustand, damit auch film.c Schritt fuer Schritt fahren kann ---- */
static int plan_i, plan_warte, plan_schlag, plan_ruhe, ende_max;
static void pause(int n) { plan_warte = n + (P.streu > 0 ? (int)zufall((u32)P.streu + 1) : -P.streu); }   /* streuung < 0: feste Verspaetung */
static int naechster(void) {             /* 0 = zu Ende */
  if (P.eilig && P.nb_t >= 0) return 0;
  if (P.tick >= ende_max) return 0; if (plan_warte > 0) { plan_warte--; schritt(); return 1; }
  if (P.stopp && !plan_schlag && plan_i < P.weg_n && P.ziel_t >= 0) plan_i = P.weg_n;
  if (plan_i >= P.weg_n) { schritt(); plan_ruhe = arbeitet() ? 0 : plan_ruhe + 1; return plan_ruhe < WARTEN; }
  { LvSchritt *q = &P.weg[plan_i]; u16 c = kern(q->x, q->y, q->z); switch (q->art) {
    case LV_HAMMER: if (!plan_schlag) { plan_schlag = 1; pause(15); return 1; } { int stark = q->wert - (plan_schlag - 1) * 2 > 1; st_treffer(c, q->richtung, stark ? LV_E_STARK : LV_E_LEICHT); P.kosten += stark + 1; P.letzt = P.tick; } plan_warte = 12; if (plan_schlag * 2 >= q->wert) { plan_schlag = 0; plan_i++; } else plan_schlag++; return 1;
    case LV_KANONE: if (!plan_schlag) { plan_schlag = 1; pause(45); return 1; } st_treffer(c, q->richtung, LV_E_KANONE); P.letzt = P.tick; P.kosten += LV_K_KANONE; plan_schlag = 0; plan_i++; return 1;
    case LV_LADUNG: if (!plan_schlag) { plan_schlag = 1; pause(20); return 1; } P.lad[P.nl++] = (Ladung){q->x, q->y, q->z, q->wert, 1}; P.kosten += LV_K_LADUNG; plan_schlag = 0; plan_i++; return 1;
    /* Stahlbau: der Brenner wirkt alle 6 Ticks, sonst faengt der Kern bei jedem Tick neu an */
    case LV_BRENNER: if (!plan_schlag) { plan_schlag = 1; brenn_n = 0; pause(20); return 1; } if (brenn_n < 30 && st_zelle(c) == ST_STAHL) { st_treffer(c, 6, 20); brenn_n++; plan_warte = 11; schritt(); return 1; } P.letzt = P.tick; P.kosten += LV_K_TRAEGER; plan_schlag = 0; plan_i++; return 1;
    case LV_SCHNITT: if (!plan_schlag) { plan_schlag = 1; brenn_n = 0; pause(20); return 1; } if (!st_stab_brennen(q->richtung, 13)) { plan_warte = 2; schritt(); return 1; } P.letzt = P.tick; P.kosten += LV_K_STAB; plan_schlag = 0; plan_i++; return 1;
    case LV_SEIL: if (!plan_schlag) { plan_schlag = 1; pause(60); return 1; } P.letzt = P.tick; seil_ist = 0; seil_c = c; seil_r = q->richtung; seil_soll = q->wert * 32; if (!q->wert) st_seil(0, c, 0, 0, 0); else { P.kosten += LV_K_SEIL; plan_warte = seil_soll / LV_WINDE * LV_WINDE_T; } plan_schlag = 0; plan_i++; return 1;
    case LV_STUETZE: { int y = q->y - 1; if (!plan_schlag) { plan_schlag = 1; pause(45); return 1; } while (y > 0 && !steht(LV_IDX(q->x, y, q->z))) y--; if (st_stab(c, kern(q->x, y, q->z), ST_STUETZE) == 255) fprintf(stderr, "Stuetze passt nicht\n"); P.kosten += LV_K_STUETZE; plan_schlag = 0; plan_i++; return 1; }
    case LV_FORT: { int i; if (!plan_schlag) { plan_schlag = 1; pause(20); return 1; } for (i = 0; i < ST_STAEBE; i++) { const StStab *t = st_stab_lesen((u8)i); if (t && t->a == c && t->art == ST_STUETZE) st_stab_weg((u8)i); } P.letzt = P.tick; plan_schlag = 0; plan_i++; return 1; }
    case LV_ZUENDEN: if (!plan_schlag) { plan_schlag = 1; pause(9); return 1; } if (plan_schlag == 1) { P.zt = P.tick + 1; plan_schlag = 2; plan_ruhe = 0; } /* weiter: warten wie bei RUHE */ /* fall through */
    default: schritt(); plan_ruhe = arbeitet() ? 0 : plan_ruhe + 1; if (plan_ruhe >= 30) { plan_ruhe = 0; plan_schlag = 0; plan_i++; if (q->art == LV_ZUENDEN) { P.zt = -1; P.nl = 0; } } return 1; } }
}
static int heil_wo;                      /* Szenenzelle mit der hoechsten Ausnutzung in Ruhe */
static int anfang(const char *zeile, int *heil, int *laden, int *blieb) {
  static u8 k[ST_ZELLEN]; char weg[4000], mod; int lv, bud, streu, saat, lupe, druck, i, n0; StHaus h = {ST_NX, ST_NY, ST_NZ, 0, 0, k};
  if (sscanf(zeile, "%d %3999s %d %d %d %c %d %d %d", &lv, weg, &bud, &streu, &saat, &mod, &lupe, &druck, &ende_max) != 9 || lv < 1 || lv > LV_ANZAHL) return 0;
  memset(&P, 0, sizeof P); lv_feuer.n = 0; plan_i = plan_warte = plan_schlag = plan_ruhe = 0;
  P.l = &LV[lv - 1]; P.budget = bud; P.streu = streu; P.zuf = (u32)saat * 7919u + 13; P.grob = mod == 'g'; P.stopp = mod == 'n'; P.eilig = mod == 's'; P.lupe = lupe; P.druck = druck; P.zt = P.erst = P.ziel_t = P.nb_t = P.lupe_bis = -1;
  if (weg[0] == '=') { char *q = weg + 1; int a[6], n; while (sscanf(q, "%d,%d,%d,%d,%d,%d;%n", a, a + 1, a + 2, a + 3, a + 4, a + 5, &n) == 6) { P.weg[P.weg_n++] = (LvSchritt){(u8)a[0], (u8)a[1], (u8)a[2], (u8)a[3], (u8)a[4], (u8)a[5]}; q += n; } }
  else { for (i = 0; i < P.l->weg_n && P.l->weg[i].name != weg[0]; i++) { } if (i == P.l->weg_n) return weg[0] == '-' ? (P.weg_n = 0, 1) : 0; P.weg_n = P.l->weg[i].anzahl; memcpy(P.weg, P.l->weg[i].schritt, sizeof(LvSchritt) * (size_t)P.weg_n); }
  lv_bauen(P.l->haus, P.l->haus_n, P.haus); lv_bauen(P.l->nachbar, P.l->nachbar_n, P.nbheil); memcpy(P.nb, P.nbheil, SZ);
  { static u8 alles[SZ]; for (i = 0; i < SZ; i++) alles[i] = P.haus[i] ? P.haus[i] : NB_IM_KERN ? P.nbheil[i] : 0; lv_kern(P.l, alles, k); }
  koe_start(); lv_ue_start(); hebt = haengt = 0; memset(B, 0, sizeof B); for (n0 = i = 0; i < SZ; i++) { koe_steht((u16)i, P.haus[i] ? P.haus[i] : P.nbheil[i]); n0 += P.haus[i] != 0; }
  st_laden(&h); P.m0 = masse(); if (n0 != P.l->bloecke || P.m0 != P.l->masse) { fprintf(stderr, "Tabelle stimmt nicht: %d %d\n", n0, P.m0); return 0; }
  seil_soll = seil_ist = gerissen = geknickt = anker_los = 0;
  for (i = 0; i < P.l->stab_n; i++) { const LvStab *t = &P.l->stab[i]; if (st_stab(kern(t->x0, t->y0, t->z0), kern(t->x1, t->y1, t->z1), t->art) != i) { fprintf(stderr, "Stab %d passt nicht\n", i); return 0; } }
  for (*laden = 0; !st_ruht() && *laden < 3000; ++*laden) { st_tick(65535); stuecke(); }
  for (*heil = i = 0; i < 60; i++) { int c; st_tick((u16)bud); stuecke(); for (c = 0; c < SZ; c++) if (P.haus[c] && steht(c) && st_last(kern(c % LV_NX, c / (LV_NX * LV_NZ), c / LV_NX % LV_NZ)) > *heil) { *heil = st_last(kern(c % LV_NX, c / (LV_NX * LV_NZ), c / LV_NX % LV_NZ)); heil_wo = c; } }
  sh_an = lv == 13; sh_knalle = 0; if (sh_an) { while (st_aenderung() != ST_KEINE) { } sh_knall = sh_ort; sh_start(); }
  *blieb = masse() == P.m0 && !nb_weg() && st_ruht(); P.erst = -1; P.gross = P.stuecke = 0; P.wohin[0] = 0; return 1;
}
#ifndef LV_FILM
int main(void) {
  static char z[6000]; int heil, laden, blieb;
  while (fgets(z, sizeof z, stdin)) { if (!anfang(z, &heil, &laden, &blieb)) { printf("{\"fehler\":1}\n"); fflush(stdout); continue; } while (naechster()) { } wohin();
    { if (sh_an) { int i; printf("{\"geld\":%u,\"knalle\":%d,\"marken\":%d,\"dinge\":[", sh_summe(), sh_knalle, sh_marken()); for (i = 0; i < SH_N; i++) printf("%s[%u,%d,%d]", i ? "," : "", sh_stand[i].geld, sh_stand[i].da ? sh_stand[i].weg * 100 / sh_stand[i].da : -1, sh_stand[i].nass); printf("],\"_\":"); } int kg = lv_gefallen((u16)P.m0, (u16)masse()), g = P.grob ? kg : lv_liegt(P.l, P.haus), n = nb_weg(); { int s, b = 0; for (s = 0; s < SZ; s++) b += P.nbtouch[s]; printf("{\"beruehrt\":%d,\"nb_e\":%d,\"nb_gew\":%d,", b, P.nb_e, P.nb_gew); } schuttliste(); printf("\"spitze\":%d,\"wo\":\"%d/%d/%d\",", spitze(), heil_wo % LV_NX, heil_wo / (LV_NX * LV_NZ), heil_wo / LV_NX % LV_NZ); printf("\"letzt\":%d,\"bewegt\":%d,\"neigt\":%d,\"wegx\":%.1f,\"wegz\":%.1f,", P.letzt, P.bewegt_t, P.neigt, P.weg_x, P.weg_z); { int gr, in = ineinander(&gr); printf("\"drin\":%d,\"rest\":%d,\"hebt\":%d,\"haengt\":%d,\"schwebt\":%d,", in, gr, hebt, haengt, schwebt()); } { int s, v = 0, w = 0; static u8 ret[SZ]; memset(ret, 0, SZ); lv_bauen(P.l->rette, P.l->rette_n, ret); for (s = 0; s < SZ; s++) if (ret[s] && P.haus[s]) { v++; w += !steht(s); } printf("\"rette\":%d,\"rette_weg\":%d,\"gerissen\":%d,\"geknickt\":%d,\"anker\":%d,", v, w, gerissen, geknickt, anker_los); } printf("\"gef\":%d,\"kern\":%d,\"klotz\":%d,\"nb\":%d,\"treff\":%.0f,\"kosten\":%d,\"sterne\":%d,\"punkte\":%d,\"ziel_t\":%d,\"nb_t\":%d,\"erst\":%d,\"gross\":%d,\"gross_t\":%d,\"stuecke\":%d,\"kippt\":%d,\"ende\":%d,\"ruht\":%d,\"heil\":%d,\"laden\":%d,\"blieb\":%d,\"zerdrueckt\":%d,\"stoesse\":%d,\"wohin\":\"%s\"}%s",
      g, kg, klotz(), n, P.treff, P.kosten, lv_sterne(P.l, (u8)g, (u16)P.kosten, (u16)(n + (int)P.treff)), lv_punkte(P.l, (u8)g, (u16)P.kosten, (u16)n), P.ziel_t, P.nb_t, P.erst, P.gross, P.gross_t, P.stuecke, P.kippt, P.tick, P.tick < ende_max, heil * 100 / 128, laden, blieb, lv_zerdrueckt, P.stoss_zahl, P.wohin, sh_an ? "" : "\n"); if (sh_an) printf(",\"ok\":1}\n"); fflush(stdout); } }
  return 0;
}
#else                                    /* Anschluss an koerper/pruefung/film.c: LV_LAUF = Zeile wie oben */
#include "szenen.h"
const char *const PR_NAME[] = {""}; const u32 PR_ANZAHL = 0; u32 pr_tick, pr_gesamt; u8 pr_weich;
/* Linien fuer film.c: Verbaende (auch in fallenden Stuecken), Stuetzen, Seil */
static void welt(int s, float *w) { double a[3] = {s % LV_NX + .5, s / (LV_NX * LV_NZ) + .5, s / LV_NX % LV_NZ + .5}; int k = koe_wem((u16)s), i, j; if (k < 2 || koe_koerper((u8)(k - 2))->zustand == KOE_BAUT) { for (i = 0; i < 3; i++) w[i] = (float)a[i]; return; } { const KoeKoerper *q = koe_koerper((u8)(k - 2)); for (i = 0; i < 3; i++) { double v = q->pos[i] / 65536.; for (j = 0; j < 3; j++) v += q->R[i][j] / 16384. * (a[j] - q->cm[j] / 1024.); w[i] = (float)v; } } }
int lv_linien(int i, float a[3], float b[3], int *art, float *glut) {
  static u8 hin[ST_STAEBE]; *art = -1; *glut = 0; if (!P.tick && !i) memset(hin, 0, sizeof hin);
  if (i < ST_STAEBE) { const StStab *t = st_stab_lesen((u8)i); const LvStab *q = i < P.l->stab_n ? &P.l->stab[i] : 0;
    if (t) { welt(szene(t->a), a); welt(szene(t->b), b); *art = t->zu & ST_S_GEKNICKT ? 4 : t->art; *glut = t->schnitt / 255.f; if (t->zu & ST_S_FUSS) b[1] = 0; return 1; }
    if (q && koe_wem(LV_IDX(q->x0, q->y0, q->z0)) > 1 && koe_wem(LV_IDX(q->x0, q->y0, q->z0)) == koe_wem(LV_IDX(q->x1, q->y1, q->z1)) && !hin[i]) { welt(LV_IDX(q->x0, q->y0, q->z0), a); welt(LV_IDX(q->x1, q->y1, q->z1), b); *art = q->art; } else hin[i] = 1; return 1; }
  if (i == ST_STAEBE) { if (st_seil_fest(0) && seil_ist) { int s = szene(seil_c); welt(s, a); b[0] = a[0]; b[2] = a[2]; b[1] = .3f; b[seil_r > 1 ? 2 : 0] += (seil_r & 1 ? 12 : -12); *art = 3; } return 1; }
  return 0;
}
void pr_start(u32 n) { int a, b, c; (void)n; if (!anfang(getenv("LV_LAUF"), &a, &b, &c)) exit(2); }
u32 pr_schritt(void) { int t = P.tick; while (P.tick == t) if (!naechster()) return 0; pr_tick = (u32)P.tick; return 1; }
u32 pr_hash(void) { return 0; }
#endif
