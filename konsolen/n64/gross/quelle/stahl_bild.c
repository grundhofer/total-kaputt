#include "welt.h"
#include "klang.h"
#include "stahl_bild.h"
#include <malloc.h>
#include <string.h>
/* Alles hier wird je Bild aus dem Kern neu gerechnet und als farbige Vierecke ohne Textur gezeichnet: kein TMEM, eine Liste je Bild.
 * Masse der Ecken: 1/64 Block. Licht je Flaeche auf der CPU, nur Flaechen, die zur Kamera zeigen */
enum { FEIN = 64, FLAECHEN = 460 };
static T3DVertPacked *ecken[BILDER], *v; static T3DMat4FP *klein; static int nf; static const float *auge; static float hell_ = 1;
static const int8_t R6[6][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0}};
volatile int pruef_stahlflaechen; stahlziel_t stahlziel; int stahl_werkzeug; static float uhr; static int laufbild;

/* ---- Orte ---- */
static struct { float o[3], R[3][3]; int bild; } lg[KOE_KOERPER];
static void welt_punkt(int w, const float g[3], float o[3])      /* w wie koe_wem: 1 steht, sonst Koerper + 2 */
{
	if (w < 2 || stueck_wartet(w - 2)) { o[0] = g[0] + g[1] * neig_x; o[1] = g[1] * (1 - setzung); o[2] = g[2] + g[1] * neig_z; return; }
	int k = w - 2; if (lg[k].bild != laufbild) { lg[k].bild = laufbild; stueck_lage(k, lg[k].o, lg[k].R); }
	for (int j = 0; j < 3; j++) o[j] = lg[k].o[j] + lg[k].R[j][0] * g[0] + lg[k].R[j][1] * g[1] + lg[k].R[j][2] * g[2];
}
void stahl_punkt(u16 c, const float ab_[3], float o[3]) { float g[3] = {c % NX + .5f + ab_[0], c / ST_LAGE + .5f + ab_[1], c / NX % NZ + .5f + ab_[2]}; welt_punkt(koe_wem(c), g, o); }

/* ---- Vierecke ---- */
static void ecke4(const float p[4][3], uint32_t a, uint32_t b, uint32_t c, uint32_t d)      /* p: unten links, unten rechts, oben links, oben rechts */
{
	if (nf >= FLAECHEN) return; nf++;
	#define P(i) {p[i][0] * FEIN, p[i][1] * FEIN, p[i][2] * FEIN}
	v[0] = (T3DVertPacked){.posA = P(0), .posB = P(1), .rgbaA = a, .rgbaB = b}; v[1] = (T3DVertPacked){.posA = P(2), .posB = P(3), .rgbaA = c, .rgbaB = d}; v += 2;
}
static uint32_t mal(uint32_t f, float m) { int r = (f >> 24) * m, g = (f >> 16 & 255) * m, b = (f >> 8 & 255) * m; return (uint32_t)(r > 255 ? 255 : r) << 24 | (g > 255 ? 255 : g) << 16 | (b > 255 ? 255 : b) << 8 | 255; }
static uint32_t misch(uint32_t a, uint32_t b, float t) { uint32_t e = 255; for (int s = 8; s < 32; s += 8) { float x = a >> s & 255, y = b >> s & 255; e |= (uint32_t)(x + (y - x) * t) << s; } return e; }
/* Streifen zwischen zwei Punkten, immer zur Kamera gedreht. Eine Kante hell, eine dunkel: wirkt rund und hebt sich von jedem Grund ab */
static void streif(const float a[3], const float b[3], float wa, float wb, uint32_t fa, uint32_t fb)
{
	float d[3], e[3], s[3]; for (int j = 0; j < 3; j++) d[j] = b[j] - a[j], e[j] = a[j] - auge[j];
	s[0] = d[1] * e[2] - d[2] * e[1]; s[1] = d[2] * e[0] - d[0] * e[2]; s[2] = d[0] * e[1] - d[1] * e[0]; float l = s[0] * s[0] + s[1] * s[1] + s[2] * s[2]; if (l < 1e-6f) return; l = 1 / sqrtf(l); if (s[1] < 0) l = -l;
	float p[4][3]; for (int j = 0; j < 3; j++) { s[j] *= l; p[0][j] = a[j] - s[j] * wa; p[1][j] = b[j] - s[j] * wb; p[2][j] = a[j] + s[j] * wa; p[3][j] = b[j] + s[j] * wb; }
	ecke4(p, mal(fa, .42f), mal(fb, .42f), mal(fa, 1.12f), mal(fb, 1.12f));
}
static void punkt(const float o[3], float r, uint32_t f)      /* kleines Quadrat zur Kamera */
{
	float x = o[0] - auge[0], z = o[2] - auge[2], l = r / sqrtf(x * x + z * z + .01f), h[3] = {-z * l, 0, x * l}, p[4][3];
	for (int i = 0; i < 4; i++) for (int j = 0; j < 3; j++) p[i][j] = o[j] + (i & 1 ? h[j] : -h[j]) + (j == 1 ? (i & 2 ? r : -r) : 0);
	ecke4(p, f, f, f, f);
}
/* Balken von a nach b mit den halben Kanten q und r: vier Seiten, hell nach Sonne. enden: auch die Stirnseiten */
static void balken(const float a[3], const float b[3], const float q[3], const float r[3], uint32_t fa, uint32_t fb, bool enden)
{
	const float *K[2] = {q, r};
	for (int i = 0; i < 4; i++) {
		const float *n = K[i >> 1], *t = K[!(i >> 1)]; float s = i & 1 ? 1 : -1, z = 0, l = 0, so = 0; for (int j = 0; j < 3; j++) { z += n[j] * s * (auge[j] - a[j] - n[j] * s); l += n[j] * n[j]; so += n[j] * s * sonne_richtung[j]; }
		if (z <= 0) continue; so /= sqrtf(l); float m = .52f + (so > 0 ? so * .62f * hell_ : so * .10f); float p[4][3];
		for (int j = 0; j < 3; j++) { p[0][j] = a[j] + n[j] * s - t[j]; p[1][j] = b[j] + n[j] * s - t[j]; p[2][j] = a[j] + n[j] * s + t[j]; p[3][j] = b[j] + n[j] * s + t[j]; }
		uint32_t x = mal(fa, m), y = mal(fb, m); ecke4(p, x, y, x, y);
	}
	if (enden) for (int i = 0; i < 2; i++) {
		const float *o = i ? b : a, *w = i ? a : b; float z = 0, l = 0, so = 0; for (int j = 0; j < 3; j++) { float n = o[j] - w[j]; z += n * (auge[j] - o[j]); l += n * n; so += n * sonne_richtung[j]; } if (z <= 0) continue; so /= sqrtf(l); float p[4][3];
		for (int k = 0; k < 4; k++) for (int j = 0; j < 3; j++) p[k][j] = o[j] + (k & 1 ? q[j] : -q[j]) + (k & 2 ? r[j] : -r[j]); uint32_t f = mal(i ? fb : fa, .52f + (so > 0 ? so * .62f * hell_ : 0)); ecke4(p, f, f, f, f);
	}
}
static void kiste(float x, float y, float z, float hx, float hy, float hz, uint32_t f) { balken((float[3]){x - hx, y, z}, (float[3]){x + hx, y, z}, (float[3]){0, hy, 0}, (float[3]){0, 0, hz}, f, f, true); }

