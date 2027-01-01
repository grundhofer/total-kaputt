/* Laedt das Kleid eines Levels und baut die Ladebloecke der Texturen. Speicher einmal fuer das groesste Level, nie neu angefordert */
#include "kleid.h"
#include <malloc.h>
#include <string.h>

const kl_kopf_t *kl; int kl_nr; static bool neutral; const uint8_t *kl_zelle, *kl_licht, *kl_form; const kl_zeile_t *kl_zeilen; const kl_lichter_t *kl_lichter; const int8_t (*kl_wege)[4];
uint32_t kl_punkt[NY + 1][NZ + 1]; bool kl_formen; uint8_t kl_fein[SL_ALLE]; float sonne_stueck[3], schatten_stueck[3];
rspq_block_t *stoff_laden[2][SL_ALLE];
uint16_t kl_baumbild[2][2048] __attribute__((aligned(16))); uint8_t kl_horizont[2048] __attribute__((aligned(16)));

static void lesen(const char *name, void *ziel, int ab, int laenge)
{
	int h = dfs_open(name); assertf(h >= 0, "%s fehlt im ROM", name); if (!laenge) laenge = dfs_size(h); dfs_seek(h, ab, SEEK_SET); int n = dfs_read(ziel, 1, laenge, h); assertf(n == laenge, "%s: %d statt %d", name, n, laenge); dfs_close(h);
}
void kleid_dach(void)
{
	/* Neutrales Kleid: Muster nach dem Stoff statt nach dem Ort */
	if (neutral) { uint8_t *z = (uint8_t *)kl_zelle; for (int c = 0; c < ST_ZELLEN; c++) z[c] = ab_bau.sicht[c] < kl->n[KS_ZEILEN] ? ab_bau.sicht[c] : M_BETON; }
	if (kl->eigen) for (int i = 0; i < ab_bau.nh; i++) { u8 *s = &ab_bau.sicht[ab_bau.hz[i]]; if (*s == M_DACHV || *s == M_DACHH) *s = M_HOLZ; }      /* nur Aussehen */
}
void kleid_laden(int nr)
{
	static uint8_t *daten; static uint16_t (*punkte)[1280]; char name[24];
	if (!daten) { daten = memalign(16, KL_BYTES); punkte = memalign(16, KL_STOFFE * sizeof punkte[0]); assertf(daten && punkte, "Speicher fuer das Kleid"); }
	snprintf(name, sizeof name, "/kleid/l%02d.bin", nr + 1); int da = dfs_open(name); neutral = da < 0; if (da >= 0) dfs_close(da);
	if (neutral) { strcpy(name, "/kleid/l00.bin"); nr = -1; }      /* Level ohne eigenes Kleid */
	lesen(name, daten, 0, 0); kl = (const kl_kopf_t *)daten; kl_nr = nr;
	const uint16_t *st = KL(uint16_t, KS_STOFFE); int h = dfs_open("/kleid/stoffe.bin"); assert(h >= 0); for (int i = 0; i < kl->n[KS_STOFFE]; i++) { dfs_seek(h, st[i] * sizeof punkte[0], SEEK_SET); dfs_read(punkte[i], 1, sizeof punkte[0], h); } dfs_close(h);
	for (int i = 0; i < 2; i++) if (kl->baum[i] != 255) lesen("/kleid/bilder.bin", kl_baumbild[i], kl->baum[i] * 4096, 4096);
	lesen("/kleid/bilder.bin", kl_horizont, 7 * 4096 + kl->horizont * 2048, 2048); data_cache_writeback_invalidate_all();
	kl_zelle = KL(uint8_t, KS_ZELLE); kl_licht = KL(uint8_t, KS_LICHT); kl_form = KL(uint8_t, KS_FORM); kl_zeilen = KL(kl_zeile_t, KS_ZEILEN); kl_lichter = KL(kl_lichter_t, KS_LICHTER); kl_wege = (const int8_t (*)[4])KL(char, KS_WEGE);
	memset(kl_punkt, 0, sizeof kl_punkt); kl_formen = kl->n[KS_WEGE] > 1; if (kl_formen) for (int y = 0; y <= NY; y++) for (int z = 0; z <= NZ; z++) for (int x = 0; x <= NX; x++) if (kl_formnr(x, y, z)) kl_punkt[y][z] |= 1u << x;
	const uint8_t (*sl)[4] = (const uint8_t (*)[4])KL(uint8_t, KS_SLOTS);
	for (int m = 0; m < SL_ALLE; m++) for (int k = 0; k < 2; k++) {
		if (stoff_laden[k][m]) { rspq_block_free(stoff_laden[k][m]); stoff_laden[k][m] = NULL; } if (m >= kl->n[KS_SLOTS] || sl[m][0] == 255) continue;
		surface_t s = surface_make_linear(punkte[sl[m][0]] + (k ? 1024 : 0), FMT_RGBA16, k ? 16 : 32, k ? 16 : 32);
		rspq_block_begin(); rdpq_sync_tile(); const int fein = kl_fein[m] = sl[m][3];
		/* Motiv um halbe Kachel versetzt, wenn es an einem ungeraden Block beginnt. rdpq_tex_upload benutzt TILE1 als Hilfskachel, danach neu setzen */
		rdpq_tex_upload(TILE0, &s, &(rdpq_texparms_t){.s = {.repeats = REPEAT_INFINITE, .scale_log = k - fein, .translate = sl[m][1] ? k ? 8 : 16 : 0}, .t = {.repeats = REPEAT_INFINITE, .scale_log = k - fein, .translate = sl[m][2] ? k ? 8 : 16 : 0}});
		rdpq_set_tile(TILE1, FMT_RGBA16, 2048, 56, &(rdpq_tileparms_t){.s = {.shift = 4}, .t = {.shift = 4}});
		stoff_laden[k][m] = rspq_block_end();
	}
	for (int i = 0; i < 3; i++) { schatten_stueck[i] = kl->grund[i] + kl->himmel[i] * .9f; sonne_stueck[i] = kl->licht[i]; if (schatten_stueck[i] > 1) schatten_stueck[i] = 1; if (sonne_stueck[i] > 1) sonne_stueck[i] = 1; }
	/* Splitter in den Farben dieses Hauses: Mittel der Bruchtextur, heller und dunkler. Nachts gedaempft */
	static const uint8_t VON[6][2] = {{M_ZIEGEL, SL_BZ}, {M_DACHV, SL_BH}, {M_DACHH, SL_BH}, {M_HOLZ, SL_BH}, {M_BETON, SL_BB}, {M_LADEN, SL_BH}};
	for (int j = 0; j < 6; j++) { const uint16_t *q = punkte[sl[VON[j][1]][0]]; int f[3] = {0}; for (int i = 0; i < 1024; i += 8) { f[0] += q[i] >> 11; f[1] += q[i] >> 6 & 31; f[2] += q[i] >> 1 & 31; } for (int a = 0; a < 3; a++) for (int i = 0; i < 3; i++) { static const float H[3] = {1.1f, .8f, 1.4f}; float l = kl->boden0[i] + kl->boden1[i] * .8f, v = f[i] * (255.f / 31 / 128) * H[a] * (l > 1 ? 1 : l); splitter_farbe[VON[j][0]][a][i] = v > 255 ? 255 : v; } }
	licht_kleid();
}
