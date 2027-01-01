/* Zeichnen: Himmel, Boden, Haus mit Wandkarten, Stuecke, Splitter, Staub und Glut im Kleinpuffer */
#include "welt.h"
#include <malloc.h>
#include <string.h>
#include "bild.h"
#include "schaden_kleid.h"
#include "kleid.h"
#include "anzeige.h"
#include "innen.h"
#include "stahl_bild.h"
static T3DMat4FP *mat_haus; static T3DVertPacked *eisen_ecken[BILDER];

#define fein_stoff(m) kl_fein[m]      /* Innenraeume zu Fuss: eine Kachel je Block statt je zwei Bloecke */
volatile int weglassen = 0, stufe_fern = 1;
int gezeichnete_gruppen, haus_quads;
MESS_PLATZ(liste); MESS_PLATZ(liste_haus); MESS_PLATZ(liste_staub);

static T3DViewport sicht_gross, sicht_klein, sicht_winzig;
static surface_t dichte, helle, glut, tiefz, bild_w, bild_f, bild_br;
static T3DVertPacked *schutt_ecken[BILDER]; static int schutt_n[BILDER], schutt_stand[BILDER], schutt_folge;
static T3DMat4FP *mat, *eins;
void sp_szene(int p, const float *auge);
int bild_rand;
float bild_fx = BILD_FX_FERN, bild_nah = 40, bild_roll;      /* Brennweite in Punkten, vordere Grenze in 1/16 Block. Zu Fuss weiter Winkel und nahe Grenze */
#define FX bild_fx
static fm_vec3_t auge, mitte;
enum { KOERPER = KOE_KOERPER, EXTRA = 24, MATRIZEN = KOERPER + WUERFEL + 72 + EXTRA };


static T3DVertPacked *viereck(T3DVertPacked *v, const float p[4][3], const float st[4][2], const uint32_t f[4])
{
	for (int h = 0; h < 2; h++) { int A = h * 2, B = A + 1; v[h] = (T3DVertPacked){.posA = {p[A][0], p[A][1], p[A][2]}, .posB = {p[B][0], p[B][1], p[B][2]}, .rgbaA = f[A], .rgbaB = f[B], .stA = {st[A][0] * 32, st[A][1] * 32}, .stB = {st[B][0] * 32, st[B][1] * 32}}; }
	return v + 2;
}

void bild_anlegen(void)
{
	sicht_gross = t3d_viewport_create_buffered(BILDER); sicht_klein = t3d_viewport_create_buffered(BILDER);
	t3d_viewport_set_area(&sicht_klein, 0, 0, 80, 60); sicht_winzig = t3d_viewport_create_buffered(BILDER); t3d_viewport_set_area(&sicht_winzig, 0, 0, 40, 30);
	mat = malloc_uncached(sizeof(T3DMat4FP) * BILDER * MATRIZEN); eins = malloc_uncached(sizeof(T3DMat4FP)); mat_haus = malloc_uncached(sizeof(T3DMat4FP) * BILDER); for (int i = 0; i < BILDER; i++) eisen_ecken[i] = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 2 * EISEN); t3d_mat4fp_from_srt_euler(eins, (float[3]){1, 1, 1}, (float[3]){0}, (float[3]){0});
	dichte = surface_alloc(FMT_I8, 80, 60); helle = surface_alloc(FMT_I8, 40, 30); glut = surface_alloc(FMT_I8, 80, 60);
	/* kleines Z ans Speicherende in die Bank des grossen Z: nie in der Bank der Farbbilder */
	tiefz = surface_alloc(FMT_RGBA16, 80, 60);
	bild_w = surface_make_linear((void *)bild_wolke, FMT_I8, 128, 32); bild_f = surface_make_linear((void *)bild_flamme, FMT_I8, 128, 32); bild_br = surface_make_linear((void *)bild_brocken, FMT_IA8, 128, 16);
	for (int i = 0; i < BILDER; i++) { schutt_ecken[i] = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 2 * SCHUTTFLAECHEN); schutt_stand[i] = -1; }
	data_cache_writeback_invalidate_all();
}

