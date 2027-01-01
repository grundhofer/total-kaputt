/* Was nicht zum Haus gehoert: Sandbett, Absperrband, Ladungen, Kanonenkugel, Hammer, Rahmen am Ziel */
#include "welt.h"
#include "kleid.h"
#include "klang.h"
#include "ziel.h"
#include "schaden.h"
#include <malloc.h>
#include <string.h>
zeiger3d_t zeiger3d;
enum { SANDFELDER = 40, BANDTEILE = 110, FEIN = 64 };
static T3DVertPacked *sand_e[BILDER], *band_e[BILDER], *ladung_e, *hammer_e, *rahmen_e, *duenn_e, *kugel_e; static struct { uint8_t a0, a1, b0, b1, stoff; } sand_k[SANDFELDER]; static int nsand, nband, satz;
static const int8_t N6[6][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0}};

/* Ecken wie der Wuerfel in stuecke.c, aber in 1/64 Block, mit eigener Farbe */
T3DVertPacked *quader(T3DVertPacked *v, float mx, float my, float mz, float hx, float hy, float hz, uint32_t f)
{
	float m[3] = {mx, my, mz}, h[3] = {hx, hy, hz};
	for (int d = 0; d < 6; d++) {
		int ax = d < 2 ? 0 : d < 4 ? 2 : 1, a = d < 2 ? 2 : 0, b = d < 4 ? 1 : 2; int16_t p[4][3]; uint16_t n = t3d_vert_pack_normal(&(fm_vec3_t){{N6[d][0], N6[d][1], N6[d][2]}});
		for (int c = 0; c < 4; c++) { int e = (d == 1 || d == 2 || d == 5) ? c ^ 1 : c; p[c][ax] = (m[ax] + (d & 1 ? h[ax] : -h[ax])) * FEIN; p[c][a] = (m[a] + (e & 1 ? h[a] : -h[a])) * FEIN; p[c][b] = (m[b] + (e & 2 ? h[b] : -h[b])) * FEIN; }
		for (int q = 0; q < 2; q++) { int A = q * 2, B = A + 1; *v++ = (T3DVertPacked){.posA = {p[A][0], p[A][1], p[A][2]}, .normA = n, .posB = {p[B][0], p[B][1], p[B][2]}, .normB = n, .rgbaA = f, .rgbaB = f}; }
	}
	return v;
}
static void formen(void)
{
	T3DVertPacked *v = ladung_e = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 12 * 6);
	for (int i = 0; i < 3; i++) v = quader(v, (i - 1) * .26f, 0, .13f, .12f, .38f, .12f, i == 1 ? 0xF04028FF : 0xD83020FF);
	v = quader(v, 0, .18f, .14f, .41f, .05f, .14f, 0x282428FF); v = quader(v, 0, -.18f, .14f, .41f, .05f, .14f, 0x282428FF); quader(v, 0, 0, .28f, .17f, .13f, .05f, 0xF0D060FF);
	/* Hammer: Bahn des Kopfes bei z 0, Kopf dahinter, Stiel nach unten rechts von der Wand weg */
	v = hammer_e = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 12 * 4);
	v = quader(v, 0, 0, .12f, .34f, .34f, .12f, 0xE8E8F4FF); v = quader(v, 0, 0, .62f, .27f, .27f, .40f, 0x9098A8FF); v = quader(v, 0, 0, 1.1f, .32f, .32f, .10f, 0xC8CCD8FF); quader(v, 0, -1.35f, .62f, .10f, 1.35f, .10f, 0xD09048FF);
	v = rahmen_e = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 12 * 4);
	v = quader(v, 0, .47f, .02f, .5f, .045f, .03f, ~0u); v = quader(v, 0, -.47f, .02f, .5f, .045f, .03f, ~0u); v = quader(v, .47f, 0, .02f, .045f, .5f, .03f, ~0u); quader(v, -.47f, 0, .02f, .045f, .5f, .03f, ~0u);
	v = duenn_e = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 12 * 4);      /* zu Fuss, aus einem Meter gesehen */
	v = quader(v, 0, .485f, .02f, .5f, .016f, .016f, ~0u); v = quader(v, 0, -.485f, .02f, .5f, .016f, .016f, ~0u); v = quader(v, .485f, 0, .02f, .016f, .5f, .016f, ~0u); quader(v, -.485f, 0, .02f, .016f, .5f, .016f, ~0u);
	/* Kugel: 8 mal 4 Vierecke */
	v = kugel_e = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 64);
	for (int j = 0; j < 4; j++) for (int i = 0; i < 8; i++) {
		int16_t p[4][3]; uint16_t n[4];
		for (int c = 0; c < 4; c++) { float w = (i + ((c & 1) ^ 1)) * .785398f, h = (j + (c >> 1)) * .785398f - 1.570796f; fm_vec3_t q = {{cosf(h) * cosf(w), sinf(h), cosf(h) * sinf(w)}}; n[c] = t3d_vert_pack_normal(&q); for (int k = 0; k < 3; k++) p[c][k] = q.v[k] * .46f * FEIN; }
		for (int q = 0; q < 2; q++) { int A = q * 2, B = A + 1; *v++ = (T3DVertPacked){.posA = {p[A][0], p[A][1], p[A][2]}, .normA = n[A], .posB = {p[B][0], p[B][1], p[B][2]}, .normB = n[B], .rgbaA = 0x707484FF, .rgbaB = 0x707484FF}; }
	}
}
static T3DVertPacked *flaeche(T3DVertPacked *v, const float p[4][3], const float st[4][2], uint32_t f)
{
	for (int h = 0; h < 2; h++) { int A = h * 2, B = A + 1; *v++ = (T3DVertPacked){.posA = {p[A][0] * E, p[A][1] * E, p[A][2] * E}, .posB = {p[B][0] * E, p[B][1] * E, p[B][2] * E}, .rgbaA = f, .rgbaB = f, .stA = {st[A][0] * 32, st[A][1] * 32}, .stB = {st[B][0] * 32, st[B][1] * 32}}; }
	return v;
}
/* ---- Absperrband: laeuft genau um die Flaeche, in der der Schutt liegen darf (lv_baustelle). Ist der dritte Stern weg, reisst es dort, wo er verloren ging ---- */
static T3DVertPacked *band_v; enum { BANDSTUECKE = 40, RISSZEIT = 110 };
static struct { float ax, az, bx, bz; int8_t nx, nz; uint8_t riss; } bs[BANDSTUECKE]; static int nbs, band_satz, riss_zeit; bool band_ab;      /* a, b: Pfosten; n: nach draussen */
static void band_strecke(float ax, float az, float bx, float bz, int nx, int nz)
{
	int n = (fabsf(bx - ax) + fabsf(bz - az)) / 3.4f + .99f; for (int i = 0; i < n && nbs < BANDSTUECKE; i++) { float t0 = (float)i / n, t1 = (i + 1.f) / n; bs[nbs++] = (typeof(bs[0])){ax + (bx - ax) * t0, az + (bz - az) * t0, ax + (bx - ax) * t1, az + (bz - az) * t1, nx, nz, 0}; }
}
/* Ein Streifen zwischen zwei Punkten; w: halbe Breite des Bandes als Richtung */
static void streifen(const float a[3], const float wa[3], const float b[3], const float wb[3], float s0, float s1)
{
	if (nband >= BANDTEILE) return; float p[4][3]; for (int i = 0; i < 3; i++) { p[0][i] = a[i] - wa[i]; p[1][i] = b[i] - wb[i]; p[2][i] = a[i] + wa[i]; p[3][i] = b[i] + wb[i]; }
	band_v = flaeche(band_v, p, (float[4][2]){{s0, 28}, {s1, 28}, {s0, 4}, {s1, 4}}, 0xFFF4E4FF); nband++;
}
static void band_formen(void)
{
	band_satz = (band_satz + 1) % BILDER; nband = 0; band_v = band_e[band_satz]; float u = riss_zeit / (float)RISSZEIT; if (u > 1) u = 1;
	float f = u * 2.2f, wild = (1 - u) * .45f; f = f > 1 ? 1 : f * f;      /* faellt immer schneller, die losen Enden flattern danach noch aus */
	float hoch = riss_zeit < 70 ? fm_sinf(riss_zeit * (3.14159f / 70)) * 3.4f : 0;      /* unter Spannung: die losen Enden schnellen erst hoch, das sieht man auch zwischen Nachbarn und Schutt */
	for (int i = 0; i < nbs; i++) {
		float dx = bs[i].bx - bs[i].ax, dz = bs[i].bz - bs[i].az, l = fabsf(dx) + fabsf(dz); dx /= l; dz /= l; float nx = bs[i].nx, nz = bs[i].nz; const float auf[3] = {0, .13f, 0};
		if (!bs[i].riss) streifen((float[3]){bs[i].ax, .85f, bs[i].az}, auf, (float[3]){bs[i].bx, .80f, bs[i].bz}, auf, 0, l * 16);
		else for (int h = 0; h < 2; h++) {      /* zwei Haelften: vom Pfosten zum Boden, dann nach draussen geweht */
			float px = h ? bs[i].bx : bs[i].ax, pz = h ? bs[i].bz : bs[i].az, r = h ? -1 : 1, m = l * .5f, w1 = m * .5f + (.22f - m * .5f) * f, w2 = m + (m * .62f - m) * f, s = fm_sinf(riss_zeit * .55f + i * 2 + h) * wild, q1 = .10f * f, q2 = (.35f + (i * 5 + h * 3) % 7 * .11f) * f + s;
			float a[3] = {px, .85f, pz}, b[3] = {px + dx * r * w1 + nx * q1, .83f + (.12f - .83f) * f + s * .5f + hoch * .35f, pz + dz * r * w1 + nz * q1}, c[3] = {px + dx * r * w2 + nx * q2, .82f + (.10f - .82f) * f + s + hoch, pz + dz * r * w2 + nz * q2};
			float wb[3] = {nx * .13f * f, .13f * (1 - f) + .03f, nz * .13f * f}, wc[3] = {(nx * .12f + dx * .06f) * f, .13f * (1 - f), (nz * .12f + dz * .06f) * f}; streifen(a, auf, b, wb, 0, m * 8); streifen(b, wb, c, wc, m * 8, m * 16);
		}
		if (nband < BANDTEILE) {      /* Pfosten am Anfang jedes Stuecks; am Riss kippt er nach draussen */
			bool k = bs[i].riss || bs[(i + nbs - 1) % nbs].riss; float x = bs[i].ax, z = bs[i].az, r = .07f, o = k ? .55f * f : 0, y = 1.12f - o * .3f;
			band_v = flaeche(band_v, (float[4][3]){{x - r, 0, z - r}, {x + r, 0, z + r}, {x - r + nx * o, y, z - r + nz * o}, {x + r + nx * o, y, z + r + nz * o}}, (float[4][2]){{0, 24}, {3, 24}, {0, 4}, {3, 4}}, 0xD8C8B8FF); nband++;
		}
	}
}
static bool in_baustelle(int x, int z) { return x >= -12 && z >= -12 && lv_baustelle(ab_bau.l, x, z); }      /* vor der Strasse zaehlt kein Schutt mehr (KOE_RAND) */
static void band_legen(void)      /* einmal um den Rand laufen, die Flaeche bleibt links */
{
	nbs = 0; riss_zeit = 0; band_ab = false; if (sh_an) return; int x0 = 0, z0 = -12; while (z0 < 40) { for (x0 = -12; x0 < 40 && !in_baustelle(x0, z0); x0++) {} if (x0 < 40) break; z0++; } if (z0 == 40) return;
	static const int8_t R[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}}; int x = x0, z = z0, r = 0, ax = x, az = z;      /* Ecken des Gitters; r: Laufrichtung, die Zelle links davon liegt drin */
	do {
		x += R[r][0]; z += R[r][1]; static const int8_t L[4][2] = {{0, 0}, {-1, 0}, {-1, -1}, {0, -1}}, A[4][2] = {{0, -1}, {0, 0}, {-1, 0}, {-1, -1}};      /* Zelle vorn links und vorn rechts der Ecke */
		int n = r; if (in_baustelle(x + A[r][0], z + A[r][1])) n = (r + 3) & 3; else if (!in_baustelle(x + L[r][0], z + L[r][1])) n = (r + 1) & 3;
		if (n != r || (x == x0 && z == z0)) { band_strecke(ax, az, x, z, R[(r + 3) & 3][0], R[(r + 3) & 3][1]); ax = x; az = z; r = n; }
	} while ((x != x0 || z != z0) && nbs < BANDSTUECKE);
}
void band_neu(void) { for (int i = 0; i < nbs; i++) bs[i].riss = 0; if (riss_zeit || band_ab) { riss_zeit = 0; band_formen(); } band_ab = false; }
static bool verschuettet(int i)
{
	for (int k = 1; k < 4; k++) { int x = (int)floorf(bs[i].ax + (bs[i].bx - bs[i].ax) * k * .25f - bs[i].nx * .5f), z = (int)floorf(bs[i].az + (bs[i].bz - bs[i].az) * k * .25f - bs[i].nz * .5f); if (koe_schutt(x, z) > 9 || koe_schutt(x + bs[i].nx, z + bs[i].nz) > 9) return true; }
	float mx = (bs[i].ax + bs[i].bx) * .5f, mz = (bs[i].az + bs[i].bz) * .5f; for (int k = 0; k < KOE_KOERPER; k++) { const KoeKoerper *q = koe_koerper(k); if (q->zustand == KOE_FREI) continue; float dx = q->pos[0] / 65536.f - mx, dy = q->pos[1] / 65536.f - .8f, dz = q->pos[2] / 65536.f - mz, w = q->radius / 256.f + .9f; if (dx * dx + dy * dy + dz * dz < w * w) return true; }
	return false;
}
void band_reissen(float x, float z, const float auge[3])      /* das naechste Stueck und seine beiden Nachbarn */
{
	if (band_ab || !nbs) return; band_ab = true; riss_zeit = 1; int b = 0; float best = 1e9f;
	for (int i = 0; i < nbs; i++) { float dx = (bs[i].ax + bs[i].bx) * .5f - x, dz = (bs[i].az + bs[i].bz) * .5f - z, d = dx * dx + dz * dz; if (d < best) { best = d; b = i; } }
	/* Dort liegt meist schon ein Haufen darueber: darum reisst alles Verschuettete und auf beiden Seiten noch das erste freie Stueck, das die Kamera auch sieht */
	bs[b].riss = 1; for (int d = -1; d < 2; d += 2) for (int i = 1, frei = 0; i < 12 && i < nbs && !frei; i++) { int k = (b + d * i + nbs * 12) % nbs; float p[3] = {(bs[k].ax + bs[k].bx) * .5f, 1, (bs[k].az + bs[k].bz) * .5f}; bs[k].riss = 1; frei = !verschuettet(k) && ziel_frei(auge, p, false); splitter_von(p[0], p[1], p[2], M_PUTZ, 4, .12f); }
	float o[3] = {(bs[b].ax + bs[b].bx) * .5f, .9f, (bs[b].az + bs[b].bz) * .5f}; splitter_von(o[0], o[1], o[2], M_PUTZ, 8, .10f); klang(TON_BRUCH_HOLZ, 100, o);
}
void band_bewegen(int vis) { if (band_ab && riss_zeit && riss_zeit < RISSZEIT) { riss_zeit += vis; if (riss_zeit > RISSZEIT) riss_zeit = RISSZEIT; band_formen(); } }
void requisiten_bauen(void)
{
	if (!ladung_e) { formen(); for (int i = 0; i < BILDER; i++) { sand_e[i] = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 2 * SANDFELDER); band_e[i] = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 2 * BANDTEILE); } }
	satz = (satz + 1) % BILDER;      /* der alte Satz wird vielleicht noch gezeichnet */
	const LvLevel *l = ab_bau.l; T3DVertPacked *v = sand_e[satz]; nsand = 0;
	for (int i = 0; i < l->sand_n; i++) {
		const LvSand *s = &l->sand[i]; int x0 = s->x0 < -12 ? -12 : s->x0, x1 = s->x1 + 1, z0 = s->z0 < -12 ? -12 : s->z0, z1 = s->z1 + 1;
		for (int z = z0; z < z1; z += 12) for (int x = x0; x < x1; x += 12) {
			if (nsand == SANDFELDER) break; int a = x + 12 > x1 ? x1 : x + 12, b = z + 12 > z1 ? z1 : z + 12;
			float p[4][3], st[4][2]; for (int c = 0; c < 4; c++) { static const uint8_t F[4] = {2, 3, 0, 1}; int k = F[c]; float X = k & 1 ? a : x, Z = k >> 1 ? b : z; p[c][0] = X; p[c][1] = 0; p[c][2] = Z; st[c][0] = (X + 12) * 16; st[c][1] = (Z + 12) * 16; }
			v = flaeche(v, p, st, 0x0C0A06FF); sand_k[nsand].a0 = x + 12; sand_k[nsand].a1 = a + 11; sand_k[nsand].b0 = z + 12; sand_k[nsand].b1 = b + 11; sand_k[nsand].stoff = SL_SAND; nsand++;
		}
	}
	/* Fliesen im Erdgeschoss, unter den Waenden durch. SL_WIRK ist in diesen Kleidern FLIESEN */
	if (FUSSHAUS) for (int i = 0; i < raum.boden_n && nsand < SANDFELDER; i++) {
		int x = raum.boden[i].x0, a = raum.boden[i].x1 + 1, z = raum.boden[i].z0, b = raum.boden[i].z1 + 1;
		float p[4][3], st[4][2]; for (int c = 0; c < 4; c++) { static const uint8_t F[4] = {2, 3, 0, 1}; int k = F[c]; float X = k & 1 ? a : x, Z = k >> 1 ? b : z; p[c][0] = X; p[c][1] = 0; p[c][2] = Z; st[c][0] = (X + 12) * 16; st[c][1] = (Z + 12) * 16; }
		v = flaeche(v, p, st, 0x040404FF); sand_k[nsand].a0 = x + 12; sand_k[nsand].a1 = a + 11; sand_k[nsand].b0 = z + 12; sand_k[nsand].b1 = b + 11; sand_k[nsand].stoff = SL_WIRK; nsand++;
	}
	band_legen(); band_formen();
}
void sand_zeichnen(const uint16_t *bodenkarte)
{
	int da = -1; for (int i = 0; i < nsand; i++) { if (sand_k[i].stoff != da) rspq_block_run(stoff_laden[0][da = sand_k[i].stoff]); karte_laden(bodenkarte, 48, sand_k[i].a0, sand_k[i].a1, sand_k[i].b0, sand_k[i].b1, 47, 47); t3d_vert_load(sand_e[satz] + i * 2, 0, 4); t3d_quad_draw_unindexed(0, 1); t3d_tri_sync(); }
}
T3DVertPacked *hammer_form(void) { return hammer_e; }
T3DVertPacked *ladung_form(void) { return ladung_e; }
void malen(const T3DVertPacked *v, int n) { for (int o = 0; o < n; o += 16) { int k = n - o > 16 ? 16 : n - o; t3d_vert_load(v + o * 2, 0, k * 4); t3d_quad_draw_unindexed(0, k); } }
void band_zeichnen(void) { if (nband) { rspq_block_run(stoff_laden[0][SL_BAND]); malen(band_e[band_satz], nband); t3d_tri_sync(); } }

