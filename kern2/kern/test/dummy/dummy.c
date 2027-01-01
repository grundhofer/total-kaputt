/* Attrappe: erfuellt die Schnittstelle, rechnet aber keine Statik. Beweist, dass der Pruefstand anschlaegt.
   DUMMY_ALLES: jeder Eingriff bringt sofort alles zum Einsturz (Gegenstueck). */
#include "stoffe.h"
static struct { u8 stoff[ST_ZELLEN], neu[ST_ZELLEN]; u16 hol, zerstoert; u8 faellt, melden; } S;
#ifdef ST_ZAEHLEN
StZaehler st_zaehler;
#endif
static void weg(u16 c) { S.stoff[c] = 0; S.neu[c] = 1;
#ifdef DUMMY_ALLES
  S.faellt = 1;
#endif
}
void st_laden(const StHaus *h) {
  u16 i; u8 x, y, z; u8 *p = (u8 *)&S; for (i = 0; i < sizeof S; i++) p[i] = 0;
  i = 0; for (y = 0; y < h->ny; y++) for (z = 0; z < h->nz; z++) for (x = 0; x < h->nx; x++) { u16 c = ST_IDX(x + h->ox, y, z + h->oz); S.stoff[c] = h->stoff[i++]; S.neu[c] = 1; }
  S.hol = ST_KEINE;
}
u8 st_ruht(void) { return 1; }
void st_treffer(u16 c, u8 r, u16 e) { (void)r; if (c < ST_ZELLEN && S.stoff[c] && e >= ST_STOFF[S.stoff[c]].bruchenergie) weg(c); }
void st_sprengung(u16 c, u8 r, u16 e) { (void)r; st_treffer(c, 0, e); }
void st_trennen(u16 c, u8 r) { (void)c; (void)r; }
void st_entfernen(u16 c) { if (c < ST_ZELLEN && S.stoff[c]) weg(c); }
void st_auflast(u16 c, u16 g, u8 d) { (void)c; (void)g; (void)d; }
void st_tick(u16 b) { (void)b; ST_Z(besuche, 1); }
u8 st_zelle(u16 c) { return S.stoff[c]; }
u8 st_fugen(u16 c) { return S.stoff[c] ? 63 : 0; }
u8 st_last(u16 c) { (void)c; return 0; }
u8 st_riss(u16 c) { (void)c; return 0; }
void st_verformung(u16 c, s8 *d) { (void)c; d[0] = d[1] = d[2] = 0; }
u16 st_aenderung(void) { u16 i; for (i = 0; i < ST_ZELLEN; i++) if (S.neu[i]) { S.neu[i] = 0; return i; } return ST_KEINE; }
u32 st_bodenlast(void) { return 0; }
u8 st_ereignis(StEreignis *e) { (void)e; return 0; }
u8 st_stueck(StStueck *s) {
  u16 i, n = 0; if (!S.faellt || S.hol != ST_KEINE) return 0;
  for (i = 0; i < ST_ZELLEN; i++) if (S.stoff[i]) n++;
  S.faellt = 0; if (!n) return 0;
  s->nummer = 1; s->bloecke = n; s->masse = n; s->sx = s->sy = s->sz = s->dx = s->dy = s->dz = 0; s->kx = s->kz = 0; s->kippt = 0; S.hol = 0; return 1;
}
u8 st_stueck_block(StBlock *b) {
  u16 i; if (S.hol == ST_KEINE) return 0;
  for (i = S.hol; i < ST_ZELLEN; i++) if (S.stoff[i]) { b->zelle = i; b->stoff = S.stoff[i]; S.stoff[i] = 0; S.neu[i] = 1; S.hol = i + 1; return 1; }
  S.hol = ST_KEINE; return 0;
}
void *st_zustand(u32 *g) { *g = sizeof S; return &S; }
