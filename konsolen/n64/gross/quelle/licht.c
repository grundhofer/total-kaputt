/* Licht im Raster, 24 Zellen je Befehl.
 * Sonne: acht leicht verschiedene Sonnenstrahlen, je ein Lauf von oben nach unten. Die Summe gibt weiche Schatten.
 * Himmel: Licht laeuft in sieben Schritten durch Luft und Scheiben in die Zimmer.
 * Geschrieben werden nur Kartenpunkte, deren Zelle sich geaendert hat. */
#include "welt.h"
#include "kleid.h"
#include <malloc.h>
#include <string.h>

uint16_t (*karte)[NZ][32];
uint16_t bodenkarte[BILDER][48][48] __attribute__((aligned(16)));
uint8_t hell[RN] __attribute__((aligned(16)));
zeilen_t schein1, schein2, last_hoch, last_mittel;
int licht_zellen, licht_modus; static int blinken; zeilen_t russ; static uint8_t boden_ru[48][48];
static uint16_t bodenbasis[48][48] __attribute__((aligned(16)));
enum { RICHTUNGEN = 32 }; static uint16_t tafel[RICHTUNGEN][256], tafel_boden[16];      /* 0..7 wie bisher, danach schraege Flaechen aus dem Kleid */
float sonne_richtung[3] = {.49f, .60f, -.63f}; static uint8_t teil[RICHTUNGEN][3]; static uint16_t lampe;
static zeilen_t s_bit[4], h_bit[3], alt[10];
static uint32_t riss_alt[RY][RZ];
static uint8_t bod_alt[48][48];
enum { SONNEN = 8 };
MESS_PLATZ(l_sonne); MESS_PLATZ(l_himmel); MESS_PLATZ(l_boden); MESS_PLATZ(l_karten);

static uint16_t farbe(float r, float g, float b, int a)
{
	int R = r * 31.f + .5f, G = g * 31.f + .5f, B = b * 31.f + .5f;
	if (R > 31) R = 31;
	if (G > 31) G = 31;
	if (B > 31) B = 31;
	return R << 11 | G << 6 | B << 1 | a;
}

static bool tafel_fuss;      /* gerechnet fuer ein Haus zum Hineingehen: innen heller, sonst waere jeder Raum fast schwarz */
static void tafeln(void)
{
	tafel_fuss = FUSSHAUS; const float dunkel = tafel_fuss ? .54f : .24f;
	static float N[RICHTUNGEN][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0},{0,.707f,-.707f},{0,.707f,.707f}}; const int eigene = kl->n[KS_NORMALEN]; memcpy(N[8], KL(float, KS_NORMALEN), eigene * sizeof N[0]);
	/* Himmel von oben heller, von unten warmer Widerschein des Bodens */
	static float H[RICHTUNGEN] = {.80f, .80f, .84f, .74f, .62f, 1.f, .95f, .90f}; for (int i = 8; i < 8 + eigene; i++) H[i] = .8f + N[i][1] * (N[i][1] > 0 ? .2f : .18f);
	for (int d = 0; d < 8 + eigene; d++) {
		float nl = N[d][0] * sonne_richtung[0] + N[d][1] * sonne_richtung[1] + N[d][2] * sonne_richtung[2];
		if (nl < 0) nl = 0;
		nl = .30f * (nl > 0) + .95f * nl;
		for (int i = 0; i < 216; i++) {
			int sch = i / 72, so = (i % 72) >> 3, hi = i & 7;
			float h = (dunkel + (1 - dunkel) * hi / 7.f) * H[d], s = so / 8.f * nl;
			float r = kl->grund[0] + kl->himmel[0] * h + kl->licht[0] * s, g = kl->grund[1] + kl->himmel[1] * h + kl->licht[1] * s, b = kl->grund[2] + kl->himmel[2] * h + kl->licht[2] * s;
			if (sch) { float k = sch == 1 ? .30f : .72f; r += k; g += k * .42f; b += k * .08f; }
			tafel[d][i] = farbe(r, g, b, 0);
		}
		for (int i = 216; i < 256; i++) tafel[d][i] = farbe(.15f, .13f, .15f, 0);
		/* Anteil eines Stuecks in voller Sonne, fuer licht_mitgift */
		float w = nl > 0 ? (nl - .30f) / .95f : 0; for (int k = 0; k < 3; k++) { float v = 64 / (schatten_stueck[k] + sonne_stueck[k] * w); teil[d][k] = v > 255 ? 255 : v; }
	}
	for (int i = 0; i < 16; i++) { float s = i > 8 ? 1 : i / 8.f; tafel_boden[i] = farbe(kl->boden0[0] + kl->boden1[0] * s, kl->boden0[1] + kl->boden1[1] * s, kl->boden0[2] + kl->boden1[2] * s, 0); }
	lampe = farbe(1, .94f, .74f, 0); memcpy(sonne_richtung, kl->sonne, sizeof sonne_richtung);
}

