/* Netz des Hauses: Bitflut fuer die Sicht, gleiche Nachbarflaechen werden ein Viereck.
 * Neu gebaut wird nur eine Ebene, deren sichtbare Flaechen sich geaendert haben. */
#include "welt.h"
#include "schaden_kleid.h"
#include "kleid.h"
#include <malloc.h>
#include <string.h>

ebene_t ebene[EBENEN];
schraege_t schraege[DACHEBENEN];
int nschraegen, netz_quads, netz_ebenen_neu, kerben_an = 1;
bool netz_schmutz[EBENEN];

static uint32_t ex_alt[EBENEN][26];
static zeilenT_t festT, sichtT, dachvT, dachhT;
MESS_PLATZ(flut); MESS_PLATZ(ebenen);

/* --- Freigabe: Listen koennen noch zwei Bilder lang gelesen werden --- */
static struct { void *p; int bild; } muell[1024]; static int muell_an, muell_ab, bild_jetzt;
static void wegwerfen(void *p) { if (!p) return; assert(((muell_an + 1) & 1023) != muell_ab); muell[muell_an].p = p; muell[muell_an].bild = bild_jetzt; muell_an = (muell_an + 1) & 1023; }
/* Auch Zeichenbloecke erst Bilder spaeter freigeben: der RSP liest ueber das Blockende hinaus vor */
void block_wegwerfen(rspq_block_t *b) { if (b) wegwerfen((void *)((uint32_t)b | 1)); }
void netz_wegwerfen(void *p) { wegwerfen(p); }
void netz_aufraeumen(int bild)
{
	bild_jetzt = bild;
	while (muell_ab != muell_an && muell[muell_ab].bild + BILDER + 1 < bild) { uint32_t q = (uint32_t)muell[muell_ab].p; if (q & 1) rspq_block_free((rspq_block_t *)(q & ~1)); else free((void *)q); muell_ab = (muell_ab + 1) & 1023; }
}

/* Wandflaechen im Zimmer zu Fuss: unten Oelfarbe, darueber Putz, der hier und da abgefallen ist. Oben haengen Tapeten, auch sie mit Loechern. Die festen Plaetze SI_* fuellt kleider.mjs nur fuer Haeuser zum Hineingehen */
static inline uint8_t stoff_von(int m, int l, int d, int x, int y, int z)
{
	uint8_t s = kl_slot(m, l, d, ST_IDX(x, y, z)); if (!FUSSHAUS) return s; bool innen = l >= L_ZIMMER1 && l <= L_ZIMMER4; if (m == M_GLAS && innen) return SI_KLARGLAS;
	if (d == 5) return s; if (raum.pfeiler[y][z] >> x & 1 && l != L_BRUCH) return SI_ZIEGELF; if (m == M_HOLZ && innen && d < 4) return kl_zeilen[kl_zelle[ST_IDX(x, y, z)]].slot[d]; if (d > 3 || !innen || m == M_HOLZ || m == M_SCHERBE) return s;
	uint32_t h = ((x * 7 + y * 31 + z * 13) * 2654435761u) >> 24; bool putz = l < L_ZIMMER3;
	if (putz && y < 2) return h < 12 ? SI_PUTZLOCH : SI_SOCKEL;
	return m != M_BETON && h < (putz ? 40 : 22) ? SI_PUTZLOCH : s;
}
static inline int stoff_schraege(int x, int y, int z) { return FUSSHAUS && raum.treppe[y][z] >> x & 1 ? SI_TREPPE : kl_slot(M_DACHV, L_AUSSEN, 5, ST_IDX(x, y, z)); }

/* Bit i von Zeile k <-> Bit k von Zeile i (32x32) */
static void drehen(uint32_t *a)
{
	uint32_t m = 0xFFFF;
	for (int j = 16; j; j >>= 1, m ^= m << j) for (int k = 0; k < 32; k = (k + j + 1) & ~j) { uint32_t t = ((a[k] >> j) ^ a[k + j]) & m; a[k] ^= t << j; a[k + j] ^= t; }
}
static void feld_drehen(zeilenT_t aus, const uint32_t (*ein)[RZ])
{
	for (int y = 0; y < RY; y++) { uint32_t t[32]; memcpy(t, ein[y], RZ * 4); memset(t + RZ, 0, (32 - RZ) * 4); drehen(t); for (int x = 0; x < RZ; x++) aus[x][y] = t[x]; }
}