/* Schutt: Hoehenfeld, Knoten unregelmaessig versetzt, Licht je Knoten */
static void schutt_bauen(int p)
{
	if (schutt_neu) { schutt_folge++; schutt_neu = false; }
	if (schutt_stand[p] == schutt_folge) return;
	schutt_stand[p] = schutt_folge; int n = 0; T3DVertPacked *v = schutt_ecken[p];
	for (int z = 1; z < 23 && n < SCHUTTFLAECHEN; z++) for (int x = 1; x < 23 && n < SCHUTTFLAECHEN; x++) {
		if (hoehe[z][x] + hoehe[z][x + 1] + hoehe[z + 1][x] + hoehe[z + 1][x + 1] < .12f) continue;
		static const uint8_t F[4][2] = {{0, 1}, {1, 1}, {0, 0}, {1, 0}}; float q[4][3], st[4][2]; uint32_t f[4];
		for (int c = 0; c < 4; c++) {
			int a = x + F[c][0], b = z + F[c][1]; const int8_t *o = versatz_von(a, 3, b), *o2 = versatz_von(b, 5, a); float h = hoehe[b][a];
			float X = a * 2 - 12, Z = b * 2 - 12;
			if (h <= .02f) {      /* Rand zum Haufen hin ziehen, das rundet die Ecken */
				float sx = 0, sz = 0; int k = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (a + i >= 0 && a + i <= 24 && b + j >= 0 && b + j <= 24 && hoehe[b + j][a + i] > .02f) { sx += i; sz += j; k++; }
				if (k) { float g = (k == 1 ? 1.35f : .8f) / k; X += sx * g; Z += sz * g; }
			}
			q[c][0] = X * E + (h > .02f ? o[0] * 2 : 0); q[c][2] = Z * E + (h > .02f ? o[2] * 2 : 0); q[c][1] = h > .02f ? h * E + o[1] * 1.2f : -1;
			st[c][0] = a * 26 - 26 * (x & ~1) + o2[0]; st[c][1] = b * 26 - 26 * (z & ~1) + o2[1];
			float nx = hoehe[b][a - (a > 0)] - hoehe[b][a + (a < 24)], nz = hoehe[b - (b > 0)][a] - hoehe[b + (b < 24)][a];
			float so = sonne_bei((int)X, (int)(h + .8f), (int)Z) / 8.f, l = (.60f + nx * .22f - nz * .26f + o2[2] * .04f); if (l < 0) l = 0;
			float r = kl->boden0[0] + 1.1f * kl->boden1[0] * l * so, g = kl->boden0[1] + 1.1f * kl->boden1[1] * l * so, bl = kl->boden0[2] + 1.1f * kl->boden1[2] * l * so; if (h < .02f) { r *= .8f; g *= .8f; bl *= .8f; }
			#define K8(w) ((uint32_t)((w) > 1 ? 255 : (w) * 255))
			f[c] = K8(r) << 24 | K8(g) << 16 | K8(bl) << 8 | 255;
		}
		v = viereck(v, q, st, f); n++;
	}
	schutt_n[p] = n;
}

/* Das stehende Haus neigt und setzt sich: Scherung mit der Hoehe, der Boden bleibt fest */
static const T3DMat4FP *haus_matrix(int p)
{
	if (fabsf(neig_x) + fabsf(neig_z) + setzung < .0004f) return eins;
	T3DMat4 g; t3d_mat4_identity(&g); g.m[1][0] = neig_x; g.m[1][1] = 1 - setzung; g.m[1][2] = neig_z; t3d_mat4_to_fixed_3x4(&mat_haus[p], &g); return &mat_haus[p];
}
float bl_v[3], bl_r[3], bl_w;      /* Blick, rechts im Bild, halbe Bildbreite je Tiefe */
static void haus(int bildp)
{
	static struct { uint8_t stoff, p; gruppe_t *g; int16_t naechste; } li[700]; static int16_t kopf[2][2][SLOTS]; int n = 0; haus_quads = 0;
	memset(kopf, -1, sizeof kopf); float eg = bild_fx / BILD_FX_FERN; eg *= eg; eg *= eg; const float enge[2] = {eg, eg / 16};      /* weiter Winkel und feine Kacheln: frueher zur kleinen Stufe */
	const float a[3] = {auge.v[0] / E, auge.v[1] / E, auge.v[2] / E};
	for (int p = 0; p < 144 + nschraegen; p++) {
		ebene_t *e = &ebene[p]; if (!e->nquads) continue;
		int d = p / 24, s = p % 24, ax = d < 2 ? 0 : d < 4 ? 2 : 1; float ab;
		if (p < 144) { ab = a[ax] - (s + (d & 1)); if (!(d & 1)) ab = -ab; }
		else { schraege_t *q = &schraege[p - 144]; ab = q->hinten ? a[2] + a[1] - q->c - 1 : a[1] - a[2] + q->c; }
		if (ab <= 0) { if (p >= 144 || !e->form) continue; ab = 4; }
		haus_quads += e->nquads;
		for (int g = 0; g < e->ngruppen && n < 700; g++) {
			gruppe_t *q = &e->gruppen[g]; float ma = (q->a0 + q->a1) * .5f, mb = (q->b0 + q->b1) * .5f, m[3];
			if (p >= 144) { m[0] = ma; m[1] = mb; m[2] = 10; } else if (ax == 0) { m[0] = s; m[1] = mb; m[2] = ma; } else if (ax == 2) { m[0] = ma; m[1] = mb; m[2] = s; } else { m[0] = ma; m[1] = s; m[2] = mb; }
			float dx = m[0] - a[0], dy = m[1] - a[1], dz = m[2] - a[2]; float d2 = dx * dx + dy * dy + dz * dz;
			/* Kleine Stoffstufe, wenn der Stoff im Bild zu eng wird: nach Entfernung und Neigung der Flaeche. Mit Spiel, sonst springt sie bei jedem Zittern der Kamera hin und her */
			/* Hinter der Kamera oder ganz neben dem Bild: gar nicht erst senden. Zu Fuss ist das meist das halbe Haus */
			if (bild_nah < 20) {
				int hinten = 0, li_ = 0, re_ = 0; for (int c = 0; c < 4; c++) { float u = c & 1 ? q->a1 : q->a0, w = c & 2 ? q->b1 : q->b0, e[3]; if (p >= 144) { schraege_t *sr = &schraege[p - 144]; e[0] = u; e[1] = w; e[2] = sr->hinten ? sr->c + 1 - w : sr->c + w; } else { float eb = s + (d & 1); if (ax == 0) { e[0] = eb; e[1] = w; e[2] = u; } else if (ax == 2) { e[0] = u; e[1] = w; e[2] = eb; } else { e[0] = u; e[1] = eb; e[2] = w; } }
					float t = 0, r = 0; for (int j = 0; j < 3; j++) { t += (e[j] - a[j]) * bl_v[j]; r += (e[j] - a[j]) * bl_r[j]; } hinten += t < .1f; li_ += r < -t * bl_w - .1f; re_ += r > t * bl_w + .1f; }
				if (hinten == 4 || li_ == 4 || re_ == 4) continue;
			}
			int fern = stufe_fern == 2 || (stufe_fern && d2 * d2 * d2 > (q->fern ? .75f : 1.2f) * 1.04e6f * enge[fein_stoff(q->stoff & (NACHBAR - 1))] * ab * ab); q->fern = fern;
			li[n].p = p; li[n].g = q; int16_t *ko = &kopf[fern][q->stoff >= NACHBAR][q->stoff & (NACHBAR - 1)]; li[n].naechste = *ko; *ko = n++;
		}
	}
	gezeichnete_gruppen = n; const T3DMat4FP *hm = haus_matrix(bildp); int jetzt = 0; t3d_matrix_push(hm);
	for (int f = 0; f < 2; f++) for (int m = 1; m < SLOTS; m++) {
		if (kopf[f][0][m] < 0 && kopf[f][1][m] < 0) continue;
		rspq_block_run(stoff_laden[f][m]);
		for (int nb = 0; nb < 2; nb++) { if (nb != jetzt && kopf[f][nb][m] >= 0) { jetzt = nb; t3d_matrix_set(nb ? eins : hm, true); }
		for (int i = kopf[f][nb][m]; i >= 0; i = li[i].naechste) {
			int p = li[i].p; gruppe_t *g = li[i].g; bool wand = p < 96 || p >= 144;
			karte_laden(&karte[p][0][0], 32, g->a0, g->a1 - 1, wand ? NY - g->b1 : g->b0, wand ? NY - 1 - g->b0 : g->b1 - 1, 23, wand ? NY - 1 : 23);
			T3DVertPacked *v = ebene[p].ecken + g->erste * 2;
			for (int o = 0; o < g->n; o += 16, v += 32) { int k = g->n - o; if (k > 16) k = 16; t3d_vert_load(v, 0, k * 4); t3d_quad_draw_unindexed(0, k); }
			t3d_tri_sync();
		} }
	}
	t3d_matrix_pop(1);
}