/* ---- Stahlbloecke als Doppel-T-Profile. Eine Zelle gehoert zur Stuetze (0) und/oder zu Balken laengs x (1) oder z (2). Gleiche Zellen hintereinander werden ein Stueck ---- */
static uint8_t laengs[ST_ZELLEN]; static u16 sz[400]; static int nsz; static const int16_t DA[3] = {ST_LAGE, 1, NX};
static uint32_t lastfarbe(int last) { return last < 77 ? 0x3C9C50FF : last < 115 ? 0xF0C020FF : laufbild & 8 ? 0xFF5838FF : 0xE02818FF; }
static void profil(int c, int n, int ax, int w)
{
	float g[3] = {c % NX + .5f, c / ST_LAGE + .5f, c / NX % NZ + .5f}, h[3] = {g[0], g[1], g[2]}, a[3], b[3], t[3], u[3], q[3], r[3]; static const uint8_t A[3] = {1, 0, 2}, U[3] = {0, 1, 1}, V[3] = {2, 2, 0};
	int i = A[ax]; g[i] -= .5f; h[i] += n - .5f; welt_punkt(w, g, a); welt_punkt(w, h, b); float gu[3] = {g[0], g[1], g[2]}, gv[3] = {g[0], g[1], g[2]}; gu[U[ax]] += 1; gv[V[ax]] += 1; welt_punkt(w, gu, t); welt_punkt(w, gv, u); for (int j = 0; j < 3; j++) q[j] = t[j] - a[j], r[j] = u[j] - a[j];
	/* q: quer zu den Flanschen, r: laengs der Flansche */
	int e = c + DA[ax] * (n - 1); uint32_t fa = 0x7488A4FF, fb = fa; hell_ = w < 2 ? (sonne_bei(c % NX, c / ST_LAGE, c / NX % NZ) + sonne_bei(e % NX, e / ST_LAGE, e / NX % NZ)) / 16.f : 1;
	if (licht_modus == 1 && w == 1) { fa = lastfarbe(st_last(c)); fb = lastfarbe(st_last(e)); hell_ = 1; } else if (licht_modus == 2) fa = fb = 0xE8D890FF;
	/* Drei Leisten: Flansch, Flansch, Steg dazwischen. q und r haben Laenge 1, darum reichen je zwei Abstaende des Auges und je Richtung eine Helligkeit. Die Schmalseiten des Stegs stecken in den Flanschen */
	float s = ax ? .20f : .24f, eq = 0, er = 0, lq = 0, lr = 0; for (int j = 0; j < 3; j++) { float e = auge[j] - a[j]; eq += e * q[j]; er += e * r[j]; lq += q[j] * sonne_richtung[j]; lr += r[j] * sonne_richtung[j]; }
	float m[4] = {-lq, lq, -lr, lr}; for (int f = 0; f < 4; f++) m[f] = .52f + (m[f] > 0 ? m[f] * .62f * hell_ : m[f] * .10f);
	for (int t_ = -1; t_ < 2; t_++) for (int f = t_ ? 0 : 2; f < 4; f++) {
		float mq = t_ * s, hq = t_ ? .055f : s - .05f, hr = t_ ? .27f : .05f, vz = f & 1 ? 1 : -1; if (f < 2 ? (eq - mq) * vz <= hq : er * vz <= hr) continue;
		float q0, q1, r0, r1; if (f < 2) { q0 = q1 = mq + vz * hq; r0 = -hr; r1 = hr; } else { q0 = mq - hq; q1 = mq + hq; r0 = r1 = vz * hr; }
		float p[4][3]; for (int j = 0; j < 3; j++) { float x = q[j] * q0 + r[j] * r0, y = q[j] * q1 + r[j] * r1; p[0][j] = a[j] + x; p[1][j] = b[j] + x; p[2][j] = a[j] + y; p[3][j] = b[j] + y; }
		uint32_t x = mal(fa, t_ ? m[f] : m[f] * .62f), y = fa == fb ? x : mal(fb, t_ ? m[f] : m[f] * .62f); ecke4(p, x, y, x, y);
	}
}
static void profile(void)
{
	int max = licht_modus == 1 ? 2 : 6;
	for (int i = 0; i < nsz; i++) {
		int c = sz[i], w = koe_wem(c); if (!w) continue;
		for (int ax = 0; ax < 3; ax++) if (laengs[c] >> ax & 1) {
			int stelle = ax == 0 ? c / ST_LAGE : ax == 1 ? c % NX : c / NX % NZ, vor = c - DA[ax]; bool erste = !stelle || !(laengs[vor] >> ax & 1) || koe_wem(vor) != w; if (!erste && stelle % max) continue;
			int n = 1; while ((stelle + n) % max && stelle + n < (ax == 0 ? NY : NX) && laengs[c + DA[ax] * n] >> ax & 1 && koe_wem(c + DA[ax] * n) == w) n++;
			profil(c, n, ax, w);
		}
	}
	hell_ = 1;
}