static inline uint32_t hoch(uint32_t a, uint32_t p) { a |= p & (a << 1); p &= p << 1; a |= p & (a << 2); p &= p << 2; a |= p & (a << 4); p &= p << 4; a |= p & (a << 8); p &= p << 8; return a | (p & (a << 16)); }
static inline uint32_t runter(uint32_t a, uint32_t p) { a |= p & (a >> 1); p &= p >> 1; a |= p & (a >> 2); p &= p >> 2; a |= p & (a >> 4); p &= p >> 4; a |= p & (a >> 8); p &= p >> 8; return a | (p & (a >> 16)); }

/* Kamerabereich lo..hi in Zellen mit Rand (0..25). Licht laeuft nur von der Kamera weg */
int saat[3]; bool saat_an;
static void flut(const int lo[3], const int hi[3])
{
	uint32_t vl = lo[0] >= 26 ? 0 : lo[0] < 0 ? ~0u : ~0u << lo[0], vr = hi[0] < 0 ? 0 : hi[0] >= 31 ? ~0u : (2u << hi[0]) - 1;
	memset(sicht, 0, sizeof sicht);
	for (int z = 0; z < RZ; z++) sicht[RY - 1][z] = ~0u;
	for (int y = 1; y < RY; y++) { sicht[y][0] = sicht[y][RZ - 1] = ~0u; for (int z = 1; z < RZ - 1; z++) sicht[y][z] |= 1u | 1u << 25; }
	if (saat_an) sicht[saat[1] + 1][saat[2] + 1] |= 2u << saat[0];
	for (int lauf = 0; lauf < (saat_an ? 8 : 6); lauf++) {
		uint32_t ch = 0; bool rueck = (lauf & 1) ^ (lo[2] > 12), auf = (lauf & 1) && lo[1] < 17;
		for (int yy = 1; yy < RY - 1; yy++) {
			int y = auf ? yy : RY - 1 - yy; uint32_t *s = sicht[y], *so = sicht[y + 1], *su = sicht[y - 1]; const uint32_t *f = &dicht[y][0], *g = &fest[y][0];
			for (int zz = 1; zz < RZ - 1; zz++) {
				int z = rueck ? RZ - 1 - zz : zz; uint32_t e = s[z], alt = e, l = ~(f[z] | g[z]);
				if (y <= hi[1]) e |= so[z];
				if (y >= lo[1] && y > 1) e |= su[z];
				if (z >= lo[2]) e |= s[z - 1];
				if (z <= hi[2]) e |= s[z + 1];
				e &= l; e = hoch(e, l & vl) | runter(e, l & vr); e |= 1u | 1u << 25;
				s[z] = e; ch |= e ^ alt;
			}
		}
		if (!ch) break;
	}
}

/* --- Zusammenfassen --- */
typedef struct { uint8_t stoff, a0, b0, a1, b1, art; } quad_t;  /* art 0 glatt, 1 versetzt, 2/3 Dreieck vorn/hinten */
static quad_t qb[1200]; static int nqb;
/* Nachbar und Haus liegen in getrennten Gruppen: das Haus bekommt beim Schwanken eine eigene Matrix */
static uint32_t mk[NACHBAR + SLOTS][27];
static void fassen(uint32_t da, int nb, int plus)
{
	while (da) {
		int m = tief(da) + plus; da &= da - 1;
		for (int b = 0; b < nb; b++) while (mk[m][b]) {
			int a = tief(mk[m][b]); uint32_t r = ~(mk[m][b] >> a); int n = r ? tief(r) : 32; uint32_t w = ((n >= 32 ? 0 : 1u << n) - 1) << a; int b1 = b;
			do mk[m][b1++] &= ~w; while (b1 < nb && (mk[m][b1] & w) == w);
			if (nqb < 1200) qb[nqb++] = (quad_t){m, a, b, a + n, b1, 0};
		}
	}
}
/* nach Stoff ordnen; liefert Zahl der Gruppen */
static int gruppieren(gruppe_t *gr, int maxgr, uint8_t *folge)
{
	enum { G = NACHBAR + SLOTS }; int zahl[G] = {0}, ab[G], ng = 0, s = 0;
	for (int i = 0; i < nqb; i++) zahl[qb[i].stoff]++;
	for (int m = 0; m < G; m++) { ab[m] = s; if (zahl[m]) { if (ng == maxgr) return ng; gr[ng++] = (gruppe_t){zahl[m], s, m, 255, 0, 255, 0}; } s += zahl[m]; }
	(void)folge;
	static quad_t um[1200];
	for (int i = 0; i < nqb; i++) um[ab[qb[i].stoff]++] = qb[i];
	memcpy(qb, um, nqb * sizeof(quad_t));
	for (int k = 0; k < ng; k++) for (int i = 0; i < gr[k].n; i++) {
		quad_t *q = &qb[gr[k].erste + i];
		if (q->a0 < gr[k].a0) gr[k].a0 = q->a0;
		if (q->a1 > gr[k].a1) gr[k].a1 = q->a1;
		if (q->b0 < gr[k].b0) gr[k].b0 = q->b0;
		if (q->b1 > gr[k].b1) gr[k].b1 = q->b1;
	}
	return ng;
}

