/* Zufallsprobe: Startzahl -> Bauwerk + Eingriffe. Schnittstelle wie szenen.h (sz_start/sz_schritt/sz_hash),
   laeuft deshalb nativ, mit Pruefern (ASan/UBSan) und im Zaehlmodell R3000 mit demselben Ablauf.
   Startzahl % 8: 0 Pruefhaus mit Luecken, 1/2 Zufallshaus, 3 Pfeiler und Platten, 4 Tuerme mit Bruecke,
   5 loses Rauschen, 6 massiver Klotz, 7 Zufallshaus mit unsinnigen Argumenten.
   Aufruf ueber zufall.mjs, -DERZAEHLE gibt jeden Eingriff aus */
#include "statik.h"
#include "haeuser.h"
/* feste Liste, damit ein neues Haus im Spiel die Startzahlen nicht umdeutet */
static const u8 ZHAUS[] = {HAUS_INNENWAND, HAUS_KLEIN, HAUS_KRAGARME, HAUS_NACHBARN, HAUS_SCHORNSTEIN, HAUS_STURZ, HAUS_TISCH, HAUS_WOHNHAUS};
#ifndef SZ_FREI
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#define PRUEFEN 1
#endif
#define N ST_ZELLEN
#define NX ST_NX
#define NY ST_NY
#define NZ ST_NZ
#define L ST_LAGE
#ifdef ERZAEHLE
#define E_(x) x
#else
#define E_(x) ((void)0)
#endif
static u8 bau[N]; static StHaus haus; static u32 zz, h, nr; static u8 art, nakt, akt, still, faul;
static u16 gesetzt, tick, laden, takt_akt[8]; static u16 T_ENDE;
static u32 z32(void) { zz ^= zz << 13; zz ^= zz >> 17; zz ^= zz << 5; return zz; }
static u16 bis(u16 n) { return (u16)((z32() >> 8) % n); }           /* 0 .. n-1 */
static void misch(u32 v) { h = (h ^ (v & 255)) * 16777619u; h = (h ^ (v >> 8 & 255)) * 16777619u; h = (h ^ (v >> 16)) * 16777619u; }
static u8 st1(void) { static const u8 W[10] = {1, 1, 1, 1, 1, 2, 2, 3, 3, 4}; return W[bis(10)]; }
static void setz(s16 x, s16 y, s16 z, u8 s) { if (x >= 0 && y >= 0 && z >= 0 && x < NX && y < NY && z < NZ) bau[ST_IDX(x, y, z)] = s; }

#ifdef PRUEFEN
static u8 war[N], sch_s[N], sch_r[N], geh[N]; static u16 av[N], af[N];
static u32 f_block, f_neu, f_masse, f_ort, f_zahl, f_nr, f_zshg, f_boden, f_ereignis, n_zerst_frei, start_n, n_stk, n_stk_bl, max_stk_tick; static u16 sv, sf, sv_t, sf_t; static u8 aktion; static u16 ruhe_nach, letzte_akt; static u8 last_ruhe; static u16 riss_laden, maxstk;
static u8 zerst_ev[N];
#define P(x) x
#else
#define P(x) ((void)0)
#endif

