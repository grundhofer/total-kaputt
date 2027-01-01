/* Nur Mac: laesst den Statikkern vor dem Spiel einschwingen und legt seinen Zustand gepackt ab. Auf der PS1 dauert das je Haus rund 12 s.
   Es ist genau der Zustand, den die PS1 selbst errechnet; test/nachrechnen.py prueft das. Aufruf: einschwingen NR... > ruhe.h
   Packung: Merkbyte fuer acht Teile; 0 = ein Byte, 1 = zwei Bytes: 12 Bit Rueckgriff, 4 Bit Laenge - 3. */
#include <stdio.h>
#include <stdlib.h>
#include "bauplan.h"
int main(int c, char **v) {
    printf("/* Erzeugt von einschwingen.c. Nicht von Hand aendern. */\n#include \"statik.h\"\n");
    for (int a = 1; a < c; a++) {
        static u8 bau[ST_ZELLEN], nb[ST_ZELLEN]; bauplan(atoi(v[a]), bau, nb); for (int i = 0; i < ST_ZELLEN; i++) if (!bau[i]) bau[i] = nb[i];
        StHaus h = {ST_NX, ST_NY, ST_NZ, 0, 0, bau}; st_laden(&h); int t = 0; while (!st_ruht() && t < 3000) { st_tick(65535); t++; } while (st_aenderung() != ST_KEINE) {} StEreignis e; while (st_ereignis(&e)) {}
        u32 g; const u8 *z = st_zustand(&g); static u8 aus[1 << 20]; u32 n = 0, i = 0;
        while (i < g) { u32 m = n++; aus[m] = 0; for (int b = 0; b < 8 && i < g; b++) { u32 bl = 0, bo = 0; for (u32 o = 1; o <= 4095 && o <= i; o++) { u32 l = 0; while (l < 18 && i + l < g && z[i + l] == z[i + l - o]) l++; if (l > bl) { bl = l; bo = o; if (l == 18) break; } }
                if (bl >= 3) { aus[m] |= (u8)(1 << b); aus[n++] = (u8)bo; aus[n++] = (u8)(bo >> 8 | (bl - 3) << 4); i += bl; } else aus[n++] = z[i++]; } }
        printf("enum { RUHE%s_TICKS = %d, RUHE%s_BYTES = %u };\nstatic const u8 ruhe%s[%u] = {", v[a], t, v[a], g, v[a], n); for (i = 0; i < n; i++) printf("%u,", aus[i]); printf("};\n"); fprintf(stderr, "Bauplan %s: %d Ticks, Zustand %u, gepackt %u Byte\n", v[a], t, g, n);
    }
    printf("#define RUHE_TABELLE"); for (int a = 1; a < c; a++) printf(" {%s, RUHE%s_TICKS, RUHE%s_BYTES, ruhe%s},", v[a], v[a], v[a], v[a]); printf("\n"); return 0;
}