/* ---- Streben und Haenger. Der Kern kennt nur heile zwischen stehenden Teilen; was gekappt oder gerissen ist oder mit einem Stueck faellt, merkt sich das Bild ---- */
enum { ST_HEIL, ST_AB, ST_FORT };
static struct { uint8_t zu, knick; float t, glut, wackeln; } sb[ST_STAEBE];
static void stab_enden(int nr, const LvStab *q, const StStab *t, float a[3], float b[3])
{
	static const float M[3] = {0, 0, 0}; u16 ca = t ? t->a : ST_IDX(q->x0, q->y0, q->z0), cb = t ? t->b : ST_IDX(q->x1, q->y1, q->z1); (void)nr;
	stahl_punkt(ca, M, a); if (t ? t->zu & ST_S_FUSS : !ab_bau.stoff[cb]) stahl_punkt(ca, (float[3]){cb % NX - ca % NX, .0f - ca / ST_LAGE - .5f, cb / NX % NZ - ca / NX % NZ}, b); else stahl_punkt(cb, M, b);
}
/* Eine Strebe ohne Kraft ist nicht nutzlos: sie teilt die Knicklaenge der Stahlstuetze (kern/src/stahl.h, KNICK / Laenge^2). Hier nur nachgerechnet, fuer die Lastansicht:
 * die Last der Stuetze aus st_last (Druckfestigkeit 500 Blockgewichte), die freie Laenge zwischen zwei Geschossen */