/* Kartenpunkt der Flaeche d des Blocks x,y,z. Waende liegen mit oben zuerst im Speicher */
static inline void punkt(int d, int x, int y, int z, uint16_t w)
{
	switch (d >> 1) {
	case 0: if ((unsigned)x < NX && (unsigned)y < NY && (unsigned)z < NZ) karte[d * 24 + x][NY - 1 - y][z] = w; break;
	case 1: if ((unsigned)x < NX && (unsigned)y < NY && (unsigned)z < NZ) karte[d * 24 + z][NY - 1 - y][x] = w; break;
	default: if ((unsigned)x < NX && (unsigned)y < NY && (unsigned)z < NZ) karte[d * 24 + y][z][x] = w; break;
	}
}
static const int8_t D[6][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0}};
static inline uint16_t wert(int d, int h, int r)
{
	return tafel[d][h] | r;
}
static uint16_t lastfarbe(int x, int y, int z, int w)
{
	/* Lastansicht: gruen, gelb, rot; Helligkeit aus dem Licht */
	int h = (w >> 6 & 31) / 4 + 24;
	if (licht_modus > 1) {      /* Auftakt: das eine leuchtet, der Rest bleibt, wie er ist */
		if (ab_bau.nachbar[ST_IDX(x, y, z)] != (licht_modus == 3)) return w;
		return licht_modus == 2 ? 31 << 11 | 28 << 6 | 14 << 1 | (w & 1) : 16 << 11 | 29 << 6 | 31 << 1 | (w & 1);
	}
	if (FUSSHAUS) {      /* Fliessend statt in drei Stufen: von innen soll man auch am heilen Haus sehen, welche Wand mehr traegt. Gruen bis 12 %, gelb um 45 %, rot ab 90 % */
		int l = st_last(ST_IDX(x, y, z)) * 100 / 128, r = 3, g = h * 3 / 8; if (l > 90 && blinken & 32) return 31 << 11 | 16 << 6 | 12 << 1 | (w & 1); if (l > 12 && l <= 45) { r += (h * 7 / 8 - r) * (l - 12) / 33; g += (h * 5 / 8 - g) * (l - 12) / 33; } else if (l > 45) { int q = l > 90 ? 45 : l - 45; r = h * 7 / 8 + h / 8 * q / 45; g = h * 5 / 8 - (h * 5 / 8 - 3) * q / 45; }
		return r << 11 | g << 6 | 3 << 1 | (w & 1);
	}
	uint32_t b = 1u << (x + 1);
	if (last_hoch[y + 1][z + 1] & b) { if (blinken & 32) return 31 << 11 | 16 << 6 | 12 << 1 | (w & 1); return h << 11 | 3 << 6 | 2 << 1 | (w & 1); }
	if (last_mittel[y + 1][z + 1] & b) return (h * 7 / 8) << 11 | (h * 5 / 8) << 6 | 2 << 1 | (w & 1);
	return 3 << 11 | (h * 3 / 8) << 6 | 4 << 1 | (w & 1);
}
static inline uint16_t grundwert(int d, int nx, int ny, int nz)
{
	int c = ST_IDX(nx, ny, nz); const kl_zeile_t *z = &kl_zeilen[kl_zelle[c]]; if (z->glanz >> d & 1 && luft[I(nx + D[d][0], ny + D[d][1], nz + D[d][2])] == L_AUSSEN && block[I(nx, ny, nz)] && !licht_modus) return lampe | (riss[I(nx, ny, nz)] != 0);      /* Licht im Fenster */
	uint16_t w = wert(kl_lichter[kl_licht[c]].t[d], hell[I(nx + D[d][0], ny + D[d][1], nz + D[d][2])], riss[I(nx, ny, nz)] != 0);
	/* Russ und tiefe Risse machen den Stein dunkler */
	if (russ[ny + 1][nz + 1] >> (nx + 1) & 1) w = (w >> 2 & 0x39CE) + (w >> 3 & 0x18C6) + 0x1082 | (w & 1); else if (riss[I(nx, ny, nz)] > 2) w = (w >> 1 & 0x7BDE) + (w >> 2 & 0x39CE) | (w & 1);
	return w;
}
static inline void setze_punkt(int d, int nx, int ny, int nz)
{
	if ((unsigned)nx >= NX || (unsigned)ny >= NY || (unsigned)nz >= NZ) return;
	uint16_t w = grundwert(d, nx, ny, nz); if (licht_modus) w = lastfarbe(nx, ny, nz, w);
	punkt(d, nx, ny, nz, w);
}
/* Das Licht der Wand, wie es gerade zu sehen ist, geteilt durch das, was ein Stueck in voller Sonne dort bekaeme.
 * Damit sieht ein Stueck im Augenblick des Loesens aus wie eben noch das Haus: Schatten, Russ und Risse gehen mit. 5 Bit je Farbe, Bit 0 = gerissen, nie 0 */
