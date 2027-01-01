/* Zufaellige Eingriffe auf den Stahlbauten. Schnittstelle wie kern/test/zufall.c (sz_start/sz_schritt/sz_hash), laeuft nativ mit ASan und UBSan,
   und im Zaehlmodell R3000. Startzahl 0 .. WEGE-1: die Loesungen und Gegenversuche aus level/LISTEN.md, danach Haus und Eingriffe gewuerfelt.
   Aufruf ueber stahl.mjs, das auch stahl_daten.h schreibt */
#include "statik.h"
typedef struct { u16 zelle; u8 stoff; } Zelle; typedef struct { u16 a, b; u8 art; } Stab; typedef struct { u8 art; u16 a, b; s16 n; u8 r; } Schritt;
typedef struct { const Zelle *z; u16 zn; const Stab *s; u8 sn; } Haus; typedef struct { u8 haus, n; const Schritt *s; } Weg;
#include "stahl_daten.h"
#ifndef BUDGET
#define BUDGET (ST_PROFIL == 3 ? 8000 : 3000)
#endif
#define N ST_ZELLEN
#define L ST_LAGE
static u8 bau[N]; static StHaus haus; static u32 zz, h, nr; static u16 tick, still, i_, warte, seil; static u8 an, spiegel;
static u16 T_ENDE = 900; static u32 start_n, stueck_n, zerst_n, entf_n;
static u32 z32(void) { zz ^= zz << 13; zz ^= zz >> 17; zz ^= zz << 5; return zz; }
static u16 bis(u16 n) { return (u16)((z32() >> 8) % n); }
static void misch(u32 v) { h = (h ^ (v & 255)) * 16777619u; h = (h ^ (v >> 8 & 255)) * 16777619u; h = (h ^ (v >> 16)) * 16777619u; }
static u16 sp(u16 c) { return spiegel && c < N ? (u16)(c - c % ST_NX + ST_NX - 1 - c % ST_NX) : c; }
static void hole(void) {
  StStueck k; StBlock b; StEreignis e;
  while (st_stueck(&k)) { misch(k.nummer); misch(k.bloecke); misch(k.masse); misch((u16)k.sx); misch((u16)k.dz); misch((u8)k.kx); misch((u8)k.kz); while (st_stueck_block(&b)) { misch(b.zelle); stueck_n++; } }
  while (st_ereignis(&e)) { misch(e.art); misch(e.zelle); misch(e.wert); if (e.art == ST_E_ZERSTOERT) zerst_n++; }
}
static u16 haus_zelle(void) { const Haus *q = &HAEUSER[an]; return sp(q->z[bis(q->zn)].zelle); }
void sz_start(u32 n) {
  u16 i; const Haus *q; nr = n; zz = n * 2654435761u + 99; if (!zz) zz = 1; h = 2166136261u; tick = still = i_ = warte = seil = 0; stueck_n = zerst_n = entf_n = 0;
  an = n < WEGE ? WEG[n].haus : (u8)bis(HAEUSER_N); q = &HAEUSER[an];
  for (i = 0; i < N; i++) bau[i] = 0; for (i = 0; i < q->zn; i++) bau[sp(q->z[i].zelle)] = q->z[i].stoff; start_n = q->zn;
  haus.nx = ST_NX; haus.ny = ST_NY; haus.nz = ST_NZ; haus.ox = haus.oz = 0; haus.stoff = bau; st_laden(&haus); for (i = 0; i < q->sn; i++) st_stab(sp(q->s[i].a), sp(q->s[i].b), q->s[i].art);
  for (i = 0; i < 3000 && !st_ruht(); i++) st_tick(65535u); hole();
}
static void wuerfle(void) {
  u16 c = haus_zelle(), d = haus_zelle(); u8 i = (u8)bis(HAEUSER[an].sn + 4);
  if (!bis(12)) c = (u16)z32(); if (!bis(12)) d = (u16)z32();                    /* unsinnige Zellen */
  switch (bis(12)) {
    case 0: case 1: case 2: st_stab_brennen(i, 255); break;
    case 3: st_stab_brennen(i, (u8)z32()); break;
    case 4: st_stab_weg((u8)(bis(9) ? i : z32())); break;
    case 5: { u16 k = c, a = c; if (c < N) while (k >= L && !st_zelle((u16)(k - L))) k -= L; st_stab(a, bis(4) ? (u16)(k >= L ? k - L : k) : d, ST_STUETZE); break; }
    case 6: st_stab(c, d, (u8)bis(5)); break;
    case 7: case 8: st_seil((u8)bis(3), c, (s16)(bis(1281) - 640), (s16)(bis(1281) - 640), (s16)bis(320)); break;
    case 9: st_seil((u8)bis(2), 0, 0, 0, 0); break;
    case 10: if (bis(2)) st_treffer(c, (u8)bis(8), (u16)z32()); else st_sprengung(c, (u8)bis(3), (u16)bis(900)); break;
    default: if (bis(2)) { u8 w = st_zelle(c); st_entfernen(c); if (w && !st_zelle(c)) entf_n++; } else if (bis(2)) st_trennen(c, (u8)bis(8)); else st_auflast(c, (u16)bis(800), (u8)bis(255)); }
}
/* einen Weg aus der Liste spielen: brennen 4 je Tick, Stahlblock alle 8 Ticks, Winde 1 Blockgewicht in 4 Ticks */
static void spiele(const Weg *w) {
  const Schritt *s = &w->s[i_]; static const s8 RX[4] = {1, -1, 0, 0}, RZ[4] = {0, 0, 1, -1}; s16 vz = spiegel ? -1 : 1; if (i_ >= w->n) return;
  if (s->art == 'S') { if (st_stab_brennen((u8)s->n, 4)) i_++; }
  else if (s->art == 'B') { if (!st_zelle(sp(s->a))) i_++; else if (tick % 8 == 0) st_treffer(sp(s->a), 6, 14); }
  else if (s->art == 'U') { st_stab(sp(s->a), sp(s->b), ST_STUETZE); i_++; }
  else if (s->art == 'W') { if (tick % 4 == 0) { seil += 16; st_seil(0, sp(s->a), (s16)(RX[s->r] * vz * (s16)seil), (s16)(RZ[s->r] * (s16)seil), (s16)(seil * (sp(s->a) / L) / 12)); } if (seil >= s->n * 16) i_++; }
  else if (s->art == 'F') { u8 j; for (j = 0; j < ST_STAEBE; j++) { const StStab *t = st_stab_lesen(j); if (t && t->art == ST_STUETZE && t->a == sp(s->a)) st_stab_weg(j); } i_++; }
  else if (++warte > 30 && st_ruht()) { warte = 0; i_++; }
}
u32 sz_schritt(void) {
  if (tick >= T_ENDE + 1500 || (tick >= T_ENDE && still > 20)) return 0;
  if (nr < WEGE) spiele(&WEG[nr]); else if (tick < T_ENDE - 200 && !bis(60)) wuerfle();
  st_tick(BUDGET); tick++; hole(); still = st_ruht() ? still + 1 : 0; return 1;
}
u32 sz_hash(void) { u16 i; for (i = 0; i < N; i++) if (st_zelle(i)) { misch(i); misch(st_last(i)); misch(st_fugen(i)); } return h; }
#ifdef SZ_FREI
void *memcpy(void *z, const void *q, __SIZE_TYPE__ n) { u8 *a = z; const u8 *b = q; while (n--) *a++ = *b++; return z; }
void *memset(void *z, int w, __SIZE_TYPE__ n) { u8 *a = z; while (n--) *a++ = (u8)w; return z; }
#else
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static u32 steht(void) { u32 n = 0; u16 i; for (i = 0; i < N; i++) n += st_zelle(i) != 0; return n; }
static s32 gewicht(void) { static const u8 G[ST_STOFFE] = {0, 16, 4, 20, 2, 6}; s32 g = 0; u16 i; for (i = 0; i < N; i++) g += G[st_zelle(i)]; return g; }
/* je Startzahl eine Zeile: Regeln, dazu Abweichung der Bodenlast vom Gewicht in Ruhe (1/1000) und Bloecke gespiegelt */
int main(int argc, char **argv) {
  int von = atoi(argv[1]), n = atoi(argv[2]); static u8 sicher[1 << 18];
  if (argc > 3) { for (; n--; von++) { spiegel = 0; sz_start((u32)von); while (sz_schritt()) { } printf("%d %08x\n", von, sz_hash()); } return 0; }      /* nur Pruefsummen */
  for (; n--; von++) { u32 g, h1, h2, st1; int f = 0, j, boden = 0; void *z = st_zustand(&g); if (g > sizeof sicher) return 2; spiegel = 0; sz_start((u32)von);
    while (sz_schritt()) {
      u8 i; for (i = 0; i < ST_STAEBE; i++) { const StStab *s = st_stab_lesen(i); if (!s) continue; if (!st_zelle(s->a) || (!(s->zu & ST_S_FUSS) && !st_zelle(s->b))) f |= 1; if (abs(s->n) > 100000) f |= 2; if (s->art == ST_ZUGSTAB && s->n > 16) f |= 4; if (s->art == ST_STUETZE && s->n < -16) f |= 8; }
      if (tick == 300 && von % 4 == 0) {      /* sichern, 60 Ticks rechnen, zuruecksetzen, noch einmal: gleiche Folge */
        u32 q[8] = {zz, h, tick, still, i_, warte, seil, 0}, s3[3] = {stueck_n, zerst_n, entf_n}; memcpy(sicher, z, g); for (j = 0; j < 60; j++) sz_schritt(); h1 = h; memcpy(z, sicher, g);
        zz = q[0]; h = q[1]; tick = (u16)q[2]; still = (u16)q[3]; i_ = (u16)q[4]; warte = (u16)q[5]; seil = (u16)q[6]; stueck_n = s3[0]; zerst_n = s3[1]; entf_n = s3[2]; for (j = 0; j < 60; j++) sz_schritt(); if (h != h1) f |= 16; } }
    if (!st_ruht()) f |= 32; st1 = steht(); if (st1 + stueck_n + zerst_n + entf_n != start_n) f |= 64;
    { s32 w = gewicht(), b = (s32)st_bodenlast(); int i; for (i = 0; i < N && !st_zelle((u16)i); i++) { } st_seil(0, (u16)i, 1, 0, 0); for (i = 0; i < ST_SEILE; i++) st_seil((u8)i, 0, 0, 0, 0); for (i = 0; i < 2300 && (i < 300 || !st_ruht()); i++) { st_tick(65535u); hole(); } w = gewicht();      /* 300: die laengste Auflast ist dann vorbei */ b = (s32)st_bodenlast(); if (st_ruht() && w > 160) boden = (int)((b - w) * 1000 / w); }
    h2 = sz_hash(); { u32 a = st1, b; spiegel = 1; if (von < WEGE) { sz_start((u32)von); while (sz_schritt()) { } b = steht(); } else b = a; spiegel = 0;
    printf("{\"nr\":%d,\"haus\":%d,\"fehler\":%d,\"steht\":%u,\"von\":%u,\"spiegel\":%u,\"ticks\":%d,\"boden\":%d,\"hash\":\"%08x\"}\n", von, an, f, a, start_n, b, tick, boden, h2); } fflush(stdout); }
  return 0;
}
#endif
