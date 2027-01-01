/* Zeichnen der Koerper aus kern/koerper.c. Ein Koerper behaelt seine Bloecke im Raster (koe_wem), sein Netz liegt
 * deshalb in Rasterkoordinaten, und die Matrix dreht es: Welt = pos + R * (Raster - cm). */
#include "welt.h"
#include "kleid.h"
#include "klang.h"
#include <malloc.h>
#include <string.h>

typedef struct { int gebaut; uint16_t kopf, n, netz_n; int8_t ngr; bool dreckig; T3DVertPacked *ecken; rspq_block_t *liste; int nquads; gruppe_t gr[SLOTS]; } anzeige_t;
static anzeige_t an[KOE_KOERPER]; static uint16_t nach[ST_ZELLEN];
static zelle_t zl[ST_ZELLEN]; static bool abgleichen[KOE_KOERPER];
static struct { float x, z, y, riss, sonne; bool glas, frisch; } mit[KOE_KOERPER];      /* Mitgift: Schieflage des Hauses beim Loesen (klingt ab), Anteil gerissener Bloecke, Sonne (32 = voll), Scheiben schon gesprungen, noch wie im Haus */
T3DVertPacked *wuerfel; static bool schutt_faellig;
float hoehe[25][25]; bool schutt_neu; int wach, wuerfel_da, stueck_quads;
MESS_PLATZ(stueckbau); MESS_PLATZ(stueckliste); MESS_PLATZ(schutt);

static void netz_weg(anzeige_t *a) { block_wegwerfen(a->liste); netz_wegwerfen(a->ecken); a->liste = NULL; a->ecken = NULL; stueck_quads -= a->nquads; a->nquads = 0; a->netz_n = 0; }
float schub_b[KOE_BROCKEN][2], schub_k[KOE_KOERPER][2];      /* zu Fuss: kleiner Schutt, den die Figur beiseite geschoben hat. Nur Anzeige, der Kern laesst ihn liegen */
void stuecke_leeren(void)
{
	memset(schub_b, 0, sizeof schub_b); memset(schub_k, 0, sizeof schub_k);
	for (int i = 0; i < KOE_KOERPER; i++) { if (an[i].liste) netz_weg(&an[i]); an[i] = (anzeige_t){.kopf = ST_KEINE}; abgleichen[i] = false; memset(&mit[i], 0, sizeof mit[i]); }
	memset(hoehe, 0, sizeof hoehe); memset(mitgift_nr, 0, sizeof mitgift_nr); mitgift_n = 1; free(mitgift); mitgift = calloc(ab_bau.nh + ab_bau.nn + 1, sizeof mitgift[0]); assertf(mitgift, "Speicher fuer das Licht der Stuecke"); schutt_neu = true; schutt_faellig = false;
	if (!wuerfel) {
		/* Wuerfel mit einem Block Kante, Mitte im Ursprung */
		static const int8_t N[6][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0}}; wuerfel = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 12);
		for (int d = 0; d < 6; d++) {
			int ax = d < 2 ? 0 : d < 4 ? 2 : 1, a = d < 2 ? 2 : 0, b = d < 4 ? 1 : 2, s = d & 1 ? 8 : -8; int16_t p[4][3], st[4][2]; uint16_t n = t3d_vert_pack_normal(&(fm_vec3_t){{N[d][0], N[d][1], N[d][2]}});
			for (int c = 0; c < 4; c++) { int e = (d == 1 || d == 2 || d == 5) ? c ^ 1 : c; p[c][ax] = s; p[c][a] = e & 1 ? 8 : -8; p[c][b] = e & 2 ? 8 : -8; st[c][0] = (e & 1) * 512; st[c][1] = (e >> 1) * 512; }
			for (int h = 0; h < 2; h++) { int A = h * 2, B = A + 1; wuerfel[d * 2 + h] = (T3DVertPacked){.posA = {p[A][0], p[A][1], p[A][2]}, .normA = n, .posB = {p[B][0], p[B][1], p[B][2]}, .normB = n, .rgbaA = ~0u, .rgbaB = ~0u, .stA = {st[A][0], st[A][1]}, .stB = {st[B][0], st[B][1]}}; }
		}
	}
}