static void baue(void) {
  u16 i; s16 x, y, z; u8 k; for (i = 0; i < N; i++) bau[i] = 0;
  art = nr & 7; haus.nx = NX; haus.ny = NY; haus.nz = NZ; haus.ox = haus.oz = 0; haus.stoff = bau;
  if (art == 0) { const StHaus *q = &HAUS[ZHAUS[bis(sizeof ZHAUS)]]; u16 j = 0; u8 weg = bis(3) ? (u8)bis(12) : 0;
    if (q->nx > NX || q->ny > NY || q->nz > NZ) q = &HAUS[HAUS_KLEIN];
    { u8 ox = (u8)bis(NX - q->nx + 1), oz = (u8)bis(NZ - q->nz + 1);
    for (y = 0; y < q->ny; y++) for (z = 0; z < q->nz; z++) for (x = 0; x < q->nx; x++) { u8 s = q->stoff[j++]; if (s && bis(100) >= weg) setz(x + ox, y, z + oz, bis(100) < weg ? st1() : s); } }
  } else if (art == 1 || art == 2 || art == 7) {
    s16 b = 4 + bis(NX - 4), t = 4 + bis(NZ - 4), ho = 3 + bis(NY - 2), ox = bis(NX - b + 1), oz = bis(NZ - t + 1), gh = 3 + bis(3); u8 w = bis(4) ? ST_ZIEGEL : ST_BETON, d = bis(4) ? ST_HOLZ : (u8)(1 + bis(3)); s16 iw = bis(2) ? 1 + bis(b - 2) : -1;
    if (ho > NY) ho = NY;
    for (y = 0; y < ho; y++) for (z = 0; z < t; z++) for (x = 0; x < b; x++) { u8 s = 0;
      if (!x || !z || x == b - 1 || z == t - 1) s = w; else if (y % gh == gh - 1) s = d; else if (x == iw) s = w;
      if (y == ho - 1) s = d; setz(x + ox, y, z + oz, s); }
    for (k = (u8)bis(8); k; k--) { s16 a = bis(b), c = bis(ho), e = 1 + bis(3), f = 1 + bis(3); u8 s = bis(3) ? 0 : ST_GLAS; for (y = c; y < c + f && y < ho; y++) for (x = a; x < a + e && x < b; x++) { z = bis(2) ? 0 : t - 1; if (bau[ST_IDX(x + ox, y, z + oz)]) setz(x + ox, y, z + oz, s); } }
  } else if (art == 3) {
    s16 eb = 1 + bis(4), g = 1; for (; eb && g < NY - 2; eb--) { s16 ho = 1 + bis(4); u8 s = st1(), p = st1(); s16 ab = 2 + bis(5), v = bis(3);
      for (y = g - 1; y < g - 1 + ho; y++) for (z = v; z < NZ; z += ab) for (x = v; x < NX; x += ab) setz(x, y, z, s);
      y = g - 1 + ho; for (z = 0; z < NZ; z++) for (x = 0; x < NX; x++) setz(x, y, z, p); g = y + 2; }
  } else if (art == 4) {
    for (k = 0; k < 3; k++) { s16 b = 1 + bis(4), x0 = bis(NX - b), z0 = bis(NZ - b), ho = 2 + bis(NY - 2); u8 s = st1(); for (y = 0; y < ho; y++) for (z = z0; z < z0 + b; z++) for (x = x0; x < x0 + b; x++) setz(x, y, z, s); }
    { s16 y0 = 1 + bis(NY - 1), z0 = bis(NZ), b = 1 + bis(3); u8 s = st1(); for (z = z0; z < z0 + b; z++) for (x = 0; x < NX; x++) setz(x, y0, z, s); }
  } else if (art == 5) { u8 d = 25 + bis(70); for (i = 0; i < N; i++) if (bis(100) < d) bau[i] = st1();
  } else { u8 s = 1 + bis(4); s16 b = NX - bis(4), t = NZ - bis(4), ho = NY - bis(4); for (y = 0; y < ho; y++) for (z = 0; z < t; z++) for (x = 0; x < b; x++) setz(x, y, z, bis(20) ? s : st1()); }
}

#ifdef PRUEFEN
static u16 st_[N]; static u8 ok_[N];
static void rand_(u16 c, int *frei) { int x = c % NX, z = c / NX % NZ, y = c / L; frei[0] = x > 0; frei[1] = x < NX - 1; frei[2] = z > 0; frei[3] = z < NZ - 1; frei[4] = y > 0; frei[5] = y < NY - 1; }
static const int OFF[6] = {-1, 1, -NX, NX, -L, L};
static u16 schweben(u16 *alter, int fug) {
  int n = 0, i, fr[6]; u16 mx = 0; memset(ok_, 0, sizeof ok_);
  for (i = 0; i < L; i++) if (st_zelle(i) && (!fug || st_fugen(i) >> ST_UNTEN & 1)) { ok_[i] = 1; st_[n++] = i; }
  while (n) { u16 c = st_[--n]; int f = fug ? st_fugen(c) : 63; rand_(c, fr); for (i = 0; i < 6; i++) if (fr[i] && f >> i & 1 && st_zelle(c + OFF[i]) && !ok_[c + OFF[i]]) { ok_[c + OFF[i]] = 1; st_[n++] = c + OFF[i]; } }
  for (i = 0; i < N; i++) { if (st_zelle(i) && !ok_[i]) alter[i]++; else alter[i] = 0; if (alter[i] > mx) mx = alter[i]; } return mx;
}
#endif

