#include "welt.h"
#include "schaden_kleid.h"
#include "kleid.h"
#include <string.h>

zeilen_t fest, dachv, dachh, dicht, sicht;
uint8_t block[RN] __attribute__((aligned(16))), luft[RN] __attribute__((aligned(16))), riss[RN] __attribute__((aligned(16)));
uint32_t kerbe[NY + 1][NZ + 1], kerbe_stueck[NY + 1][NZ + 1];
/* Ein Stueck loest sich: seine Fransen merken, bevor das Raster an seiner Stelle leer wird */
void kerben_merken(int x, int y, int z) { for (int j = 0; j < 2; j++) for (int k = 0; k < 2; k++) kerbe_stueck[y + j][z + k] = (kerbe_stueck[y + j][z + k] & ~(3u << x)) | (kerbe[y + j][z + k] & (3u << x)); }
int8_t versatz[256][3];
uint32_t zufall_ = 0x1234567;
int bloecke_jetzt; float haus_mitte[3], haus_halb;

static void setze(int x, int y, int z, int m)
{
	uint32_t b = 1u << (x + 1);
	bloecke_jetzt++; block[I(x, y, z)] = m; if (m == M_DING || m == M_STAHL) return; fest[y + 1][z + 1] |= b;      /* STAHL: schlankes Profil, verdeckt und beschattet nichts */
	if (m != M_GLAS && m != M_SCHERBE) dicht[y + 1][z + 1] |= b;
	if (m == M_DACHV) dachv[y + 1][z + 1] |= b;
	if (m == M_DACHH) dachh[y + 1][z + 1] |= b;
}

/* Ausgefranst ist ein Rasterpunkt nur, wo wirklich Baustoff durchgebrochen ist. Verschwindet ein Holzpfosten unter einer Betonwand, bleibt deren Kante glatt:
 * mit Fransen hing sie durch wie Stoff (Level 7) */
static uint32_t betonrand[NY + 1][NZ + 1];      /* Rasterpunkte, an denen im heilen Haus Beton liegt: nur dort muss nachgesehen werden. Beim Bruch kommen Hunderte Bloecke auf einmal */
static void ausfransen(int x, int y, int z)
{
	bool beton = ab_bau.stoff[ST_IDX(x, y, z)] == ST_BETON;
	for (int j = 0; j < 2; j++) for (int k = 0; k < 2; k++) {
		uint32_t neu = 3u << x, pruef = beton ? 0 : betonrand[y + j][z + k] & neu;
		for (int gx = x; pruef && gx < x + 2; gx++) if (pruef >> gx & 1) for (int i = 0; i < 8; i++) { int a = gx - (i & 1), b = y + j - (i >> 1 & 1), c = z + k - (i >> 2); if ((unsigned)a < NX && (unsigned)b < NY && (unsigned)c < NZ && block[I(a, b, c)] && ab_bau.stoff[ST_IDX(a, b, c)] == ST_BETON) { neu &= ~(1u << gx); break; } }
		kerbe[y + j][z + k] |= neu;
	}
}
static void schmutz(int x, int y, int z);
void zelle_weg(int x, int y, int z)
{
	uint32_t b = ~(1u << (x + 1)); int i = I(x, y, z);
	if (!block[i]) return;
	bloecke_jetzt--;
	block[i] = 0; luft[i] = L_BRUCH; riss[i] = 0;
	fest[y + 1][z + 1] &= b; dicht[y + 1][z + 1] &= b; dachv[y + 1][z + 1] &= b; dachh[y + 1][z + 1] &= b;
	ausfransen(x, y, z);
	schmutz(x, y, z);
}
/* Scheibe springt: nur Aussehen, der Block traegt wie vorher */
void scheibe_kaputt(int x, int y, int z) { if (block[I(x, y, z)] == M_GLAS) { block[I(x, y, z)] = M_SCHERBE; schmutz(x, y, z); } }
/* Flaechen des Blocks und seiner sechs Nachbarn */
static void schmutz(int x, int y, int z)
{
	netz_schmutz[x] = netz_schmutz[24 + x] = netz_schmutz[48 + z] = netz_schmutz[72 + z] = netz_schmutz[96 + y] = netz_schmutz[120 + y] = true;
	if (x < NX - 1) netz_schmutz[x + 1] = netz_schmutz[24 + x + 1] = true;
	if (x) netz_schmutz[24 + x - 1] = netz_schmutz[x - 1] = true;
	if (z < NZ - 1) netz_schmutz[48 + z + 1] = netz_schmutz[72 + z + 1] = true;
	if (z) netz_schmutz[72 + z - 1] = netz_schmutz[48 + z - 1] = true;
	if (y < NY - 1) netz_schmutz[96 + y + 1] = netz_schmutz[120 + y + 1] = true;
	if (y) netz_schmutz[120 + y - 1] = netz_schmutz[96 + y - 1] = true;
	for (int k = 0; k < nschraegen; k++) netz_schmutz[144 + k] = true;
}

