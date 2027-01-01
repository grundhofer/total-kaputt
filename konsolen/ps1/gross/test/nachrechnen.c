/* Nur Mac: spielt das Protokoll der PS1 gegen denselben Kern nach und vergleicht den ganzen Zustand alle 64 Ticks.
   Eingabe: Bauplan, dann je Eintrag zwei Zahlen. Rueckgabe 0 = jeder Abdruck gleich. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bauplan.h"
static void leeren(void) { StEreignis e; while (st_aenderung() != ST_KEINE) {} while (st_ereignis(&e)) {} }
static u32 abdruck(void) { u32 g, h = 2166136261u; const u32 *z = st_zustand(&g); for (g >>= 2; g; g--) h = (h ^ *z++) * 16777619u; return h; }
static u8 *sich;
int main(void) {
    static u8 bau[ST_ZELLEN], nb[ST_ZELLEN]; int plan; unsigned a, w, n = 0, gut = 0, ticks = 0, bl = 0, st = 0, tr = 0; if (scanf("%d", &plan) != 1) return 2;
    bauplan(plan, bau, nb); for (int i = 0; i < ST_ZELLEN; i++) if (!bau[i]) bau[i] = nb[i]; StHaus h = {ST_NX, ST_NY, ST_NZ, 0, 0, bau}; st_laden(&h); StStueck s; StBlock b;
    while (scanf("%u %u", &a, &w) == 2) { u16 c = a >> 16 & 0xfff, z = a & 0xffff; switch (a >> 28) {
        case 1: st_tick(z); ticks++; break; case 2: st_treffer(c, (u8)z, (u16)w); tr++; break; case 3: st_auflast(c, (u16)w, (u8)z); break; case 4: if (z) { StEreignis e; for (unsigned i = 0; i < z; i++) if (st_aenderung() == ST_KEINE) { printf("Aenderung fehlt\n"); return 1; } while (st_ereignis(&e)) {} } else leeren(); break;
        case 5: if (!st_stueck(&s)) { printf("Stueck fehlt\n"); return 1; } st++; break; case 6: while (w--) { if (!st_stueck_block(&b)) { printf("Block fehlt\n"); return 1; } bl++; } break; case 7: if (st_stueck_block(&b)) { printf("Block zu viel\n"); return 1; } break;
        case 8: st_sprengung(c, (u8)z, (u16)w); tr++; break; case 9: for (unsigned i = 0; i < w; i++) st_tick(65535); if (!st_ruht()) { printf("schwingt noch\n"); return 1; } leeren(); break;
        case 12: st_entfernen(c); break; case 15: if (st_stueck(&s)) { printf("Stueck zu viel\n"); return 1; } break;
        case 13: { u32 g; const void *q = st_zustand(&g); static u8 k[200000]; if (g > sizeof k) return 3; sich = k; memcpy(k, q, g); } break; case 14: { u32 g; void *q = st_zustand(&g); if (!sich) return 3; memcpy(q, sich, g); } break;     /* Zug zurueck */
        case 10: while (w--) { leeren(); st_tick(z); ticks++; } break; case 11: n++; if (abdruck() == w) gut++; else { printf("Abdruck %u weicht ab nach %u Ticks\n", n, ticks); return 1; } break; } }
    printf("%u von %u Abdruecken gleich, %u Ticks, %u Treffer und Sprengungen, %u Stuecke mit %u Bloecken\n", gut, n, ticks, tr, st, bl); return !n || gut != n;
}