static uint8_t verband[ST_STAEBE];
static bool halt(int c, int r) { int s = r ? NX : 1, a = st_zelle(c + s), b = st_zelle(c - s); return (a && a != ST_GLAS) || (b && b != ST_GLAS); }
static int verband_rechnen(const StStab *q)
{
	int best = 0, r = q->dz != 0; if (q->art != ST_STREBE) return 0; for (int e = 0; e < 2; e++) {
		int c = e ? q->b : q->a, u = c, o = c, last = 255; if (st_zelle(c) != ST_STAHL || koe_wem(c) != 1 || halt(c, r)) continue;
		while (u >= ST_LAGE && st_zelle(u - ST_LAGE) == ST_STAHL && !halt(u - ST_LAGE, r)) u -= ST_LAGE;
		while (o + ST_LAGE < ST_ZELLEN && st_zelle(o + ST_LAGE) == ST_STAHL && !halt(o + ST_LAGE, r)) o += ST_LAGE;
		for (int k = u; k <= o; k += ST_LAGE) if (st_last(k) < last) last = st_last(k); int l = (o - u) / ST_LAGE + 1, p = l < 5 ? 0 : (last * 2 + 1) * 500 * l * l / (256 * 2048 / 100); if (p > best) best = p;
	}
	return best > 255 ? 255 : best;
}
int stahl_verband(int nr) { return verband[nr]; }
static void zwischen3(const float a[3], const float b[3], float t, float o[3]) { for (int j = 0; j < 3; j++) o[j] = a[j] + (b[j] - a[j]) * t; }
static uint32_t glutfarbe(float g) { return g > .66f ? misch(0xFFB040FF, 0xFFF8D8FF, (g - .66f) * 3) : g > .33f ? misch(0xE04010FF, 0xFFB040FF, (g - .33f) * 3) : misch(0x4C4448FF, 0xE04010FF, g * 3); }
static void stumpf(const float a[3], const float b[3], float w, uint32_t f, float glut)      /* Rest eines Stabs: b ist die gluehende Schnittkante */
{
	float m[3]; float l = sqrtf((b[0] - a[0]) * (b[0] - a[0]) + (b[1] - a[1]) * (b[1] - a[1]) + (b[2] - a[2]) * (b[2] - a[2])), k = l > .7f ? 1 - .55f / l : .2f; zwischen3(a, b, k, m); streif(a, m, w, w, f, f); if (glut > .02f) streif(m, b, w, w * 1.25f, misch(f, glutfarbe(glut), .3f), glutfarbe(glut)); else streif(m, b, w, w, f, f);
}
static void staebe(void)
{
	const LvLevel *l = ab_bau.l; const bool last = licht_modus == 1;
	for (int i = 0; i < ST_STAEBE; i++) {
		const StStab *t = st_stab_lesen(i); const LvStab *q = i < l->stab_n ? &l->stab[i] : NULL; float a[3], b[3], m[3];
		if (t && t->art == ST_STUETZE) {      /* gestellte Stuetze: Rohr mit Fuss- und Kopfplatte */
			stab_enden(i, q, t, a, b); a[1] -= .5f; if (!(t->zu & ST_S_FUSS)) b[1] += .5f; uint32_t f = last ? lastfarbe(t->last) : 0xF4BC2CFF; streif(b, a, .13f, .13f, f, f); zwischen3(b, a, .5f, m); float n[3] = {m[0], m[1] + .22f, m[2]}; streif(m, n, .19f, .19f, 0x505460FF, 0x505460FF);
			kiste(b[0], b[1] + .06f, b[2], .34f, .06f, .34f, last ? f : 0x9096A8FF); kiste(a[0], a[1] - .06f, a[2], .40f, .06f, .40f, last ? f : 0x9096A8FF); continue;
		}
		if (!q || sb[i].zu == ST_FORT) continue; u16 ca = ST_IDX(q->x0, q->y0, q->z0), cb = ST_IDX(q->x1, q->y1, q->z1); int wa = koe_wem(ca), wb = koe_wem(cb); float w = q->art == ST_ZUGSTAB ? .085f : .115f; uint32_t f = q->art == ST_ZUGSTAB ? 0xC8CCD8FF : 0xA4B2C8FF;
		if (!t && sb[i].zu == ST_HEIL && (wa < 2 || wa != wb)) { if (ab_bau.stoff[cb] && wa && wb) sb[i].zu = ST_AB, sb[i].t = .5f; else sb[i].zu = ST_FORT; }      /* ohne Meldung verschwunden: Knoten weg oder Teile auseinander */
		stab_enden(i, q, NULL, a, b); bool gezielt = stahl_werkzeug == LV_BRENNER && stahlziel.art == SZ_STAB && stahlziel.nr == i;
		if (sb[i].zu == ST_AB) {      /* zwei Stummel, jeder haengt an seinem Ende */
			float x[3], y[3]; zwischen3(a, b, sb[i].t - .05f, x); zwischen3(a, b, sb[i].t + .05f, y);
			if (last) f = 0x787C84FF; if (wa && wa == wb) { stumpf(a, x, w, f, sb[i].glut); stumpf(b, y, w, f, sb[i].glut); }
			else { float r[3] = {q->x1 - q->x0, (float)q->y1 - q->y0, q->z1 - q->z0}, g[3]; for (int j = 0; j < 3; j++) g[j] = r[j] * (sb[i].t - .05f); if (wa) { stahl_punkt(ca, g, x); stumpf(a, x, w, f, sb[i].glut); } for (int j = 0; j < 3; j++) g[j] = -r[j] * (.95f - sb[i].t); if (wb) { stahl_punkt(cb, g, y); stumpf(b, y, w, f, sb[i].glut); } }
			continue;
		}
		int kraft = t ? abs(t->n) : 0; if (last && t) { bool leer = kraft < 4 && t->last < 6; bool h = verband[i] >= 100; f = leer ? h ? 0x48A8FFFF : 0x8C9498FF : lastfarbe(t->last); w = leer ? h ? .09f : .06f : .10f + .13f * (t->last > 128 ? 128 : t->last) / 128; }
		if (gezielt) { f = licht_modus == 1 ? laufbild & 8 ? 0xFFFFFFFF : 0xD0D8E8FF : laufbild & 8 ? 0xFFF0A0FF : 0xFFD040FF; w += .05f; }
		if (sb[i].knick || (t && t->zu & ST_S_GEKNICKT)) {      /* ausgeknickt: Bogen zur Seite */
			float s[3] = {-(b[2] - a[2]), 0, b[0] - a[0]}, k = .16f * sb[i].knick / 12.f; if (!sb[i].knick) sb[i].knick = 12; float x[3], y[3]; zwischen3(a, b, .3f, x); zwischen3(a, b, .7f, y); for (int j = 0; j < 3; j++) x[j] += s[j] * k, y[j] += s[j] * k; x[1] -= k * 2; y[1] -= k * 2; streif(a, x, w, w, f, f); streif(x, y, w, w, f, f); streif(y, b, w, w, f, f);
		} else if (sb[i].wackeln > .02f) { float s = fm_sinf(uhr * 1.9f) * sb[i].wackeln; zwischen3(a, b, .5f, m); m[1] += s; streif(a, m, w, w, f, f); streif(m, b, w, w, f, f); }      /* schwingt nach, wenn nebenan einer reisst */
		else streif(a, b, w, w, f, f);
		/* Lastansicht: Punkte laufen bei Zug von der Mitte nach aussen, bei Druck von aussen zur Mitte, schneller unter hoher Last */
		if (last && kraft >= 4) { float u = uhr * (.012f + t->last * .00012f); u -= (int)u; float x = t->n < 0 ? .5f + u * .45f : .95f - u * .45f; float o[3]; for (int h = 0; h < 2; h++) { zwischen3(a, b, h ? 1 - x : x, o); for (int j = 0; j < 3; j++) o[j] += (auge[j] - o[j]) * .012f; punkt(o, .13f, 0xFFFFFFFF); } }
		if (t && t->schnitt) { float g = ab.stahl.brennt == 1 && ab.stahl.ziel == i ? .75f + .25f * fm_sinf(uhr * 2.3f) : sb[i].glut, L = .30f + t->schnitt * .0016f, dl = sqrtf((b[0] - a[0]) * (b[0] - a[0]) + (b[1] - a[1]) * (b[1] - a[1]) + (b[2] - a[2]) * (b[2] - a[2])); float x[3], y[3]; zwischen3(a, b, sb[i].t - L / dl, x); zwischen3(a, b, sb[i].t + L / dl, y); zwischen3(a, b, sb[i].t, m); for (int j = 0; j < 3; j++) { float n = (auge[j] - m[j]) * .008f; x[j] += n; y[j] += n; m[j] += n; } uint32_t h = glutfarbe(g); streif(x, m, w * .9f, w * 1.35f, misch(f, h, .25f), h); streif(m, y, w * 1.35f, w * .9f, h, misch(f, h, .25f)); }
	}
}