/* Kleiner Farbzusatz je Richtung: Himmelsblau auf Schattenseiten */
static const uint32_t zusatz[8] = {0x04060CFF, 0x040404FF, 0x040303FF, 0x04060CFF, 0x030304FF, 0x040404FF, 0x040303FF, 0x040406FF};
static const uint8_t FOLGE[2][4] = {{0, 1, 2, 3}, {1, 0, 3, 2}};

static const uint32_t (*kb)[NZ + 1] = kerbe;      /* welche Rasterpunkte ausgefranst sind: Haus oder Stuecke */
/* Mitgift einer Ecke: Mittel der bis zu vier Bloecke, die sich in der Ebene hier treffen, so wie die Wandkarte dort geglaettet ist */
static float schaden_jetzt; static bool zerlegt; uint16_t (*mitgift)[6], mitgift_nr[ST_ZELLEN], mitgift_n;
static uint32_t eckfarbe(int d, int gx, int gy, int gz)
{
	int r = 0, g = 0, b = 0, ri = 0, n = 0, f = d < 6 ? d : 5, x0 = gx - 1, x1 = gx, y0 = gy - 1, y1 = gy, z0 = gz - 1, z1 = gz;
	if (d < 2) x0 = x1 = gx - d; else if (d < 4) z0 = z1 = gz - (d & 1); else if (d < 6) y0 = y1 = gy - (d & 1);
	for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) {
		if ((unsigned)x >= NX || (unsigned)y >= NY || (unsigned)z >= NZ) continue; int c = ST_IDX(x, y, z); uint32_t w = mitgift[mitgift_nr[c]][f]; if (!w) continue;
		uint32_t h = (c * 2654435761u) >> 24; r += w >> 11; g += w >> 6 & 31; b += w >> 1 & 31; ri += (w & 1) || h < schaden_jetzt * 256; n++;
	}
	if (!n) return 0xB0B0B000; static const uint16_t Q[9] = {0, 1053, 526, 351, 263, 211, 175, 150, 132}; int q = Q[n];      /* 255 / 31 / n in 1/128 */
	r = r * q >> 7; g = g * q >> 7; b = b * q >> 7; if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255; ri = ri * 250 / n;
	if (zerlegt) { r += (255 - r) * 3 >> 4; g += (255 - g) * 3 >> 4; b += (255 - b) * 3 >> 4; }      /* der Schatten von frueher gilt fuer Bruchteile nur noch zum Teil. Mit 3/8 wurde berusster Beton beim Zerbrechen in einem Bild hellgrau */
	return (uint32_t)r << 24 | g << 16 | b << 8 | ri;
}
/* wohin: Platz jedes Vierecks in ziel, NULL = der Reihe nach */
static void ecken_schreiben(T3DVertPacked *ziel, const quad_t *qs, int n, const uint16_t *wohin, int d, int s, const float *ort, uint16_t norm)
{
	/* d 0..5 Achsen, 6 Dach vorn (z = s+y), 7 Dach hinten (z = s-y+1) */
	const uint8_t *r = FOLGE[d == 1 || d == 2 || d == 5 || d == 6]; int off = (s + (d & 1)) * E;
	const uint16_t grund = norm; int ox = 0, oy = 0, oz = 0; if (ort) { ox = ort[0] * E; oy = ort[1] * E; oz = ort[2] * E; }
	for (int i = 0; i < n; i++) {
		if (wohin && wohin[i] == 65535) continue; T3DVertPacked *v = ziel + (wohin ? wohin[i] : i) * 2; const quad_t *q = &qs[i]; int16_t p[4][3], st[4][2]; uint32_t fa[4];
		for (int c = 0; c < 4; c++) {
			int a = c & 1 ? q->a1 : q->a0, b = c & 2 ? q->b1 : q->b0;
			if (q->art == 2 && c == 2) a = q->a1;
			if (q->art == 3 && c == 3) a = q->a0;
			int gx, gy, gz;
			if (d < 2) { p[c][0] = off; p[c][1] = b * E; p[c][2] = a * E; gx = s + (d & 1); gy = b; gz = a; }
			else if (d < 4) { p[c][0] = a * E; p[c][1] = b * E; p[c][2] = off; gx = a; gy = b; gz = s + (d & 1); }
			else if (d < 6) { p[c][0] = a * E; p[c][1] = off; p[c][2] = b * E; gx = a; gy = s + (d & 1); gz = b; }
			else { gz = d == 6 ? s + b : s - b + 1; p[c][0] = a * E; p[c][1] = b * E; p[c][2] = gz * E; gx = a; gy = b; }
			if ((q->art == 1 || q->art == 4) && kl_formen && gx >= 0 && gz >= 0 && gy <= NY && gz <= NZ && (kl_punkt[gy][gz] >> gx & 1)) { const int8_t *o = kl_wege[kl_formnr(gx, gy, gz)]; p[c][0] += o[0]; p[c][1] += o[1]; p[c][2] += o[2]; }
			if (q->art == 1 && kerben_an && gx >= 0 && gy > 0 && gz >= 0 && gy <= NY && gz <= NZ && (kb[gy][gz] >> gx & 1)) { const int8_t *o = versatz_von(gx, gy, gz); p[c][0] += o[0]; p[c][1] += o[1]; p[c][2] += o[2]; }
			st[c][0] = a * 16 * 32; st[c][1] = (d == 4 || d == 5 ? b : NY - b) * 16 * 32;
			if (norm) fa[c] = eckfarbe(d, gx, gy, gz);
			p[c][0] -= ox; p[c][1] -= oy; p[c][2] -= oz;
		}
		uint32_t f = zusatz[d]; if (norm && kl_formen && d < 6) { int li = kl_licht[d < 2 ? ST_IDX(s, q->b0, q->a0) : d < 4 ? ST_IDX(q->a0, q->b0, s) : ST_IDX(q->a0, s, q->b0)]; norm = grund; if (li) { int r = kl_lichter[li].t[d]; if (r > 7) { const float *w = KL(float, KS_NORMALEN) + (r - 8) * 3; norm = t3d_vert_pack_normal(&(fm_vec3_t){{w[0], w[1], w[2]}}); } } }
		/* Stuecke: Farbe = mitgenommenes Licht, Alpha = Staerke der Risse */
		for (int h = 0; h < 2; h++) {
			int A = r[h * 2], B = r[h * 2 + 1];
			v[h] = (T3DVertPacked){.posA = {p[A][0], p[A][1], p[A][2]}, .normA = norm, .posB = {p[B][0], p[B][1], p[B][2]}, .normB = norm, .rgbaA = norm ? fa[A] : f, .rgbaB = norm ? fa[B] : f, .stA = {st[A][0], st[A][1]}, .stB = {st[B][0], st[B][1]}};
		}
	}
}