static void netz_bauen(int k)
{
	MESS_AN(stueckbau);
	anzeige_t *a = &an[k]; int n = 0; if (a->liste) netz_weg(a);
	for (uint16_t c = a->kopf; c != ST_KEINE; c = nach[c]) if (ab_bau.sicht[c] != M_STAHL) zl[n++] = (zelle_t){c % NX, c / ST_LAGE, c / NX % NZ, ab_bau.sicht[c]};
	a->dreckig = false; a->netz_n = n; if (!n) { MESS_AUS(stueckbau); return; }
	static const float NULLPUNKT[3] = {0, 0, 0};
	a->ngr = stueck_netz(zl, n, NULLPUNKT, &a->ecken, a->gr, SLOTS, &a->nquads, mit[k].frisch, mit[k].riss); stueck_quads += a->nquads; if (!a->ecken) a->dreckig = true;
	rspq_block_begin();
	for (int i = 0; i < a->ngr; i++) {
		rspq_block_run(stoff_laden[a->n < 40][a->gr[i].stoff]);
		for (int o = 0; o < a->gr[i].n; o += 16) { int q = a->gr[i].n - o; if (q > 16) q = 16; t3d_vert_load(a->ecken + (a->gr[i].erste + o) * 2, 0, q * 4); t3d_quad_draw_unindexed(0, q); }
		t3d_tri_sync();
	}
	a->liste = rspq_block_end();
	MESS_AUS(stueckbau);
}
void stuecke_neu(int k, const u16 *z, int n)
{
	anzeige_t *a = &an[k]; if (a->liste) netz_weg(a); schub_k[k][0] = schub_k[k][1] = 0;
	mit[k].x = neig_x; mit[k].z = neig_z; mit[k].y = setzung; mit[k].riss = 0; mit[k].sonne = 32; mit[k].glas = false; mit[k].frisch = true;
	for (int i = 0; i < n; i++) { int c = z[i], k = mitgift_nr[c]; if (!k) { if (mitgift_n > ab_bau.nh + ab_bau.nn) continue; mitgift_nr[c] = k = mitgift_n++; } for (int d = 0; d < 6; d++) mitgift[k][d] = licht_mitgift(d, c % NX, c / ST_LAGE, c / NX % NZ); }
	a->kopf = ST_KEINE; a->n = n; for (int i = 0; i < n; i++) { nach[z[i]] = a->kopf; a->kopf = z[i]; }
	netz_bauen(k);
}
void stueck_dreckig(int k) { if ((unsigned)k < KOE_KOERPER) an[k].dreckig = true; }
void stuecke_geteilt(int neu, int alt) { if (alt < KOE_KOERPER) mit[alt].frisch = false; if (neu < KOE_KOERPER && alt < KOE_KOERPER) mit[neu] = mit[alt]; if (neu < KOE_KOERPER) abgleichen[neu] = true; if (alt < KOE_KOERPER) abgleichen[alt] = true; }
void stuecke_schutt(void) { schutt_faellig = true; }