/* Zimmer: Luft, die von aussen nicht erreichbar ist. Jeder abgeschlossene Raum bekommt eine der drei Tapeten.
 * Gerechnet am heilen Haus, damit eine Wand auch nach dem Einsturz ihre Tapete behaelt */
static void zimmer_fuss(void)      /* Haus zum Hineingehen: Tueren und Fenster stehen offen, die Raeume kommen aus raum.c. Ein Loch in der Decke franst aus, Eisen stehen heraus */
{
	static const uint8_t L[6] = {L_AUSSEN, L_ZIMMER1, L_ZIMMER2, L_ZIMMER3, L_ZIMMER4, L_BRUCH}; static const int16_t N[4] = {-1, 1, -NX, NX};
	for (int c = 0; c < ST_ZELLEN; c++) if (!ab_bau.stoff[c]) {
		int x = c % NX, y = c / ST_LAGE, z = c / NX % NZ, r = raum.von[c]; luft[I(x, y, z)] = L[r]; if (r != R_LOCH) continue;
		for (int j = 0; j < 2; j++) for (int k = 0; k < 2; k++) kerbe[y + j][z + k] |= 3u << x;
		for (int i = 0; i < 4; i++) if (ab_bau.stoff[c + N[i]] == ST_BETON) eisen_neu(c + N[i], i ^ 1);
	}
}
static void zimmer(void)
{
	if (FUSSHAUS) { zimmer_fuss(); return; }
	static uint16_t st[ST_ZELLEN]; int n = 0; const u8 *f = ab_bau.stoff; uint8_t nr = 0;
	for (int c = 0; c < ST_ZELLEN; c++) if (!f[c]) luft[I(c % NX, c / ST_LAGE, c / NX % NZ)] = L_ZAHL;
	for (int c = -1; c < ST_ZELLEN; c++) {
		uint8_t art = L_AUSSEN;
		if (c < 0) { for (int i = 0; i < ST_ZELLEN; i++) { int x = i % NX, z = i / NX % NZ, y = i / ST_LAGE; if ((x == 0 || z == 0 || x == NX - 1 || z == NZ - 1 || y == NY - 1) && !f[i]) { luft[I(x, y, z)] = art; st[n++] = i; } } }
		else { uint8_t *l = &luft[I(c % NX, c / ST_LAGE, c / NX % NZ)]; if (f[c] || *l != L_ZAHL) continue; art = L_ZIMMER1 + nr++ % 3; *l = art; st[n++] = c; }
		while (n) {
			int i = st[--n], x = i % NX, z = i / NX % NZ, y = i / ST_LAGE;
			#define NACH(b, j, k) if (b) { uint8_t *l = &luft[k]; if (!f[j] && *l == L_ZAHL) { *l = art; st[n++] = j; } }
			NACH(x, i - 1, I(x - 1, y, z)) NACH(x < NX - 1, i + 1, I(x + 1, y, z)) NACH(z, i - NX, I(x, y, z - 1)) NACH(z < NZ - 1, i + NX, I(x, y, z + 1)) NACH(y, i - ST_LAGE, I(x, y - 1, z)) NACH(y < NY - 1, i + ST_LAGE, I(x, y + 1, z))
		}
	}
}