uint16_t licht_mitgift(int d, int x, int y, int z)
{
	int r, g, b; bool frei = hell[I(x + D[d][0], y + D[d][1], z + D[d][2])] != 255; uint16_t w = !frei ? 0 : d == 5 && y == NY - 1 ? tafel[5][71] | (riss[I(x, y, z)] != 0) : grundwert(d, x, y, z);      /* die oberste Luftschicht rechnet der Sonnenlauf nicht: dort ist immer volle Sonne */
	if (!frei) return 22 << 11 | 22 << 6 | 22 << 1 | (riss[I(x, y, z)] != 0);
	const uint8_t *t = teil[kl_lichter[kl_licht[ST_IDX(x, y, z)]].t[d]]; r = (w >> 11) * t[0] >> 6; g = (w >> 6 & 31) * t[1] >> 6; b = (w >> 1 & 31) * t[2] >> 6; if (r > 31) r = 31; if (g > 31) g = 31; if (b > 31) b = 31;
	return r << 11 | g << 6 | b << 1 | (w & 1) | 0x0040;
}
static void zelle_schreiben(int x, int y, int z)
{
	for (int d = 0; d < 6; d++) setze_punkt(d, x - D[d][0], y - D[d][1], z - D[d][2]);
	/* Dachschraege darunter bekommt das Licht der Zelle darueber */
	if (y > 0 && y <= NY && (unsigned)x < NX && (unsigned)z < NZ) for (int k = 0; k < nschraegen; k++) {
		int c = schraege[k].hinten ? z + y - 1 : z - y + 1;
		if (c == schraege[k].c) { uint16_t w = wert(6 + schraege[k].hinten, hell[I(x, y, z)], riss[I(x, y - 1, z)] != 0); karte[144 + k][NY - y][x] = licht_modus ? lastfarbe(x, y - 1, z, w) : w; }
	}
	/* Wangen der Treppe: was neben und hinter der Schraege steht, sieht dieselbe Luft */
	if (FUSSHAUS && y > 0 && y <= NY && (unsigned)x < NX && (unsigned)z < NZ && raum.treppe[y - 1][z] >> x & 1 && block[I(x, y - 1, z)]) for (int d = 0; d < 4; d++) { int a = x - D[d][0], b = z - D[d][2]; if ((unsigned)a < NX && (unsigned)b < NZ && block[I(a, y - 1, b)]) { uint16_t v = wert(d, hell[I(x, y, z)], riss[I(a, y - 1, b)] != 0); punkt(d, a, y - 1, b, licht_modus ? lastfarbe(a, y - 1, b, v) : v); } }
}