static void klein_wolken(surface_t *ziel, color_t grund, surface_t *tex, TPXParticleS16 *t, int n, bool z)
{
	rdpq_attach(ziel, z ? &tiefz : NULL); rdpq_set_mode_fill(grund); rdpq_fill_rectangle(0, 0, ziel->width, ziel->height);
	rdpq_set_mode_standard(); rdpq_mode_begin(); rdpq_mode_filter(FILTER_BILINEAR); rdpq_mode_combiner(RDPQ_COMBINER1((0, 0, 0, PRIM), (TEX0, 0, PRIM, 0))); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_mode_dithering(DITHER_NONE_NOISE); rdpq_mode_zbuf(z, false); rdpq_mode_zoverride(true, 0, 0); rdpq_mode_end();
	rdpq_sync_tile(); rdpq_tex_upload(TILE0, tex, &(rdpq_texparms_t){.s = {.scale_log = -2, .repeats = REPEAT_INFINITE}, .t = {.scale_log = -2, .repeats = REPEAT_INFINITE}});
	if (n && !(weglassen & (ziel == &dichte ? 256 : ziel == &helle ? 512 : 1024))) tpx_particle_draw_tex_s16(t, n);
}

/* Kasten aller Teilchen im 80x60-Bild und ihre Flaeche. Nur dieser Kasten wird ins grosse Bild gemischt */
/* Dicht vor dem Auge liegen leicht dreissig Lagen Staub ueber dem ganzen Bild, ab etwa zehn sieht man keinen Unterschied mehr: hoechstens DECKEL (gemalt werden etwa viermal so viele Punkte), der Rest faellt weg (hell: dieselbe Wolke auch dort) */
#define DECKEL 24000
typedef struct { int x0, y0, x1, y1, flaeche; bool voll; } kasten_t;
static kasten_t umriss(TPXParticleS16 *t, int n, float basis, TPXParticleS16 *hell)
{
	int gemalt = 0; kasten_t k = {80, 60, 0, 0, 0, false}; const float *A = &sicht_gross.matCamera.m[0][0];
	for (int i = 0; i < n; i++) {
		const int16_t *q = i & 1 ? t[i >> 1].posB : t[i >> 1].posA; int g = i & 1 ? (uint8_t)t[i >> 1].sizeB : (uint8_t)t[i >> 1].sizeA; if (!g) continue;
		float x = q[0] * A[0] + q[1] * A[4] + q[2] * A[8] + A[12], y = q[0] * A[1] + q[1] * A[5] + q[2] * A[9] + A[13], z = -(q[0] * A[2] + q[1] * A[6] + q[2] * A[10] + A[14]);
		if (z < 40) continue;
		float f = bild_fx * .25f / z; int r = g * basis * (8.f / 220) * f + 1, u = 40 - x * f, v = 30 - y * f; k.flaeche += 4 * r * r;
		if (r > 6) {
			int a0 = u - r < 0 ? 0 : u - r, a1 = u + r > 80 ? 80 : u + r, b0 = v - r < 0 ? 0 : v - r, b1 = v + r > 60 ? 60 : v + r; if (a1 <= a0 || b1 <= b0) continue;
			if (gemalt > DECKEL) { if (i & 1) t[i >> 1].sizeB = 0; else t[i >> 1].sizeA = 0; if (hell) hell[i].sizeA = hell[i].sizeB = 0; k.voll = true; continue; }
			gemalt += (a1 - a0) * (b1 - b0);
		}
		if (u - r < k.x0) k.x0 = u - r;
		if (u + r > k.x1) k.x1 = u + r;
		if (v - r < k.y0) k.y0 = v - r;
		if (v + r > k.y1) k.y1 = v + r;
	}
	if (k.x0 < 0) k.x0 = 0;
	if (k.y0 < 0) k.y0 = 0;
	if (k.x1 > 80) k.x1 = 80;
	if (k.y1 > 60) k.y1 = 60;
	k.x0 &= ~7; k.y0 &= ~1;
	if (k.voll) { data_cache_hit_writeback(t, sizeof *t * (n / 2 + 1)); if (hell) data_cache_hit_writeback(hell, sizeof *hell * (n + 1)); }
	return k;
}