void welt_bauen(void)
{
	schaden_laden_bild();
	memset(fest, 0, sizeof fest); memset(dachv, 0, sizeof fest); memset(dachh, 0, sizeof fest); memset(dicht, 0, sizeof fest);
	memset(block, 0, sizeof block); memset(luft, L_AUSSEN, sizeof luft); memset(riss, 0, sizeof riss); memset(kerbe, 0, sizeof kerbe);
	static const LvLevel *angezogen; if (angezogen != ab_bau.l) { angezogen = ab_bau.l; kleid_laden(ab.haus); } kleid_dach(); um_neu();
	for (int i = 0; i < ab_bau.nh; i++) { u8 *m = &ab_bau.sicht[ab_bau.hz[i]]; if (*m == M_SCHERBE) *m = M_GLAS; }
	bloecke_jetzt = 0; zufall_ = 0x1234567; int lo[3] = {99, 99, 99}, hi[3] = {0};
	for (int i = 0; i < 256; i++) for (int k = 0; k < 3; k++) { int v = (int)(zufall() % 9) - 4; versatz[i][k] = v; }
	zimmer();
	for (int c = 0; c < ST_ZELLEN; c++) if (ab_bau.stoff[c]) {
		int x = c % NX, z = c / NX % NZ, y = c / ST_LAGE;
		if (!ab_bau.nachbar[c]) { int q[3] = {x, y, z}; for (int i = 0; i < 3; i++) { if (q[i] < lo[i]) lo[i] = q[i]; if (q[i] > hi[i]) hi[i] = q[i]; } }
		if (koe_wem(c) == 1) { setze(x, y, z, ab_bau.sicht[c]); riss[I(x, y, z)] = st_riss(c) > 1 ? st_riss(c) : 0; }
		else luft[I(x, y, z)] = L_BRUCH;
	}
	memset(betonrand, 0, sizeof betonrand); for (int c = 0; c < ST_ZELLEN; c++) if (ab_bau.stoff[c] == ST_BETON) for (int e = 0; e < 4; e++) betonrand[c / ST_LAGE + (e & 1)][c / NX % NZ + (e >> 1)] |= 3u << (c % NX);
	for (int c = 0; c < ST_ZELLEN; c++) if (ab_bau.stoff[c] && koe_wem(c) != 1) ausfransen(c % NX, c / ST_LAGE, c / NX % NZ);
	for (int i = 0; i < 3; i++) haus_mitte[i] = (lo[i] + hi[i] + 1) * .5f; haus_halb = (hi[0] - lo[0] + hi[2] - lo[2] + 2) * .25f;
	static const LvLevel *gebaut; if (gebaut != ab_bau.l) { gebaut = ab_bau.l; requisiten_bauen(); } else band_neu();
	for (int z = 0; z < RZ; z++) dicht[0][z] = fest[0][z] = ~0u;       /* unter dem Boden */
	/* Dachschraegen sammeln, am heilen Haus: gleiche Ebene = gleiches z-y (vorn) oder z+y (hinten) */
	nschraegen = 0;
	for (int h = 0; h < 2; h++) for (int c = -15; c < 40; c++) {
		uint32_t da = 0;
		for (int y = 0; y < NY; y++) { int z = h ? c - y : c + y; if (z >= 0 && z < NZ) for (int x = 0; x < NX; x++) da |= ab_bau.sicht[ST_IDX(x, y, z)] == (h ? M_DACHH : M_DACHV); }
		if (da && nschraegen < DACHEBENEN) schraege[nschraegen++] = (schraege_t){h, c};
	}
}
