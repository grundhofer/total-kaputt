/* Nur Mac: rechnet fuesse_weiter (Portionen) dasselbe wie fuesse aus fremd/uebergabe.c? Zufaellige Sprengungen in allen Haeusern und Leveln. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define UE_ARBEIT 0
#include "uebergabe_ps1.c"
#undef st_entfernen
void ue_entfernen(u16 c) { st_entfernen(c); }
#include "bauplan.h"
int main(void) {
    static u8 bau[ST_ZELLEN], nb[ST_ZELLEN], z0[200000], z1[200000], ta[ST_ZELLEN], tv[ST_ZELLEN]; static u16 qa[96]; int n = 0, gut = 0, gedrueckt = 0, gross = 0; u32 g; u8 *z = st_zustand(&g); srand(5);
    for (int plan = 0; plan < 9; plan++) for (int lauf = 0; lauf < 60; lauf++) {
        memset(bau, 0, sizeof bau); memset(nb, 0, sizeof nb); bauplan(plan, bau, nb); for (int i = 0; i < ST_ZELLEN; i++) if (!bau[i]) bau[i] = nb[i];
        StHaus h = {ST_NX, ST_NY, ST_NZ, 0, 0, bau}; st_laden(&h); ue_neu(); for (int i = 0; i < 3000 && !st_ruht(); i++) st_tick(65535);
        for (int e = 0; e < 12; e++) { int c, v = 0; do c = rand() % (ST_LAGE * (1 + rand() % 5)); while (!st_zelle((u16)c) && ++v < 5000); st_sprengung((u16)c, (u8)(4 + rand() % 5), (u16)(100 + rand() % 500));
            for (int t = 0; t < 80; t++) { st_tick(rand() & 1 ? 6700 : 65535); while (st_aenderung() != ST_KEINE) {} StEreignis ev; while (st_ereignis(&ev)) {} StStueck s; StBlock b;
                while (st_stueck(&s)) { ue_anfang(); while (st_stueck_block(&b)) ue_block(&b); if (st_n <= 24) continue; s16 mx = (s16)(s.sx >> 6), mz = (s16)(s.sz >> 6);
                    if ((int)schlank(&s, 17) != lang(&s, 17) || (int)schlank(&s, 14) != lang(&s, 14)) { printf("schlank weicht ab\n"); return 1; }
                    memcpy(z0, z, g); memcpy(tv, teil, sizeof teil); fuesse((s32)s.masse, mx, mz); int na = quetsch_n; memcpy(qa, quetsch, sizeof qa); memcpy(ta, teil, sizeof teil); memcpy(z1, z, g);
                    memcpy(z, z0, g); memcpy(teil, tv, sizeof teil); quetsch_n = 0; while (!fuesse_weiter((s32)s.masse, mx, mz)) {}
                    n++; gedrueckt += na; gross += st_n > 200; if (na == quetsch_n && !memcmp(qa, quetsch, 2 * (size_t)na) && !memcmp(ta, teil, sizeof teil) && !memcmp(z1, z, g)) gut++; else { printf("Plan %d Lauf %d: %d gegen %d Fuesse\n", plan, lauf, na, quetsch_n); return 1; } } } } }
    printf("Fuesse: %d von %d Stuecken gleich (%d ueber 200 Bloecke), %d Fuesse zerdrueckt\n", gut, n, gross, gedrueckt); return !n || gut != n;
}
