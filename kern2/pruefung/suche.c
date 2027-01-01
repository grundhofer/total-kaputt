/* Treffer mitten in der Wegsuche: Betontisch auf vier Beinen, alle vier Beine weg, waehrend der Suche ein leichter Treffer auf die Platte */
#include "statik.h"
#include <stdio.h>
static u8 b[ST_ZELLEN];
#define C(x,y,z) ((u16)((x)+ST_NX*((z)+ST_NZ*(y))))
int main(void) { int hau, x, y, z, i, st, stuecke; for (hau = 0; hau < 14; hau++) { StHaus h; StStueck k; StBlock q; StEreignis e; for (i = 0; i < ST_ZELLEN; i++) b[i] = 0;
  for (y = 0; y < 3; y++) { b[C(2,y,2)] = b[C(5,y,2)] = b[C(2,y,5)] = b[C(5,y,5)] = 3; } for (y = 3; y < 5; y++) for (x = 2; x < 6; x++) for (z = 2; z < 6; z++) b[C(x,y,z)] = 3;
  h.nx = ST_NX; h.ny = ST_NY; h.nz = ST_NZ; h.ox = h.oz = 0; h.stoff = b; st_laden(&h); for (i = 0; i < 500; i++) st_tick(3000);
  st_entfernen(C(2,0,2)); st_entfernen(C(5,0,2)); st_entfernen(C(2,0,5)); st_entfernen(C(5,0,5));
  st_tick(60); st_tick(hau * 60 + 60); if (hau) st_treffer(C(3,4,3), 6, 10); stuecke = 0;
  for (i = 0; i < 600; i++) { st_tick(3000); while (st_stueck(&k)) { stuecke++; while (st_stueck_block(&q)) { } } while (st_ereignis(&e)) { } }
  for (st = 0, i = 0; i < ST_ZELLEN; i++) st += st_zelle((u16)i) != 0; printf("%s Treffer in der Suche: %d Stuecke geloest, %d Bloecke schweben, Ruhe %d, Bodenlast %u\n", hau ? "mit" : "ohne", stuecke, st, st_ruht(), (unsigned)st_bodenlast()); } return 0; }