/* Bloecke haben den Koerper gewechselt oder sind abgeplatzt: jede Liste neu nach koe_wem verteilen */
static void verteilen(int k)
{
	anzeige_t *a = &an[k]; uint16_t c = a->kopf; int alt = a->n; a->kopf = ST_KEINE; a->n = 0;
	while (c != ST_KEINE) { uint16_t w = nach[c]; int m = koe_wem(c) - 2; if (m >= 0) { anzeige_t *b = &an[m]; nach[c] = b->kopf; b->kopf = c; b->n++; if (m != k) b->dreckig = true; } c = w; }
	if (a->n != alt) a->dreckig = true;
}
static void schutt_lesen(void)
{
	MESS_AN(schutt);
	for (int b = 1; b < 24; b++) for (int a = 1; a < 24; a++) {
		int x = a * 2 - 12, z = b * 2 - 12, s = 0, m = 0;
		for (int j = -1; j < 1; j++) for (int i = -1; i < 1; i++) { int h = koe_schutt(x + i, z + j); s += h; if (h > m) m = h; }
		hoehe[b][a] = (s + m * 2) * (1.f / 96);
	}
	schutt_neu = true;
	MESS_AUS(schutt);
}
void stuecke_pflegen(void)
{
	static int takt; takt++; wach = 0;
	for (int k = 0; k < KOE_KOERPER; k++) { const KoeKoerper *q = koe_koerper(k); wach += q->zustand == KOE_WACHT; if (q->zustand > KOE_BAUT ? q->n != an[k].n : an[k].n) abgleichen[k] = true; }
	for (int k = 0; k < KOE_KOERPER; k++) if (abgleichen[k]) { abgleichen[k] = false; verteilen(k); }
	/* Hoechstens so viele Bloecke je Bild in neue Netze. Zuerst Koerper ohne Netz, die waeren sonst unsichtbar */
	extern mess_t mess_kern; const int voll = mess_kern.letzte > TICKS_FROM_MS(11) ? 130 : 260; int frei = voll;      /* rechnet der Kern gerade schwer, kommen weitere Netze ein Bild spaeter und das Nachbessern vorhandener nur jedes zweite, im schwersten Einsturz jedes vierte Bild */
	for (int r = 0; r < (voll < 260 && takt & (mess_kern.letzte > TICKS_FROM_MS(16) ? 3 : 1) ? 1 : 2); r++) for (int i = 0; i < KOE_KOERPER && frei > 0; i++) {
		int k = (i + takt) % KOE_KOERPER; if (!an[k].dreckig || (!r && an[k].liste)) continue;
		/* Beim Kippen broeckelt vorn alle paar Ticks etwas ab. Ein grosses Netz deswegen jedes Mal neu zu bauen kostete je 30 bis 40 ms: hoechstens alle 14 Bilder, ausser es fehlt wirklich viel */
		if (an[k].liste && an[k].n > 200 && takt - an[k].gebaut < 14 && (an[k].netz_n - an[k].n) * 12 < an[k].n) continue;
		an[k].gebaut = takt;
		if (an[k].n > frei && frei < voll) continue;
		frei -= an[k].n + 20; netz_bauen(k);
	}
	if (schutt_faellig && !(takt & 3)) { schutt_faellig = false; schutt_lesen(); }
}

static void ort(const KoeKoerper *q, const float l[3], float o[3])
{
	for (int j = 0; j < 3; j++) o[j] = q->pos[j] * (1.f / 65536) + ((q->R[j][0] * (l[0] - q->cm[0] * (1.f / 1024)) + q->R[j][1] * (l[1] - q->cm[1] * (1.f / 1024)) + q->R[j][2] * (l[2] - q->cm[2] * (1.f / 1024))) * (1.f / 16384));
}
/* ---- Bild zwischen zwei Ticks. Gemischt wird die Matrix selbst (Ort des Rasterursprungs und Drehung), nicht der Schwerpunkt:
 * der springt, wenn Bloecke abplatzen. Ein neues Stueck beginnt an seinem Platz im Haus oder in der Lage dessen, von dem es abbrach ---- */