static void sonnenlauf(void)
{
	memset(s_bit, 0, sizeof s_bit);
	const float ax = sonne_richtung[0] / sonne_richtung[1], az = -sonne_richtung[2] / sonne_richtung[1];
	for (int k = 0; k < SONNEN; k++) {
		float gx = ax + ((k & 3) - 1.5f) * .09f, gz = az + ((k >> 1 & 3) - 1.5f) * .09f, px = (k * 3 & 7) * .125f + .06f, pz = (k * 5 & 7) * .125f + .06f;
		static uint32_t licht[RY + 1][RZ];
		for (int z = 0; z < RZ; z++) licht[RY - 1][z] = ~0u;
		for (int y = RY - 2; y >= 1; y--) {
			int dx = (int)((y + 1) * gx + px) - (int)(y * gx + px), dz = (int)((y + 1) * gz + pz) - (int)(y * gz + pz);
			const uint32_t *lo = licht[y + 1], *fo = dicht[y + 1], *fy = dicht[y]; uint32_t *l = licht[y];
			uint32_t rand = dx ? ~(~0u >> dx) : 0, *b0 = s_bit[0][y], *b1 = s_bit[1][y], *b2 = s_bit[2][y], *b3 = s_bit[3][y];
			for (int z = 0; z < RZ; z++) {
				uint32_t v = ~0u;
				if (z >= dz) { v = lo[z - dz] & ~fo[z - dz]; if (k & 1) v &= ~fy[z - dz] | (dx | dz ? 0 : ~0u); v = v >> dx | rand; }
				l[z] = v;
				uint32_t c = b0[z] & v; b0[z] ^= v; uint32_t c2 = b1[z] & c; b1[z] ^= c; c = b2[z] & c2; b2[z] ^= c2; b3[z] |= c;
			}
		}
	}
}

static void himmelslauf(void)
{
	static zeilen_t a, b; zeilen_t *q = &a, *n = &b;
	memset(h_bit, 0, sizeof h_bit);
	for (int z = 0; z < RZ; z++) { uint32_t v = ~0u; for (int y = RY - 1; y >= 1; y--) { v &= ~dicht[y][z]; (*q)[y][z] = v; } (*q)[0][z] = 0; }
	for (int s = 0; s < 7; s++) {
		for (int y = 1; y < RY; y++) for (int z = 0; z < RZ; z++) {
			uint32_t v = (*q)[y][z], c = h_bit[0][y][z] & v; h_bit[0][y][z] ^= v; uint32_t c2 = h_bit[1][y][z] & c; h_bit[1][y][z] ^= c; h_bit[2][y][z] ^= c2;
			if (s == 6) continue;
			uint32_t e = v | v << 1 | v >> 1 | (*q)[y - 1][z];
			if (y < RY - 1) e |= (*q)[y + 1][z];
			if (z) e |= (*q)[y][z - 1];
			if (z < RZ - 1) e |= (*q)[y][z + 1];
			(*n)[y][z] = e & ~dicht[y][z];
		}
		zeilen_t *t = q; q = n; n = t;
	}
}