static inline bool gekerbt(int d, int s, int a, int b)
{
	int f = s + (d & 1); if (!kerben_an) return false;
	if (d < 2) return ((kb[b][a] | kb[b][a + 1] | kb[b + 1][a] | kb[b + 1][a + 1]) >> f) & 1;
	if (d < 4) return ((kb[b][f] | kb[b + 1][f]) >> a) & 3;
	return ((kb[f][b] | kb[f][b + 1]) >> a) & 3;
}

/* Form aus dem Kleid: verschobene Rasterpunkte (runde Ecken, Spitzen, Schraegen). Gleich verschobene Nachbarn werden trotzdem ein Viereck */
static inline int fo(int d, int f, int a, int b) { return d < 2 ? kl_formnr(f, b, a) : d < 4 ? kl_formnr(a, b, f) : kl_formnr(a, f, b); }
static inline bool geformt(int d, int s, int a, int b)
{
	int f = s + (d & 1); if (!kl_formen) return false;
	if (d < 2) return ((kl_punkt[b][a] | kl_punkt[b][a + 1] | kl_punkt[b + 1][a] | kl_punkt[b + 1][a + 1]) >> f) & 1;
	if (d < 4) return ((kl_punkt[b][f] | kl_punkt[b + 1][f]) >> a) & 3;
	return ((kl_punkt[f][b] | kl_punkt[f][b + 1]) >> a) & 3;
}
static void form_dazu(int m, int d, int s, int a, int b)
{
	int f = s + (d & 1), e0 = fo(d, f, a, b), e1 = fo(d, f, a + 1, b), e2 = fo(d, f, a, b + 1), e3 = fo(d, f, a + 1, b + 1), bis = nqb > 48 ? nqb - 48 : 0;
	for (int i = nqb - 1; i >= bis; i--) {
		quad_t *q = &qb[i]; if (q->art != 4 || q->stoff != m) continue;
		if (q->b1 == b && q->a0 == a && q->a1 == a + 1 && e0 == e2 && e1 == e3 && fo(d, f, a, q->b0) == e0 && fo(d, f, a + 1, q->b0) == e1) { q->b1++; return; }
		if (q->a1 == a && q->b0 == b && q->b1 == b + 1 && e0 == e1 && e2 == e3 && fo(d, f, q->a0, b) == e0 && fo(d, f, q->a0, b + 1) == e2) { q->a1++; return; }
	}
	if (nqb < 1200) qb[nqb++] = (quad_t){m, a, b, a + 1, b + 1, 4};
}
/* Hauswechsel, der RSP ruht: alle Ebenen und alles Weggeworfene sofort frei, damit das neue Haus in einen leeren Speicher kommt */
void netz_leeren(int bild)
{
	for (int i = 0; i < EBENEN; i++) if (ebene[i].ecken) { ebene_t *e = &ebene[i]; netz_quads -= e->nquads; wegwerfen(e->ecken); e->ecken = NULL; e->gruppen = NULL; e->ngruppen = e->nquads = 0; }
	netz_aufraeumen(1 << 30); netz_aufraeumen(bild);
}
static void ebene_fertig(int p, int d, int s)
{
	ebene_t *e = &ebene[p]; netz_quads -= e->nquads;
	wegwerfen(e->ecken); e->ecken = NULL; e->gruppen = NULL; e->ngruppen = e->nquads = 0;
	if (!nqb) return; e->form = false; for (int i = 0; i < nqb; i++) if (qb[i].art == 4) e->form = true;
	gruppe_t gr[SLOTS * 2]; int ng = gruppieren(gr, SLOTS * 2, NULL);
	int gross = nqb * 2 * sizeof(T3DVertPacked);
	/* Ecken und Gruppen in einem Stueck: eine Anforderung, eine Freigabe */
	e->ecken = memalign(16, gross + ng * sizeof(gruppe_t)); if (!e->ecken) { int b = bild_jetzt; rspq_wait(); netz_aufraeumen(1 << 30); netz_aufraeumen(b); e->ecken = memalign(16, gross + ng * sizeof(gruppe_t)); } assertf(e->ecken, "Speicher fuer Ebene %d", p);
	e->gruppen = (gruppe_t *)((char *)e->ecken + gross); e->ngruppen = ng; e->nquads = nqb; netz_quads += nqb;
	memcpy(e->gruppen, gr, ng * sizeof(gruppe_t));
	ecken_schreiben(e->ecken, qb, nqb, NULL, d, s, NULL, 0);
	data_cache_hit_writeback(e->ecken, gross);
}