typedef struct { float o[3], R[3][3]; bool da; } lage_t;
static lage_t alt[KOE_KOERPER]; float zwischen = 1;
static void lage(const KoeKoerper *q, lage_t *l)
{
	static const float N[3] = {0, 0, 0}; ort(q, N, l->o); for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) l->R[r][c] = q->R[r][c] * (1.f / 16384);
	int i = q - koe_koerper(0); if (fabsf(mit[i].x) + fabsf(mit[i].z) + mit[i].y > .001f) for (int r = 0; r < 3; r++) l->R[r][1] += l->R[r][0] * mit[i].x + l->R[r][2] * mit[i].z - l->R[r][1] * mit[i].y;
}
void stuecke_merken(void) { for (int i = 0; i < KOE_KOERPER; i++) { mit[i].x *= .9f; mit[i].z *= .9f; mit[i].y *= .9f; const KoeKoerper *q = koe_koerper(i); if ((alt[i].da = q->zustand == KOE_WACHT || q->zustand == KOE_RUHT)) { lage(q, &alt[i]); } } }
static void lage_jetzt(int i, lage_t *l)
{
	const KoeKoerper *q = koe_koerper(i); lage(q, l); if (zwischen >= 1 || q->zustand != KOE_WACHT) return;
	const lage_t HAUS = {{0, 0, 0}, {{1, neig_x, 0}, {0, 1 - setzung, 0}, {0, neig_z, 1}}, true}; const lage_t *v = alt[i].da ? &alt[i] : q->eltern != 255 && alt[q->eltern].da ? &alt[q->eltern] : &HAUS; float a = 1 - zwischen;
	for (int r = 0; r < 3; r++) { l->o[r] += (v->o[r] - l->o[r]) * a; for (int c = 0; c < 3; c++) l->R[r][c] += (v->R[r][c] - l->R[r][c]) * a; }
}
void stueck_lage(int k, float o[3], float R[3][3]) { lage_t l; lage_jetzt(k, &l); memcpy(o, l.o, sizeof l.o); memcpy(R, l.R, sizeof l.R); }
int stuecke_schatten(float (*pk)[4], int max)
{
	int np = 0;
	for (int i = 0; i < KOE_KOERPER; i++) {
		const KoeKoerper *q = koe_koerper(i); if (!an[i].liste || q->n < 8) continue;
		float m[3], h[3]; for (int j = 0; j < 3; j++) { m[j] = (q->lo[j] + q->hi[j] + 1) * .5f; h[j] = (q->hi[j] + 1 - q->lo[j]) * .5f; }
		for (int j = 0; j < 5 && np < max; j++) {
			float l[3] = {m[0], m[1], m[2]}; int a = h[0] > h[2] ? 0 : 2; if (j < 4) { l[a] += (j & 1 ? .55f : -.55f) * h[a]; l[1] += (j & 2 ? .55f : -.55f) * h[1]; }
			ort(q, l, pk[np]); pk[np++][3] = q->radius * (.7f / 256);
		}
	}
	return np;
}
/* Staub, den ein fallendes Stueck macht: unter der Unterkante herausgedrueckt und aus den Fenstern geblasen. Menge nach Tempo und Groesse */
void stuecke_staub(void)
{
	static const int8_t R[6][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0}}; int wolken = 7;
	for (int i = 0; i < KOE_KOERPER && wolken > 0; i++) {
		const KoeKoerper *q = koe_koerper(i); if (q->zustand != KOE_WACHT || q->n < 12 || !an[i].liste) continue;
		float vy = q->v[1] * (-1.f / 65536); if (vy < .035f) continue; if (vy > .5f) vy = .5f;
		float gr = sqrtf(q->n), menge = vy * gr * 1.1f, m[3], h[3]; for (int j = 0; j < 3; j++) { m[j] = (q->lo[j] + q->hi[j] + 1) * .5f; h[j] = (q->hi[j] + 1 - q->lo[j]) * .5f; }
		int n = menge + zf(0, 1); if (n > 4) n = 4;
		for (int j = 0; j < n; j++, wolken--) {
			/* Rand der Unterseite: im Raster unten, gedreht mit dem Stueck. Liegt der Punkt hoch ueber dem Boden, nur ein Fetzen */
			float l[3], p[3], c[3], a = zf(-1, 1), s = zufall() & 1 ? 1 : -1; bool quer = zf(0, h[0] + h[2]) < h[0]; l[0] = m[0] + (quer ? a : s) * h[0]; l[2] = m[2] + (quer ? s : a) * h[2]; l[1] = q->lo[1]; ort(q, l, p);
			for (int k = 0; k < 3; k++) c[k] = q->pos[k] * (1.f / 65536);
			float dx = p[0] - c[0], dz = p[2] - c[2], d = sqrtf(dx * dx + dz * dz) + .1f, w = .05f + vy * .9f; if (p[1] > 6) { if (j) continue; w *= .4f; }
			staubstoss(p[0], p[1] < .4f ? .4f : p[1], p[2], dx / d * w, .012f + vy * .10f, dz / d * w, .7f + gr * .035f, p[1] > 6 ? 60 : 130);
		}
		if (vy > .06f && q->n > 40) {
			int weiter = zufall() % q->n; uint16_t z = an[i].kopf; while (weiter-- && z != ST_KEINE) z = nach[z];
			for (int k = 0; k < 40 && z != ST_KEINE; k++, z = nach[z]) if (ab_bau.sicht[z] == M_GLAS || ab_bau.sicht[z] == M_SCHERBE) {
				int x = z % NX, y = z / ST_LAGE, zz = z / NX % NZ, r; for (r = 0; r < 4; r++) if (!ab_bau.stoff[ST_IDX(x + R[r][0], y, zz + R[r][2])]) break;
				if (r == 4 || x + R[r][0] < 0 || x + R[r][0] >= NX || zz + R[r][2] < 0 || zz + R[r][2] >= NZ) continue;
				float l[3] = {x + .5f + R[r][0] * .6f, y + .5f, zz + .5f + R[r][2] * .6f}, p[3], v[3]; ort(q, l, p); for (int j = 0; j < 3; j++) v[j] = (q->R[j][0] * R[r][0] + q->R[j][2] * R[r][2]) * ((.10f + vy * .8f) / 16384);
				staubstoss(p[0], p[1], p[2], v[0], v[1] + .01f, v[2], .5f, 140); wolken--; break;
			}
		}
	}
}
void stueck_getroffen(int k, float w)
{
	if ((unsigned)k >= KOE_KOERPER) return; const KoeKoerper *q = koe_koerper(k); float r = mit[k].riss; mit[k].riss += w * .5f; if (mit[k].riss > .8f) mit[k].riss = .8f; if ((int)(mit[k].riss * 6) > (int)(r * 6)) an[k].dreckig = true;
	if (mit[k].glas || w < .11f) return; mit[k].glas = true; int laut = 0;
	for (uint16_t c = an[k].kopf; c != ST_KEINE; c = nach[c]) if (ab_bau.sicht[c] == M_GLAS) {
		ab_bau.sicht[c] = M_SCHERBE; an[k].dreckig = true; float l[3] = {c % NX + .5f, c / ST_LAGE + .5f, c / NX % NZ + .5f}, p[3]; ort(q, l, p); if (laut++ < 9) splitter_von(p[0], p[1], p[2], M_GLAS, 5, .16f);
	}
	if (laut) { float o[3]; for (int j = 0; j < 3; j++) o[j] = q->pos[j] * (1.f / 65536); klang(TON_BRUCH_GLAS, 120, o); }
}
/* Bewehrung: wo Beton reisst, ragen Eisen aus der Bruchstelle. Sie haengen an ihrem Block und gehen mit ihm */
static struct { uint16_t c; uint8_t r, form; } eisen[EISEN]; static int eisen_n;
void eisen_neu(uint16_t c, int r)
{
	for (int i = 0; i < 2; i++) eisen[eisen_n++ % EISEN] = (typeof(eisen[0])){c, r, zufall()};
}
void eisen_leeren(void) { eisen_n = 0; for (int i = 0; i < EISEN; i++) eisen[i].c = ST_KEINE; }
int eisen_bauen(T3DVertPacked *v, const float auge[3])
{
	static const int8_t R[6][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0}}; int n = 0;
	for (int i = 0; i < EISEN; i++) {
		int c = eisen[i].c, f = eisen[i].form, w; if (c == ST_KEINE || !(w = koe_wem(c))) continue;
		const int8_t *r = R[eisen[i].r]; float g[3] = {c % NX + .5f, c / ST_LAGE + .5f, c / NX % NZ + .5f}, a[3], b[3], qa = ((f & 7) - 3.5f) * .1f, qb = ((f >> 3 & 7) - 3.5f) * .1f, la = .95f + (f >> 6) * .30f;
		g[0] += r[0] * .45f + (r[0] ? 0 : qa); g[1] += r[1] * .45f + (r[1] ? 0 : r[0] ? qa : qb); g[2] += r[2] * .45f + (r[2] ? 0 : qb);
		float h[3] = {g[0] + r[0] * la + qb * .5f, g[1] + r[1] * la - (r[1] ? 0 : .22f * la), g[2] + r[2] * la + qa * .5f};
		if (w == 1) { for (int j = 0; j < 3; j++) a[j] = g[j], b[j] = h[j]; a[0] += a[1] * neig_x; a[2] += a[1] * neig_z; b[0] += b[1] * neig_x; b[2] += b[1] * neig_z; } else { const KoeKoerper *q = koe_koerper(w - 2); ort(q, g, a); ort(q, h, b); }
		float d[3], s[3], e[3]; for (int j = 0; j < 3; j++) d[j] = b[j] - a[j], e[j] = a[j] - auge[j]; s[0] = d[1] * e[2] - d[2] * e[1]; s[1] = d[2] * e[0] - d[0] * e[2]; s[2] = d[0] * e[1] - d[1] * e[0];
		float l = s[0] * s[0] + s[1] * s[1] + s[2] * s[2]; if (l < .01f) continue; l = .11f / sqrtf(l) * E;
		for (int k = 0; k < 2; k++) { float *p = k ? b : a, m = k ? .7f : 1; uint32_t fa = k ? 0xC87848FF : 0x54281CFF; v[n * 2 + k] = (T3DVertPacked){.posA = {p[0] * E - s[0] * l * m, p[1] * E - s[1] * l * m, p[2] * E - s[2] * l * m}, .posB = {p[0] * E + s[0] * l * m, p[1] * E + s[1] * l * m, p[2] * E + s[2] * l * m}, .rgbaA = fa, .rgbaB = fa}; }
		n++;
	}
	return n;
}
static void licht_bei(const float p[3], float ra, float *weich)
{
	/* Sonne am Rand des Stuecks auf der Sonnenseite messen, sonst sieht es seinen eigenen alten Platz im Haus */
	static const int8_t O[4][2] = {{0, 0}, {1, 1}, {-1, 0}, {0, -1}}; int s = 0; fm_vec3_t so = {{sonne_richtung[0], sonne_richtung[1], sonne_richtung[2]}};
	for (int j = 0; j < 4; j++) s += sonne_bei((int)floorf(p[0] + sonne_richtung[0] * ra) + O[j][0], (int)(p[1] + sonne_richtung[1] * ra), (int)floorf(p[2] + sonne_richtung[2] * ra) + O[j][1]);
	/* langsam zum gemessenen Wert: beim Loesen steckt der Schatten schon in den Ecken */
	if (weich) { *weich += (s - *weich) * .06f; s = *weich; }
	t3d_light_set_directional(0, (uint8_t[4]){s * 7.9f * sonne_stueck[0], s * 7.9f * sonne_stueck[1], s * 7.9f * sonne_stueck[2], 0}, &so);
}
bool stueck_matrix(int k, T3DMat4 *g)      /* fuer Aufsaetze (umgebung.c) */
{
	if (!an[k].liste || koe_koerper(k)->zustand == KOE_FREI) return false; lage_t l; lage_jetzt(k, &l); g->m[0][3] = g->m[1][3] = g->m[2][3] = 0; g->m[3][3] = 1;
	for (int c = 0; c < 3; c++) { for (int r = 0; r < 3; r++) g->m[c][r] = l.R[r][c]; g->m[3][c] = l.o[c] * E; } return true;
}
void stuecke_zeichnen(T3DMat4FP *mat, int max)
{
	MESS_AN(stueckliste); int nm = 0;
	/* Risse der Stuecke: Maske im Stoff mal Schaden im Alpha der Grundfarbe */
	rdpq_mode_combiner(RDPQ_COMBINER2((TEX0, 0, SHADE, 0), (SHADE, PRIM, TEX0, 0), (ENV, COMBINED, COMBINED_ALPHA, COMBINED), (0, 0, 0, 1))); rdpq_set_env_color(RGBA32(24, 16, 14, 255)); T3DMat4 g; g.m[0][3] = g.m[1][3] = g.m[2][3] = 0; g.m[3][3] = 1;
	for (int i = 0; i < KOE_KOERPER; i++) {
		const KoeKoerper *q = koe_koerper(i); if (!an[i].liste || q->zustand == KOE_FREI || stueck_wartet(i)) continue;
		lage_t l; lage_jetzt(i, &l); float p[3]; for (int j = 0; j < 3; j++) p[j] = q->pos[j] * (1.f / 65536);
		licht_bei(p, q->radius * (.8f / 256) + 1, &mit[i].sonne);
		for (int c = 0; c < 3; c++) { for (int r = 0; r < 3; r++) g.m[c][r] = l.R[r][c]; g.m[3][c] = l.o[c] * E; } g.m[3][0] += schub_k[i][0] * E; g.m[3][2] += schub_k[i][1] * E;
		T3DMat4FP *f = &mat[nm++]; t3d_mat4_to_fixed_3x4(f, &g); t3d_matrix_push(f); rdpq_set_prim_color(RGBA32(255, 255, 255, 0)); rspq_block_run(an[i].liste); t3d_matrix_pop(1);
	}
	/* lose Bloecke, nach Stoff geordnet */
	static const uint8_t ST[ST_STOFFE] = {0, SL_BZ, SL_BH, SL_BB, 0, SL_BB}; wuerfel_da = 0;
	for (int s = ST_ZIEGEL; s <= ST_STAHL; s++) {
		if (s == ST_GLAS) continue; bool erst = true;
		for (int i = 0; i < KOE_BROCKEN && wuerfel_da < WUERFEL && nm < max; i++) {
			const KoeBrocken *b = koe_brocken(i); if (!b->art || b->stoff != s) continue;
			if (erst) { if (!wuerfel_da) rdpq_set_prim_color(RGBA32(255, 255, 255, 120)); rspq_block_run(stoff_laden[1][ST[s]]); erst = false; t3d_light_set_directional(0, (uint8_t[4]){190 * sonne_stueck[0], 190 * sonne_stueck[1], 190 * sonne_stueck[2], 0}, &(fm_vec3_t){{sonne_richtung[0], sonne_richtung[1], sonne_richtung[2]}}); }
			float a = (b->dreh + (b->art == 1 ? b->alter * 6 : 0)) * (6.2831853f / 256), e = b->dreh * .11f, sa = fm_sinf(a), ca = fm_cosf(a), se = fm_sinf(e), ce = fm_cosf(e), gr = .8f;
			g.m[0][0] = ca * gr; g.m[0][1] = sa * ce * gr; g.m[0][2] = sa * se * gr; g.m[1][0] = -sa * gr; g.m[1][1] = ca * ce * gr; g.m[1][2] = ca * se * gr; g.m[2][0] = 0; g.m[2][1] = -se * gr; g.m[2][2] = ce * gr;
			for (int j = 0; j < 3; j++) g.m[3][j] = (b->pos[j] - (b->art == 1 ? b->v[j] * 4 * (1 - zwischen) : 0)) * (E / 65536.f); if (b->art == 1) schub_b[i][0] = schub_b[i][1] = 0; g.m[3][0] += schub_b[i][0] * E; g.m[3][2] += schub_b[i][1] * E;
			T3DMat4FP *f = &mat[nm++]; t3d_mat4_to_fixed_3x4(f, &g); t3d_matrix_push(f); t3d_vert_load(wuerfel, 0, 24); t3d_quad_draw_unindexed(0, 6); t3d_matrix_pop(1); wuerfel_da++;
		}
		if (!erst) t3d_tri_sync();
	}
	rdpq_mode_combiner(RDPQ_COMBINER1((TEX0, 0, SHADE, 0), (0, 0, 0, TEX0)));
	nm += requisiten_zeichnen(mat + nm, max - nm);
	if (nm) data_cache_writeback_invalidate_all();
	MESS_AUS(stueckliste);
}
