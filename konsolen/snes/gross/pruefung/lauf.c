/* Spielt die Loesungen und Fallen der SNES-Level auf dem Rechner gegen einen Kern mit der Schnittstelle statik.h.
   lauf [budget] [level] [plan]   Mit level und plan: jedes Ereignis einzeln.
   Bewegungsmodell absichtlich grob: Kippende Stuecke drehen starr um ihre Kante bis 90 Grad, freie fallen senkrecht.
   Nur um zu sehen, wohin etwas faellt. Zeiten der Eingaben sind geschaetzt. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "statik.h"
#include "level.h"
static const Level *lv; static int viel, budget = 650, tick, erst, gross, gross_t, letzt, nst, trifft, einzel; static double kx, kz; static u32 zerst;
static int GEW[5] = {0, 16, 4, 20, 2};
static u32 masse(void) { u32 m = 0; for (int i = 0; i < ST_ZELLEN; i++) m += GEW[st_zelle(i)]; return m; }
static int zahl(void) { int m = 0; for (int i = 0; i < ST_ZELLEN; i++) m += !!st_zelle(i); return m; }
static int in_nachbar(double x, double y, double z) {
  for (int i = 0; i < lv->nn; i++) { const signed char *n = lv->n[i]; if (x > n[0] - .3 && x < n[1] + 1.3 && y > n[2] && y < n[3] + 1.3 && z > n[4] - .3 && z < n[5] + 1.3) return i + 1; } return 0; }
static u8 feuer[ST_ZELLEN]; static int nfeuer;
static void zuende(int c) { if (!lv->feuer || nfeuer >= 8 || feuer[c] || st_zelle(c) != ST_HOLZ) return; feuer[c] = 120; nfeuer++; }
static void feuer_tick(void) {
  static const int O[6] = {-1, 1, -10, 10, -100, 100};
  for (int c = 0; c < ST_ZELLEN; c++) if (feuer[c]) {
    if (!st_zelle(c)) { feuer[c] = 0; nfeuer--; } else { if (feuer[c] % 30 == 0) st_treffer(c, 255, 10); if (--feuer[c] == 0 || !st_zelle(c)) { feuer[c] = 0; nfeuer--; } }
    if (!feuer[c]) for (int r = 5; r >= 0; r--) { int x = c % 10, z = c / 10 % 10, y = c / 100; if (r == 0 ? x : r == 1 ? x < 9 : r == 2 ? z : r == 3 ? z < 9 : r == 4 ? y : y < 7) zuende(c + O[r]); } } }
static void takt(void) {
  StStueck s; StBlock b; StEreignis e; static u16 li[ST_ZELLEN];
  if (nfeuer) feuer_tick();
  st_tick(budget); tick++;
  while (st_stueck(&s)) { int n = 0, tr = 0; while (st_stueck_block(&b)) li[n++] = b.zelle;
    nst++; if (n == 1) einzel++; if (n > gross) { gross = n; gross_t = tick; } if (!erst) erst = tick; letzt = tick; kx += s.kx / 127. * s.masse; kz += s.kz / 127. * s.masse;
    if (s.kippt) { double ux = s.kx / 127., uz = s.kz / 127.; for (int w = 0; w <= 90 && !tr; w += 5) { double c = cos(w * M_PI / 180), q = sin(w * M_PI / 180); for (int i = 0; i < n && !tr; i++) {
      double X = li[i] % 10 + .5 - s.dx / 256., Y = li[i] / 100 + .5 - s.dy / 256., Z = li[i] / 10 % 10 + .5 - s.dz / 256.; double a = X * ux + Z * uz, q2 = X * uz - Z * ux, A = a * c + Y * q, H = -a * q + Y * c + s.dy / 256.;
      if (H > 0) tr = in_nachbar(s.dx / 256. + A * ux + q2 * uz, H, s.dz / 256. + A * uz - q2 * ux); } } }
    if (tr) trifft |= 1 << tr;
    if (viel) printf("  t%d Stueck %d: %d Bl, m %u, S %.1f %.1f %.1f, kippt %d k %d %d%s\n", tick, s.nummer, n, s.masse, s.sx / 256., s.sy / 256., s.sz / 256., s.kippt, s.kx, s.kz, tr ? "  TRIFFT" : ""); }
  while (st_ereignis(&e)) { if (e.art == ST_E_ZERSTOERT) zerst++; if (viel > 1 && e.art != ST_E_KNARREN) printf("  t%d Ereignis %d r%d (%d,%d,%d) %d\n", tick, e.art, e.richtung, e.zelle % 10, e.zelle / 100, e.zelle / 10 % 10, e.wert); }
}
static void warte(int n) { while (n--) takt(); }
static void spiele(const Level *l, const Plan *p) {
  StHaus h = {10, 8, 10, 0, 0, l->b}; int i, j, laden, hl = 0; u32 m0; struct { int c, st; } la[16]; int nl = 0;
  lv = l; tick = erst = gross = gross_t = letzt = nst = trifft = zerst = einzel = 0; kx = kz = 0; memset(feuer, 0, sizeof feuer); nfeuer = 0;
  st_laden(&h); for (laden = 0; laden < 3000 && !st_ruht(); laden++) { st_tick(65535); StEreignis e; while (st_ereignis(&e)) if (e.art == ST_E_BRUCH) printf("BRUCH BEIM LADEN\n"); }
  for (i = 0; i < ST_ZELLEN; i++) if (st_last(i) > hl) hl = st_last(i);
  m0 = masse(); warte(10);
  for (i = 0; i < p->anz; i++) { const Schritt *s = &p->s[i]; int c = ST_IDX(s->x, s->y, s->z);
    if (s->a == 0) { warte(8); for (j = 0; j < s->w; j++) { if (st_zelle(c)) st_treffer(c, ST_ZP, 30); warte(9); } }
    else if (s->a == 1) { static const int O[4] = {-1, 1, -10, 10}; warte(30); int k = c; for (j = 0; j < 9 && !st_zelle(k); j++) { int x = k % 10 + (s->w < 2 ? O[s->w] : 0), z = k / 10 % 10 + (s->w > 1 ? (s->w == 3 ? 1 : -1) : 0); if (x < 0 || x > 9 || z < 0 || z > 9) break; k += O[s->w]; } st_treffer(k, s->w, 180); }
    else if (s->a == 2) { warte(15); la[nl].c = c; la[nl++].st = s->w; }
    else if (s->a == 3) { warte(10); for (int st = 1; st <= 4; st++) { int da = 0; for (j = 0; j < nl; j++) if (la[j].st == st) { st_sprengung(la[j].c, l->ladung3 ? 3 : 5, 300); da = 1; if (l->feuer) for (int q = 0; q < ST_ZELLEN; q++) { int x = q % 10 - la[j].c % 10, z = q / 10 % 10 - la[j].c / 10 % 10, y = q / 100 - la[j].c / 100; if (x * x + y * y + z * z <= 12) zuende(q); } } (void)da; warte(45); } nl = 0; }
    else { for (j = 0; j < 1500 && !(st_ruht() && !nfeuer); j++) takt(); } }
  for (j = 0, i = 0; i < 6000 && j < 60; i++) { takt(); j = st_ruht() && !nfeuer ? j + 1 : 0; }
  if (viel) for (i = 0; i < ST_ZELLEN; i++) if (st_zelle(i) && st_last(i) > (viel > 1 ? 80 : 128)) printf("  noch ueberlastet (%d,%d,%d) %d Riss %d Fugen %02x\n", i % 10, i / 100, i / 10 % 10, st_last(i), st_riss(i), st_fugen(i));
  { u32 m = masse(); int ub = 0; for (i = 0; i < ST_ZELLEN; i++) if (st_zelle(i) && st_last(i) > 128) ub++;
    printf("%d %-12s %c  heil %3d%%  faellt %3.0f%%  %-9s k (%+4.0f,%+4.0f)%%  Stuecke %2d (einzeln %2d) groesstes %3d bei %4.1f s, erstes %4.1f, letztes %4.1f s, Rest %3d%s%s\n", (int)(l - LEVEL) + 1, l->name, p->n, hl * 100 / 128, 100. * (m0 - m) / m0, trifft ? "TRIFFT" : "", 100 * kx / m0, 100 * kz / m0, nst, einzel, gross, gross_t / 30., erst / 30., letzt / 30., zahl(), st_ruht() ? "" : " UNRUHIG", ub ? " UEBERLAST" : ""); }
}
int main(int c, char **v) {
  if (c > 1) budget = atoi(v[1]); int nur = c > 2 ? atoi(v[2]) : 0; char pl = c > 3 ? v[3][0] : 0; viel = c > 4 ? atoi(v[4]) : 0;
  for (int i = 0; i < (int)(sizeof LEVEL / sizeof *LEVEL); i++) if (!nur || nur == i + 1) for (int j = 0; j < LEVEL[i].np; j++) if (!pl || LEVEL[i].p[j].n == pl) spiele(&LEVEL[i], &LEVEL[i].p[j]);
  return 0;
}