static void bodenlauf(bool alles)
{
	static uint64_t su[4][48]; memset(su, 0, sizeof su);
	const float ax = sonne_richtung[0] / sonne_richtung[1], az = -sonne_richtung[2] / sonne_richtung[1];
	for (int k = 0; k < SONNEN; k++) {
		float gx = ax + ((k & 3) - 1.5f) * .09f, gz = az + ((k >> 1 & 3) - 1.5f) * .09f, px = (k * 3 & 7) * .125f, pz = (k * 5 & 7) * .125f;
		uint64_t sch[48]; memset(sch, 0, sizeof sch);
		for (int y = 0; y < NY; y++) {
			int ox = (y + .4f) * gx + px, oz = (y + .4f) * gz + pz; const uint32_t *f = dicht[y + 1] + 1;
			for (int z = 0; z < NZ; z++) if (f[z] && z + oz + 12 < 48) sch[z + oz + 12] |= (uint64_t)f[z] << 11 >> ox;
		}
		for (int z = 0; z < 48; z++) { uint64_t v = ~sch[z], c = su[0][z] & v; su[0][z] ^= v; uint64_t c2 = su[1][z] & c; su[1][z] ^= c; c = su[2][z] & c2; su[2][z] ^= c2; su[3][z] |= c; }
	}
	const kl_baum_t *BAUM = KL(kl_baum_t, KS_BAEUME); const float bx = -3.2f * ax / .8167f, bz = 4 * az / 1.05f; const int nb = kl->nacht || kl->wetter ? 0 : kl->n[KS_BAEUME];
	for (int z = 0; z < 48; z++) {
		uint32_t f = z >= 12 && z < 36 ? dicht[1][z - 11] : 0;
		for (int x = 0; x < 48; x++) {
			int s = (su[0][z] >> x & 1) | (su[1][z] >> x & 1) << 1 | (su[2][z] >> x & 1) << 2 | (su[3][z] >> x & 1) << 3;
			if (x >= 12 && x < 36 && f >> (x - 11) & 1) s = 15;
			/* Im Haus zum Hineingehen kommt nur an, was durch Fenster und Loecher faellt */
			bool innen = FUSSHAUS && x >= 12 && x < 36 && z >= 12 && z < 36 && raum.von[ST_IDX(x - 12, 0, z - 12)]; int hi = 0; if (innen) for (int i = 0; i < 3; i++) hi |= (h_bit[i][1][z - 11] >> (x - 11) & 1) << i;
			if (!alles && bod_alt[z][x] == (s | hi << 4)) continue;
			bod_alt[z][x] = s | hi << 4;
			uint16_t w = s == 15 ? 0x2949 & ~1 : innen ? tafel[5][s * 8 + hi] : tafel_boden[s];
			for (int i = 0; i < nb; i++) { float dx = x - 12 - BAUM[i].x - bx, dz = z - 12 - BAUM[i].z - bz; if (dx * dx * 1.2f + dz * dz * .7f < 7) w = tafel_boden[1]; }
			if (boden_ru[z][x]) { int k = 256 - boden_ru[z][x]; w = ((w >> 11) * k >> 8) << 11 | ((w >> 6 & 31) * k >> 8) << 6 | ((w >> 1 & 31) * k >> 8) << 1; }
			bodenbasis[z][x] = w;
		}
	}
}

void boden_schatten(int p, const float (*punkte)[4], int n)
{
	const float ax = sonne_richtung[0] / sonne_richtung[1], az = -sonne_richtung[2] / sonne_richtung[1];
	uint16_t *b = &bodenkarte[p][0][0];
	memcpy(b, bodenbasis, sizeof bodenbasis);
	/* Halbschatten: am Rand weich, und um so breiter, je hoeher das Stueck fliegt. Staerke 0 bis 8 je Feld, das staerkste Stueck zaehlt */
	static uint8_t st[48][48]; if (n) memset(st, 0, sizeof st);
	for (int i = 0; i < n; i++) {
		float y = punkte[i][1] < 0 ? 0 : punkte[i][1], r = punkte[i][3] * .5f + .5f, hb = .7f + y * .16f, x = punkte[i][0] - y * ax + 11.5f, z = punkte[i][2] + y * az + 11.5f, a = r + hb * .5f, k = 8 / hb, voll = y > 9 ? 5 : 8 - y * .33f;
		int x0 = x - a + 1, x1 = x + a, z0 = z - a + 1, z1 = z + a; if (x0 < 0) x0 = 0; if (z0 < 0) z0 = 0; if (x1 > 47) x1 = 47; if (z1 > 47) z1 = 47;
		for (int zz = z0; zz <= z1; zz++) for (int xx = x0; xx <= x1; xx++) { if (st[zz][xx] >= 8) continue; float dx = xx - x, dz = zz - z, v = (a - sqrtf(dx * dx + dz * dz)) * k; if (v > voll) v = voll; if (v > st[zz][xx]) st[zz][xx] = v; }
	}
	if (n) for (int i = 0; i < 48 * 48; i++) { int s = (&st[0][0])[i], w = b[i], t = tafel_boden[1]; if (!s || w <= t) continue; int f = 8 - s;
		int r = ((w >> 11) * f + (t >> 11) * s) >> 3, g = ((w >> 6 & 31) * f + (t >> 6 & 31) * s) >> 3, bl = ((w >> 1 & 31) * f + (t >> 1 & 31) * s) >> 3; b[i] = r << 11 | g << 6 | bl << 1 | (w & 1); }
	data_cache_hit_writeback(b, sizeof bodenbasis);
}