static void hole(void) {
  StStueck k; StBlock b; StEreignis e; static const u8 GEW[5] = {0, 16, 4, 20, 2}; P(u32 nst = 0);
  while (st_stueck(&k)) {
    P(static u16 li[N]); P(u32 n = 0; u32 m = 0; double sx = 0; double sy = 0; double sz = 0);
    misch(k.nummer); misch(k.bloecke); misch(k.masse); misch((u16)k.sx); misch((u16)k.sy); misch((u16)k.sz); misch((u16)k.dx); misch((u16)k.dy); misch((u16)k.dz); misch((u8)k.kx); misch((u8)k.kz); misch(k.kippt);
    P(nst++);
    while (st_stueck_block(&b)) { misch(b.zelle); misch(b.stoff);
#ifdef PRUEFEN
      if (b.zelle >= N || !war[b.zelle] || war[b.zelle] != b.stoff || geh[b.zelle] || st_zelle(b.zelle)) f_block++; else { u16 c = b.zelle; geh[c] = 1; li[n] = c; m += GEW[b.stoff]; sx += GEW[b.stoff] * (c % NX + .5); sz += GEW[b.stoff] * (c / NX % NZ + .5); sy += GEW[b.stoff] * (c / L + .5); }
      n++; if (n > N) { f_zahl++; break; }
#endif
    }
#ifdef PRUEFEN
    n_stk++; n_stk_bl += n; if (n != k.bloecke) f_zahl++; if (m != k.masse) f_masse++; if (n > maxstk) maxstk = n;
    if (m && n == k.bloecke) { sx /= m; sy /= m; sz /= m; if (abs((int)(sx * 256) - k.sx) > 8 || abs((int)(sy * 256) - k.sy) > 8 || abs((int)(sz * 256) - k.sz) > 8) f_ort++; }
    { int l2 = k.kx * k.kx + k.kz * k.kz; if (l2 && (l2 < 100 * 100 || l2 > 140 * 140)) f_ort++; if (k.kippt && !l2) f_ort++; }
    if (n == k.bloecke) { u32 a = 0, e2 = 1, i, j; int fr[6]; static u8 in[N]; memset(in, 0, sizeof in); for (i = 0; i < n; i++) in[li[i]] = 1; st_[0] = li[0]; in[li[0]] = 2; while (a < e2) { u16 c = st_[a++]; rand_(c, fr); for (j = 0; j < 6; j++) if (fr[j] && in[c + OFF[j]] == 1) { in[c + OFF[j]] = 2; st_[e2++] = c + OFF[j]; } } if (e2 != n) f_zshg++; }
#endif
  }
  P(if (nst > max_stk_tick) max_stk_tick = nst);
  while (st_ereignis(&e)) { misch(e.art); misch(e.richtung); misch(e.zelle); misch(e.wert);
#ifdef PRUEFEN
    if (!e.art || e.art > ST_E_RUHE || (e.zelle >= N && e.zelle != ST_KEINE) || e.richtung > 5) f_ereignis++; else if (e.art == ST_E_ZERSTOERT) zerst_ev[e.zelle] = 1; if (e.art == ST_E_BRUCH && !tick) riss_laden++;
#endif
  }
}
static void abdruck(void) { u16 i; for (i = 0; i < N; i++) if (st_zelle(i)) { misch(i); misch((u32)st_zelle(i) | (u32)st_last(i) << 8); misch(st_riss(i)); misch(st_fugen(i)); } }

