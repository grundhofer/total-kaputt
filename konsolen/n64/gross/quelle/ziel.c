#include "ziel.h"
static const int8_t R6[6][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0}};
static void achsen(const kamera_t *k, float a[3], fm_vec3_t *v, fm_vec3_t *r, fm_vec3_t *o)
{
	float m[3]; kamera_ort(k, a, m); *v = (fm_vec3_t){{m[0] - a[0], m[1] - a[1], m[2] - a[2]}}; fm_vec3_norm(v, v);
	*r = (fm_vec3_t){{-v->v[2], 0, v->v[0]}}; fm_vec3_norm(r, r); fm_vec3_cross(o, r, v);
}
bool ziel_punkt(const kamera_t *k, const float p[3], float *x, float *y)
{
	float a[3]; fm_vec3_t v, r, o; achsen(k, a, &v, &r, &o); float t = 0, s = 0, h = 0;
	for (int i = 0; i < 3; i++) { float d = p[i] - a[i]; t += d * v.v[i]; s += d * r.v[i]; h += d * o.v[i]; }
	if (t < .3f) return false;
	*x = 160 - s / t * BILD_FX; *y = 120 - h / t * BILD_FX; return true;
}
void ziel_flaeche(int x, int y, int z, int s, float o[3], float n[3]) { int c[3] = {x, y, z}; for (int i = 0; i < 3; i++) { n[i] = R6[s][i]; o[i] = c[i] + .5f + n[i] * .5f; } }

void ziel_suchen(const kamera_t *k, float zx, float zy, treffer_t *e)
{
	float a[3]; fm_vec3_t v, r, o; achsen(k, a, &v, &r, &o); e->art = 0; e->koerper = -1; e->weg = 1e9f;
	fm_vec3_t dn; for (int i = 0; i < 3; i++) dn.v[i] = v.v[i] - r.v[i] * (zx - 160) / BILD_FX + o.v[i] * (120 - zy) / BILD_FX;
	fm_vec3_norm(&dn, &dn); const float *d = dn.v; for (int i = 0; i < 3; i++) e->d[i] = d[i];
	/* Koerper: an den Ort jedes Koerpers in dessen Raster gehen, in halben Bloecken */
	for (int i = 0; i < KOE_KOERPER; i++) {
		const KoeKoerper *q = koe_koerper(i); if (q->zustand != KOE_WACHT && q->zustand != KOE_RUHT) continue;
		float w[3], ra = q->radius / 256.f, b = 0, c = 0; for (int j = 0; j < 3; j++) { w[j] = q->pos[j] / 65536.f - a[j]; b += w[j] * d[j]; c += w[j] * w[j]; }
		if (b < 0 || c - b * b > ra * ra) continue;
		for (float t = b - ra; t < b + ra && t < e->weg; t += .4f) {
			float l[3]; int z[3]; bool da = true; for (int j = 0; j < 3; j++) l[j] = d[j] * t - w[j];
			for (int j = 0; j < 3; j++) { z[j] = (int)floorf((q->R[0][j] * l[0] + q->R[1][j] * l[1] + q->R[2][j] * l[2]) / 16384 + q->cm[j] / 1024.f); if (z[j] < q->lo[j] || z[j] > q->hi[j]) da = false; }
			if (da && koe_wem(ST_IDX(z[0], z[1], z[2])) == i + 2) { e->weg = t; e->koerper = i; e->art = 2; break; }
		}
	}
	float t[3], dt[3]; int c[3], s[3];
	for (int i = 0; i < 3; i++) { c[i] = (int)floorf(a[i]); s[i] = d[i] > 0 ? 1 : -1; dt[i] = fabsf(d[i]) < 1e-5f ? 1e9f : fabsf(1 / d[i]); t[i] = (d[i] > 0 ? c[i] + 1 - a[i] : a[i] - c[i]) * dt[i]; }
	for (int n = 0; n < 200; n++) {
		int i = t[0] < t[1] ? (t[0] < t[2] ? 0 : 2) : (t[1] < t[2] ? 1 : 2);
		for (int j = 0; j < 3; j++) e->vor[j] = c[j];
		float jetzt = t[i]; c[i] += s[i]; t[i] += dt[i]; if (jetzt > e->weg) return;
		if ((unsigned)c[0] < NX && (unsigned)c[1] < NY && (unsigned)c[2] < NZ && block[I(c[0], c[1], c[2])]) { for (int j = 0; j < 3; j++) e->z[j] = c[j]; e->koerper = -1; e->art = 1; e->weg = jetzt; e->seite = i == 0 ? (s[0] > 0 ? ST_XM : ST_XP) : i == 2 ? (s[2] > 0 ? ST_ZM : ST_ZP) : s[1] > 0 ? ST_UNTEN : ST_OBEN; return; }
		if (c[1] < 0) { if (!e->art) { e->art = 3; e->weg = jetzt; } return; }
	}
}
bool ziel_frei(const float a[3], const float b[3], bool nn)
{
	float d[3], l = 0; for (int i = 0; i < 3; i++) { d[i] = b[i] - a[i]; l += d[i] * d[i]; } int n = sqrtf(l) * 2.5f;
	for (int i = 1; i < n; i++) { float t = (float)i / n; int x = (int)floorf(a[0] + d[0] * t), y = (int)floorf(a[1] + d[1] * t), z = (int)floorf(a[2] + d[2] * t);
		if ((unsigned)x < NX && (unsigned)y < NY && (unsigned)z < NZ && block[I(x, y, z)] && (!nn || ab_bau.nachbar[ST_IDX(x, y, z)])) return false; }
	return true;
}
