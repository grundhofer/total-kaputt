#include "schaden.h"
#include "schaden_karten.h"
#define ZX(c) ((c) % ST_NX)
#define ZZ(c) ((c) / ST_NX % ST_NZ)
#define ZY(c) ((c) / ST_LAGE)
ShStand sh_stand[SH_MAX]; void (*sh_knall)(u16); static u8 gehoert[ST_ZELLEN], zuend[SH_MAX]; static u16 wo[SH_MAX]; static u32 summe;
static void zahle(u8 i, u32 g) { sh_stand[i].geld += g; summe += g; }
void sh_start(void) {
  u16 c; u8 i; summe = 0; for (i = 0; i < SH_N; i++) { sh_stand[i].da = sh_stand[i].weg = 0; sh_stand[i].geld = 0; sh_stand[i].ganz = sh_stand[i].nass = zuend[i] = 0; }
  for (c = 0; c < ST_ZELLEN; c++) { u8 s = st_zelle(c), x = (u8)ZX(c), y = (u8)ZY(c), z = (u8)ZZ(c); gehoert[c] = 0; if (!s) continue;
    for (i = 0; i < SH_N; i++) { const ShDing *d = &SH[i]; if (x >= d->x0 && x <= d->x1 && y >= d->y0 && y <= d->y1 && z >= d->z0 && z <= d->z1 && (!d->stoff || d->stoff == s)) { gehoert[c] = (u8)(i + 1); sh_stand[i].da++; break; } } }
}
static u8 fern(u8 a0, u8 a1, u8 b0, u8 b1) { return a0 > b1 ? a0 - b1 : b0 > a1 ? b0 - a1 : 0; }
void sh_weg(u16 c) {
  u8 i = gehoert[c], j; const ShDing *d; ShStand *s; if (!i) return; gehoert[c] = 0; i--; d = &SH[i]; s = &sh_stand[i]; s->weg++; if (d->block) zahle(i, d->block);
  if (s->ganz || !(d->art == SH_AUTO || d->art == SH_GAS || (u32)s->weg * 100 >= (u32)s->da * SH_GANZ)) return;
  s->ganz = 1; zahle(i, d->ganz); if (d->art == SH_GAS) { zuend[i] = SH_KNALL; wo[i] = c; }
  if (d->art == SH_TANK) for (j = 0; j < SH_N; j++) { const ShDing *e = &SH[j]; if (e->nass && !sh_stand[j].nass && fern(d->x0, d->x1, e->x0, e->x1) <= SH_FLUT && fern(d->z0, d->z1, e->z0, e->z1) <= SH_FLUT) { sh_stand[j].nass = 1; zahle(j, e->nass); } }
}
void sh_last(u16 c, u16 g, u16 e) { u8 i = gehoert[c]; if (!i--) return; if (SH[i].art == SH_AUTO && !sh_stand[i].ganz && (g >= 16 || e >= 12)) { sh_stand[i].ganz = 1; zahle(i, SH[i].ganz); } }
u8 sh_tick(void) { u8 i, n = 0; for (i = 0; i < SH_N; i++) if (zuend[i]) { if (--zuend[i]) n = 1; else { st_sprengung(wo[i], SH_RADIUS, SH_ENERGIE); if (sh_knall) sh_knall(wo[i]); } } return n; }
u32 sh_summe(void) { return summe; }
u8 sh_marken(void) { u8 n = 0; while (n < 3 && summe >= SH_MARKE[n]) n++; return n; }
u8 sh_offen(void) { u8 i; for (i = 0; i < SH_N; i++) if (zuend[i]) return 1; return 0; }