#ifdef ERZAEHLE      /* -DERZAEHLE: jeden Eingriff mit Tick und Ort ausgeben */
#define O_(c) (c) % NX, (c) / L, (c) / NX % NZ
static void e_treffer(u16 c, u8 r, u16 e) { printf("  t%u treffer (%d,%d,%d) r%d e%d\n", tick, O_(c), r, e); st_treffer(c, r, e); }
static void e_sprengung(u16 c, u8 r, u16 e) { printf("  t%u sprengung (%d,%d,%d) rh%d e%d\n", tick, O_(c), r, e); st_sprengung(c, r, e); }
static void e_trennen(u16 c, u8 r) { printf("  t%u trennen (%d,%d,%d) r%d\n", tick, O_(c), r); st_trennen(c, r); }
static void e_auflast(u16 c, u16 g, u8 d) { printf("  t%u auflast (%d,%d,%d) g%d d%d\n", tick, O_(c), g, d); st_auflast(c, g, d); }
#define st_treffer e_treffer
#define st_sprengung e_sprengung
#define st_trennen e_trennen
#define st_auflast e_auflast
#endif
static u16 zelle_da(void) { u8 v; u16 c = 0; for (v = 0; v < 60; v++) { c = bis(N); if (st_zelle(c)) return c; } return c; }
static void tu(void) {
  u8 w = (u8)bis(10), wild = art == 7; u16 c = zelle_da(); s16 x, y, z;
  if (wild && !bis(3)) { static const u16 E[8] = {0, 1, 250, 5000, 32767, 32768, 65535, 60000}; c = bis(4) ? c : (u16)z32();
    switch (bis(5)) { case 0: st_treffer(c, (u8)bis(8), E[bis(8)]); break; case 1: st_sprengung(c, (u8)(bis(3) ? bis(24) : 255), E[bis(8)]); break; case 2: st_trennen(c, (u8)bis(8)); break; case 3: st_entfernen(c); break; default: st_auflast(c, E[bis(8)], (u8)z32()); gesetzt++; } return; }
  if (w < 4) { s16 x0 = bis(NX), y0 = bis(4) ? bis(3) : bis(NY), z0 = bis(NZ), a = 1 + bis(NX / 2), b = 1 + bis(3), t = 1 + bis(NZ); E_(printf("  t%u entfernen x%d-%d y%d-%d z%d-%d\n", tick, x0, x0 + a - 1, y0, y0 + b - 1, z0, z0 + t - 1)); for (y = y0; y < y0 + b && y < NY; y++) for (z = z0; z < z0 + t && z < NZ; z++) for (x = x0; x < x0 + a && x < NX; x++) st_entfernen(ST_IDX(x, y, z)); }
  else if (w < 6) st_sprengung(c, (u8)(1 + bis(9)), (u16)(20 + bis(600)));
  else if (w == 6) { u8 n = (u8)(1 + bis(12)), r = (u8)bis(6); while (n--) st_treffer(c, r, (u16)bis(200)); }
  else if (w == 7) { u8 n = (u8)(1 + bis(20)); while (n--) st_trennen(zelle_da(), (u8)bis(6)); }
  else { u8 n = (u8)(1 + bis(10)); gesetzt += n; while (n--) st_auflast(zelle_da(), (u16)(16 + bis(bis(4) ? 200 : 4000)), (u8)(bis(5) ? 1 + bis(40) : 255)); }
}
void sz_start(u32 n) {
  u8 i; nr = n; zz = n * 2654435761u + 0x9E3779B9u; if (!zz) zz = 1; for (i = 0; i < 4; i++) z32();
  h = 2166136261u; gesetzt = 0; tick = 0; akt = 0; still = 0; baue(); nakt = (u8)(1 + bis(4)); takt_akt[0] = 2; for (i = 1; i < nakt; i++) takt_akt[i] = (u16)(takt_akt[i - 1] + (bis(3) ? 1 + bis(120) : bis(4)));
  T_ENDE = 6000; st_laden(&haus);
#ifdef PRUEFEN
  for (int j = 0; j < N; j++) war[j] = bau[j], start_n += !!bau[j];
#endif
  for (laden = 0; laden < 3000 && !st_ruht(); laden++) { st_tick(65535u); hole(); P(memset(geh, 0, sizeof geh)); }
  misch(laden); abdruck();
#ifdef PRUEFEN
  start_n = 0; for (int j = 0; j < N; j++) { war[j] = st_zelle(j); start_n += !!war[j]; }
  for (;;) { u16 a = st_aenderung(); if (a == ST_KEINE) break; sch_s[a] = st_zelle(a); sch_r[a] = st_riss(a); }
  f_block = f_neu = f_masse = f_ort = f_zahl = f_zshg = n_stk = n_stk_bl = max_stk_tick = maxstk = 0; memset(zerst_ev, 0, sizeof zerst_ev);
#endif
}
u32 sz_schritt(void) {
  if (tick >= T_ENDE || (akt >= nakt && still >= 25)) return 0;
  while (akt < nakt && takt_akt[akt] <= tick) { tu(); akt++; still = 0; P(aktion = 1); P(letzte_akt = tick); }
  st_tick(ST_BUDGET); tick++; hole(); if (tick % 16 == 0) abdruck();
  if (st_ruht()) still++; else still = 0;
  return 1;
}
u32 sz_hash(void) { abdruck(); misch(tick); misch(st_bodenlast()); return h; }
u32 sz_anzahl(void) { return 0; }

