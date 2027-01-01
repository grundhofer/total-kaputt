/* Baut ein Haus aus der Leveltabelle. Der Statikkern bekommt nur die Stoffe; Putz, Fensterlaeden, Dachschraegen sind Aussehen. */
#include "haus.h"
#include "schaden.h"
#include "zufuss_level.h"
#include "raum.h"
#include <string.h>

static HausBau *B;
/* Holz, ueber dem Luft ist und das vorn oder hinten frei steht, wird Dachschraege. Nur oberhalb der letzten Mauerlage */
static void dach(void)
{
	int oben = 0; for (int c = 0; c < ST_ZELLEN; c++) if (B->stoff[c] == ST_ZIEGEL && !B->nachbar[c]) oben = c / ST_LAGE;
	int hoch = 0; for (int c = 0; c < ST_ZELLEN; c++) if (B->stoff[c] && !B->nachbar[c]) hoch = c / ST_LAGE;
	#define L(x, y, z) ((y) >= ST_NY || (z) < 0 || (z) >= ST_NZ || !B->stoff[ST_IDX(x, y, z)])
	for (int y = oben + 1; y < ST_NY; y++) for (int z = 0; z < ST_NZ; z++) for (int x = 0; x < ST_NX; x++) {
		int c = ST_IDX(x, y, z); if (B->stoff[c] != ST_HOLZ || B->nachbar[c] || !L(x, y + 1, z)) continue;
		bool v = L(x, y, z - 1), h = L(x, y, z + 1);
		/* nur, wo eine Lage hoeher weitergeht: ein flaches Dach bleibt flach */
		if (hoch - oben >= 2 && v != h) B->sicht[c] = v ? M_DACHV : M_DACHH;
	}
	#undef L
}
/* Nachbar: Ziegel wird Putz, in breiten Waenden sitzen Fenster. Unten sind sie vernagelt, oben dunkel. Fuer den Kern bleibt alles Mauer */
static void nachbar(const LvKasten *k)
{
	if (!(k->stoff & LV_WAND)) return;
	for (int y = k->y0; y <= k->y1; y++) for (int z = k->z0; z <= k->z1; z++) for (int x = k->x0; x <= k->x1; x++) {
		int c = ST_IDX(x, y, z); if (B->sicht[c] != M_PUTZ) continue;
		bool lx = x == k->x0 || x == k->x1, lz = z == k->z0 || z == k->z1; int lage = y & 3; if (lx == lz || (lage != 1 && lage != 2) || y >= k->y1) continue;
		int i = lz ? x - k->x0 : z - k->z0, n = lz ? k->x1 - k->x0 + 1 : k->z1 - k->z0 + 1;
		if (n >= 6 && i >= 2 && i < n - 2 && (i - 2) % 4 < 2) B->sicht[c] = y < 4 ? M_LADEN : M_BLIND;
	}
}

void haus_bauen(HausBau *b, int nr)
{
	static const u8 S[ST_STOFFE] = {M_LUFT, M_ZIEGEL, M_HOLZ, M_BETON, M_GLAS, M_STAHL}, N[ST_STOFFE] = {M_LUFT, M_PUTZ, M_HOLZ, M_BETON, M_GLAS, M_STAHL};
	B = b; memset(b, 0, sizeof *b); const LvLevel *l = b->l = haus_level(nr);
	lv_bauen(l->nachbar, l->nachbar_n, b->nachbar);
	lv_bauen(l->haus, l->haus_n, b->stoff);
	for (int c = 0; c < ST_ZELLEN; c++) {
		if (b->stoff[c]) { b->nachbar[c] = 0; b->hz[b->nh++] = c; b->sicht[c] = S[b->stoff[c]]; if (b->stoff[c] == ST_GLAS && c / ST_LAGE < 4 && nr < SH_HAUS) b->sicht[c] = M_LADEN; }
		else if (b->nachbar[c]) { b->stoff[c] = b->nachbar[c]; b->nachbar[c] = 1; b->nz[b->nn++] = c; b->sicht[c] = N[b->stoff[c]]; }
	}
	for (int i = 0; i < l->nachbar_n; i++) nachbar(&l->nachbar[i]);
	if (nr < SH_HAUS || nr >= ZF_AB) dach();
	if (nr >= ZF_AB) raum_rechnen(b); else raum_leer();
}
