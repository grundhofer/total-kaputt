/* Bauplaene als Zellen im gemeinsamen Raster 24x12x12. Laeuft auf der PS1 und auf dem Mac (einschwingen.c, test/).
   0 = Beweishaus haeuser/wohnhaus.txt mit einem Nachbarn rechts, 1 bis 8 = Level aus kern2/level. */
#include "bauplan.h"
#include "level.h"
#include "haeuser.h"
enum { NX = 24, NY = 12, NZ = 12 };
void bauplan(int nr, u8 *bau, u8 *nb) {
    for (int i = 0; i < NX * NY * NZ; i++) bau[i] = nb[i] = 0;
    if (nr > 0 && nr <= LV_ANZAHL) { const LvLevel *l = &LV[nr - 1]; lv_bauen(l->haus, l->haus_n, bau); lv_bauen(l->nachbar, l->nachbar_n, nb); return; }
    const StHaus *h = &HAUS[HAUS_WOHNHAUS];
    for (int y = 0; y < NY; y++) for (int z = 0; z < NZ; z++) for (int x = 0; x < NX; x++) {
        int c = x + NX * (z + NZ * y), s = 0; if (x < h->nx) { bau[c] = h->stoff[x + h->nx * (z + h->nz * y)]; continue; }
        if (x < 17 || z < 2 || z > 9) continue;
        int a = x - 17, w = z - 2, r = a == 0 || a == 6 || w == 0 || w == 7;          /* 7x8, zwei Decken, Dach in Stufen */
        if (y == 5) s = ST_BETON; else if (y == 9 || (y == 10 && w >= 1 && w <= 6) || (y == 11 && w >= 2 && w <= 5)) s = ST_HOLZ; else if (y < 9 && r) s = ST_ZIEGEL;
        if (r && y < 9 && y != 5 && (y % 6 == 2 || y % 6 == 3) && ((w == 0 || w == 7) ? (a == 1 || a == 2 || a == 4 || a == 5) : (w == 2 || w == 5))) s = ST_GLAS;
        if (w == 0 && a == 3 && y < 3) s = ST_LEER;
        nb[c] = (u8)s; }
}
