/* Besonderheiten der Level 9 bis 12: Fluss, Wassertank, Glocke, Korn. Nur Schmuck: liest den Spielkern, aendert ihn nie.
 * Je Tick wi_tick (rueckrufe.c), je Bild wi_zeichnen (bild.c). Was faellt, entscheidet allein der Kern; hier steht nur, was dabei spritzt, klingt und rieselt */
#include "kleid.h"
#include "klang.h"
#include <string.h>
#include <malloc.h>
enum { L_FLUSS = 8, L_TANK, L_GLOCKE, L_KORN, RINGE = 6, QUELLEN = 10, VIERECKE = 220 };
static T3DVertPacked *ecken_[BILDER]; static T3DMat4FP *mat_g; static wav64_t *w_klang[3]; enum { W_GLOCKE, W_WASSER, W_KORN };
static int takt, nass[KOE_KOERPER]; static struct { float x, z, r, v, h; int alter; } ring[RINGE];
static int platz_t; static float po[3];                                    /* Tank: Ticks seit dem Platzen, -1 = heil */
static struct { float o[3], v[3], a, av, dreh, dv; int lose, ruhe, zuletzt; } gl; static float gl_alt[3];
static struct { float o[3]; int rest; } qu[QUELLEN]; static int qu_n; static float haufen; static struct { float x, z, v; } hf[4];      /* haufen: Summe, hf: bis zu vier Kegel, jeder waechst, wo es hinrieselt */
static float korn_o[64][3]; static uint8_t korn_da[64]; static int korn_zuletzt; static float lk[5][3]; static int lk_n; static int korn_t; static float ko[3];      /* Korn: Ticks seit dem Aufreissen der Zelle, -1 = dicht; Mitte der Fuellung */

/* Ort eines Rasterpunkts in der Welt, falls sein Block in Stueck w - 2 steckt */
static void welt_ort(int w, const float r[3], float o[3]) { if (w < 2) { memcpy(o, r, 12); return; } const KoeKoerper *k = koe_koerper(w - 2); for (int i = 0; i < 3; i++) { o[i] = k->pos[i] / 65536.f; for (int j = 0; j < 3; j++) o[i] += k->R[i][j] * (1 / 16384.f) * (r[j] - k->cm[j] / 1024.f); } }
static float tiefster(const KoeKoerper *k) { float y = k->pos[1] / 65536.f; for (int j = 0; j < 3; j++) { float a = k->lo[j] - k->cm[j] / 1024.f, b = k->hi[j] + 1 - k->cm[j] / 1024.f, r = k->R[1][j] / 16384.f; y += r > 0 ? r * a : r * b; } return y; }
static float boden(float x, float z) { int i = (x + 12) * .5f, j = (z + 12) * .5f; return (unsigned)i < 25 && (unsigned)j < 25 ? hoehe[j][i] : 0; }
/* Eigene Klaenge auf dem niedrigsten freien Geraeuschkanal; ton_n64.c vergibt von oben, beide stoeren sich erst, wenn alle zwoelf laufen */
static void ton_eigen(int nr, float laut, float hoch, const float o[3])
{
	if (!klang_an) return; static const char *const N[3] = {"rom:/kleid/glocke.wav64", "rom:/kleid/wasser.wav64", "rom:/kleid/korn.wav64"}; if (!w_klang[nr]) w_klang[nr] = wav64_load(N[nr], NULL);
	for (int c = 6; c < 18; c++) if (!mixer_ch_playing(c)) { float s = .5f + ((o[0] - klang_mitte[0]) * cosf(klang_winkel) + (o[2] - klang_mitte[2]) * sinf(klang_winkel)) * .025f; if (s < .15f) s = .15f; if (s > .85f) s = .85f; if (laut > 1) laut = 1; mixer_ch_set_vol_ramp(c, laut * (1 - s) * 1.3f, laut * s * 1.3f, 0); wav64_play(w_klang[nr], c); mixer_ch_set_freq(c, 22050 * hoch); return; }
}
void wi_neu(void)
{
	memset(nass, 0, sizeof nass); memset(qu, 0, sizeof qu); memset(korn_da, 1, sizeof korn_da); for (int i = 0; i < RINGE; i++) ring[i].alter = 999; platz_t = korn_t = -1; haufen = 0; memset(hf, 0, sizeof hf); korn_zuletzt = -999; takt = 0;
	memset(&gl, 0, sizeof gl); gl.av = .012f; gl_alt[1] = -99;
}
static const uint32_t KORNFARBE[4] = {0xF0C850FF, 0xD8A838FF, 0xF8DC78FF, 0xC08C30FF};
static const uint32_t WASSER[4] = {0xD8ECF4FF, 0xA8CCDEFF, 0xF4FCFFFF, 0x7CA8C4FF};
static void ringwelle(float x, float z, float v, float h) { int b = 0; for (int i = 0; i < RINGE; i++) if (ring[i].alter > ring[b].alter) b = i; ring[b] = (typeof(ring[0])){x, z, .8f, v, h, 0}; }

