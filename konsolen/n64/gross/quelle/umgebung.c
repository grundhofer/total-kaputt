/* Himmel, Boden, Kulisse, Baeume, Aufsaetze und Wetter eines Levels. Die Ecken liegen fertig beleuchtet im Kleid, hier wird nur ausgewaehlt und gezeichnet */
#include "kleid.h"
#include <malloc.h>
#include <string.h>
#define FX bild_fx
extern uint16_t kl_baumbild[2][2048]; extern uint8_t kl_horizont[2048];
static uint8_t weg[32]; static T3DMat4FP *mat_auf; static T3DVertPacked *baum_e[BILDER]; enum { BAEUME = 24 };
MESS_PLATZ(kulisse);

#define FARBE(f) color_from_packed32(f)
void um_neu(void) { memset(weg, 0, sizeof weg); wi_neu(); }

void um_himmel(const kamera_t *k)
{
	float h = 120 - tanf(k->neigung) * FX;                 /* Horizont in Bildzeilen */
	const float HOEHE[6] = {-.06f, .02f, .10f, .24f, .48f, bild_fx < 300 ? 1.45f : 1.1f}, weit = BILD_FX_FERN / bild_fx;      /* weit: so viel mehr passt zu Fuss ins Bild */
	rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_SHADE); rdpq_mode_dithering(DITHER_SQUARE_SQUARE);
	float y0 = h - HOEHE[0] * FX;
	for (int i = 0; i < 5; i++) {
		float y1 = h - tanf(HOEHE[i + 1]) * FX; if (y1 < -400) y1 = -400;
		if (y0 > 0 && y1 < 240) { const float *a = kl->verlauf[i], *b = kl->verlauf[i + 1]; float v0[6] = {0, y1, b[0], b[1], b[2], 1}, v1[6] = {320, y1, b[0], b[1], b[2], 1}, v2[6] = {0, y0, a[0], a[1], a[2], 1}, v3[6] = {320, y0, a[0], a[1], a[2], 1}; rdpq_triangle(&TRIFMT_SHADE, v0, v1, v2); rdpq_triangle(&TRIFMT_SHADE, v1, v3, v2); }
		y0 = y1;
	}
	if (h < -20) return;
	if (kl->sterne || kl->mond) {
		rdpq_set_mode_fill(RGBA32(210, 214, 240, 255)); uint32_t z = 77;
		if (kl->sterne) for (int i = 0; i < 110; i++) {      /* fest am Himmel: Richtung und Hoehe aus einer Zahlenfolge */
			z = z * 1664525 + 1013904223; float w = (z >> 16) * (6.2831853f / 65536) + k->winkel; w -= floorf(w / 6.2831853f + .5f) * 6.2831853f; z = z * 1664525 + 1013904223; float e = .10f + (z >> 16) * (.75f / 65536); if (fabsf(w) > .5f * weit) continue;
			int x = 160 + tanf(w) * FX, y = h - tanf(e) * FX / fm_cosf(w); if (x < 1 || x > 317 || y < 1 || y > 238) continue; rdpq_fill_rectangle(x, y, x + 1 + (i % 9 == 0), y + 1 + (i % 9 == 0)); }
		if (kl->mond) { float w = k->winkel + 1.02f; w -= floorf(w / 6.2831853f + .5f) * 6.2831853f; int x = 160 + tanf(w) * FX, y = h - 118; if (fabsf(w) < .7f * weit) { rdpq_set_fill_color(FARBE(kl->mond)); for (int j = -11; j < 11; j++) { int r = sqrtf(121 - (j + .5f) * (j + .5f)) + .5f, s = sqrtf(121 - (j + 3.5f) * (j + 3.5f) > 0 ? 121 - (j + 3.5f) * (j + 3.5f) : 0) - 5; (void)s; if (y + j >= 0 && y + j < 240) rdpq_fill_rectangle(x - r < 0 ? 0 : x - r, y + j, x + r > 320 ? 320 : x + r, y + j + 1); } } }
		rdpq_set_mode_standard();
	}
	/* Bildbreite = 54 Grad. Wolken wiederholen sich viermal, der Horizont achtmal je Umdrehung */
	float dreh = k->winkel / 6.2831853f; dreh -= floorf(dreh);
	surface_t wo = surface_make_linear((void *)bild_wolken, FMT_I4, 128, 64), ho = surface_make_linear(kl_horizont, FMT_I4, 128, 32);
	rdpq_mode_begin(); rdpq_mode_filter(FILTER_BILINEAR); rdpq_mode_combiner(RDPQ_COMBINER1((PRIM, ENV, TEX0, ENV), (TEX0, 0, PRIM, 0))); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_mode_dithering(DITHER_SQUARE_SQUARE); rdpq_mode_end();
	rdpq_set_prim_color(FARBE(kl->wolke)); rdpq_set_env_color(FARBE(kl->wolke2));
	rdpq_tex_upload(TILE0, &wo, &(rdpq_texparms_t){.s = {.repeats = REPEAT_INFINITE}});
	float s = dreh * 512; s -= floorf(s / 128) * 128; float wy = h - 150;
	if (h > 0) rdpq_texture_rectangle_scaled(TILE0, 0, wy, 320, h - 6, s - 38 * (weit - 1), 0, s + 77 + 38 * (weit - 1), 64);
	rdpq_mode_begin(); rdpq_mode_combiner(RDPQ_COMBINER1((ENV, PRIM, TEX0, PRIM), (0, 0, 0, TEX0))); rdpq_mode_blender(0); rdpq_mode_alphacompare(40); rdpq_mode_end();
	rdpq_set_prim_color(FARBE(kl->fern)); rdpq_set_env_color(FARBE(kl->nah));
	rdpq_tex_upload(TILE0, &ho, &(rdpq_texparms_t){.s = {.repeats = REPEAT_INFINITE}});
	s = dreh * 1024; s -= floorf(s / 128) * 128;
	rdpq_texture_rectangle_scaled(TILE0, 0, h - 38, 320, h + 10, s - 77 * (weit - 1), 0, s + 154 + 77 * (weit - 1), 32);
	rdpq_mode_alphacompare(0);
}