void licht_anlegen(void)
{
	karte = memalign(64, sizeof(uint16_t[NZ][32]) * EBENEN); assertf(karte, "Speicher fuer die Wandkarten"); memset(karte, 0, sizeof(uint16_t[NZ][32]) * EBENEN); data_cache_hit_writeback(karte, sizeof(uint16_t[NZ][32]) * EBENEN);
}
void licht_kleid(void) { tafeln(); }

/* Lastansicht: drei Schichten je Bild neu schreiben, sechs Bilder fuer das ganze Haus. Solange die Taste gehalten wird,
 * laeuft das im Kreis, so zeigen die Farben immer die Lasten, die der Statikkern gerade ausrechnet */
static int blende = RY;
void licht_blende(void) { blende = 0; }
static void last_lesen(int y)       /* Grenzen aus dem Entwurf: 60 % und 90 % der Tragfaehigkeit, 128 = 100 % */
{
	if ((unsigned)y >= NY) return;
	for (int z = 0; z < NZ; z++) {
		uint32_t h = 0, m = 0, f = fest[y + 1][z + 1] >> 1 & 0xFFFFFF; int c = y * NX * NZ + z * NX;
		while (f) { int x = tief(f); f &= f - 1; int l = st_last(c + x); if (l > 115) h |= 2u << x; else if (l >= 77) m |= 2u << x; }
		last_hoch[y + 1][z + 1] = h; last_mittel[y + 1][z + 1] = m;
	}
}
bool licht_blende_schritt(void)
{
	if (blende >= RY) { if (licht_modus != 1) return false; blende = 0; }
	if (licht_modus == 1) { blinken++; if (!blende) last_lesen(0); for (int y = blende; y < blende + 3; y++) last_lesen(y); }
	for (int e = blende + 3; blende < e; blende++) for (int z = 0; z < RZ; z++) {
		int y = blende; uint32_t v = 0;
		if (z > 0) v |= fest[y][z - 1];
		if (z < RZ - 1) v |= fest[y][z + 1];
		if (y > 0) v |= fest[y - 1][z];
		if (y < RY - 1) v |= fest[y + 1][z];
		v = (v | fest[y][z] << 1 | fest[y][z] >> 1) & ~fest[y][z];
		while (v) { int b = tief(v); v &= v - 1; zelle_schreiben(b - 1, y - 1, z - 1); }
	}
	return true;
}
/* Ein Riss ist nur ein Bit im Kartenpunkt: gleich setzen, das Licht bleibt */
void licht_riss(int x, int y, int z)
{
	uint32_t *a = &riss_alt[y][z]; *a |= 1u << x;
	for (int d = 0; d < 6; d++) setze_punkt(d, x, y, z);
	if (block[I(x, y, z)] >= M_DACHV) zelle_schreiben(x, y + 1, z);
}
void boden_russ(float x, float z, float r)
{
	for (int b = z + 12 - r; b <= z + 12 + r; b++) for (int a = x + 12 - r; a <= x + 12 + r; a++) if ((unsigned)a < 48 && (unsigned)b < 48) { float dx = a - x - 11.5f, dz = b - z - 11.5f, d = 1 - sqrtf(dx * dx + dz * dz) / r + zf(-.18f, .18f); int v = d * 190; if (v > boden_ru[b][a]) { boden_ru[b][a] = v > 170 ? 170 : v; bod_alt[b][a] = 99; } }
}
int boden_sonne(float x, float z) { int a = x + 12, b = z + 12; if ((unsigned)a >= 48 || (unsigned)b >= 48) return 8; int s = bod_alt[b][a] & 15; return s > 8 ? 0 : s; }

