#include "szenen.h"
SzStand sz;
static const Szene *s; static u32 h; static u16 naechste;

static void misch(u32 v) { h = (h ^ (v & 255)) * 16777619u; h = (h ^ (v >> 8 & 255)) * 16777619u; h = (h ^ (v >> 16)) * 16777619u; }
#ifdef SZ_MELDEN
#define M(x) x
#else
#define M(x) ((void)0)
#endif

static void hole(void) {
  StStueck k; StBlock b; StEreignis e;
  while (st_stueck(&k)) {
    M(sz_m_stueck(&k)); misch(k.nummer); misch(k.bloecke); misch(k.masse); misch((u16)k.sx); misch((u16)k.sy); misch((u16)k.sz);
    misch((u16)k.dx); misch((u16)k.dy); misch((u16)k.dz); misch((u8)k.kx); misch((u8)k.kz); misch(k.kippt);
    while (st_stueck_block(&b)) { M(sz_m_block(&b)); misch(b.zelle); misch(b.stoff); }
  }
  while (st_ereignis(&e)) { M(sz_m_ereignis(&e)); misch(e.art); misch(e.richtung); misch(e.zelle); misch(e.wert); }
}
static void abdruck(void) { u16 i; for (i = 0; i < ST_ZELLEN; i++) if (st_zelle(i)) { misch(i); misch((u32)st_zelle(i) | (u32)st_last(i) << 8); misch(st_riss(i)); misch(st_fugen(i)); } }

static void tu(const Aktion *a) {
  s8 x, y, z; M(sz_m_aktion(a));
  for (y = a->p[2]; y <= a->p[3]; y++) for (z = a->p[4]; z <= a->p[5]; z++) for (x = a->p[0]; x <= a->p[1]; x++) {
    u16 c = ST_IDX(x, y, z);
    if (a->art == A_ENTFERNE) st_entfernen(c); else if (a->art == A_TREFFER) st_treffer(c, a->zusatz, a->wert);
    else if (a->art == A_SPRENGE) st_sprengung(c, a->zusatz, a->wert); else if (a->art == A_TRENNE) st_trennen(c, a->zusatz);
    else st_auflast(c, a->wert, a->zusatz);
  }
}
void sz_start(u32 nr) {
  s = &SZENE[nr]; h = 2166136261u; naechste = 0; sz.tick = 0; st_laden(SZ_HAUS[s->haus]);
  for (sz.laden_ticks = 0; sz.laden_ticks < SZ_LADEN_MAX && !st_ruht(); sz.laden_ticks++) { st_tick(65535u); }
  misch(sz.laden_ticks); hole(); abdruck();
}
u32 sz_schritt(void) {
  if (sz.tick >= s->ticks) return 0;
  while (naechste < s->n && s->a[naechste].tick <= sz.tick) tu(&s->a[naechste++]);
  st_tick(s->budget); sz.tick++; hole(); if (sz.tick % 10 == 0) abdruck();
  return 1;
}
u32 sz_hash(void) { return h; }
u32 sz_anzahl(void) { return SZENEN; }
#ifdef SZ_FREI     /* wasm und MIPS: clang erzeugt trotz -ffreestanding solche Aufrufe */
void *memcpy(void *z, const void *q, __SIZE_TYPE__ n) { u8 *a = z; const u8 *b = q; while (n--) *a++ = *b++; return z; }
void *memset(void *z, int w, __SIZE_TYPE__ n) { u8 *a = z; while (n--) *a++ = (u8)w; return z; }
#endif