static void ecken(int erste, int n) { const T3DVertPacked *v = KL(T3DVertPacked, KS_ECKEN) + erste * 2; for (int o = 0; o < n; o += 16, v += 32) { int k = n - o > 16 ? 16 : n - o; t3d_vert_load(v, 0, k * 4); t3d_quad_draw_unindexed(0, k); } }
void um_fern(void) { ecken(kl->n[KS_BODEN], kl->n[KS_FERN]); t3d_tri_sync(); }
void um_boden(int p)
{
	static int takt; takt++; const kl_boden_t *b = KL(kl_boden_t, KS_BODEN); int da = -1;
	for (int i = 0; i < kl->n[KS_BODEN]; i++, b++) {
		if (b->slot != da) { rspq_block_run(stoff_laden[b->klein][da = b->slot]); if (b->art) { int s = (takt >> (b->art == 2)) & 127, t = (takt * 3 >> (b->art == 2 ? 3 : 1)) & 127; rdpq_set_tile_size_fx(TILE0, s, t, s + 127, t + 127); } }      /* Wasser: der Ausschnitt der Kachel wandert */
		karte_laden(&bodenkarte[p][0][0], 48, b->a0, b->a1 - 1, b->b0, b->b1 - 1, 47, 47); ecken(i, 1); t3d_tri_sync();
	}
}

