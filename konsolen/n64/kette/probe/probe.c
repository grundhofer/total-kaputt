/* Probe-ROM der N64-Kette: eine Wand aus Bloecken dreht sich. Steuerkreuz bewegt die Markierung,
 * A schlaegt den markierten Block heraus (mit Ton), der Stick dreht die Wand. */
#include <libdragon.h>
#include <t3d/t3d.h>
#include "messen.h"

enum { BREIT = 8, HOCH = 6, TIEF = 2, BLOECKE = BREIT * HOCH * TIEF, PUFFER = 3 };

typedef struct { float x, y, z, vx, vy, vz, dreh, vdreh; bool fest, weg; } block_t;

/* Von aussen lesbar, siehe probe/probe.skript */
volatile int pruef_bereit, pruef_bild, pruef_zeiger_x, pruef_zeiger_y, pruef_schlaege, pruef_stick_x;
volatile float pruef_winkel;
MESS_PLATZ(rechnen);
MESS_PLATZ(zeichnen);

static block_t bloecke[BLOECKE];
static T3DVertPacked *ecken;
static int ton_rest;

static void ecken_bauen(void)
{
	static const int8_t n[6][3] = {{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
	static const uint32_t farbe[6] = {0xC8643CFF, 0xB45A36FF, 0xA0502FFF, 0xA0502FFF, 0xE0A070FF, 0x603020FF};
	ecken = malloc_uncached(sizeof(T3DVertPacked) * 12);
	for (int f = 0; f < 6; f++) {
		fm_vec3_t nn = {{n[f][0], n[f][1], n[f][2]}};
		uint16_t norm = t3d_vert_pack_normal(&nn);
		int a = n[f][0] ? 0 : n[f][1] ? 1 : 2, u = (a + 1) % 3, v = (a + 2) % 3, s = n[f][a];
		int16_t p[4][3];
		for (int i = 0; i < 4; i++) {
			int eu = (i == 1 || i == 2) ? 1 : -1, ev = i >= 2 ? 1 : -1;
			p[i][a] = s * 15; p[i][u] = eu * s * 15; p[i][v] = ev * 15;
		}
		for (int i = 0; i < 2; i++)
			ecken[f * 2 + i] = (T3DVertPacked){
				.posA = {p[i*2][0], p[i*2][1], p[i*2][2]}, .rgbaA = farbe[f], .normA = norm,
				.posB = {p[i*2+1][0], p[i*2+1][1], p[i*2+1][2]}, .rgbaB = farbe[f], .normB = norm,
			};
	}
}

static void ton_fuellen(void)
{
	static uint32_t zufall = 1;
	while (audio_can_write()) {
		short *b = audio_write_begin();
		for (int i = 0; i < audio_get_buffer_length(); i++) {
			zufall = zufall * 1103515245 + 12345;
			int v = ton_rest > 0 ? (int)(zufall >> 17) % 8000 * ton_rest / 12000 : 0;
			if (ton_rest > 0) ton_rest--;
			b[i * 2] = b[i * 2 + 1] = v;
		}
		audio_write_end();
	}
}

int main(void)
{
	debug_init_isviewer();
	display_init(RESOLUTION_320x240, DEPTH_16_BPP, PUFFER, GAMMA_NONE, FILTERS_RESAMPLE);
	rdpq_init();
	joypad_init();
	audio_init(32000, 4);
	t3d_init((T3DInitParams){});
	rdpq_text_register_font(1, rdpq_font_load_builtin(FONT_BUILTIN_DEBUG_MONO));

	ecken_bauen();
	T3DMat4FP *matrizen = malloc_uncached(sizeof(T3DMat4FP) * BLOECKE * PUFFER);
	T3DViewport sicht = t3d_viewport_create_buffered(PUFFER);
	for (int i = 0; i < BLOECKE; i++)
		bloecke[i] = (block_t){ .x = (i % BREIT - (BREIT - 1) / 2.0f) * 31, .y = (i / BREIT % HOCH) * 31 + 16,
			.z = (i / (BREIT * HOCH)) * 31 - 15.5f, .fest = true };

	rspq_block_begin();
	t3d_vert_load(ecken, 0, 24);
	for (int f = 0; f < 6; f++) {
		t3d_tri_draw(f * 4, f * 4 + 1, f * 4 + 2);
		t3d_tri_draw(f * 4 + 2, f * 4 + 3, f * 4);
	}
	t3d_tri_sync();
	rspq_block_t *wuerfel = rspq_block_end();

	float winkel = 0.5f;
	int zx = 3, zy = 3;
	debugf("Probe bereit\n");

	for (int bild = 0;; bild++) {
		joypad_poll();
		joypad_buttons_t t = joypad_get_buttons_pressed(JOYPAD_PORT_1);
		joypad_inputs_t in = joypad_get_inputs(JOYPAD_PORT_1);
		surface_t *ziel = display_get();
		int p = bild % PUFFER;

		MESS_AN(rechnen);
		if (t.d_left && zx > 0) zx--;
		if (t.d_right && zx < BREIT - 1) zx++;
		if (t.d_up && zy < HOCH - 1) zy++;
		if (t.d_down && zy > 0) zy--;
		winkel += 0.004f + in.stick_x * 0.0006f;
		if (t.a)
			for (int k = TIEF - 1; k >= 0; k--) {
				block_t *b = &bloecke[(k * HOCH + zy) * BREIT + zx];
				if (!b->fest) continue;
				b->fest = false; b->vz = 5; b->vy = 3; b->vdreh = 0.15f;
				ton_rest = 12000;
				pruef_schlaege++;
				debugf("Schlag auf %d/%d\n", zx, zy);
				break;
			}
		for (int i = 0; i < BLOECKE; i++) {
			block_t *b = &bloecke[i];
			if (!b->fest) {
				b->vy -= 0.25f;
				b->x += b->vx; b->y += b->vy; b->z += b->vz; b->dreh += b->vdreh;
				if (b->y < 16) { b->y = 16; b->vy *= -0.35f; b->vz *= 0.8f; b->vdreh *= 0.6f; }
			}
			t3d_mat4fp_from_srt_euler(&matrizen[p * BLOECKE + i], (float[3]){1, 1, 1},
				(float[3]){b->dreh, 0, 0}, (float[3]){b->x, b->y, b->z});
		}
		MESS_AUS(rechnen);
		ton_fuellen();

		MESS_AN(zeichnen);
		fm_vec3_t auge = {{fm_sinf(winkel) * 260, 170, fm_cosf(winkel) * 260}}, mitte = {{0, 75, 0}};
		t3d_viewport_set_projection(&sicht, T3D_DEG_TO_RAD(65), 20, 700);
		t3d_viewport_look_at(&sicht, &auge, &mitte, &(fm_vec3_t){{0, 1, 0}});

		rdpq_attach(ziel, display_get_zbuf());
		t3d_frame_start();
		t3d_viewport_attach(&sicht);
		t3d_screen_clear_color(RGBA32(70, 110, 150, 255));
		t3d_screen_clear_depth();
		rdpq_mode_combiner(RDPQ_COMBINER1((PRIM, 0, SHADE, 0), (0, 0, 0, 1)));
		t3d_light_set_ambient((uint8_t[4]){90, 95, 110, 255});
		fm_vec3_t licht = {{0.5f, 0.7f, 0.5f}};
		fm_vec3_norm(&licht, &licht);
		t3d_light_set_directional(0, (uint8_t[4]){255, 240, 210, 255}, &licht);
		t3d_light_set_count(1);
		t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_DEPTH | T3D_FLAG_CULL_BACK);
		rdpq_set_prim_color(RGBA32(255, 255, 255, 255));
		for (int i = 0; i < BLOECKE; i++) {
			bool wahl = bloecke[i].fest && i % BREIT == zx && i / BREIT % HOCH == zy;
			if (wahl) { rdpq_sync_pipe(); rdpq_set_prim_color(RGBA32(120, 255, 120, 255)); }
			t3d_matrix_push(&matrizen[p * BLOECKE + i]);
			rspq_block_run(wuerfel);
			t3d_matrix_pop(1);
			if (wahl) { rdpq_sync_pipe(); rdpq_set_prim_color(RGBA32(255, 255, 255, 255)); }
		}
		rdpq_text_printf(NULL, 1, 16, 20, "Bruchlast N64-Probe  Bild %d", bild);
		rdpq_text_printf(NULL, 1, 16, 32, "Feld %d/%d  Schlaege %d  %.1f Bilder/s", zx, zy, pruef_schlaege, display_get_fps());
		rdpq_detach_show();
		MESS_AUS(zeichnen);

		pruef_zeiger_x = zx; pruef_zeiger_y = zy; pruef_winkel = winkel; pruef_stick_x = in.stick_x;
		pruef_bild = bild;
		pruef_bereit = PRUEF_LOS;
	}
}