static const int OFF[6] = {-1, 1, -RX, RX, -RX * RZ, RX * RZ};
static void ebene_bauen(int d, int s, const uint32_t *ex, const uint32_t *dv, const uint32_t *dh, int nb)
{
	uint32_t da[2] = {0}; nqb = 0;
	for (int b = 0; b < nb; b++) {
		uint32_t v = ex[b];
		while (v) {
			int a = tief(v); v &= v - 1; int i = d < 2 ? I(s, b, a) : d < 4 ? I(a, b, s) : I(a, s, b);
			int nn = nachbarhaus(d < 2 ? s : a, d < 4 ? b : s, d < 2 ? a : d < 4 ? s : b), m = stoff_von(block[i], luft[i + OFF[d]], d, d < 2 ? s : a, d < 4 ? b : s, d < 2 ? a : d < 4 ? s : b) + nn * NACHBAR; bool k = gekerbt(d, s, a, b);
			int drei = dv && (dv[b] >> a & 1) ? 2 : dh && (dh[b] >> a & 1) ? 3 : 0;
			if (drei) { if (nqb < 1200) qb[nqb++] = (quad_t){m, a, b, a + 1, b + 1, drei}; }
			else if (k) { if (nqb < 1200) qb[nqb++] = (quad_t){m, a, b, a + 1, b + 1, 1}; }
			else if (geformt(d, s, a, b)) form_dazu(m, d, s, a, b);
			else { mk[m][b] |= 1u << a; da[nn] |= 1u << (m & (NACHBAR - 1)); }
		}
	}
	fassen(da[0], nb, 0); fassen(da[1], nb, NACHBAR);
	ebene_fertig(d * 24 + s, d, s);
}