/* Farbe = Stoff * Eckfarbe, dann nach Entfernung in den Dunst. Den Dunst mischt der Blender: ein Takt je Punkt statt zwei */
#define DUNST RDPQ_BLENDER((FOG_RGB, SHADE_ALPHA, IN_RGB, INV_MUX_ALPHA))
static void stand(void)
{
	rdpq_sync_pipe(); rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, 0, SHADE, 0), (0, 0, 0, 1))); rdpq_mode_blender(DUNST); rdpq_set_fog_color(FARBE(kl->dunst));
	t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_DEPTH | T3D_FLAG_CULL_FRONT | T3D_FLAG_NO_LIGHT);
}
static float blick_d[3], blick_D;      /* Kamera zum Haus, fuer die Baeume */
void um_objekte(const float a[3], const float m[3], const T3DViewport *v)
{
	MESS_AN(kulisse); static uint8_t da[256]; const kl_objekt_t *o = KL(kl_objekt_t, KS_OBJEKTE); float d[3] = {m[0] - a[0], m[1] - a[1], m[2] - a[2]}, D = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); memcpy(blick_d, d, 12); blick_D = D;
	for (int i = 0; i < kl->n[KS_OBJEKTE]; i++, o++) {
		fm_vec3_t w = {{o->o[0] * E, o->o[1] * E, o->o[2] * E}}; da[i] = 0; if (!t3d_frustum_vs_sphere(&v->viewFrustum, &w, o->r * E)) continue;
		/* zwischen Kamera und Haus: weglassen, sonst verdeckt es das Spiel */
		float e[3] = {o->o[0] - a[0], o->o[1] - a[1], o->o[2] - a[2]}, t = (e[0] * d[0] + e[1] * d[1] + e[2] * d[2]) / D, q = e[0] * e[0] + e[1] * e[1] + e[2] * e[2] - t * t, r = o->r * .75f + 9 * t / D;
		if (t < D - 6 && (t < o->r + 3 || q < r * r)) continue; da[i] = 1;
	}
	stand(); int slot = -1; const kl_lage_t *l = KL(kl_lage_t, KS_LAGEN);
	for (int i = 0; i < kl->n[KS_LAGEN]; i++, l++) { if (!da[l->objekt]) continue; if (l->slot != slot) { t3d_tri_sync(); rspq_block_run(stoff_laden[l->klein][slot = l->slot]); } ecken(l->erste, l->n); }
	t3d_tri_sync(); rdpq_sync_pipe(); rdpq_mode_blender(0); MESS_AUS(kulisse);
}
void um_baeume(int p, float winkel, const float a[3])
{
	int n = kl->n[KS_BAEUME]; if (!n) return; if (!baum_e[0]) for (int i = 0; i < BILDER; i++) baum_e[i] = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 2 * BAEUME);
	const kl_baum_t *b = KL(kl_baum_t, KS_BAEUME); T3DVertPacked *v = baum_e[p]; float c = fm_cosf(winkel), s = fm_sinf(winkel); int je[2] = {0};
	for (int art = 0; art < 2; art++) for (int i = 0; i < n; i++) {
		if (b[i].art != art || je[0] + je[1] >= BAEUME) continue; float dx = b[i].x - a[0], dz = b[i].z - a[2]; if (dx * dx + dz * dz < (bild_nah < 20 ? 9 : 17 * 17) || -dx * s + dz * c < 0) continue;      /* nicht vor der Linse, nicht dahinter */
		{ float e[3] = {dx, b[i].g * .6f - a[1], dz}, t = (e[0] * blick_d[0] + e[1] * blick_d[1] + e[2] * blick_d[2]) / blick_D, q = e[0] * e[0] + e[1] * e[1] + e[2] * e[2] - t * t, r = b[i].g * .3f + 8 * t / blick_D; if (t < blick_D - 7 && q < r * r) continue; }      /* steht im Blick auf das Haus */
		float h = b[i].g * E * .5f, br = h * .5f, x = b[i].x * E, z = b[i].z * E; h *= 2; int16_t x0 = x - br * c, z0 = z - br * s, x1 = x + br * c, z1 = z + br * s;
		v[0] = (T3DVertPacked){.posA = {x1, 0, z1}, .posB = {x0, 0, z0}, .rgbaA = b[i].unten, .rgbaB = b[i].unten, .stA = {1023, 2047}, .stB = {0, 2047}}; v[1] = (T3DVertPacked){.posA = {x1, h, z1}, .posB = {x0, h, z0}, .rgbaA = b[i].oben, .rgbaB = b[i].oben, .stA = {1023, 0}, .stB = {0, 0}}; v += 2; je[art]++;
	}
	if (!(je[0] + je[1])) return; v = baum_e[p]; rdpq_sync_pipe(); rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, 0, SHADE, 0), (0, 0, 0, TEX0))); rdpq_mode_blender(DUNST); rdpq_set_fog_color(FARBE(kl->dunst)); rdpq_mode_alphacompare(100); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_DEPTH | T3D_FLAG_NO_LIGHT);
	for (int art = 0; art < 2; art++) if (je[art]) { rdpq_sync_tile(); /* libdragon weiss nichts von den Dreiecken aus tiny3d und setzt die Sperre nicht selbst */ surface_t q = surface_make_linear(kl_baumbild[art], FMT_RGBA16, 32, 64); rdpq_tex_upload(TILE0, &q, &(rdpq_texparms_t){.s = {.repeats = 1}, .t = {.repeats = 1}}); for (int o = 0; o < je[art]; o += 16) { int k = je[art] - o > 16 ? 16 : je[art] - o; t3d_vert_load(v, 0, k * 4); t3d_quad_draw_unindexed(0, k); v += k * 2; } t3d_tri_sync(); }
	rdpq_mode_alphacompare(0); rdpq_mode_blender(0);
}