/* ---- Brenner am Stahlblock: gluehendes Band ---- */
static struct { u16 c; float g, n; } band_[4];
static void baender(void)
{
	for (int i = 0; i < 4; i++) if (band_[i].g > .02f && koe_wem(band_[i].c)) {
		int c = band_[i].c, ax = laengs[c] & 1 ? 0 : laengs[c] & 2 ? 1 : 2; float h = .05f + .10f * band_[i].n, x[3] = {0, 0, 0}, y[3] = {0, 0, 0}, a[3], b[3]; int j = ax == 0 ? 1 : ax == 1 ? 0 : 2; x[j] = -h; y[j] = h; stahl_punkt(c, x, a); stahl_punkt(c, y, b);
		float q[3] = {0, 0, 0}, r[3] = {0, 0, 0}; if (ax == 0) { q[0] = .32f; r[2] = .30f; } else if (ax == 1) { q[1] = .29f; r[2] = .30f; } else { q[1] = .29f; r[0] = .30f; } uint32_t f = glutfarbe(band_[i].g); balken(a, b, q, r, mal(f, 1.7f), mal(f, 1.7f), true);
	}
}
void stahl_brennpunkt(float o[3])
{
	if (ab.stahl.brennt == 1) { float a[3], b[3]; int nr = ab.stahl.ziel; const StStab *t = st_stab_lesen(nr); stab_enden(nr, nr < ab_bau.l->stab_n ? &ab_bau.l->stab[nr] : NULL, t, a, b); zwischen3(a, b, sb[nr].t, o); }
	else for (int j = 0; j < 3; j++) o[j] = stahlziel.ort[j];
}
bool stahl_glut(void) { return ab.stahl.brennt; }

/* ---- Seil und Winde ---- */
static void seil_kurve(const float a[3], const float b[3], float durch, float w, uint32_t f, int teile, float zittern)
{
	float x[3] = {a[0], a[1], a[2]}; for (int i = 1; i <= teile; i++) { float t = (float)i / teile, y[3]; zwischen3(a, b, t, y); y[1] -= durch * 4 * t * (1 - t); if (zittern > 0) y[1] += fm_sinf(uhr * 2.1f + i * 1.7f) * zittern * 4 * t * (1 - t); if (y[1] < .06f) y[1] = .06f; streif(x, y, w, w, f, f); for (int j = 0; j < 3; j++) x[j] = y[j]; }
}
static float zug_bild, winde_dreh;
static void winde(const float o[3], int r, uint32_t gelb, float dreh)      /* Raupenwinde: Wanne, Trommel, Haube */
{
	bool x = r < 2; float s = r & 1 ? 1 : -1, q[3] = {x ? s : 0, 0, x ? 0 : s}; float hl = .95f, hb = .75f;
	kiste(o[0] + q[0] * .5f, .22f, o[2] + q[2] * .5f, x ? hl : hb, .22f, x ? hb : hl, 0x3C3A44FF); kiste(o[0] + q[0] * .95f, .75f, o[2] + q[2] * .95f, x ? .45f : .6f, .32f, x ? .6f : .45f, gelb); kiste(o[0] + q[0] * 1.05f, 1.25f, o[2] + q[2] * 1.05f, x ? .28f : .4f, .2f, x ? .4f : .28f, 0x6890A8FF);
	float a[3] = {o[0] + (x ? 0 : -.55f), .62f, o[2] + (x ? -.55f : 0)}, b[3] = {o[0] + (x ? 0 : .55f), .62f, o[2] + (x ? .55f : 0)}, c = fm_cosf(dreh) * .26f, n = fm_sinf(dreh) * .26f; balken(a, b, (float[3]){x ? c : 0, n, x ? 0 : c}, (float[3]){x ? -n : 0, c, x ? 0 : -n}, 0xD8B878FF, 0xB08850FF, true);
}
static void seil(void)
{
	const AbStahl *s = &ab.stahl; bool plan = !s->seil && stahl_werkzeug == LV_SEIL && stahlziel.art == SZ_ZELLE && ab_rest(LV_SEIL); if (!s->seil && !plan) return;
	u16 c = plan ? stahlziel.zelle : s->seil_c; int r = plan ? stahlziel.r : s->seil_r; float a[3], w[3] = {c % NX + .5f + R6[r][0] * AS_WEIT, .62f, c / NX % NZ + .5f + R6[r][2] * AS_WEIT}; stahl_punkt(c, (float[3]){R6[r][0] * .5f, 0, R6[r][2] * .5f}, a);
	if (plan) { if ((laufbild & 15) > 11) return; for (int i = 0; i < 8; i++) { float x[3], y[3]; zwischen3(a, w, i / 8.f + .03f, x); zwischen3(a, w, i / 8.f + .09f, y); streif(x, y, .06f, .06f, 0xFFE070FF, 0xFFE070FF); } winde(w, r, 0xF8D860FF, 0); return; }
	float z = zug_bild / AS_WINDE_VOLL, frei = 1 - z; uint32_t f = z < .6f ? misch(0xE8C070FF, 0xFFC040FF, z * 1.6f) : misch(0xFFC040FF, 0xFF5030FF, (z - .6f) * 2.5f);
	seil_kurve(a, w, .06f + 2.4f * frei * frei * frei, .085f, f, 8, s->winde ? .03f + z * .05f : z * .012f); winde(w, r, 0xF0B428FF, winde_dreh);
	/* Schlinge um den Block */
	float h = .56f; for (int i = 0; i < 4; i++) { static const int8_t K[5][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1}}; float x[3], y[3]; stahl_punkt(c, (float[3]){K[i][0] * h, 0, K[i][1] * h}, x); stahl_punkt(c, (float[3]){K[i + 1][0] * h, 0, K[i + 1][1] * h}, y); streif(x, y, .07f, .07f, f, f); }
}
static void stuetze_plan(void)
{
	if (stahl_werkzeug != LV_STUETZE || stahlziel.art != SZ_ZELLE || (laufbild & 15) > 11) return; int u; u16 c = stahl_fuss(stahlziel.zelle, &u); if (u < 0 || stahl_stuetze_an(c) >= 0 || !ab_rest(LV_STUETZE)) return;
	float x = c % NX + .5f, z = c / NX % NZ + .5f, oben = c / ST_LAGE, unten = u + (st_zelle(ST_IDX(c % NX, u, c / NX % NZ)) ? 1 : 0); float a[3] = {x, oben, z}, b[3] = {x, unten, z}; streif(b, a, .12f, .12f, 0xFFE070FF, 0xFFE070FF); kiste(x, unten + .06f, z, .34f, .06f, .34f, 0xFFE070FF);
}