/* Lage: z der Form zeigt entlang n von der Wand weg. dreh kippt um die Querachse durch den Punkt (0, dp, dz). kopf: Stiel nach oben */
static void lage(T3DMat4FP *m, const float o[3], const float n[3], float gr, float dreh, float dp, float dz, bool kopf)
{
	fm_vec3_t N = {{n[0], n[1], n[2]}}, U = fabsf(n[1]) > .9f ? (fm_vec3_t){{0, 0, 1}} : (fm_vec3_t){{0, kopf ? -1 : 1, 0}}, S; fm_vec3_cross(&S, &U, &N); fm_vec3_norm(&S, &S); fm_vec3_cross(&U, &N, &S);
	float c = fm_cosf(dreh), s = fm_sinf(dreh); T3DMat4 g; g.m[0][3] = g.m[1][3] = g.m[2][3] = 0; g.m[3][3] = 1;
	for (int i = 0; i < 3; i++) {
		float u = U.v[i] * c + N.v[i] * s, w = N.v[i] * c - U.v[i] * s;
		g.m[0][i] = S.v[i] * gr * E / FEIN; g.m[1][i] = u * gr * E / FEIN; g.m[2][i] = w * gr * E / FEIN;
		g.m[3][i] = (o[i] + (U.v[i] * dp + N.v[i] * dz - u * dp - w * dz) * gr) * E;
	}
	t3d_mat4_to_fixed_3x4(m, &g);
}
int requisiten_zeichnen(T3DMat4FP *mat, int max)
{
	int nm = 0; if (max < 14) return 0; static int blink; blink++;
	rdpq_mode_combiner(RDPQ_COMBINER_SHADE); t3d_light_set_directional(0, (uint8_t[4]){190 * sonne_stueck[0], 190 * sonne_stueck[1], 190 * sonne_stueck[2], 0}, &(fm_vec3_t){{sonne_richtung[0], sonne_richtung[1], sonne_richtung[2]}});
	for (int i = 0; i < ab.nladung; i++) {
		const AbLadung *q = &ab.ladung[i]; float o[3], n[3]; int c = q->zelle; for (int j = 0; j < 3; j++) { n[j] = N6[q->seite][j]; o[j] = (j == 0 ? c % NX : j == 1 ? c / ST_LAGE : c / NX % NZ) + .5f + n[j] * .5f; }
		lage(&mat[nm], o, n, q->zeit >= 0 && blink & 4 ? 1.12f : 1, 0, 0, 0, false); t3d_matrix_push(&mat[nm++]); malen(ladung_e, 36); t3d_matrix_pop(1);
	}
	if (ab.kugel.an) { float o[3], n[3] = {0, 0, 1}; for (int j = 0; j < 3; j++) o[j] = (ab.kugel.ort[j] - ab.kugel.v[j] * (1 - zwischen)) / 65536.f; lage(&mat[nm], o, n, 1, 0, 0, 0, false); t3d_matrix_push(&mat[nm++]); malen(kugel_e, 32); t3d_matrix_pop(1); }
	const zeiger3d_t *q = &zeiger3d;
	if (q->an) {
		if (q->nur_rahmen) {}      /* zu Fuss haelt die Hand das Werkzeug (innen.c) */
		else if (q->werkzeug == LV_HAMMER) { float o[3]; for (int j = 0; j < 3; j++) o[j] = q->ort[j] + q->n[j] * q->schwung * .5f; lage(&mat[nm], o, q->n, 1.3f * q->gross, q->schwung * .85f, -2.6f, .6f, q->oben); t3d_matrix_push(&mat[nm++]); malen(hammer_e, 24); t3d_matrix_pop(1); }
		else if (q->werkzeug == LV_LADUNG && !q->leer && blink & 8) { lage(&mat[nm], q->ort, q->n, 1, 0, 0, 0, false); t3d_matrix_push(&mat[nm++]); malen(ladung_e, 36); t3d_matrix_pop(1); }
		t3d_tri_sync(); rdpq_mode_combiner(RDPQ_COMBINER_FLAT); rdpq_set_prim_color(q->leer ? RGBA32(150, 146, 156, 255) : q->schwung > .9f ? RGBA32(255, 96, 40, 255) : RGBA32(255, 232, 80, 255));
		lage(&mat[nm], q->ort, q->n, 1, 0, 0, 0, false); t3d_matrix_push(&mat[nm++]); malen(q->nur_rahmen ? duenn_e : rahmen_e, 24); t3d_matrix_pop(1);
	}
	t3d_tri_sync(); return nm;
}
