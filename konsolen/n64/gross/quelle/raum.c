#include "raum.h"
#include <math.h>
#include <string.h>
raum_t raum; static const HausBau *B;
static bool H(int x, int y, int z) { return (unsigned)x < ST_NX && (unsigned)y < ST_NY && (unsigned)z < ST_NZ && B->stoff[ST_IDX(x, y, z)] && !B->nachbar[ST_IDX(x, y, z)]; }
static bool voll(int x, int y, int z) { return y < 0 || ((unsigned)x < ST_NX && (unsigned)y < ST_NY && (unsigned)z < ST_NZ && B->stoff[ST_IDX(x, y, z)]); }
static int R(int x, int y, int z) { return (unsigned)x < ST_NX && (unsigned)y < ST_NY && (unsigned)z < ST_NZ ? raum.von[ST_IDX(x, y, z)] : 0; }
static const s8 V[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
static int bis(int x, int y, int z, int r) { for (int n = 1; n < 24; n++) { x += V[r][0]; z += V[r][1]; if ((unsigned)x >= ST_NX || (unsigned)z >= ST_NZ) return 0; if (H(x, y, z)) return n; } return 0; }      /* so weit bis zum ersten Block, 0 = freie Sicht nach draussen */
void raum_leer(void) { memset(&raum, 0, sizeof raum); }

/* Treppe: beginnt am Boden, jede Stufe aus Holz liegt einen Block weiter und einen hoeher, mindestens drei. Die Figur geht darauf wie auf einer Schraege */
static bool stufe(int x, int y, int z, int d) { return H(x, y, z) && B->stoff[ST_IDX(x, y, z)] == ST_HOLZ && !voll(x, y + 1, z) && !voll(x, y, z - d); }
static void treppen(HausBau *b)
{
	for (int d = -1; d < 2; d += 2) for (int z = 0; z < ST_NZ; z++) for (int x = 0; x < ST_NX; x++) {
		if (!stufe(x, 0, z, d) || H(x, 0, z - d)) continue; int n = 1; while (z + n * d >= 0 && z + n * d < ST_NZ && stufe(x, n, z + n * d, d)) n++;
		if (n < 3) continue; for (int i = 0; i < n; i++) { int q = z + i * d; raum.treppe[i][q] |= 1u << x; b->sicht[ST_IDX(x, i, q)] = d > 0 ? M_DACHV : M_DACHH; }
	}
}
/* Drinnen: ueber der Zelle liegt Haus, und an der Decke steht nach mindestens drei Seiten eine Wand (Tueren und Fenster haben einen Sturz) */
static void drinnen(void)
{
	for (int z = 0; z < ST_NZ; z++) for (int x = 0; x < ST_NX; x++) {
		int o = -1; for (int y = ST_NY - 1; y >= 0; y--) {
			if (H(x, y, z)) { o = y; raum.grund[z] |= 1u << x; continue; } if (o < 0) continue; raum.unter[y][z] |= 1u << x; if (o != y + 1 || voll(x, y, z)) continue;
			int n = 0; for (int r = 0; r < 4; r++) n += bis(x, y, z, r) > 0; if (n >= 3) for (int q = y; q >= 0 && !voll(x, q, z); q--) raum.von[ST_IDX(x, q, z)] = 255;
		}
	}
}
/* Tuer oder Durchgang: ueber der Zelle ein Sturz, der nur einen Block dick ist */
static bool tuer(int x, int y, int z)
{
	int o = y; while (o < ST_NY && !voll(x, o, z)) o++; if (o - y > 4 || o >= ST_NY) return false;
	for (int a = 0; a < 2; a++) { int l = a * 2; if (voll(x + V[l][0], o, z + V[l][1]) || voll(x + V[l + 1][0], o, z + V[l + 1][1])) continue; int q = 2 - l, m = bis(x, y, z, q), n = bis(x, y, z, q + 1); if (m && n && m + n <= 7) return true; }
	return false;
}
/* Loch in einer Decke: ringsum duenne Platte, hoechstens 10 Felder */
static bool deckenloch(int x, int y, int z)
{
	int w[4], platte = 0; for (int r = 0; r < 4; r++) { w[r] = bis(x, y, z, r); if (!w[r]) return false; int a = x + V[r][0] * w[r], b = z + V[r][1] * w[r]; platte += !voll(a, y + 1, b) && y > 0 && !voll(a, y - 1, b); }
	int bx = w[0] + w[1] - 1, bz = w[2] + w[3] - 1; return platte >= 2 && bx <= 6 && bz <= 6 && bx * bz <= 10;
}
static void raeume(void)
{
	static u16 st[ST_ZELLEN]; static u8 art[ST_ZELLEN]; int nr[2] = {0}; memset(art, 0, sizeof art);
	for (int c = ST_ZELLEN - 1; c >= ST_LAGE; c--) { int x = c % ST_NX, y = c / ST_LAGE, z = c / ST_NX % ST_NZ; if (!B->stoff[c] && !(raum.unter[y][z] >> x & 1) && deckenloch(x, y, z)) for (int q = c - ST_LAGE; q >= 0 && !B->stoff[q]; q -= ST_LAGE) { raum.von[q] = 255; raum.unter[q / ST_LAGE][z] |= 1u << x; } }      /* unter einem Loch im Dach ist auch drinnen */
	for (int c = 0; c < ST_ZELLEN; c++) { int x = c % ST_NX, y = c / ST_LAGE, z = c / ST_NX % ST_NZ; if (B->stoff[c]) continue; if (y && deckenloch(x, y, z)) { bool t = false; for (int q = 0; q < y; q++) t |= raum.treppe[q][z] >> x & 1; art[c] = t ? 2 : 3; } else if (raum.von[c] == 255 && tuer(x, y, z)) art[c] = 1; }
	for (int c = 0; c < ST_ZELLEN; c++) {
		if (raum.von[c] != 255 || art[c]) continue; int n = 0, tief = c / ST_LAGE, hoch = tief, zahl = 0, ab = 0, sx = 0, sz = 0; st[n++] = c; raum.von[c] = 254;
		while (ab < n) { int i = st[ab++], x = i % ST_NX, y = i / ST_LAGE, z = i / ST_NX % ST_NZ; if (y > hoch) hoch = y; zahl++; sx += x; sz += z;
			for (int r = 0; r < 6; r++) { int a = x + (r < 4 ? V[r][0] : 0), b = z + (r < 4 ? V[r][1] : 0), q = y + (r == 4) - (r == 5); if ((unsigned)a >= ST_NX || (unsigned)b >= ST_NZ || (unsigned)q >= ST_NY) continue; int j = ST_IDX(a, q, b); if (raum.von[j] == 255 && !art[j]) { raum.von[j] = 254; st[n++] = j; } } }
		int oben = tief >= 4, k = (oben ? R_3 : R_1) + (nr[oben] & 1); if (zahl > 20) nr[oben]++; for (int i = 0; i < n; i++) raum.von[st[i]] = k;
		/* Lampe unter der Decke, so nah wie moeglich an der Mitte. Kammern und Schaechte bekommen keine */
		if (zahl < 50 || raum.lampe_n == LAMPEN_MAX) continue; float mx = (float)sx / zahl, mz = (float)sz / zahl, best = 1e9f; int w = -1; for (int i = 0; i < n; i++) { int q = st[i] + ST_LAGE; if (q >= ST_ZELLEN || !B->stoff[q] || st[i] / ST_LAGE - tief > 8) continue; float dx = st[i] % ST_NX - mx, dz = st[i] / ST_NX % ST_NZ - mz, d = dx * dx + dz * dz; if (d < best) { best = d; w = q; } }
		if (w >= 0) { u8 *l = raum.lampe[raum.lampe_n++]; l[0] = w % ST_NX; l[1] = w / ST_LAGE; l[2] = w / ST_NX % ST_NZ; }
	}
	/* Tueren und Treppenloecher gehoeren zu dem Raum daneben */
	for (int lauf = 0; lauf < 3; lauf++) for (int c = 0; c < ST_ZELLEN; c++) if (art[c] == 1 || art[c] == 2) { if (raum.von[c] && raum.von[c] < 6) continue; int x = c % ST_NX, y = c / ST_LAGE, z = c / ST_NX % ST_NZ; for (int r = 0; r < 6; r++) { int q = R(x + (r < 4 ? V[r][0] : 0), y + (r == 4) - (r == 5), z + (r < 4 ? V[r][1] : 0)); if (q && q < 6) { raum.von[c] = q; break; } } }
	for (int c = 0; c < ST_ZELLEN; c++) { if (art[c] == 3) raum.von[c] = R_LOCH; else if (raum.von[c] > 5) raum.von[c] = R_1; }
}
static void pfeiler(void)
{
	for (int c = 0; c < ST_ZELLEN; c++) if (B->stoff[c] == ST_ZIEGEL && !B->nachbar[c]) {
		int x = c % ST_NX, y = c / ST_LAGE, z = c / ST_NX % ST_NZ, w[4]; bool frei = true; for (int r = 0; r < 4 && frei; r++) { int a = x, b = z; w[r] = 0; while (w[r] < 4 && H(a, y, b)) { a += V[r][0]; b += V[r][1]; w[r]++; } frei = w[r] < 4 && R(a, y, b); }
		if (frei && w[0] + w[1] <= 4 && w[2] + w[3] <= 4) raum.pfeiler[y][z] |= 1u << x;
	}
}
/* ---- Licht von draussen: Oeffnungen, auf die die Sonne scheint (vorn und rechts) und Loecher im Dach, zu Rechtecken gefasst ---- */
static int ort(int art, int e, int a, int b) { return art == 0 ? ST_IDX(a, b, e) : art == 1 ? ST_IDX(e, b, a) : ST_IDX(a, e, b); }
static bool offen(int art, int e, int a, int b)
{
	int c = ort(art, e, a, b), x = c % ST_NX, y = c / ST_LAGE, z = c / ST_NX % ST_NZ; bool glas = B->stoff[c] == ST_GLAS && !B->nachbar[c]; if (B->stoff[c] && !glas) return false;
	if (art == 2) return raum.von[c] == R_LOCH && !(raum.unter[y][z] >> x & 1) && y; int r = art ? 0 : 3; if (glas ? !R(x + V[r][0], y, z + V[r][1]) : !raum.von[c]) return false;
	return !R(x - V[r][0], y, z - V[r][1]) && !bis(x, y, z, art ? 1 : 2) && !voll(x - V[r][0], y, z - V[r][1]);
}
static void oeffnungen(void)
{
	static u32 weg[24]; for (int art = 0; art < 3; art++) for (int e = 0; e < (art == 2 ? ST_NY : 24); e++) {
		int nb = art == 2 ? ST_NZ : ST_NY; memset(weg, 0, sizeof weg);
		for (int b = 0; b < nb; b++) for (int a = 0; a < 24; a++) {
			if (weg[b] >> a & 1 || !offen(art, e, a, b)) continue; int a1 = a, b1 = b; while (a1 < 23 && !(weg[b] >> (a1 + 1) & 1) && offen(art, e, a1 + 1, b)) a1++;
			for (; b1 + 1 < nb; b1++) { bool g = true; for (int i = a; i <= a1 && g; i++) g = !(weg[b1 + 1] >> i & 1) && offen(art, e, i, b1 + 1); if (!g) break; }
			for (int j = b; j <= b1; j++) for (int i = a; i <= a1; i++) weg[j] |= 1u << i; int gr = (a1 - a + 1) * (b1 - b + 1); if (gr < 4 || a1 - a > 9) continue;
			oeffnung_t o = {.art = art, .e = e, .a0 = a, .a1 = a1, .b0 = b, .b1 = b1}; int m = (a + a1) / 2, h = (b + b1) / 2, x = art == 1 ? e - 1 : m, y = art == 2 ? e - 1 : b, z = art == 0 ? e + 1 : art == 1 ? m : h; o.ganz = B->stoff[ort(art, e, a, b)] == ST_GLAS;
			while (y > 0 && !voll(x, y - 1, z)) y--; o.boden = y; int q = art == 1 ? m : z; while (q < ST_NZ - 1 && !voll(x, art == 2 ? y + 1 : h, q)) q++; o.hinten = q; o.kreuz = !o.ganz && art < 2 && b > y && a1 - a < 5 && b1 - b < 5;
			int w = raum.oeff_n; if (w == OEFF_MAX) { w = 0; for (int i = 1; i < OEFF_MAX; i++) { const oeffnung_t *p = &raum.oeff[i], *u = &raum.oeff[w]; if ((p->a1 - p->a0 + 1) * (p->b1 - p->b0 + 1) < (u->a1 - u->a0 + 1) * (u->b1 - u->b0 + 1)) w = i; } const oeffnung_t *u = &raum.oeff[w]; if ((u->a1 - u->a0 + 1) * (u->b1 - u->b0 + 1) >= gr) continue; } else raum.oeff_n++;
			raum.oeff[w] = o;
		}
	}
}
/* Boden im Erdgeschoss: Raeume und die Waende darauf, in Rechtecke bis 12 mal 12 zerlegt */
static void boeden(void)
{
	u32 f[ST_NZ]; for (int z = 0; z < ST_NZ; z++) { f[z] = 0; for (int x = 0; x < ST_NX; x++) if (R(x, 0, z) || (H(x, 0, z) && (raum.treppe[0][z] >> x & 1 ? R(x, 1, z) : 1))) f[z] |= 1u << x; }
	for (int z = 0; z < ST_NZ; z++) for (int x = 0; x < ST_NX; x++) while (f[z] >> x & 1 && raum.boden_n < BODEN_MAX) {
		int a = x, b = z; while (a < x + 11 && a < ST_NX - 1 && f[z] >> (a + 1) & 1) a++; u32 m = ((2u << a) - 1) & ~((1u << x) - 1); while (b < z + 11 && b < ST_NZ - 1 && (f[b + 1] & m) == m) b++;
		for (int q = z; q <= b; q++) f[q] &= ~m; raum.boden[raum.boden_n++] = (feld_t){x, a, z, b};
	}
}
void raum_rechnen(HausBau *b)
{
	B = b; raum_leer(); for (int i = 0; i < 3; i++) raum.lo[i] = 99;
	for (int i = 0; i < b->nh; i++) { int c = b->hz[i], q[3] = {c % ST_NX, c / ST_LAGE, c / ST_NX % ST_NZ}; for (int j = 0; j < 3; j++) { if (q[j] < raum.lo[j]) raum.lo[j] = q[j]; if (q[j] > raum.hi[j]) raum.hi[j] = q[j]; } }
	treppen(b); drinnen(); raeume(); pfeiler(); oeffnungen(); boeden(); raum.da = true;
}
float raum_abstand(float x, float z)
{
	float best = 1e9f; for (int b = raum.lo[2]; b <= raum.hi[2]; b++) for (u32 v = raum.grund[b]; v;) {      /* je Zeile die Laeufe von Einsen */
		int a = __builtin_ctz(v), e = a; while (e < 31 && v >> e & 1) e++; v &= e < 32 ? ~((1u << e) - 1) : 0; float dx = x < a ? a - x : x > e ? x - e : 0, dz = z < b ? b - z : z > b + 1 ? z - b - 1 : 0, q = dx * dx + dz * dz; if (q < best) best = q; }
	return sqrtf(best);
}