/* ---- Kran und Birne ---- */
static float kran_da, kran_quer; static AbBirne kran_b;
static void kugel(const float o[3], float r)
{
	for (int j = 0; j < 4; j++) for (int i = 0; i < 8; i++) {
		float p[4][3], n[3] = {0, 0, 0}, z = 0, so = 0; for (int c = 0; c < 4; c++) { float w = (i + (c & 1)) * .785398f, h = (j + (c >> 1)) * .785398f - 1.570796f; float q[3] = {fm_cosf(h) * fm_cosf(w), fm_sinf(h), fm_cosf(h) * fm_sinf(w)}; for (int k = 0; k < 3; k++) { p[c][k] = o[k] + q[k] * r; n[k] += q[k] * .25f; } }
		for (int k = 0; k < 3; k++) { z += n[k] * (auge[k] - o[k] - n[k] * r); so += n[k] * sonne_richtung[k]; } if (z <= 0) continue; uint32_t f = mal(0x707888FF, .45f + (so > 0 ? so * so * 1.5f : 0)); ecke4(p, f, f, f, f);
	}
}
static void birne_welt(const AbBirne *b, s32 s, s32 y, float o[3]) { s32 q[3]; birne_ort(b, s, y, q); for (int j = 0; j < 3; j++) o[j] = q[j] * (1.f / 65536); }
static void kran(void)
{
	const AbBirne *b = ab.stahl.b.phase ? &ab.stahl.b : &kran_b; if (kran_da < .02f) return; float weg = 1 - kran_da; weg *= weg;
	int r = b->r; bool x = r < 2; if (kran_da < .12f || !kran_quer) kran_quer = (x ? auge[2] - b->zelle / NX % NZ : auge[0] - b->zelle % NX) > 0 ? -7.5f : 7.5f;
	float n[3] = {R6[r][0], 0, R6[r][2]}, spitze[3], o[3], v1 = 1 - zwischen; birne_welt(b, b->p, b->h, spitze); birne_welt(b, b->s - (b->phase == BP_KEINE ? 0 : b->vs) * v1, b->y - (b->phase == BP_KEINE ? 0 : b->vy) * v1, o);
	if (o[1] < .62f) o[1] = .62f;
	/* Der Wagen steht seitlich vor dem Haus, auf der Seite, die der Kamera fern ist: der Mast soll das Ziel nicht verdecken. Beim Kommen und Gehen hebt sich der Ausleger aus dem Bild */
	float quer = kran_quer, f[3] = {spitze[0] + n[0] * 3 + (x ? 0 : quer), 0, spitze[2] + n[2] * 3 + (x ? quer : 0)}; for (int j = 0; j < 3; j++) { spitze[j] += n[j] * weg * 14 + (j == 1 ? weg * 6 : 0); o[j] += n[j] * weg * 14 + (j == 1 ? weg * 9 : 0); f[j] += n[j] * weg * 18; }
	kiste(f[0], .4f, f[2], 1.5f, .4f, 1.1f, 0x3C3A44FF); kiste(f[0], 1.35f, f[2], 1.2f, .55f, 1.0f, 0xF0B428FF); kiste(f[0] + .2f, 2.3f, f[2], .6f, .4f, .7f, 0x6890A8FF);
	/* Gittermast: zwei Gurte und Fuellstaebe */
	float u[3] = {f[0], 1.9f, f[2]}, ob[3] = {spitze[0], spitze[1] + .15f, spitze[2]}, a[3], c[3], alt[3]; float q[3] = {x ? 0 : .34f, .34f, x ? .34f : 0}; const uint32_t G = 0xF4B828FF;
	for (int h = -1; h < 2; h += 2) { for (int j = 0; j < 3; j++) { a[j] = u[j] + q[j] * h; c[j] = ob[j] + q[j] * h * .35f; } streif(a, c, .075f, .055f, G, G); }
	for (int i = 0; i <= 9; i++) { float t = i / 9.f, h = (i & 1 ? -1 : 1) * (1 - .65f * t); for (int j = 0; j < 3; j++) a[j] = u[j] + (ob[j] - u[j]) * t + q[j] * h; if (i) streif(alt, a, .045f, .045f, 0xD89818FF, 0xD89818FF); for (int j = 0; j < 3; j++) alt[j] = a[j]; }
	/* Tragseil: straff, solange sie schwingt; laeuft beim Flug durchhaengend von der Trommel */
	float haken[3] = {o[0], o[1] + .66f, o[2]}; float locker = b->phase == BP_FLIEGT || b->phase == BP_LIEGT ? 1.1f : 0; if (locker > 0) seil_kurve(spitze, haken, locker, .05f, 0xE0DCD0FF, 6, 0); else { float d[3], l = 0; for (int j = 0; j < 3; j++) d[j] = spitze[j] - o[j], l += d[j] * d[j]; l = .66f / sqrtf(l + .01f); for (int j = 0; j < 3; j++) haken[j] = o[j] + d[j] * l; streif(spitze, haken, .05f, .05f, 0xE0DCD0FF, 0xE0DCD0FF); }
	kugel(o, .66f);
}
int stahl_schatten(float (*pk)[4], int n, int max)
{
	if (kran_da > .3f && n < max) { const AbBirne *b = ab.stahl.b.phase ? &ab.stahl.b : &kran_b; birne_welt(b, b->s, b->y, pk[n]); pk[n++][3] = .8f; }
	return n;
}