/* Aufsaetze haengen an einem Block und gehen mit ihm: im Haus schwanken sie mit, im Stueck fallen sie mit, zerbroeselt er, zerspringen sie. In der Statik gibt es sie nicht */
void um_schmuck(const T3DMat4FP *haus, int p)
{
	int n = kl->n[KS_SCHMUCK]; if (!n) return; if (!mat_auf) mat_auf = malloc_uncached(sizeof(T3DMat4FP) * BILDER * 32); const kl_schmuck_t *s = KL(kl_schmuck_t, KS_SCHMUCK); stand(); int slot = -1;
	for (int i = 0; i < n; i++, s++) {
		if (weg[i]) continue; int w = koe_wem(s->zelle); if (w > 1 && stueck_wartet(w - 2)) w = 1; const T3DMat4FP *q = ab_bau.nachbar[s->zelle] ? NULL : haus;
		if (w > 1) { T3DMat4 g; if (!stueck_matrix(w - 2, &g)) continue; t3d_mat4_to_fixed_3x4(&mat_auf[p * 32 + i], &g); q = &mat_auf[p * 32 + i]; }
		if (!w) { weg[i] = 1; for (int j = 0; j < 3; j++) { splitter_von(s->o[0] + zf(-.5f, .5f) * s->r, s->o[1] + zf(-.5f, .5f) * s->r, s->o[2] + zf(-.5f, .5f) * s->r, M_DACHV, 5, .12f); staub(s->o[0], s->o[1], s->o[2], s->r * .6f, 2, .06f); } continue; }
		if (q) t3d_matrix_push(q); const kl_lage_t *l = KL(kl_lage_t, KS_LAGEN) + s->ab;
		for (int j = 0; j < s->n; j++, l++) { if (l->slot != slot) { t3d_tri_sync(); rspq_block_run(stoff_laden[l->klein][slot = l->slot]); } ecken(l->erste, l->n); }
		t3d_tri_sync(); if (q) t3d_matrix_pop(1);
	}
	rdpq_sync_pipe(); rdpq_mode_blender(0);
}
void um_wetter(int bild)
{
	if (!kl->wetter) return; rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_FLAT); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); uint32_t z = 5;
	for (int e = 0; e < 2; e++) {      /* zwei Tiefen: ferne Tropfen kurz und blass, nahe lang */
		rdpq_set_prim_color(e ? RGBA32(214, 224, 236, 120) : RGBA32(190, 204, 222, 80));
		for (int i = 0; i < (e ? 26 : 44); i++) { z = z * 1664525 + 1013904223; int l = e ? 15 : 8, v = e ? 17 : 10, y = (int)((z >> 8 & 1023) + bild * v) % 262 - 20, x = ((int)(z >> 18 & 1023) * 5 / 16 + ((bild * v + (z >> 8 & 1023)) / 262) * 97) % 320; if (y < 0) continue; rdpq_fill_rectangle(x, y, x + 1, y + l); }
	}
}