bool staub_voll;      /* im Bild davor deckte der Staub fast alles zu */
static void staub_und_glut(surface_t *zb, int p)
{
	MESS_AN(liste_staub);
	int ng = 0; for (int i = 0; i < 8; i++) ng += brand[i].rest > 0;
	kasten_t ks = umriss(wolken_dichte[p], nwolken, 32, wolken_hell[p]), kg = umriss(flammen[p], nflammen + nball + nschein, 48, NULL); staub_voll = ks.voll || kg.flaeche > 20000; staub_flaeche = sh_an ? ks.flaeche * 2 : ks.flaeche;      /* Schadensmodus: Feuer und Lupe kosten schon viel, Staub darum frueher sparen */
	ng += nball; if (!nwolken && !ng) { MESS_AUS(liste_staub); return; }
	/* 1. Tiefe ausduennen: nur jede vierte Zeile und Spalte */
	rdpq_attach(&tiefz, NULL); rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_TEX); rdpq_mode_filter(FILTER_POINT); rdpq_mode_dithering(DITHER_NONE_NONE);
	surface_t zz = surface_make(zb->buffer, FMT_RGBA16, 320, 120, 1280); rdpq_tex_blit(&zz, 0, 0, &(rdpq_blitparms_t){.scale_x = .25f, .scale_y = .5f, .filtering = false}); rdpq_detach();
	/* 2. Teilchen in 80x60, dieselbe Kamera */
	/* Helligkeit nur 40x30 und ohne Tiefe: sie aendert sich langsam, die Dichte schneidet sie aus */
	if (nwolken) {
		rdpq_attach(&helle, NULL); t3d_viewport_attach(&sicht_winzig); t3d_matrix_push(eins); tpx_state_from_t3d(); tpx_state_set_base_size(16); tpx_state_set_scale(1, 1); tpx_state_set_tex_params(0, 0);
		rdpq_detach(); klein_wolken(&helle, RGBA32(150, 150, 150, 255), &bild_w, wolken_hell[p], nwolken * 2, false); rdpq_detach(); t3d_matrix_pop(1);
	}
	rdpq_attach(&dichte, NULL); t3d_viewport_attach(&sicht_klein); rdpq_detach(); t3d_matrix_push(eins); tpx_state_from_t3d(); tpx_state_set_base_size(32); tpx_state_set_scale(1, 1); tpx_state_set_tex_params(0, 0);   /* ohne diesen Aufruf bleiben die Wolken leer */
	if (nwolken) {
		klein_wolken(&dichte, RGBA32(0, 0, 0, 0), &bild_w, wolken_dichte[p], nwolken, true); rdpq_detach();
	}
	if (ng) {
		tpx_state_set_base_size(64); tpx_state_set_scale(.44f, .94f); klein_wolken(&glut, RGBA32(0, 0, 0, 0), &bild_f, flammen[p], nflammen, true);
		rdpq_sync_tile(); rdpq_tex_upload(TILE0, &bild_w, &(rdpq_texparms_t){.s = {.scale_log = -2, .repeats = REPEAT_INFINITE}, .t = {.scale_log = -2, .repeats = REPEAT_INFINITE}});
		tpx_state_set_base_size(48); tpx_state_set_scale(1, 1);
		if (nball) tpx_particle_draw_tex_s16(flammen[p] + nflammen / 2, nball);
		if (nschein) { rdpq_mode_zbuf(false, false); tpx_particle_draw_tex_s16(flammen[p] + (nflammen + nball) / 2, nschein); }
		rdpq_detach();
	}
	t3d_matrix_pop(1);
	if (bild_rand) rdpq_set_scissor(BILD_SEITE, bild_rand, 320 - BILD_SEITE, 240 - bild_rand);
	/* 3. ins Bild. Abdeckung erhalten, sonst sind alle Kanten wieder treppig */
	rdpq_set_mode_standard(); rdpq_mode_begin(); rdpq_mode_filter(FILTER_BILINEAR); rdpq_mode_dithering(DITHER_SQUARE_SQUARE); rdpq_mode_combiner(RDPQ_COMBINER2((PRIM, ENV, TEX1, ENV), (0, 0, 0, TEX0), (0, 0, 0, COMBINED), (0, 0, 0, COMBINED))); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_mode_end(); rdpq_change_other_modes_raw(SOM_COVERAGE_DEST_MASK, SOM_COVERAGE_DEST_SAVE);
	if (nwolken && ks.x1 > ks.x0 && !(weglassen & 2048)) {
		rdpq_set_prim_color(color_from_packed32(kl->staub)); rdpq_set_env_color(color_from_packed32(kl->staub2));
		for (int y = ks.y0; y < ks.y1; y += 22) { int y1 = y + 22 > ks.y1 ? ks.y1 : y + 22, u0 = y ? y - 1 : 0, u1 = y1 < 60 ? y1 + 1 : 60, h0 = u0 / 2 & ~1, h1 = u1 / 2 + 2 > 30 ? 30 : u1 / 2 + 2; rdpq_sync_tile(); rdpq_tex_multi_begin(); rdpq_tex_upload_sub(TILE0, &dichte, NULL, 0, u0, 80, u1); rdpq_tex_upload_sub(TILE1, &helle, &(rdpq_texparms_t){.s = {.scale_log = 1}, .t = {.scale_log = 1}}, 0, h0, 40, h1); rdpq_tex_multi_end(); rdpq_texture_rectangle_scaled(TILE0, ks.x0 * 4, y * 4, ks.x1 * 4, y1 * 4, ks.x0, y, ks.x1, y1); }
	}
	if (ng && kg.x1 > kg.x0 && !(weglassen & 4096)) {
		rdpq_set_mode_standard(); rdpq_mode_begin(); rdpq_mode_filter(FILTER_BILINEAR); rdpq_mode_dithering(DITHER_SQUARE_SQUARE); rdpq_mode_combiner(RDPQ_COMBINER2((TEX0, 0, TEX0, 0), (0, 0, 0, TEX0), (PRIM, ENV, COMBINED, ENV), (0, 0, 0, COMBINED))); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_mode_end(); rdpq_change_other_modes_raw(SOM_COVERAGE_DEST_MASK, SOM_COVERAGE_DEST_SAVE);
		rdpq_set_prim_color(RGBA32(255, 250, 176, 255)); rdpq_set_env_color(RGBA32(255, 66, 0, 255));
		for (int y = kg.y0; y < kg.y1; y += 44) { int y1 = y + 44 > kg.y1 ? kg.y1 : y + 44, u0 = y ? y - 1 : 0, u1 = y1 < 60 ? y1 + 1 : 60; rdpq_sync_tile(); rdpq_tex_upload_sub(TILE0, &glut, NULL, 0, u0, 80, u1); rdpq_texture_rectangle_scaled(TILE0, kg.x0 * 4, y * 4, kg.x1 * 4, y1 * 4, kg.x0, y, kg.x1, y1); }
	}
	MESS_AUS(liste_staub);
}