static void fluss(void)
{
	for (int i = 0; i < KOE_KOERPER; i++) {
		const KoeKoerper *k = koe_koerper(i); if (nass[i]) nass[i]--; if (k->zustand == KOE_FREI || k->zustand == KOE_RUHT || nass[i]) continue; float v = -k->v[1] / 65536.f; if (v < .05f || tiefster(k) > .8f) continue;
		float x = k->pos[0] / 65536.f, z = k->pos[2] / 65536.f, h = k->radius * (1 / 256.f), w = sqrtf(k->n) * v * 1.6f; if (x < -1 || x > 25) continue; if (h > 4) h = 4; if (w > 1.6f) w = 1.6f; nass[i] = 16;
		int n = 6 + w * 26; for (int j = 0; j < n; j++) { float a = zf(0, 6.283f), c = fm_cosf(a), s = fm_sinf(a), r = h * zf(.5f, 1); tropfen(x + c * r, .6f, z + s * r, c * zf(.02f, .12f) * (.6f + w), zf(.12f, .34f) * (.5f + w * .6f), s * zf(.02f, .12f) * (.6f + w), WASSER[j & 3], 4 + (zufall() % (3 + (int)(w * 4)))); }
		ringwelle(x, z, .10f + w * .06f, .8f + w * 3.2f); float o[3] = {x, 1, z}; if (w > .12f) ton_eigen(W_WASSER, .25f + w * .5f, 1.35f - w * .3f, o);
	}
	if (takt % 5 == 0) for (int i = 0; i < 2; i++) { int x = i ? 19 : 3; if (koe_wem(ST_IDX(x, 0, 9)) == 1) tropfen(x + zf(0, 2), .62f, 8.9f, zf(-.02f, .02f), zf(.02f, .05f), -.01f, WASSER[2], 3); }      /* Strudel an den Pfeilern */
}
static void tank(void)
{
	int fort = 0, da = 0, leck = 0; float m[3] = {0};
	for (int i = 0; i < ab_bau.nh; i++) {
		int c = ab_bau.hz[i], y = c / ST_LAGE; if (y < 9 || y > 10 || ab_bau.stoff[c] != ST_HOLZ) continue; int w = koe_wem(c), x = c % NX, z = c / NX % NZ; if (!w) { fort++; continue; }
		if (!(i & 7)) { float r[3] = {x + .5f, y + .5f, z + .5f}, o[3]; welt_ort(w, r, o); for (int j = 0; j < 3; j++) m[j] += o[j]; da++; }
		/* Vorher schon: aus Rissen im Blech spritzt es in duennen Strahlen */
		if (platz_t < 0 && w == 1 && leck < 5 && riss[I(x, y, z)] > 1 && ((takt + i) & 1)) { float dx = x + .5f - 12, dz = z + .5f - 12, l = sqrtf(dx * dx + dz * dz); if (l < 3) continue; dx /= l; dz /= l; leck++; tropfen(x + .5f + dx * .7f, y + .3f, z + .5f + dz * .7f, dx * .09f + zf(-.01f, .01f), .03f, dz * .09f + zf(-.01f, .01f), WASSER[leck & 3], 3); }
	}
	if (platz_t < 0) {
		if (da) for (int j = 0; j < 3; j++) po[j] = m[j] / da; if (fort < 6 && !(da && po[1] < 5)) return;
		platz_t = 0; beben += .4f; if (po[0] < -6) po[0] = -6; if (po[2] < -6) po[2] = -6; ton_eigen(W_WASSER, 1, .8f, po); ton_eigen(W_WASSER, .8f, 1.1f, po); if (po[1] < 1) po[1] = 1; return;
	}
	int t = platz_t++; if (t == 50) ton_eigen(W_WASSER, .5f, 1.2f, po); if (t > 100) return;
	if (da) { float f = .15f; po[0] += (m[0] / da - po[0]) * f; po[2] += (m[2] / da - po[2]) * f; float y = m[1] / da; po[1] += ((y < 1 ? 1 : y) - po[1]) * f; }
	float st = 1 - t / 100.f; int n = 3 + st * 11; for (int j = 0; j < n; j++) { float a = zf(0, 6.283f), c = fm_cosf(a), s = fm_sinf(a), v = zf(.08f, .34f) * (.4f + st); tropfen(po[0] + c * zf(.5f, 3), zf(.4f, po[1] + 1), po[2] + s * zf(.5f, 3), c * v, zf(.02f, .30f) * (.3f + st), s * v, WASSER[j & 3], 5 + zufall() % 9); }
}
static void glocke(void)
{
	enum { ZELLE = ST_IDX(3, 11, 8) }; static const float P[3] = {4, 11.75f, 6.9f}; float o[3]; int w = koe_wem(ZELLE);
	if (!gl.lose) {
		welt_ort(w, P, o); if (gl_alt[1] < -9) memcpy(gl_alt, o, 12); float v[3]; for (int j = 0; j < 3; j++) { v[j] = o[j] - gl_alt[j]; gl_alt[j] = o[j]; }
		float stoss = (v[0] - gl.v[0]) * .35f; if (stoss > .04f) stoss = .04f; if (stoss < -.04f) stoss = -.04f; memcpy(gl.v, v, 12); if (stoesse) gl.av += (gl.av > 0 ? .0035f : -.0035f) * (stoesse > 4 ? 4 : stoesse); float vor = gl.a; gl.av += -gl.a * .012f - stoss; gl.av *= .994f; gl.a += gl.av; if (gl.a > 1.1f) { gl.a = 1.1f; gl.av *= -.5f; } if (gl.a < -1.1f) { gl.a = -1.1f; gl.av *= -.5f; }
		if (vor * gl.a < 0 && fabsf(gl.av) > .022f && takt - gl.zuletzt > 12) { gl.zuletzt = takt; ton_eigen(W_GLOCKE, .25f + fabsf(gl.av) * 5, 1, o); }      /* Kloeppel */
		memcpy(gl.o, o, 12); gl.o[0] += fm_sinf(gl.a) * .7f; gl.o[1] -= fm_cosf(gl.a) * .7f;
		bool ab_ = !w || (w > 1 && koe_koerper(w - 2)->R[1][1] < 11500) || (w > 1 && o[1] < 5); if (!ab_) return;      /* Turm ueber 45 Grad geneigt, unten angekommen oder zerfallen: der Haken reisst */
		gl.lose = 1; gl.dv = gl.av + .05f; gl.dreh = gl.a; for (int j = 0; j < 3; j++) gl.v[j] = gl.v[j] > .5f ? .5f : gl.v[j] < -.5f ? -.5f : gl.v[j]; gl.v[2] -= .05f; gl.v[1] += .06f; ton_eigen(W_GLOCKE, .8f, 1, gl.o); return;
	}
	if (gl.ruhe) return; gl.v[1] -= .0218f; for (int j = 0; j < 3; j++) gl.o[j] += gl.v[j]; gl.dreh += gl.dv; float b = boden(gl.o[0], gl.o[2]) + .62f;
	if (gl.o[1] < b) {
		gl.o[1] = b; float h = -gl.v[1]; gl.v[1] = h * .48f; gl.v[0] *= .74f; gl.v[2] *= .74f; gl.dv = gl.dv * .5f - gl.v[0] * .5f + zf(-.06f, .06f);
		if (h > .05f && takt - gl.zuletzt > 5) { gl.zuletzt = takt; ton_eigen(W_GLOCKE, .3f + h * 1.6f, h > .2f ? 1 : 1.06f, gl.o); staub(gl.o[0], gl.o[1] - .5f, gl.o[2], .8f, 2, .06f); funken(gl.o[0], gl.o[1] - .5f, gl.o[2], 4 + h * 20, .16f); }
		if (h < .04f) { gl.v[1] = 0; gl.dv *= .8f; float l = floorf(gl.dreh / 3.1416f) * 3.1416f + 1.75f; gl.dreh += (l - gl.dreh) * .25f; if (fabsf(gl.v[0]) + fabsf(gl.v[2]) < .008f && fabsf(l - gl.dreh) < .02f) gl.ruhe = 1; }
	}
}
static void dazu(float x, float z, float v)
{
	haufen += v; int b = 0; float d = 99; for (int i = 0; i < 4; i++) { if (!hf[i].v) { if (d > 3) { b = i; hf[i].x = x; hf[i].z = z; } break; } float e = fabsf(hf[i].x - x) + fabsf(hf[i].z - z); if (e < d) { d = e; b = i; } }
	if (hf[b].v < 14) hf[b].v += v;
}
static void quelle(const float o[3], int rest) { qu[qu_n] = (typeof(qu[0])){{o[0], o[1], o[2]}, rest}; qu_n = (qu_n + 1) % QUELLEN; }
static void korn(void)
{
	int k = 0, leck = 0, viel = 0, offen = 0, da = 0; float mi[3] = {0}; lk_n = 0; static const int N[5] = {-ST_LAGE, -1, 1, -NX, NX};
	for (int i = 0; i < ab_bau.nh && k < 64; i++) {
		int c = ab_bau.hz[i], y = c / ST_LAGE; if (y < 4 || ab_bau.stoff[c] != ST_ZIEGEL) continue; int n = k++; if (!korn_da[n]) continue; int w = koe_wem(c); float r[3] = {c % NX + .5f, y + .5f, c / NX % NZ + .5f};
		if (!w) { korn_da[n] = 0; if (takt < 2) memcpy(korn_o[n], r, 12); quelle(korn_o[n], 50 + zufall() % 40); continue; } welt_ort(w, r, korn_o[n]); da++; for (int j = 0; j < 3; j++) mi[j] += korn_o[n][j];
		if (w > 1) for (int j = 1; j < 5; j++) if (koe_wem(c + N[j]) != w) { offen++; break; }
		/* Die Wand daneben ist weg: es laeuft aus */
		if (leck < 5 && n % 3 == 0 && haufen < 14) for (int j = 0; j < 5; j++) if (koe_wem(c + N[j]) != w) { leck++; float q[3] = {(j == 1 ? -.5f : j == 2 ? .5f : 0), j ? 0 : -.5f, (j == 3 ? -.5f : j == 4 ? .5f : 0)}; for (int m = 0; m < 3; m++) q[m] += r[m]; float o[3]; welt_ort(w, q, o); if (o[1] > .4f) { viel++; memcpy(lk[lk_n++], o, 12); for (int m = 0; m < 2; m++) tropfen(o[0] + zf(-.25f, .25f), o[1] + zf(-.3f, .3f), o[2] + zf(-.25f, .25f), zf(-.02f, .02f), -.03f, zf(-.02f, .02f), KORNFARBE[zufall() & 3], 3 + (zufall() & 3)); dazu(o[0], o[2], .016f); } break; }
	}
	for (int i = 0; i < QUELLEN; i++) if (qu[i].rest) {
		qu[i].rest--; viel++; const float *o = qu[i].o; int n = 2 + (qu[i].rest > 12); for (int m = 0; m < n; m++) { float a = zf(0, 6.283f), v = zf(0, .09f); tropfen(o[0] + zf(-.4f, .4f), o[1] + zf(-.4f, .4f), o[2] + zf(-.4f, .4f), fm_cosf(a) * v, zf(-.05f, .10f), fm_sinf(a) * v, KORNFARBE[zufall() & 3], 3 + (zufall() & 3)); }
		dazu(o[0], o[2], .008f);
	}
	/* Die volle Zelle reisst auf: alles rutscht auf einmal heraus */
	if (da) { for (int j = 0; j < 3; j++) { mi[j] /= da; ko[j] = korn_t < 0 ? mi[j] : ko[j] + (mi[j] - ko[j]) * .12f; } if (ko[1] < 1) ko[1] = 1; }
	if (korn_t < 0 && offen >= 6) { korn_t = 0; ton_eigen(W_KORN, 1, .8f, ko); ton_eigen(W_KORN, .8f, 1.2f, ko); }
	if (korn_t >= 0 && korn_t < 999 && korn_t++ < 130) { viel += 4; dazu(ko[0], ko[2], .085f); float st = 1 - korn_t / 130.f; for (int j = 0; j < 7; j++) { float a = zf(0, 6.283f), c = fm_cosf(a), q = fm_sinf(a), v = zf(.05f, .20f) * (.4f + st); tropfen(ko[0] + c * 2, zf(.5f, ko[1] + 1), ko[2] + q * 2, c * v, zf(.02f, .16f) * st, q * v, KORNFARBE[j & 3], 3 + zufall() % 5); } }
	if (viel && takt - korn_zuletzt > 48) { korn_zuletzt = takt; float o[3] = {hf[0].v ? hf[0].x : 7, 1, hf[0].v ? hf[0].z : 12}; ton_eigen(W_KORN, .45f + viel * .06f, 1, o); }
}
void wi_tick(void)
{
	takt++; for (int i = 0; i < RINGE; i++) if (ring[i].alter < 60) { ring[i].alter++; ring[i].r += ring[i].v; ring[i].v *= .985f; }
	if (kl_nr == L_FLUSS) fluss(); else if (kl_nr == L_TANK) tank(); else if (kl_nr == L_GLOCKE) glocke(); else if (kl_nr == L_KORN) korn();
}