bool licht_rechnen(bool alles)
{
	static zeilen_t riss_jetzt; static int teil, ab_y; const uint32_t los = TICKS_READ(); if (alles) teil = 0;
	#define GENUG (!alles && TICKS_SINCE(los) > TICKS_FROM_MS(9))
	if (alles && tafel_fuss != FUSSHAUS) tafeln();
	if (alles) { memset(russ, 0, sizeof russ); memset(boden_ru, 0, sizeof boden_ru); }
	if (teil == 0) { MESS_AN(l_sonne); sonnenlauf(); MESS_AUS(l_sonne); MESS_AN(l_himmel); himmelslauf(); MESS_AUS(l_himmel); teil = 1; if (!alles) return false; }
	if (teil == 1) { MESS_AN(l_boden); bodenlauf(alles); MESS_AUS(l_boden); teil = 2; ab_y = 0; licht_zellen = 0; if (GENUG) return false; }
	MESS_AN(l_karten);
	uint32_t *q[10];
	if (teil == 2) for (int y = ab_y; y < RY; y++) { if (GENUG) { ab_y = y; MESS_AUS(l_karten); return false; } for (int z = 0; z < RZ; z++) {
		uint32_t w[10] = {s_bit[0][y][z], s_bit[1][y][z], s_bit[2][y][z], s_bit[3][y][z], h_bit[0][y][z], h_bit[1][y][z], h_bit[2][y][z], schein1[y][z], schein2[y][z], dicht[y][z]};
		uint32_t ch = 0;
		for (int i = 0; i < 10; i++) { q[i] = &alt[i][y][z]; ch |= *q[i] ^ w[i]; *q[i] = w[i]; }
		if (alles) ch = ~0u;
		ch &= 0x3FFFFFF;
		if (!ch) continue;
		/* Karten nur dort, wo eine Flaeche an die Luftzelle grenzt; bei vollem Lauf schichtweise ueber mehrere Bilder */
		uint32_t nah = 0;
		if (y > 0 && y < RY - 1 && z > 0 && z < RZ - 1) { const uint32_t *f = fest[y]; nah = (f[z] << 1 | f[z] >> 1 | f[z - 1] | f[z + 1] | fest[y - 1][z] | fest[y + 1][z]) & ~f[z]; }
		else { if (y > 0) nah |= fest[y - 1][z]; if (y < RY - 1) nah |= fest[y + 1][z]; if (z > 0) nah |= fest[y][z - 1]; if (z < RZ - 1) nah |= fest[y][z + 1]; }
		uint8_t *h = &hell[RX * (z + RZ * y)];
		while (ch) {
			int b = tief(ch); ch &= ch - 1; licht_zellen++;
			#define B(i) (w[i] >> b & 1)
			h[b] = B(9) ? 255 : (B(0) | B(1) << 1 | B(2) << 2 | B(3) << 3) * 8 + (B(4) | B(5) << 1 | B(6) << 2) + 72 * (B(8) ? 2 : B(7));
			riss_jetzt[y][z] |= nah & 1u << b;
		}
	} }
	if (teil == 2) { teil = 3; ab_y = 0; }
	if (teil == 3) for (int y = ab_y; y < RY; y++) { if (GENUG) { ab_y = y; MESS_AUS(l_karten); return false; } for (int z = 0; z < RZ; z++) {
		uint32_t ch = riss_jetzt[y][z]; riss_jetzt[y][z] = 0;
		while (ch) { int b = tief(ch); ch &= ch - 1; zelle_schreiben(b - 1, y - 1, z - 1); }
	} }
	teil = 0;
	/* Risse: nur geaenderte Bloecke */
	for (int y = 0; y < NY; y++) for (int z = 0; z < NZ; z++) {
		uint32_t v = 0, f = fest[y + 1][z + 1]; const uint8_t *r = &riss[I(0, y, z)];
		if (f & 0x1FFFFFE) for (int x = 0; x < NX; x++) if (r[x]) v |= 1u << x;
		uint32_t ch = v ^ riss_alt[y][z]; riss_alt[y][z] = v;
		if (alles) ch = 0;
		while (ch) { int x = tief(ch); ch &= ch - 1; for (int d = 0; d < 6; d++) setze_punkt(d, x, y, z); if (block[I(x, y, z)] >= M_DACHV) zelle_schreiben(x, y + 1, z); }
	}
	MESS_AUS(l_karten);
	return true;
}
