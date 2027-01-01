/* Bauplaene: fuellt Statikkern, Koerperraster und Anzeige mit demselben Haus und laesst den Kern einschwingen.
   Bauplaene: bauplan.c.
   Kacheln waehlt art_waehlen nur aus der Form des Hauses: innen, aussen, Decke, Dach. Keine Sonderfaelle je Haus. */
#include "welt.h"
#include "kleid.h"
#include "level.h"
#include "bauplan.h"
#include "stoffe.h"
_Static_assert(KOE_NX == NX && KOE_NY == NY && KOE_NZ == NZ && LV_NX == NX && LV_NY == NY && LV_NZ == NZ && ST_NX == NX, "Raster passen nicht zusammen");
extern u8 art_tab[PN][6];
u8 nachbar[PN]; u8 innen[PN], dach_ueber[NZ][NX]; static u8 decke[2][NY + 1], bau[NC], nb[NC]; volatile u32 heil_masse, laden_ticks;
const LvLevel *haus_level(int nr) { return nr > 0 && nr <= LV_ANZAHL ? &LV[nr - 1] : 0; }

static void innen_suchen(void) {             /* innen = Dach darueber und in mindestens drei von vier Richtungen eine Wand */
    for (int i = 0; i < PN; i++) innen[i] = 0;
    for (int z = 0; z < NZ; z++) for (int x = 0; x < NX; x++) { dach_ueber[z][x] = 0; for (int q = 2; q < NY; q++) if (heil[PI(x, q, z)] && !nachbar[PI(x, q, z)]) dach_ueber[z][x] = 1; }
    for (int y = 0; y < NY; y++) for (int z = 0; z < NZ; z++) for (int x = 0; x < NX; x++) { int c = PI(x, y, z), n = 0, oben = 0; if (heil[c]) continue;
        for (int q = y + 1; q < NY; q++) if (heil[PI(x, q, z)]) { oben = 1; break; } if (!oben) continue;
        for (int q = x - 1; q >= 0; q--) if (heil[PI(q, y, z)]) { n++; break; } for (int q = x + 1; q < NX; q++) if (heil[PI(q, y, z)]) { n++; break; }
        for (int q = z - 1; q >= 0; q--) if (heil[PI(x, y, q)]) { n++; break; } for (int q = z + 1; q < NZ; q++) if (heil[PI(x, y, q)]) { n++; break; }
        innen[c] = n >= 3; }
    for (int g = 0; g < 2; g++) { int x0 = 99, x1 = -1, z0 = 99, z1 = -1; for (int i = 0; i < NC; i++) { int c = nach_pi[i]; if (heil[c] && nachbar[c] == g) { int x = KX(c), z = KZ(c); if (x < x0) x0 = x; if (x > x1) x1 = x; if (z < z0) z0 = z; if (z > z1) z1 = z; } }
        for (int y = 0; y <= NY; y++) decke[g][y] = 0; for (int y = 0; y < NY; y++) { int n = 0; for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) n += heil[PI(x, y, z)] && nachbar[PI(x, y, z)] == g; decke[g][y] = n * 10 > (x1 - x0 + 1) * (z1 - z0 + 1) * 6; } }
}
Kasten kasten_[KASTEN]; int kasten_n;       /* 0 = das Haus, dahinter alles, was heil bleiben soll */
static void kaesten_messen(int nr) {
    const LvLevel *l = haus_level(nr); Kasten a = {99, 0, 0, 0, 99, 0}; for (int i = 0; i < NC; i++) if (bau[i]) { int c = nach_pi[i], x = KX(c), y = KY(c), z = KZ(c); if (x < a.x0) a.x0 = (u8)x; if (x > a.x1) a.x1 = (u8)x; if (y > a.y1) a.y1 = (u8)y; if (z < a.z0) a.z0 = (u8)z; if (z > a.z1) a.z1 = (u8)z; }
    kasten_[0] = a; kasten_n = 1; if (!l) { kasten_[kasten_n++] = (Kasten){17, 23, 0, 11, 2, 9}; return; }
    for (int i = 0; i < l->nachbar_n; i++) { const LvKasten *q = &l->nachbar[i]; int j = 1; while (j < kasten_n && (kasten_[j].x0 != q->x0 || kasten_[j].x1 != q->x1 || kasten_[j].z0 != q->z0 || kasten_[j].z1 != q->z1)) j++; if (j == KASTEN) continue; if (j == kasten_n) kasten_[kasten_n++] = (Kasten){q->x0, q->x1, 0, q->y1, q->z0, q->z1}; else if (q->y1 > kasten_[j].y1) kasten_[j].y1 = q->y1; }
}
/* stand = 1: Haus so, wie es vor dem letzten Eingriff war (bruecke_sichern) */
void haus_laden(int nr, int stand) {
    kleid_waehlen(nr); gitter_leeren(); bauplan(nr, bau, nb); kaesten_messen(nr);
    for (int i = 0; i < PN; i++) nachbar[i] = 0;
    heil_masse = 0; for (int i = 0; i < NC; i++) { int c = nach_pi[i]; if (bau[i]) heil_masse += ST_STOFF[bau[i]].gewicht; else if (nb[i]) { bau[i] = nb[i]; nachbar[c] = 1; } stoff[c] = heil[c] = bau[i]; if (bau[i]) zl[c] = 16; }
    for (int y = 0; y < NY; y++) for (int z = 0; z < NZ; z++) { u32 w = 0; for (int x = 0; x < NX; x++) if (stoff[PI(x, y, z)]) w |= 1u << x; voll[y][z] = w; }
    innen_suchen(); kleid_formen(); for (int i = 0; i < NC; i++) { int c = nach_pi[i]; if (heil[c]) for (int d = 0; d < 6; d++) art_tab[c][d] = kleid_art(c, d); }
    bruecke_start(nr, bau, stand); if (!stand) return;
    for (int i = 0; i < NC; i++) if (bau[i]) { int c = nach_pi[i]; if (st_zelle((u16)i)) riss[c] = st_riss((u16)i); else { stoff[c] = 0; zl[c] = 1; voll[KY(c)][KZ(c)] &= ~(1u << KX(c)); } }
}