/* ---- Zeichnen ---- */
static T3DVertPacked *v_; static int nv;
static void feld(const float p[4][3], const uint32_t f[4], const float st[4][2])
{
	if (nv >= VIERECKE) return; for (int h = 0; h < 2; h++) { int A = h * 2, B = A + 1; v_[nv * 2 + h] = (T3DVertPacked){.posA = {p[A][0] * E, p[A][1] * E, p[A][2] * E}, .posB = {p[B][0] * E, p[B][1] * E, p[B][2] * E}, .rgbaA = f[A], .rgbaB = f[B], .stA = {st[A][0] * 32, st[A][1] * 32}, .stB = {st[B][0] * 32, st[B][1] * 32}}; } nv++;
}
static void los(int ab) { for (int o = ab; o < nv; o += 16) { int n = nv - o > 16 ? 16 : nv - o; t3d_vert_load(v_ + o * 2, 0, n * 4); t3d_quad_draw_unindexed(0, n); } t3d_tri_sync(); }
static uint32_t licht(float hell, int a) { float f[3]; for (int i = 0; i < 3; i++) { f[i] = (kl->boden0[i] + kl->boden1[i]) * hell; if (f[i] > 1) f[i] = 1; } return (uint32_t)(f[0] * 255) << 24 | (uint32_t)(f[1] * 255) << 16 | (uint32_t)(f[2] * 255) << 8 | a; }
static void durchsichtig(int bild, int teiler)      /* Farbe = Textur * Ecke, Deckung nur aus der Ecke; prueft die Tiefe, schreibt sie nicht */
{
	rdpq_sync_pipe(); rdpq_mode_begin(); rdpq_mode_antialias(AA_NONE); rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, 0, SHADE, 0), (0, 0, 0, SHADE))); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_mode_zbuf(true, false); rdpq_mode_end();
	t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_DEPTH | T3D_FLAG_NO_LIGHT); rspq_block_run(stoff_laden[0][SL_WIRK]); int s = bild / teiler & 127, t = bild & 127; rdpq_set_tile_size_fx(TILE0, s, t, s + 127, t + 127);
}
/* Ein Band, das von o mit v losfliegt und faellt: Wasserschwall, Kornstrahl. Bis zeit Ticks weit, unterwegs von b0 auf b1 breiter; Muster laeuft mit */
static void strahl(const float o[3], const float v[3], float zeit, int teile, float b0, float b1, uint32_t f0, uint32_t f1, float qx, float qz)
{
	float a[3] = {o[0], o[1], o[2]}, b = b0; int lauf = takt * 3 & 31;
	for (int i = 1; i <= teile; i++) {
		float t = zeit * i / teile, e[3] = {o[0] + v[0] * t, o[1] + v[1] * t - .0065f * t * t, o[2] + v[2] * t}, c = b0 + (b1 - b0) * i / teile; if (e[1] < .15f) e[1] = .15f; uint32_t fa = i == 1 ? f0 : f0 & ~255u | ((f0 & 255) * (teile - i + 1) + (f1 & 255) * (i - 1)) / teile, fe = f0 & ~255u | ((f0 & 255) * (teile - i) + (f1 & 255) * i) / teile;
		float ta = (i - 1) * 24 - lauf, te = i * 24 - lauf; feld((float[4][3]){{a[0] - qx * b, a[1], a[2] - qz * b}, {a[0] + qx * b, a[1], a[2] + qz * b}, {e[0] - qx * c, e[1], e[2] - qz * c}, {e[0] + qx * c, e[1], e[2] + qz * c}}, (uint32_t[4]){fa, fa, fe, fe}, (float[4][2]){{0, ta}, {b * 24, ta}, {0, te}, {c * 24, te}});
		if (e[1] <= .15f) return; memcpy(a, e, 12); b = c;
	}
}
/* Was davor steht, zeichnen; danach mischt sich die Farbe zu k von 255 unter die Textur: Gischt, Goldton */
static int hell_ab; static void gischt(int r, int g, int b, int k) { los(hell_ab); hell_ab = nv; rdpq_sync_pipe(); rdpq_mode_combiner(RDPQ_COMBINER1((PRIM, TEX0, PRIM_ALPHA, TEX0), (0, 0, 0, SHADE))); rdpq_set_prim_color(RGBA32(r, g, b, k)); }
/* Was aus einem geplatzten Behaelter schiesst: ein unregelmaessiger Schirm nach allen Seiten, nach dauer Ticks leer */
static void schirm(const float m[3], float alter, float dauer, float hoch, float weit)
{
	float st = 1 - alter * alter / (dauer * dauer), zeit = alter * 1.6f, Q[12][5][3]; if (zeit > 46) zeit = 46; int lauf = takt * 3 & 31;
	for (int j = 0; j < 12; j++) { float w = j * .5236f, c = fm_cosf(w), q = fm_sinf(w), z = (.09f + (j * 7 % 12) * .010f) * (.35f + .9f * st) * weit, h = (.13f + (j * 5 % 12) * .016f) * st * hoch; for (int i = 0; i < 5; i++) { float t = zeit * i / 4, y = m[1] + 1 + h * t - .0065f * t * t; Q[j][i][0] = m[0] + c * (2.6f + z * t); Q[j][i][1] = y < .2f ? .2f : y; Q[j][i][2] = m[2] + q * (2.6f + z * t); } }
	for (int j = 0; j < 12; j++) for (int i = 0; i < 4; i++) {
		const float *a = Q[j][i], *b = Q[(j + 1) % 12][i], *c = Q[j][i + 1], *d = Q[(j + 1) % 12][i + 1]; if (a[1] <= .2f && b[1] <= .2f) continue; int A = (60 + 175 * st) * (1 - i * .16f), B = i == 3 ? 0 : (60 + 175 * st) * (.84f - i * .16f); if (j & 1) A = A * 3 / 4; uint32_t e = 0xFFFFFF00;
		feld((float[4][3]){{a[0], a[1], a[2]}, {b[0], b[1], b[2]}, {c[0], c[1], c[2]}, {d[0], d[1], d[2]}}, (uint32_t[4]){e | A, e | (A * 3 / 4), e | (B * 3 / 4), e | B}, (float[4][2]){{j * 32, i * 24 - lauf}, {j * 32 + 32, i * 24 - lauf}, {j * 32, i * 24 + 24 - lauf}, {j * 32 + 32, i * 24 + 24 - lauf}});
	}
}
static void ringe_zeichnen(float y)
{
	gischt(236, 246, 250, 150);
	/* Krone: beim Eintauchen steht das Wasser kurz als Kelch hoch */
	for (int i = 0; i < RINGE; i++) if (ring[i].alter < 30) { float u = ring[i].alter / 30.f, h = ring[i].h * 4 * u * (1 - u), r = ring[i].r * .8f; uint32_t f = licht(1.9f, 210 * (1 - u)), g = licht(2.2f, 30); for (int j = 0; j < 10; j++) { float a0 = j * .62832f, a1 = a0 + .62832f, c0 = fm_cosf(a0), s0 = fm_sinf(a0), c1 = fm_cosf(a1), s1 = fm_sinf(a1), h0 = h * (.7f + (j * 7 % 10) * .06f), h1 = h * (.7f + ((j + 1) % 10 * 7 % 10) * .06f), q0 = r + h0 * .45f, q1 = r + h1 * .45f; feld((float[4][3]){{ring[i].x + c0 * r, y, ring[i].z + s0 * r}, {ring[i].x + c1 * r, y, ring[i].z + s1 * r}, {ring[i].x + c0 * q0, y + h0, ring[i].z + s0 * q0}, {ring[i].x + c1 * q1, y + h1, ring[i].z + s1 * q1}}, (uint32_t[4]){f, f, g, g}, (float[4][2]){{j * 16, 0}, {j * 16 + 16, 0}, {j * 16, 24}, {j * 16 + 16, 24}}); } }
	for (int i = 0; i < RINGE; i++) if (ring[i].alter < 60) { int a = (60 - ring[i].alter) * 3; float r = ring[i].r, q = r + .55f; uint32_t f = licht(1.7f, a), g = licht(1.7f, 0); for (int j = 0; j < 10; j++) { float a0 = j * .62832f, a1 = a0 + .62832f, c0 = fm_cosf(a0), s0 = fm_sinf(a0), c1 = fm_cosf(a1), s1 = fm_sinf(a1); feld((float[4][3]){{ring[i].x + c0 * r, y, ring[i].z + s0 * r}, {ring[i].x + c1 * r, y, ring[i].z + s1 * r}, {ring[i].x + c0 * q, y, ring[i].z + s0 * q}, {ring[i].x + c1 * q, y, ring[i].z + s1 * q}}, (uint32_t[4]){f, f, g, g}, (float[4][2]){{0, 0}, {16, 0}, {0, 8}, {16, 8}}); } }
}
void wi_weg(void) { for (int i = 0; i < BILDER; i++) if (ecken_[i]) { free_uncached(ecken_[i]); ecken_[i] = NULL; } }
void wi_zeichnen(int p, int bild, const T3DMat4FP *eins)
{
	if (kl_nr < L_FLUSS || kl_nr > L_KORN) return; if (!ecken_[0]) { for (int i = 0; i < BILDER; i++) ecken_[i] = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 2 * VIERECKE); if (!mat_g) mat_g = malloc_uncached(sizeof(T3DMat4FP) * BILDER); } v_ = ecken_[p]; nv = 0;
	if (kl_nr == L_FLUSS) {
		t3d_matrix_push(eins); durchsichtig(bild, 3); float y = .5f + .05f * fm_sinf(bild * .03f); uint32_t f = licht(1.05f, 150), g = licht(1.05f, 60); static const float Z[5] = {-36, -8, 14, 36, 64};
		for (int i = 0; i < 4; i++) { float a = Z[i], b = Z[i + 1]; uint32_t fa = i == 0 ? g : f, fb = i == 3 ? g : f; feld((float[4][3]){{24, y, a}, {0, y, a}, {24, y, b}, {0, y, b}}, (uint32_t[4]){fa, fa, fb, fb}, (float[4][2]){{384, 0}, {0, 0}, {384, (b - a) * 16}, {0, (b - a) * 16}}); }
		hell_ab = 0; ringe_zeichnen(y + .06f); los(hell_ab); t3d_matrix_pop(1);
	} else if (kl_nr == L_TANK && platz_t > 2) {
		/* Flut: laeuft nach allen Seiten, wird duenner und bleibt als nasser Fleck */
		float t = platz_t, r = 13 * (1 - expf(-t / 42)), d = t < 200 ? 1 : t > 440 ? .35f : 1 - (t - 200) * (.65f / 240); int a = 190 * d; t3d_matrix_push(eins); durchsichtig(bild, 2); float y = .16f; uint32_t f = licht(1, a), g = licht(1.15f, a * 3 / 4), s = licht(1.6f, t < 90 ? 230 - t * 2 : 30), n = licht(1.4f, 0);
		for (int j = 0; j < 16; j++) { float P[2][2], R[2]; for (int e = 0; e < 2; e++) { int q = (j + e) & 15; float w = q * .3927f; P[e][0] = fm_cosf(w); P[e][1] = fm_sinf(w); R[e] = r * (.78f + (q * 29 % 16) * .018f); }
			#define O(e, m) {po[0] + P[e][0] * R[e] * (m), y, po[2] + P[e][1] * R[e] * (m)}
			#define T(e, m) {512 + P[e][0] * R[e] * (m) * 16, 512 + P[e][1] * R[e] * (m) * 16}
			feld((float[4][3]){O(0, 0), O(0, 0), O(0, .82f), O(1, .82f)}, (uint32_t[4]){f, f, g, g}, (float[4][2]){T(0, 0), T(0, 0), T(0, .82f), T(1, .82f)}); feld((float[4][3]){O(0, .82f), O(1, .82f), O(0, .94f), O(1, .94f)}, (uint32_t[4]){g, g, s, s}, (float[4][2]){T(0, .82f), T(1, .82f), T(0, .94f), T(1, .94f)}); feld((float[4][3]){O(0, .94f), O(1, .94f), O(0, 1), O(1, 1)}, (uint32_t[4]){s, s, n, n}, (float[4][2]){T(0, .94f), T(1, .94f), T(0, 1), T(1, 1)}); }
		if (platz_t < 150) { hell_ab = 0; gischt(232, 244, 250, 130); schirm(po, platz_t, 150, 1, 1); los(hell_ab); } else los(0);
		 t3d_matrix_pop(1);
	} else if (kl_nr == L_GLOCKE) {
		static const float PR[7][2] = {{.02f, .62f}, {.26f, .60f}, {.36f, .42f}, {.42f, .05f}, {.54f, -.36f}, {.72f, -.62f}, {.62f, -.60f}}; T3DMat4 g; float a = gl.lose ? gl.dreh : gl.a, c = fm_cosf(a), s = fm_sinf(a); g = (T3DMat4){{{c, s, 0, 0}, {-s, c, 0, 0}, {0, 0, 1, 0}, {gl.o[0] * E, gl.o[1] * E, gl.o[2] * E, 1}}}; t3d_mat4_to_fixed_3x4(&mat_g[p], &g);
		rdpq_sync_pipe(); rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, 0, SHADE, 0), (0, 0, 0, 1))); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_DEPTH | T3D_FLAG_NO_LIGHT); rspq_block_run(stoff_laden[0][SL_WIRK]);
		for (int j = 0; j < 8; j++) { float a0 = j * .7854f, a1 = a0 + .7854f, c0 = fm_cosf(a0), s0 = fm_sinf(a0), c1 = fm_cosf(a1), s1 = fm_sinf(a1); uint32_t F[2]; for (int e = 0; e < 2; e++) { float l = (e ? c1 : c0) * kl->sonne[0] + (e ? s1 : s0) * kl->sonne[2]; F[e] = licht(.75f + (l > 0 ? l * .9f : l * .25f), 255); }
			for (int i = 0; i < 6; i++) feld((float[4][3]){{c0 * PR[i][0], PR[i][1], s0 * PR[i][0]}, {c1 * PR[i][0], PR[i][1], s1 * PR[i][0]}, {c0 * PR[i + 1][0], PR[i + 1][1], s0 * PR[i + 1][0]}, {c1 * PR[i + 1][0], PR[i + 1][1], s1 * PR[i + 1][0]}}, (uint32_t[4]){F[0], F[1], F[0], F[1]}, (float[4][2]){{j * 8, i * 5}, {j * 8 + 8, i * 5}, {j * 8, i * 5 + 5}, {j * 8 + 8, i * 5 + 5}}); }
		for (int i = 0; i < 4; i++) { float x = (i & 1 ? .1f : -.1f), z = (i & 2 ? .1f : -.1f); feld((float[4][3]){{x, 0, z}, {-z, 0, x}, {x, -.78f, z}, {-z, -.78f, x}}, (uint32_t[4]){0x302420FF, 0x302420FF, 0x302420FF, 0x302420FF}, (float[4][2]){{0}}); }      /* Kloeppel */
		t3d_matrix_push(&mat_g[p]); los(0); t3d_matrix_pop(1);
	} else if (kl_nr == L_KORN && haufen > .03f) {
		/* Kornstrahlen: je Austritt zwei gekreuzte Baender bis zum Boden */
		int offen = lk_n; for (int i = 0; i < QUELLEN; i++) offen += qu[i].rest > 0;
		if (offen || (korn_t >= 0 && korn_t < 130)) { t3d_matrix_push(eins); durchsichtig(bild, 2); hell_ab = 0; gischt(246, 176, 30, 175); if (korn_t >= 0 && korn_t < 130) schirm(ko, korn_t, 130, .35f, .7f); static const float N0[3] = {0}; for (int i = 0; i < lk_n + QUELLEN; i++) { bool l = i < lk_n; if (!l && !qu[i - lk_n].rest) continue; const float *o = l ? lk[i] : qu[i - lk_n].o; if (o[1] < .5f) continue; float b = l ? .28f : .12f + qu[i - lk_n].rest * .006f, t = sqrtf(o[1] / .0065f); for (int j = 0; j < 2; j++) strahl(o, N0, t, 3, b, b * 1.5f, licht(1, 250), licht(1, 190), j, !j); } los(0); t3d_matrix_pop(1); nv = 0; v_ += 2 * 140; }
		t3d_matrix_push(eins); rdpq_sync_pipe(); rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, 0, SHADE, 0), (0, 0, 0, 1))); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_DEPTH | T3D_FLAG_NO_LIGHT); rspq_block_run(stoff_laden[0][SL_WIRK]);
		for (int i = 0; i < 4 && hf[i].v; i++) for (int j = 0; j < 10; j++) { float x = hf[i].x, z = hf[i].z, g = cbrtf(hf[i].v), r = 2.5f * g, h = .7f * g, P[2][2], R[2]; uint32_t F[2]; for (int e = 0; e < 2; e++) { int k = (j + e) % 10; float w = k * .62832f; P[e][0] = fm_cosf(w); P[e][1] = fm_sinf(w); R[e] = r * (.85f + (k * 7 % 10) * .03f); float l = P[e][0] * kl->sonne[0] + P[e][1] * kl->sonne[2]; uint32_t f = licht(1.35f + l * .4f, 255); F[e] = (f & 0xFF000000) | (f >> 16 & 255) * 225 / 255 << 16 | (f >> 8 & 255) * 150 / 255 << 8 | 255;      /* satter als der Sand daneben */ }
			feld((float[4][3]){{x, h, z}, {x, h, z}, {x + P[0][0] * R[0] * .5f, h * .52f, z + P[0][1] * R[0] * .5f}, {x + P[1][0] * R[1] * .5f, h * .52f, z + P[1][1] * R[1] * .5f}}, (uint32_t[4]){F[0], F[1], F[0], F[1]}, (float[4][2]){{j * 16 + 8, 0}, {j * 16 + 8, 0}, {j * 16, r * 8}, {j * 16 + 16, r * 8}});
			feld((float[4][3]){{x + P[0][0] * R[0] * .5f, h * .52f, z + P[0][1] * R[0] * .5f}, {x + P[1][0] * R[1] * .5f, h * .52f, z + P[1][1] * R[1] * .5f}, {x + P[0][0] * R[0], .02f, z + P[0][1] * R[0]}, {x + P[1][0] * R[1], .02f, z + P[1][1] * R[1]}}, (uint32_t[4]){F[0], F[1], F[0], F[1]}, (float[4][2]){{j * 16, 0}, {j * 16 + 16, 0}, {j * 16, r * 8}, {j * 16 + 16, r * 8}}); }
		los(0); t3d_matrix_pop(1);
	}
}