/* ---- Ablauf ---- */
void stahl_bild_neu(void)
{
	memset(sb, 0, sizeof sb); memset(band_, 0, sizeof band_); memset(laengs, 0, sizeof laengs); nsz = 0; kran_da = 0; zug_bild = ab.stahl.zug; stahlziel.art = SZ_NICHTS;
	const u8 *f = ab_bau.stoff; for (int i = 0; i < ab_bau.nh && nsz < 400; i++) {
		int c = ab_bau.hz[i], x = c % NX, z = c / NX % NZ, y = c / ST_LAGE; if (f[c] != ST_STAHL) continue; sz[nsz++] = c; int m = 0;
		if (!y || f[c - ST_LAGE] == ST_STAHL || (y < NY - 1 && f[c + ST_LAGE] == ST_STAHL)) m |= 1; if ((x && f[c - 1] == ST_STAHL) || (x < NX - 1 && f[c + 1] == ST_STAHL)) m |= 2; if ((z && f[c - NX] == ST_STAHL) || (z < NZ - 1 && f[c + NX] == ST_STAHL)) m |= 4; laengs[c] = m ? m : 1;
	}
	/* nach Zug zurueck oder mitten im Spiel: was dem Kern fehlt, ist schon gekappt */
	for (int i = 0; i < ab_bau.l->stab_n; i++) { sb[i].t = .5f; if (!st_stab_lesen(i)) sb[i].zu = ST_AB; }
	if (!ecken[0] && (ab_bau.l->stab_n || stahl_hat(LV_BRENNER) || stahl_hat(LV_SEIL) || stahl_hat(LV_STUETZE) || stahl_hat(LV_BIRNE))) for (int i = 0; i < BILDER; i++) { ecken[i] = memalign(16, sizeof(T3DVertPacked) * 2 * FLAECHEN); assertf(ecken[i], "Speicher fuer den Stahlbau"); }
	if (!klein) { klein = malloc_uncached(sizeof(T3DMat4FP)); t3d_mat4fp_from_srt_euler(klein, (float[3]){(float)E / FEIN, (float)E / FEIN, (float)E / FEIN}, (float[3]){0}, (float[3]){0}); }
}
void stahl_bild_weg(void) { for (int i = 0; i < BILDER; i++) { free(ecken[i]); ecken[i] = NULL; } }      /* 88 KB, nur fuer Haeuser mit Stahlwerkzeug */
void m_schnitt(u8 nr) { sb[nr].zu = ST_AB; sb[nr].glut = 1; float o[3], a[3], b[3]; stab_enden(nr, &ab_bau.l->stab[nr], NULL, a, b); zwischen3(a, b, sb[nr].t, o); funken(o[0], o[1], o[2], 22, .22f); klang(TON_HAMMER_BETON, 110, o); beben += .12f; stoesse += 2; for (int i = 0; i < ST_STAEBE; i++) if (i != nr) sb[i].wackeln = .10f; }
void stahl_bild_ereignis(const StEreignis *e)
{
	if (e->art != ST_E_STAB_REISST && e->art != ST_E_STAB_KNICKT) return; int i = e->wert; if (i >= ab_bau.l->stab_n) return; float a[3], b[3], o[3]; stab_enden(i, &ab_bau.l->stab[i], NULL, a, b);
	if (e->art == ST_E_STAB_KNICKT) { sb[i].knick = 1; zwischen3(a, b, .5f, o); klang(TON_AECHZEN_3, 127, o); klang(TON_HAMMER_BETON, 90, o); splitter_von(o[0], o[1], o[2], M_BETON, 4, .08f); beben += .15f; stoesse += 3; ruck = 2; return; }
	/* reisst: Knall wie ein Schuss, Funken, die Enden schnellen zurueck, alle anderen zittern */
	sb[i].zu = ST_AB; sb[i].t = .35f + (zufall() & 255) * (.3f / 255); sb[i].glut = .45f; zwischen3(a, b, sb[i].t, o); funken(o[0], o[1], o[2], 18, .34f); klang(TON_KANONE, 118, o); klang(TON_BRUCH_BETON, 100, o); beben += .4f; if (beben > 1) beben = 1; stoesse += 5; ruck = 3; for (int j = 0; j < ST_STAEBE; j++) if (j != i) sb[j].wackeln = .22f;
}
void stahl_bewegen(int schritte)
{
	const AbStahl *s = &ab.stahl; uhr += .5f; laufbild++; { int i = laufbild % ST_STAEBE; const StStab *t = st_stab_lesen(i); verband[i] = t ? verband_rechnen(t) : 0; } zug_bild += (s->zug - zug_bild) * .2f; if (s->winde && s->zug < AS_WINDE_VOLL) winde_dreh += .22f;
	for (int i = 0; i < ST_STAEBE; i++) { if (sb[i].knick && sb[i].knick < 12) sb[i].knick++; if (schritte) { sb[i].glut *= .982f; sb[i].wackeln *= .90f; } }
	for (int i = 0; i < 4; i++) if (schritte) band_[i].g *= .985f;
	if (s->brennt == 1) { const StStab *t = st_stab_lesen(s->ziel); if (stahlziel.art == SZ_STAB && stahlziel.nr == s->ziel && t && t->schnitt < 20) sb[s->ziel].t = stahlziel.t; sb[s->ziel].glut = 1; }
	if (s->brennt == 2) { int n = 0; for (int i = 0; i < 4; i++) { if (band_[i].c == s->ziel && band_[i].g > 0) { n = i; break; } if (band_[i].g < band_[n].g) n = i; } if (band_[n].c != s->ziel || band_[n].g <= 0) band_[n] = (typeof(band_[0])){s->ziel, .2f, 0}; band_[n].g += (.95f - band_[n].g) * .05f; band_[n].n += (1 - band_[n].n) * .004f; }
	if (s->brennt && schritte) { float o[3]; stahl_brennpunkt(o); funken(o[0], o[1], o[2], 2, .13f); if (laufbild % 5 == 0) rauch(o[0], o[1] + .3f, o[2], .35f, .05f); if (laufbild % 24 == 0) klang(TON_RIESELN, 60, o); }
	/* Der Kran kommt, wenn die Birne gewaehlt ist, und faehrt zum Ziel */
	bool da = s->b.phase || (stahl_werkzeug == LV_BIRNE && ab_rest(LV_BIRNE)); kran_da += ((da ? 1 : 0) - kran_da) * (da ? .10f : .06f);
	if (!s->b.phase && stahl_werkzeug == LV_BIRNE && stahlziel.art == SZ_ZELLE && stahlziel.r <= ST_ZP && stahl_birne_platz(stahlziel.zelle, stahlziel.r)) { AbBirne b = {.zelle = stahlziel.zelle, .r = stahlziel.r}; s32 tief = (stahlziel.zelle / ST_LAGE) * 65536 + 32768; if (tief < 78000) tief = 78000; b.p = b.p0 = b.s = BI_VOR; b.h = tief + BI_SEIL; b.y = tief; if (b.r != kran_b.r) kran_da *= .3f; kran_b = b; }
	if (s->b.phase) { kran_b = s->b; kran_b.phase = BP_KEINE; kran_b.s = kran_b.p = kran_b.p0; kran_b.y = kran_b.h - BI_SEIL; kran_b.vs = kran_b.vy = 0; }
}
MESS_PLATZ(stahl);
void stahl_zeichnen(const float a[3], int p)
{
	pruef_stahlflaechen = 0; if (!ecken[0]) return; MESS_AN(stahl); auge = a; v = ecken[p]; nf = 0; profile(); staebe(); baender(); seil(); stuetze_plan(); kran();
	if (ab.stahl.brennt) { float o[3]; stahl_brennpunkt(o); for (int j = 0; j < 3; j++) o[j] += (a[j] - o[j]) * .02f; punkt(o, .20f + .07f * fm_sinf(uhr * 5), 0x70B8FFFF); for (int j = 0; j < 3; j++) o[j] += (a[j] - o[j]) * .004f; punkt(o, .11f + .04f * fm_sinf(uhr * 7), 0xFFFFF0FF); }
	pruef_stahlflaechen = nf; if (!nf) { MESS_AUS(stahl); return; } data_cache_hit_writeback(ecken[p], nf * 2 * sizeof(T3DVertPacked));
	rdpq_sync_pipe(); rdpq_mode_combiner(RDPQ_COMBINER_SHADE); rdpq_mode_zbuf(true, true); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_DEPTH | T3D_FLAG_NO_LIGHT); t3d_matrix_push(klein);
	for (int o = 0; o < nf; o += 16) { int n = nf - o > 16 ? 16 : nf - o; t3d_vert_load(ecken[p] + o * 2, 0, n * 4); t3d_quad_draw_unindexed(0, n); } t3d_tri_sync(); t3d_matrix_pop(1); MESS_AUS(stahl);
}