/* Zwei Effekte aus dem fertigen Bild.
 * Druckwelle: ein Ring, in dem das Bild nach innen versetzt ist, wie dichte Luft. Zeilenpaare aus dem laufenden Farbbild.
 * Wisch: das vorige Bild, etwas vergroessert, liegt halb durchsichtig darueber: Bewegungsunschaerfe beim grossen Aufschlag */
float wisch; static int wisch_folge;
static void nachbild(surface_t *ziel)
{
	static surface_t vorher; static int alt; bool gut = vorher.buffer && alt == wisch_folge - 1; alt = wisch_folge++;
	if (wisch > .05f && gut && bild_nah >= 20) {
		rdpq_sync_pipe(); rdpq_set_mode_standard(); rdpq_mode_filter(FILTER_BILINEAR); rdpq_mode_combiner(RDPQ_COMBINER1((0, 0, 0, TEX0), (0, 0, 0, PRIM))); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_change_other_modes_raw(SOM_COVERAGE_DEST_MASK, SOM_COVERAGE_DEST_SAVE); rdpq_set_prim_color(RGBA32(255, 255, 255, (int)(wisch * 150)));
		float g = 1.012f + wisch * .03f; rdpq_set_scissor(0, 22, 320, 218); rdpq_tex_blit(&vorher, 160 - 160 * g, 126 - 126 * g, &(rdpq_blitparms_t){.scale_x = g, .scale_y = g, .t0 = 0, .height = 0, .filtering = true}); rdpq_set_scissor(0, 0, 320, 240);
	}
	vorher = *ziel;
	for (int f = 0; f < 4; f++) if (front[f].an && front[f].r > .8f) {
		fm_vec3_t w = {{front[f].ort[0] * E, front[f].ort[1] * E, front[f].ort[2] * E}}, o; t3d_viewport_calc_viewspace_pos(&sicht_gross, &o, &w); float dx = w.x - auge.x, dy = w.y - auge.y, dz = w.z - auge.z, s = 1 - front[f].r / 11.5f;
		float R = front[f].r * E * FX / sqrtf(dx * dx + dy * dy + dz * dz), Ri = R * .86f - 5, V = 1 + 4 * s; if (Ri < 2) Ri = 2;
		if (o.z >= 1 || s <= 0) continue; rdpq_sync_pipe(); rdpq_set_mode_standard(); rdpq_mode_filter(FILTER_BILINEAR); rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, 0, PRIM, ENV), (0, 0, 0, 1))); rdpq_change_other_modes_raw(SOM_COVERAGE_DEST_MASK, SOM_COVERAGE_DEST_SAVE); rdpq_set_prim_color(RGBA32(255, 252, 244, 255)); int hell = 18 * s; rdpq_set_env_color(RGBA32(hell, hell, hell, 0));
		int y0 = (int)(o.y - R) & ~1, y1 = o.y + R; if (y0 < 0) y0 = 0; if (y1 > 238) y1 = 238;
		/* Gelesen wird zur Mitte hin: obere Haelfte abwaerts, untere aufwaerts malen, sonst liest der Ring sich selbst */
		int ym = (int)o.y & ~1; if (ym < y0) ym = y0; if (ym > y1) ym = y1;
		for (int i = y0; i < y1; i += 2) {
			int y = i < ym ? i : ((y1 - 1) & ~1) - (i - ym);
			float h = y + 1 - o.y, q = R * R - h * h; if (q <= 0) continue; float xa = sqrtf(q), xi = Ri * Ri - h * h; xi = xi > 0 ? sqrtf(xi) : 0; int vy = -h / R * V;
			for (int k = 0; k < 2; k++) {
				int a = k ? o.x + xi : o.x - xa, b = k ? o.x + xa : o.x - xi; if (a < 0) a = 0; if (b > 320) b = 320; if (b - a < 1) continue; int vx = (k ? -1 : 1) * V * xa / R, sx = a + vx, sy = y + vy; if (sx < 0) sx = 0; if (sx + b - a > 320) sx = 320 - (b - a); if (sy < 0) sy = 0; if (sy > 238) sy = 238;
				int bis = (sx + b - a + 4) & ~3; if (bis > 320) bis = 320;      /* am rechten Rand gibt es keine Punkte mehr zu laden */
				rdpq_tex_upload_sub(TILE0, ziel, NULL, sx & ~3, sy, bis, sy + 2); rdpq_texture_rectangle(TILE0, a, y, b, y + 2, sx, sy);
			}
		}
	}
}