void netz_rechnen(const float auge[3], bool alles)
{
	static int lo_alt[3]; static bool erst = true, fuss_alt;
	if (erst || fuss_alt != FUSSHAUS) { fuss_alt = FUSSHAUS; erst = false; alles = true; }
	/* Bereich der Kamera grob rastern, damit die Flut beim Drehen selten neu laeuft */
	int lo[3], hi[3]; bool anders = alles; static const int N[3] = {NX, NY, NZ};
	/* Figur im Raster: die Flut beginnt in ihrer Zelle und laeuft nur von ihr weg. Der Kasten ist 3 Zellen breit, damit nicht jeder Schritt neu rechnet */
	int c[3]; for (int i = 0; i < 3; i++) c[i] = (int)floorf(auge[i]);
	static int saat_alt = -1; bool drin = saat_an;
	if (drin) {
		bool neu = alles || saat_alt != 1 || !(sicht[c[1] + 1][c[2] + 1] >> (c[0] + 1) & 1); for (int i = 0; i < 3; i++) neu |= abs(c[i] - saat[i]) > 1;
		if (neu) { anders = true; for (int i = 0; i < 3; i++) saat[i] = c[i]; } for (int i = 0; i < 3; i++) { lo[i] = saat[i]; hi[i] = saat[i] + 2; }
	} else if (saat_alt) anders = true;
	saat_alt = drin;
	if (!drin) for (int i = 0; i < 3; i++) {
		int c = (int)floorf(auge[i]);
		if (c < 0) lo[i] = hi[i] = -1; else if (c >= N[i]) lo[i] = hi[i] = N[i] + 1; else { lo[i] = c / 6 * 6; hi[i] = lo[i] + 6; if (hi[i] >= N[i]) hi[i] = N[i]; lo[i]++; hi[i]++; }
		if (lo[i] != lo_alt[i]) anders = true;
		lo_alt[i] = lo[i];
	}
	bool schmutz = false; for (int i = 0; i < EBENEN; i++) schmutz |= netz_schmutz[i];
	netz_ebenen_neu = 0;
	/* Zu Fuss im Einsturz, der Kern rechnet schwer: das Haus nur jedes zweite Bild neu, es fehlen dann hoechstens fuer ein Bild ein paar Bruchstellen */
	extern mess_t mess_kern; static bool eben; if (!anders && (!schmutz || (eben && FUSSHAUS && mess_kern.letzte > TICKS_FROM_MS(12)))) { eben = false; return; }
	eben = true;
	MESS_AN(flut);
	flut(lo, hi);
	/* Ueber einer Schraege ist Luft: die Nachbarn sind dort zu sehen */
	if (FUSSHAUS) for (int y = 1; y < RY - 1; y++) for (int z = 1; z < RZ - 1; z++) { if (dachv[y][z]) sicht[y][z] |= dachv[y][z] & (sicht[y + 1][z] | sicht[y][z - 1]); if (dachh[y][z]) sicht[y][z] |= dachh[y][z] & (sicht[y + 1][z] | sicht[y][z + 1]); }
	feld_drehen(sichtT, sicht); feld_drehen(festT, fest); feld_drehen(dachvT, dachv); feld_drehen(dachhT, dachh);
	MESS_AUS(flut);
	MESS_AN(ebenen);
	for (int d = 0; d < 6; d++) {
		int ns = d == 4 || d == 5 ? NY : 24, nb = d == 4 || d == 5 ? NZ : NY;
		for (int s = 0; s < ns; s++) {
			uint32_t ex[24], ch = 0; int p = d * 24 + s;
			for (int b = 0; b < nb; b++) {
				uint32_t v;
				if (d < 2) v = festT[s + 1][b + 1] & sichtT[d ? s + 2 : s][b + 1] & ~((dachvT[s + 1][b + 1] & dachvT[d ? s + 2 : s][b + 1]) | (dachhT[s + 1][b + 1] & dachhT[d ? s + 2 : s][b + 1]));
				else if (d == 2) v = fest[b + 1][s + 1] & sicht[b + 1][s] & ~dachv[b + 1][s + 1];
				else if (d == 3) v = fest[b + 1][s + 1] & sicht[b + 1][s + 2] & ~dachh[b + 1][s + 1];
				else if (d == 4) v = s ? fest[s + 1][b + 1] & sicht[s][b + 1] : 0;
				else v = fest[s + 1][b + 1] & sicht[s + 2][b + 1] & ~(dachv[s + 1][b + 1] | dachh[s + 1][b + 1]);
				v = v >> 1 & 0xFFFFFF; ex[b] = v; ch |= v ^ ex_alt[p][b]; ex_alt[p][b] = v;
			}
			if (!ch && !netz_schmutz[p] && !alles) continue;
			netz_schmutz[p] = false; netz_ebenen_neu++;
			if (d < 2) { uint32_t dv[24], dh[24]; for (int b = 0; b < nb; b++) { dv[b] = dachvT[s + 1][b + 1] >> 1; dh[b] = dachhT[s + 1][b + 1] >> 1; } ebene_bauen(d, s, ex, dv, dh, nb); }
			else ebene_bauen(d, s, ex, NULL, NULL, nb);
		}
	}
	for (int k = 0; k < nschraegen; k++) {
		int h = schraege[k].hinten, c = schraege[k].c, p = 144 + k; uint32_t ch = 0, ex[NY];
		for (int y = 0; y < NY; y++) {
			int z = h ? c - y : c + y; uint32_t v = 0;
			if (z >= 0 && z < NZ) v = (h ? dachh : dachv)[y + 1][z + 1] & (sicht[y + 2][z + 1] | sicht[y + 1][h ? z + 2 : z]);
			v = v >> 1 & 0xFFFFFF; ex[y] = v; ch |= v ^ ex_alt[p][y]; ex_alt[p][y] = v;
		}
		if (!ch && !netz_schmutz[p] && !alles) continue;
		netz_schmutz[p] = false; netz_ebenen_neu++; nqb = 0; uint32_t dn[2] = {0};
		for (int y = 0; y < NY; y++) for (uint32_t v = ex[y]; v; v &= v - 1) {
			int a = tief(v), m = stoff_schraege(a, y, h ? c - y : c + y), nn = nachbarhaus(a, y, h ? c - y : c + y) * NACHBAR, z0 = h ? c - y + 1 : c + y, z1 = h ? c - y : c + y + 1;
			if (kerben_an && ((kerbe[y][z0] | kerbe[y + 1][z1]) >> a & 3)) { if (nqb < 1200) qb[nqb++] = (quad_t){m + nn, a, y, a + 1, y + 1, 1}; }
			else { mk[m + nn][y] |= 1u << a; dn[nn != 0] |= 1u << m; }
		}
		fassen(dn[0], NY, 0); fassen(dn[1], NY, NACHBAR);
		ebene_fertig(p, 6 + h, c);
	}
	MESS_AUS(ebenen);
}

