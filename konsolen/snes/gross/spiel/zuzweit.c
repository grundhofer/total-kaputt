#include "zuzweit.h"
void zz_start(Zuzweit *z, zz8 beginnt, zz8 ziel, zz8 zuege_max, zz8 kanonen, zz8 ladungen) {
  zz8 i; z->phase = ZZ_WAHL; z->dran = beginnt & 1; z->letzter = z->sieger = ZZ_NIEMAND; z->zug = 0; z->zuege_max = zuege_max; z->ziel = ziel; z->gefallen = 0; z->takt = z->ruhe = 0;
  for (i = 0; i < 2; i++) { z->vorrat[i][ZZ_HAMMER] = ZZ_ENDLOS; z->vorrat[i][ZZ_KANONE] = kanonen; z->vorrat[i][ZZ_LADUNG] = ladungen; }
}
zz8 zz_darf(const Zuzweit *z, zz8 art, zz8 hoehe) { return z->phase == ZZ_WAHL && art < ZZ_ARTEN && z->vorrat[z->dran][art] && (art != ZZ_HAMMER || hoehe < ZZ_HOCH); }
zz8 zz_zug(Zuzweit *z, zz8 art, zz8 hoehe) {
  if (!zz_darf(z, art, hoehe)) return 0;
  if (z->vorrat[z->dran][art] != ZZ_ENDLOS) z->vorrat[z->dran][art]--;
  z->letzter = z->dran; z->phase = ZZ_WIRKT; z->takt = z->ruhe = 0; return 1;
}
static zz8 ende(Zuzweit *z, zz8 sieger) { z->phase = ZZ_ENDE; z->sieger = sieger; return sieger == ZZ_NIEMAND ? ZZ_REMIS : ZZ_SIEG; }
zz8 zz_takt(Zuzweit *z, zz8 gefallen, zz8 ruht, zz8 treffbar) {
  if (z->phase == ZZ_ENDE) return ZZ_NICHTS;
  z->gefallen = gefallen; z->takt++;
  if (gefallen >= z->ziel) return ende(z, z->letzter);      /* letzter == NIEMAND: von selbst gefallen, unentschieden */
  if (z->phase == ZZ_WAHL) { if (!treffbar) return ende(z, ZZ_NIEMAND); if (z->takt < ZZ_BEDENK) return ZZ_NICHTS; z->takt = 0; return ZZ_ZWANG; }
  z->ruhe = ruht ? (zz16)(z->ruhe + 1) : 0; if (z->ruhe < ZZ_RUHE && z->takt < ZZ_LANG) return ZZ_NICHTS;
  z->takt = z->ruhe = 0; if (++z->zug >= z->zuege_max) return ende(z, ZZ_NIEMAND);
  z->dran ^= 1; z->phase = ZZ_WAHL; return ZZ_WECHSEL;
}
