#!/bin/sh
# Grundrisse der Haeuser fuer "Zu Fuss", so wie quelle/raum.c sie versteht: Raeume, Tueren, Treppen, Oeffnungen, Lampen. Aufruf: raum.sh [Nummer ab 1]
set -eu; H=$(cd "$(dirname "$0")" && pwd); G=$H/../..; T=$(mktemp -d)
cat > "$T/m.c" <<'X'
#include "raum.h"
#include "zufuss_level.h"
#include <stdio.h>
#include <stdlib.h>
static HausBau b;
int main(int n, char **v)
{
	for (int h = 0; h < ZF_ANZAHL; h++) { if (n > 1 && atoi(v[1]) != h + 1) continue; haus_bauen(&b, ZF_AB + h); printf("==== Haus %d (Quelle %d), %d Bloecke, Kasten %d-%d %d-%d %d-%d\n", h + 1, ZF_REGEL[h].quelle, b.nh, raum.lo[0], raum.hi[0], raum.lo[1], raum.hi[1], raum.lo[2], raum.hi[2]);
		for (int i = 0; i < raum.oeff_n; i++) { oeffnung_t *o = &raum.oeff[i]; printf("Oeffnung art %d e %d a %d-%d b %d-%d boden %d hinten %d%s%s\n", o->art, o->e, o->a0, o->a1, o->b0, o->b1, o->boden, o->hinten, o->kreuz ? " Kreuz" : "", o->ganz ? " Glas" : ""); }
		for (int i = 0; i < raum.lampe_n; i++) printf("Lampe %d/%d/%d\n", raum.lampe[i][0], raum.lampe[i][1], raum.lampe[i][2]); printf("Boden %d Felder\n", raum.boden_n);
		for (int y = 0; y <= raum.hi[1]; y++) { if (y != 1 && y != 3 && y != 5 && y != 7 && y != 11) continue; printf("-- y %d (vorn unten)\n", y); for (int z = raum.hi[2] + 1; z >= raum.lo[2] - 1; z--) { printf("%3d ", z); for (int x = 0; x < 24; x++) { int c = ST_IDX(x, y, z), s = z >= 0 && z < 24 ? b.stoff[c] : 0; putchar(z < 0 || z > 23 ? ' ' : b.nachbar[c] ? 'n' : s ? raum.treppe[y][z] >> x & 1 ? '/' : raum.pfeiler[y][z] >> x & 1 ? 'I' : "?ZHBG"[s] : raum.von[c] ? '0' + raum.von[c] : raum.unter[y][z] >> x & 1 ? ',' : '.'); } putchar('\n'); } } }
	return 0;
}
X
clang -O1 -w -std=gnu2x -DST_PROFIL=3 -I"$G/../../../kern/include" -I"$G/kern" -I"$G/level" -I"$G/quelle" "$G/kern/statik.c" "$G/level/level.c" "$G/level/level_n64.c" "$G/level/zufuss_level.c" "$G/quelle/haus.c" "$G/quelle/raum.c" "$T/m.c" -lm -o "$T/raum"
"$T/raum" "$@"; rm -rf "$T"
