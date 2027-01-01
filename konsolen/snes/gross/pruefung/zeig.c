/* Zeigt Auslastung (Prozent), je Lage ein Feld. zeig LEVEL [x y z energie]... : Treffer vor dem Rechnen, dann N Ticks */
#include <stdio.h>
#include <stdlib.h>
#include "statik.h"
#include "level.h"
int main(int c, char **v) {
  const Level *l = &LEVEL[atoi(v[1]) - 1]; StHaus h = {10, 8, 10, 0, 0, l->b}; int i, x, y, z, t = c > 2 ? atoi(v[2]) : 40; StEreignis e;
  st_laden(&h); for (i = 0; i < (getenv("ERST") ? 1 : 40); i++) st_tick(65535); for (i = 3; i + 2 < c; i += 3) st_entfernen(ST_IDX(atoi(v[i]), atoi(v[i + 1]), atoi(v[i + 2])));
  for (i = 0; i < t; i++) { st_tick(65535); while (st_ereignis(&e)) if (e.art == ST_E_BRUCH) printf("t%d Bruch (%d,%d,%d) r%d\n", i, e.zelle % 10, e.zelle / 100, e.zelle / 10 % 10, e.richtung); }
  unsigned m = 0; static const int G[] = {0, 16, 4, 20, 2}; for (i = 0; i < 800; i++) m += G[st_zelle(i)];
  printf("Bodenlast %u, Gewicht %u, ruht %d\n", st_bodenlast(), m, st_ruht());
  for (y = 7; y >= 0; y--) { printf("y=%d\n", y); for (z = 9; z >= 0; z--) { for (x = 0; x < 10; x++) { int q = ST_IDX(x, y, z); if (st_zelle(q)) printf("%4d%c", st_last(q) * 100 / 128, ".ZHBG"[st_zelle(q)]); else printf("    ."); } puts(""); } }
  return 0;
}