void kamera_ort(const kamera_t *k, float a[3], float m[3])
{
	m[0] = k->mx; m[1] = k->my; m[2] = k->mz; float c = fm_cosf(k->neigung);
	a[0] = m[0] + fm_sinf(k->winkel) * c * k->abstand; a[1] = m[1] + fm_sinf(k->neigung) * k->abstand; a[2] = m[2] - fm_cosf(k->winkel) * c * k->abstand;
	if (a[1] < .6f) a[1] = .6f;
}

void bild_zeichnen(const kamera_t *k, int bild, int zx, int zy, int blitz)
{
	surface_t *ziel = display_get(), *zb = display_get_zbuf(); int p = bild % BILDER; float a[3], m[3];
	MESS_AN(liste);
	kamera_ort(k, a, m); auge = (fm_vec3_t){{a[0] * E, a[1] * E, a[2] * E}}; mitte = (fm_vec3_t){{m[0] * E, m[1] * E, m[2] * E}};
	const float fov = 2 * fm_atan2f(120, bild_fx); fm_vec3_t oben = {{bild_roll * fm_cosf(k->winkel), 1, bild_roll * fm_sinf(k->winkel)}};      /* x zeigt im Bild nach rechts wie im Entwurf: Projektion gespiegelt, deshalb wird vorn statt hinten verworfen */
	t3d_viewport_set_projection(&sicht_gross, fov, bild_nah, 6600); sicht_gross.matProj.m[0][0] *= -1; t3d_viewport_look_at(&sicht_gross, &auge, &mitte, &oben);
	t3d_viewport_set_projection(&sicht_klein, fov, bild_nah, 6600); sicht_klein.matProj.m[0][0] *= -1; t3d_viewport_look_at(&sicht_klein, &auge, &mitte, &oben);
	t3d_viewport_set_projection(&sicht_winzig, fov, bild_nah, 6600); sicht_winzig.matProj.m[0][0] *= -1; t3d_viewport_look_at(&sicht_winzig, &auge, &mitte, &oben);
	{ float l = 0; for (int i = 0; i < 3; i++) { bl_v[i] = m[i] - a[i]; l += bl_v[i] * bl_v[i]; } l = 1 / sqrtf(l); for (int i = 0; i < 3; i++) bl_v[i] *= l; float h = 1 / sqrtf(bl_v[0] * bl_v[0] + bl_v[2] * bl_v[2] + 1e-6f); bl_r[0] = bl_v[2] * h; bl_r[1] = 0; bl_r[2] = -bl_v[0] * h; bl_w = 160 / bild_fx * 1.03f; }
	/* Schatten der bewegten Stuecke in die Bodenkarte */
	static float pk[96][4]; int np = stahl_schatten(pk, stuecke_schatten(pk, 96), 96);
	extern mess_t mess_arbeit; static int karte_nr, karte_bild; if (bild - karte_bild > 1 || bild < karte_bild || mess_arbeit.letzte < TICKS_FROM_MS(28)) { karte_nr = (karte_nr + 1) % BILDER; karte_bild = bild; boden_schatten(karte_nr, pk, np); }      /* unter Last nur jedes zweite Bild. Die Karte von vor drei Rechnungen liest dann sicher niemand mehr */
	schutt_bauen(p);

	rdpq_attach(ziel, zb); t3d_frame_start(); t3d_viewport_attach(&sicht_gross);
	if (bild_rand) rdpq_set_scissor(BILD_SEITE, bild_rand, 320 - BILD_SEITE, 240 - bild_rand);
	t3d_screen_clear_depth();
	if (weglassen & 1) { rdpq_set_mode_fill(RGBA32(255, 0, 255, 255)); rdpq_fill_rectangle(0, 0, 320, 240); } else um_himmel(k);
	rdpq_sync_pipe(); rdpq_set_mode_standard();
	t3d_matrix_push(eins); t3d_light_set_count(0); t3d_light_set_ambient((uint8_t[4]){255, 255, 255, 255});
	rspq_flush();      /* die grosse Warteschlange laeuft erst auf Zuruf an: fruehes Losschicken spart Wartezeit bis zum Bild */
	/* Saum ohne Textur, dann Boden mit Schattenkarte, beides ohne Z */
	rdpq_mode_begin(); rdpq_mode_persp(true); rdpq_mode_filter(FILTER_BILINEAR); rdpq_mode_dithering(DITHER_SQUARE_SQUARE); rdpq_mode_antialias(AA_REDUCED); rdpq_mode_combiner(RDPQ_COMBINER_SHADE); rdpq_mode_zbuf(false, false); rdpq_mode_end();
	if (!(weglassen & 2)) {
		t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_NO_LIGHT);
		um_fern();
	}
	/* Takt 1: Stoff * Licht + Zusatz, Alpha = Rissmaske * Schaden. Takt 2: zur Rissfarbe hin */
	rdpq_mode_combiner(RDPQ_COMBINER2((TEX0, 0, TEX1, SHADE), (TEX0, 0, TEX1, 0), (ENV, COMBINED, COMBINED_ALPHA, COMBINED), (0, 0, 0, 1)));
	rdpq_set_env_color(RGBA32(24, 16, 14, 255));
	rdpq_set_tile(TILE6, FMT_RGBA16, 2048, 56, NULL);
	t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_NO_LIGHT);
	if (!(weglassen & 2)) {
		um_boden(karte_nr);
		sand_zeichnen(&bodenkarte[karte_nr][0][0]); if (sh_an) schaden_boden(p);
	}
	rdpq_mode_zbuf(true, true); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_DEPTH | T3D_FLAG_CULL_FRONT | T3D_FLAG_NO_LIGHT);
	/* Lastansicht: Stoff erst aufhellen, sonst faerbt der Ziegel die Warnfarbe um */
	if (licht_modus) { rdpq_set_prim_color(RGBA32(255, 255, 255, licht_modus == 1 ? 150 : 70)); rdpq_mode_combiner(RDPQ_COMBINER2((PRIM, TEX0, PRIM_ALPHA, TEX0), (0, 0, 0, 1), (COMBINED, 0, TEX1, 0), (0, 0, 0, 1))); }
	rspq_flush();
	MESS_AN(liste_haus); if (!(weglassen & 4)) haus(p); MESS_AUS(liste_haus);
	rspq_flush(); if (!licht_modus) um_schmuck(haus_matrix(p), p);
	/* Schutt und Baeume: Stoff mal Eckfarbe */
	rdpq_sync_pipe();
	rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, 0, SHADE, 0), (0, 0, 0, TEX0)));
	if (schutt_n[p] && !(weglassen & 8)) { rspq_block_run(stoff_laden[0][SL_SCHUTT]); for (int o = 0; o < schutt_n[p]; o += 16) { int n = schutt_n[p] - o; if (n > 16) n = 16; t3d_vert_load(schutt_ecken[p] + o * 2, 0, n * 4); t3d_quad_draw_unindexed(0, n); } t3d_tri_sync(); }
	t3d_matrix_pop(1);
	if (!(weglassen & 16)) {
		t3d_matrix_push(eins); um_objekte(a, m, &sicht_gross); um_baeume(p, k->winkel, a); rdpq_sync_pipe(); rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, 0, SHADE, 0), (0, 0, 0, TEX0))); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_DEPTH | T3D_FLAG_NO_LIGHT);
		band_zeichnen(); t3d_matrix_pop(1);
	}
	rspq_flush();
	/* Stuecke: ein fertiger Block je Stueck, Licht nach Ort */
	if (!(weglassen & 32)) {
		t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_DEPTH | T3D_FLAG_CULL_FRONT); t3d_light_set_ambient((uint8_t[4]){255 * schatten_stueck[0], 255 * schatten_stueck[1], 255 * schatten_stueck[2], 255}); t3d_light_set_count(1);
		stuecke_zeichnen(&mat[p * MATRIZEN], MATRIZEN - 8 - EXTRA);
	}
	if (sh_an) { t3d_matrix_push(eins); schaden_szene(p); t3d_matrix_pop(1); }
	/* Fensterkreuze, Lampen, Deckung, Figur: nur Eckfarben. Grundlicht nach dem Ort der Figur */
	T3DMat4FP *extra = &mat[p * MATRIZEN + MATRIZEN - 8 - EXTRA]; if (FUSSHAUS) { float ort_[3] = {figur.x, figur.y + 2, figur.z}; bool im_raster = ort_[0] >= 0 && ort_[2] >= 0 && ort_[0] < NX && ort_[2] < NZ; int hz_ = im_raster ? hell[I((int)ort_[0], (int)ort_[1], (int)ort_[2])] : 71; if (hz_ == 255) hz_ = 3; int hi_ = hz_ & 7, so_ = hz_ % 72 >> 3;
	rdpq_sync_pipe(); rdpq_mode_combiner(RDPQ_COMBINER_SHADE); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_DEPTH | T3D_FLAG_CULL_FRONT);
	t3d_light_set_ambient((uint8_t[4]){56 + hi_ * 12, 54 + hi_ * 12, 66 + hi_ * 13, 255}); t3d_light_set_count(1); t3d_light_set_directional(0, (uint8_t[4]){30 + so_ * 20, 28 + so_ * 16, 24 + so_ * 9, 0}, &(fm_vec3_t){{sonne_richtung[0], sonne_richtung[1], sonne_richtung[2]}});
	innen_fest(extra, EXTRA - 1, a, bl_v, bl_r); t3d_tri_sync(); }
	int ne = eisen_bauen(eisen_ecken[p], a);
	if (ne) {
		rdpq_sync_pipe(); rdpq_mode_combiner(RDPQ_COMBINER_SHADE); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_DEPTH | T3D_FLAG_NO_LIGHT); t3d_matrix_push(eins);
		for (int o = 0; o < ne; o += 16) { int n = ne - o > 16 ? 16 : ne - o; t3d_vert_load(eisen_ecken[p] + o * 2, 0, n * 4); t3d_quad_draw_unindexed(0, n); } t3d_tri_sync(); t3d_matrix_pop(1);
	}
	sp_szene(p, a);      /* Zusaetze der Spielart, siehe modus.h */
	wi_zeichnen(p, bild, eins);
	stahl_zeichnen(a, p);
	if (nsplitter && !(weglassen & 64)) {
		rdpq_sync_pipe(); rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, 0, PRIM, 0), (0, 0, 0, TEX0))); rdpq_mode_filter(FILTER_BILINEAR); rdpq_mode_alphacompare(110); rdpq_mode_zoverride(true, 0, 0); rdpq_mode_zbuf(true, true);
		rdpq_sync_tile(); rdpq_tex_upload(TILE0, &bild_br, &(rdpq_texparms_t){.s = {.scale_log = -1, .repeats = REPEAT_INFINITE}, .t = {.scale_log = -1, .repeats = REPEAT_INFINITE}});
		t3d_matrix_push(eins); tpx_state_from_t3d(); { float g = bild_nah < 20 ? .56f : .80f; tpx_state_set_base_size(64); tpx_state_set_scale(g, g); } tpx_state_set_tex_params(0, 0); tpx_particle_draw_tex_s16(splitter[p], nsplitter); t3d_matrix_pop(1); rdpq_mode_alphacompare(0);
	}
	/* Lichtbahnen: halb durchsichtig, prueft die Tiefe, schreibt sie nicht. Danach die Hand ohne Tiefe */
	if (bild_nah < 20) {
		rdpq_sync_pipe(); rdpq_set_mode_standard(); rdpq_mode_begin(); rdpq_mode_combiner(RDPQ_COMBINER1((0, 0, 0, SHADE), (TEX0, 0, SHADE, 0))); rdpq_mode_filter(FILTER_BILINEAR); rdpq_mode_persp(true); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_mode_dithering(DITHER_SQUARE_NOISE); rdpq_mode_zbuf(true, false); rdpq_mode_end(); rdpq_change_other_modes_raw(SOM_COVERAGE_DEST_MASK, SOM_COVERAGE_DEST_SAVE);
		t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_DEPTH | T3D_FLAG_NO_LIGHT); t3d_matrix_push(eins); if (!(weglassen & 8192)) innen_strahlen(a);
		rdpq_sync_pipe(); rdpq_set_mode_standard(); rdpq_mode_begin(); rdpq_mode_combiner(RDPQ_COMBINER1((0, 0, 0, PRIM), (0, 0, 0, 1))); rdpq_mode_zbuf(true, false); rdpq_mode_zoverride(true, 0, 0); rdpq_mode_end(); innen_koerner_malen(p); t3d_matrix_pop(1);
		rdpq_sync_pipe(); rdpq_set_mode_standard(); rdpq_mode_begin(); rdpq_mode_combiner(RDPQ_COMBINER_SHADE); rdpq_mode_antialias(AA_STANDARD); rdpq_mode_zbuf(false, false); rdpq_mode_end();
		t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_CULL_FRONT); innen_hand(&extra[EXTRA - 1], a, bl_v, bl_r); t3d_tri_sync(); rdpq_sync_pipe();
	}
	rspq_flush();
	if (!(weglassen & 128)) staub_und_glut(zb, p);
	if (!(weglassen & 256)) nachbild(ziel);
	um_wetter(bild);
	/* Blitz, Zielkreuz, Anzeige */
	if (blitz) { rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_FLAT); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_set_prim_color(RGBA32(255, 236, 200, blitz)); rdpq_fill_rectangle(0, 0, 320, 240); }
	if (bild_rand) { rdpq_set_scissor(0, 0, 320, 240); rdpq_set_mode_fill(RGBA32(6, 4, 4, 255)); rdpq_fill_rectangle(0, 0, 320, bild_rand); rdpq_fill_rectangle(0, 240 - bild_rand, 320, 240); rdpq_fill_rectangle(0, bild_rand, BILD_SEITE, 240 - bild_rand); rdpq_fill_rectangle(320 - BILD_SEITE, bild_rand, 320, 240 - bild_rand); }
	if (zx >= 0) {
		for (int s = 1; s >= 0; s--) { rdpq_set_mode_fill(s ? RGBA32(30, 20, 20, 255) : RGBA32(255, 244, 214, 255)); for (int i = 0; i < 4; i++) { static const int8_t Z[4][4] = {{-9, 0, -4, 1}, {4, 0, 9, 1}, {0, -9, 1, -4}, {0, 4, 1, 9}}; rdpq_fill_rectangle(zx + Z[i][0] + s, zy + Z[i][1] + s, zx + Z[i][2] + s, zy + Z[i][3] + s); } }
	}
	anzeige_zeichnen();
	rdpq_detach_show();
	MESS_AUS(liste);
}