/* --- Bruchstueck: eigenes Netz aus einer Blockliste --- */
enum { STUECKFLAECHEN = 1300 };
int stueck_netz(const zelle_t *z, int n, const float ort[3], T3DVertPacked **ecken, gruppe_t *gr, int maxgr, int *nquads, bool fein, float schaden)
{
	schaden_jetzt = schaden; zerlegt = !fein; static uint8_t drin[RN]; static quad_t alle[STUECKFLAECHEN]; static uint16_t wohin[STUECKFLAECHEN]; static struct { int8_t d, s; int16_t ab, n; } lage[24 * 4 + 25 * 2 + 80]; int nl = 0; static uint16_t norm[8];
	int lo[3] = {99, 99, 99}, hi[3] = {-1, -1, -1}, nv = 0, na = 0; kb = kerbe_stueck;
	if (!norm[0]) { static const float N[8][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0},{0,.707f,-.707f},{0,.707f,.707f}}; for (int d = 0; d < 8; d++) norm[d] = t3d_vert_pack_normal(&(fm_vec3_t){{N[d][0], N[d][1], N[d][2]}}); }
	for (int i = 0; i < n; i++) {
		drin[I(z[i].x, z[i].y, z[i].z)] = z[i].m;
		int c[3] = {z[i].x, z[i].y, z[i].z}; for (int k = 0; k < 3; k++) { if (c[k] < lo[k]) lo[k] = c[k]; if (c[k] > hi[k]) hi[k] = c[k]; }
	}
	for (int d = 0; d < 6; d++) for (int s = lo[d >> 1 == 0 ? 0 : d >> 1 == 1 ? 2 : 1], e = hi[d >> 1 == 0 ? 0 : d >> 1 == 1 ? 2 : 1]; s <= e; s++) {
		uint32_t da = 0, dd = 0; nqb = 0; int b0 = d < 4 ? lo[1] : lo[2], b1 = d < 4 ? hi[1] : hi[2], a0 = d < 2 ? lo[2] : lo[0], a1 = d < 2 ? hi[2] : hi[0];
		for (int b = b0; b <= b1; b++) for (int a = a0; a <= a1; a++) {
			int i = d < 2 ? I(s, b, a) : d < 4 ? I(a, b, s) : I(a, s, b), m = drin[i];
			if (!m || drin[i + OFF[d]]) continue;
			if ((m == M_DACHV && (d == 2 || d == 5)) || (m == M_DACHH && (d == 3 || d == 5))) continue;
			if (m == M_DING) continue; int l = block[i + OFF[d]] ? L_BRUCH : luft[i + OFF[d]], t = stoff_von(m, l, d, d < 2 ? s : a, d < 4 ? b : s, d < 2 ? a : d < 4 ? s : b);
			if ((m == M_DACHV || m == M_DACHH) && d < 2) { if (nqb < 1200) qb[nqb++] = (quad_t){t, a, b, a + 1, b + 1, m == M_DACHV ? 2 : 3}; }
			else if (gekerbt(d, s, a, b)) { if (nqb < 1200) qb[nqb++] = (quad_t){t, a, b, a + 1, b + 1, 1}; }
			else if (geformt(d, s, a, b)) { if (nqb < 1200) qb[nqb++] = (quad_t){t, a, b, a + 1, b + 1, 4}; }
			else if (fein && l == L_AUSSEN && na + nqb < STUECKFLAECHEN - 300) qb[nqb++] = (quad_t){t, a, b, a + 1, b + 1, 0};
			else { int dunkel = !fein && (mitgift[mitgift_nr[d < 2 ? ST_IDX(s, b, a) : d < 4 ? ST_IDX(a, b, s) : ST_IDX(a, s, b)]][d] >> 6 & 31) < 13 ? NACHBAR : 0; mk[t + dunkel][b] |= 1u << a; if (dunkel) dd |= 1u << t; else da |= 1u << t; }
		}
		fassen(da, 24, 0); fassen(dd, 24, NACHBAR);
		if (nqb && na + nqb <= STUECKFLAECHEN) { lage[nl++] = (typeof(lage[0])){d, s, na, nqb}; memcpy(alle + na, qb, nqb * sizeof(quad_t)); na += nqb; }
	}
	for (int h = 0; h < 2; h++) for (int c = 0; c < 40; c++) {   /* Dachschraegen */
		uint32_t da = 0; nqb = 0; int cc = h ? c : c - 15;
		for (int y = lo[1]; y <= hi[1]; y++) { int zz = h ? cc - y : cc + y; if (zz < lo[2] || zz > hi[2]) continue; for (int x = lo[0]; x <= hi[0]; x++) if (drin[I(x, y, zz)] == (h ? M_DACHH : M_DACHV)) { int m = stoff_schraege(x, y, zz); mk[m][y] |= 1u << x; da |= 1u << m; } }
		if (!da) continue;
		fassen(da, NY, 0);
		if (na + nqb <= STUECKFLAECHEN) { lage[nl++] = (typeof(lage[0])){6 + h, cc, na, nqb}; memcpy(alle + na, qb, nqb * sizeof(quad_t)); na += nqb; }
	}
	for (int i = 0; i < n; i++) drin[I(z[i].x, z[i].y, z[i].z)] = 0;
	/* nach Stoff ordnen, dann erst die Ecken an ihren Platz schreiben: das spart einen Zwischenpuffer von 83 KB */
	const int gross = na * 2 * sizeof(T3DVertPacked) + 16; for (int i = 0; i < 2; i++) {      /* dazu 8 KB Luft fuer den Zeichenblock. Reicht es nicht: warten, alles Weggeworfene gleich freigeben, noch einmal */
		*ecken = memalign(16, gross); void *luft = malloc(8192); free(luft); if (*ecken && luft) break;
		free(*ecken); *ecken = NULL; if (!i) { int b = bild_jetzt; rspq_wait(); netz_aufraeumen(1 << 30); netz_aufraeumen(b); }
	}
	if (!*ecken) { *nquads = 0; kb = kerbe; return 0; }      /* immer noch voll: das Stueck fehlt im Bild, bis Platz ist, aber nichts stuerzt ab */
	int ng = 0; memset(wohin, 255, na * sizeof wohin[0]);
	for (int m = 1; m < SLOTS; m++) {
		int ab = nv; for (int i = 0; i < na; i++) if ((alle[i].stoff & (NACHBAR - 1)) == m) wohin[i] = nv++;
		if (nv > ab) { if (ng < maxgr) gr[ng++] = (gruppe_t){.stoff = m, .n = nv - ab, .erste = ab}; else break; }
	}
	for (int i = 0; i < nl; i++) ecken_schreiben(*ecken, alle + lage[i].ab, lage[i].n, wohin + lage[i].ab, lage[i].d, lage[i].s, ort, norm[lage[i].d]);
	data_cache_hit_writeback(*ecken, na * 2 * sizeof(T3DVertPacked)); *nquads = na; kb = kerbe;
	return ng;
}