#ifdef SZ_FREI
void *memcpy(void *z, const void *q, __SIZE_TYPE__ n) { u8 *a = z; const u8 *b = q; while (n--) *a++ = *b++; return z; }
void *memset(void *z, int w, __SIZE_TYPE__ n) { u8 *a = z; while (n--) *a++ = (u8)w; return z; }
#else
static void alarm_(int s) { (void)s; printf("{\"nr\":%u,\"art\":%u,\"haengt\":1,\"tick\":%u}\n", nr, art, tick); fflush(stdout); _exit(7); }
static u32 einer(u32 n, int zeig) {
  u32 g, i; u8 *z = st_zustand(&g); u16 q; int k_t = 0; u32 kmax = 0;
  memset(z, (int)(n * 37 + zeig * 91), g);                      /* Laden muss alles zuruecksetzen */
  start_n = f_block = f_neu = f_masse = f_ort = f_zahl = f_zshg = f_boden = f_ereignis = n_zerst_frei = n_stk = n_stk_bl = max_stk_tick = 0; sv = sf = sv_t = sf_t = riss_laden = maxstk = 0; letzte_akt = ruhe_nach = 0; aktion = 0;
  memset(av, 0, sizeof av); memset(af, 0, sizeof af); memset(sch_s, 0, sizeof sch_s); memset(sch_r, 0, sizeof sch_r); memset(geh, 0, sizeof geh); memset(zerst_ev, 0, sizeof zerst_ev);
  sz_start(n); u8 lad_ruht = st_ruht(); (void)k_t;
  for (;;) {
    aktion = 0; memset(geh, 0, sizeof geh); StZaehler a = st_zaehler; if (!sz_schritt()) break;
    { StZaehler d = {st_zaehler.besuche - a.besuche, st_zaehler.bindungen - a.bindungen, st_zaehler.leer - a.leer, st_zaehler.mult - a.mult, st_zaehler.div - a.div}; u32 k = ST_KOSTEN(d); if (k > kmax) kmax = k; }
    for (i = 0; i < N; i++) { u8 j = st_zelle(i); if (j && j != war[i]) f_block++; if (war[i] && !j && !geh[i]) { if (!aktion) { n_zerst_frei++; if (!zerst_ev[i]) f_block++; } } war[i] = j; zerst_ev[i] = 0; if (st_riss(i) > 3) f_block++; }
    for (i = 0; i < 2 * N; i++) { u16 c = st_aenderung(); if (c == ST_KEINE) break; if (c >= N) { f_neu++; break; } sch_s[c] = st_zelle(c); sch_r[c] = st_riss(c); }
    for (i = 0; i < N; i++) if (sch_s[i] != st_zelle(i) || (st_zelle(i) && sch_r[i] != st_riss(i))) f_neu++;
    q = schweben(av, 0); if (q > sv) { sv = q; sv_t = tick; } q = schweben(af, 1); if (q > sf) { sf = q; sf_t = tick; }
  }
  g = sz_hash(); if (!zeig) return g;
  { u32 rest = 0, gw = 0, ueber = 0, mxl = 0, dl = 0; static const u8 GEW[5] = {0, 16, 4, 20, 2}; for (i = 0; i < N; i++) if (st_zelle(i)) { rest++; gw += GEW[st_zelle(i)]; if (st_last(i) > 128) ueber++; if (st_last(i) > mxl) mxl = st_last(i); } (void)dl;
  printf("{\"nr\":%u,\"art\":%u,\"hash\":\"%08x\",\"lad\":%u,\"ladruht\":%u,\"ladbruch\":%u,\"n\":%u,\"ticks\":%u,\"akt\":%u,\"letzte\":%u,\"ruht\":%u,\"rest\":%u,\"stk\":%u,\"stk_bl\":%u,\"stk_tick\":%u,\"maxstk\":%u,\"zf\":%u,\"f_block\":%u,\"f_neu\":%u,\"f_masse\":%u,\"f_ort\":%u,\"f_zahl\":%u,\"f_zshg\":%u,\"f_ereignis\":%u,\"sv\":%u,\"sv_t\":%u,\"sf\":%u,\"sf_t\":%u,\"boden\":%u,\"gew\":%u,\"ueber\":%u,\"mxl\":%u,\"kmax\":%u,\"al\":%u",
    n, art, g, laden, lad_ruht, riss_laden, start_n, tick, nakt, letzte_akt, st_ruht(), rest, n_stk, n_stk_bl, max_stk_tick, maxstk, n_zerst_frei, f_block, f_neu, f_masse, f_ort, f_zahl, f_zshg, f_ereignis, sv, sv_t, sf, sf_t, st_bodenlast(), gw, ueber, mxl, kmax, gesetzt); }
  return g;
}
void bericht(u32 n) { u32 g = einer(n, 1), h2 = einer(n, 0); printf(",\"gleich\":%d}\n", g == h2); }
/* Kopf der Werte VOR dem zweiten Lauf festhalten */
int main(int c, char **v) {
  u32 a = c > 1 ? strtoul(v[1], 0, 10) : 0, n = c > 2 ? strtoul(v[2], 0, 10) : 1; signal(SIGALRM, alarm_);
  if (c > 3) { for (; n--; a++) { alarm(120); u32 g; u8 *z = st_zustand(&g); memset(z, 0, g); sz_start(a); while (sz_schritt()) {} printf("%u %08x\n", a, sz_hash()); } return 0; }
  for (; n--; a++) { alarm(120); bericht(a); fflush(stdout); } return 0;
}
#endif
