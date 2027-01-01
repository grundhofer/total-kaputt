#include "innen.h"
#include "klang.h"
#include <malloc.h>
#include <string.h>
innen_t innen;
enum { FEIN = 64, STRAHLEN = OEFF_MAX, LAMPEN = LAMPEN_MAX, SAECKE = 30 };
#define O raum.oeff
static uint8_t weich[16 * 16] __attribute__((aligned(16)));      /* Querschnitt der Lichtbahn: weich zum Rand, leicht streifig */
enum { KOERNER = 72 }; static TPXParticleS16 *korn[BILDER]; static int nkorn[BILDER];
static bool heil[STRAHLEN]; static float glanz[STRAHLEN];
static T3DVertPacked *strahl_e[BILDER], *kreuz_e, *lampe_e, *sack_e, *teil_e; static int kreuz_ab[STRAHLEN + 1], satz, nsack;
static float LAMPE[LAMPEN][3]; static struct { float x, z, vx, vz; bool da; } lampe[LAMPEN];
enum { T_KOPF = 0, T_RUMPF = 18, T_BEIN = 30, T_ARM = 36, T_ENDE = 42 };      /* Vierecke in teil_e */

static bool steht(int x, int y, int z) { return koe_wem(ST_IDX(x, y, z)) == 1; }
static int zelle_o(const oeffnung_t *o, int a, int b) { return o->art == 0 ? ST_IDX(a, b, o->e) : o->art == 1 ? ST_IDX(o->e, b, a) : ST_IDX(a, o->e, b); }
static bool rand_heil(const oeffnung_t *o, int a, int b) { return a < 0 || a > 23 || b < 0 || b >= (o->art == 2 ? NZ : NY) || !ab_bau.stoff[zelle_o(o, a, b)] || koe_wem(zelle_o(o, a, b)) == 1; }      /* was am Anfang da war, steht noch */
static bool oeffnung_heil(int i)
{
	if (i >= raum.oeff_n) return false; const oeffnung_t *o = &O[i]; int m = (o->b0 + o->b1) / 2;
	for (int a = o->a0; a <= o->a1; a++) if (!rand_heil(o, a, o->b1 + 1) || !rand_heil(o, a, o->b0 - 1)) return false;
	return rand_heil(o, o->a0 - 1, m) && rand_heil(o, o->a1 + 1, m) && (!o->ganz || koe_wem(zelle_o(o, o->a0, o->b0)) == 1);
}
/* Fensterkreuze und Saecke: je Haus neu. Beim Laden, wenn nichts mehr gezeichnet wird */
static void haus_formen(void)
{
	T3DVertPacked *v = kreuz_e;
	for (int i = 0; i < STRAHLEN; i++) {      /* in 1/16 Block direkt in der Welt: quader rechnet in 1/64, deshalb durch 4 */
		kreuz_ab[i] = (v - kreuz_e) / 2; if (i >= raum.oeff_n || !O[i].kreuz) continue; float w = O[i].a1 + 1 - O[i].a0, h = O[i].b1 + 1 - O[i].b0, ma = O[i].a0 + w * .5f, mb = O[i].b0 + h * .5f; const uint32_t f = 0x8A7A6CFF;
		#define K(a, b, ha, hb) v = O[i].art ? quader(v, (O[i].e + .55f) * .25f, (b) * .25f, (a) * .25f, .05f * .25f, (hb) * .25f, (ha) * .25f, f) : quader(v, (a) * .25f, (b) * .25f, (O[i].e + .45f) * .25f, (ha) * .25f, (hb) * .25f, .05f * .25f, f)
		K(ma, mb, .07f, h * .5f); K(ma, mb + h * .16f, w * .5f, .06f); K(ma, O[i].b0 + .06f, w * .5f, .08f);
	}
	kreuz_ab[STRAHLEN] = (v - kreuz_e) / 2;
	/* Deckung: zwei Mauern aus drei Reihen Sandsaecken, versetzt. Zwei Kaesten je Sack, einer flach und breit, einer hoch und schmal: das rundet die Kante */
	v = sack_e; nsack = 0;
	for (int w = 0; w < 2; w++) for (int r = 0; r < 3; r++) { const deckung_t *d = &deckung[w]; bool quer = d->x1 - d->x0 > d->z1 - d->z0; int n = quer == (deckung[0].x1 - deckung[0].x0 > deckung[0].z1 - deckung[0].z0) ? 5 : 3; float l = quer ? d->x1 - d->x0 : d->z1 - d->z0, a = l / n, hy = d->h / 6;
		for (int i = 0; i < n; i++) { float m = (i + .5f + (r & 1 ? .14f : -.10f)) * a; static const uint32_t F[4] = {0xC0A478FF, 0xAE9268FF, 0xCCB284FF, 0xB69A6EFF}; uint32_t f = F[(i * 3 + r * 2 + w) & 3]; float mx = quer ? d->x0 + m : (d->x0 + d->x1) * .5f, mz = quer ? (d->z0 + d->z1) * .5f : d->z0 + m, my = hy + r * hy * 2;
			for (int k = 0; k < 2; k++) { float hl = a * (k ? .42f : .50f), hb = k ? .36f : .47f, hh = hy * (k ? 1.02f : .66f); v = quader(v, mx * .25f, my * .25f, mz * .25f, (quer ? hl : hb) * .25f, hh * .25f, (quer ? hb : hl) * .25f, f); } nsack++; } }
}
static void formen(void)
{
	for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { static const uint8_t STREIF[16] = {0, 40, 120, 190, 235, 200, 250, 255, 215, 255, 240, 185, 225, 150, 60, 0}; weich[y * 16 + x] = STREIF[x] * (y < 5 ? y * 2 + 1 : 11) / 11; } data_cache_hit_writeback(weich, sizeof weich);
	kreuz_e = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 12 * STRAHLEN * 3); sack_e = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 12 * SAECKE * 2); T3DVertPacked *v;
	/* Lampe: Aufhaengung im Ursprung, Schnur und Blechschirm darunter */
	v = lampe_e = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 12 * 3);
	v = quader(v, 0, -.28f, 0, .025f, .28f, .025f, 0x302824FF); v = quader(v, 0, -.60f, 0, .13f, .09f, .13f, 0x3C5A50FF); quader(v, 0, -.73f, 0, .34f, .05f, .34f, 0x4C7466FF);
	/* Figur, Fuesse bei 0: Kopf mit Helm, Rumpf mit Warnweste, ein Bein, ein Arm (Gelenk im Ursprung) */
	v = teil_e = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 2 * T_ENDE);
	v = quader(v, 0, 2.98f, 0, .19f, .22f, .20f, 0xE0A880FF); v = quader(v, 0, 3.26f, 0, .27f, .13f, .29f, 0xF8C828FF); v = quader(v, 0, 3.15f, .22f, .25f, .03f, .20f, 0xE8B420FF);
	v = quader(v, 0, 2.22f, 0, .40f, .54f, .23f, 0xF07828FF); v = quader(v, 0, 2.12f, 0, .41f, .07f, .24f, 0xF4F0D0FF);
	v = quader(v, 0, -.78f, 0, .17f, .80f, .19f, 0x38486CFF); quader(v, 0, -.55f, 0, .12f, .62f, .13f, 0xE88038FF);
}
void innen_weg(void)
{
	if (!kreuz_e) return; free_uncached(kreuz_e); free_uncached(sack_e); free_uncached(lampe_e); free_uncached(teil_e); kreuz_e = sack_e = lampe_e = teil_e = NULL;
	for (int i = 0; i < BILDER; i++) { free(korn[i]); free_uncached(strahl_e[i]); korn[i] = NULL; strahl_e[i] = NULL; nkorn[i] = 0; }
}
void innen_bauen(void)
{
	if (!FUSSHAUS) return;
	if (!kreuz_e) { formen(); for (int i = 0; i < BILDER; i++) korn[i] = memalign(16, sizeof(TPXParticleS16) * (KOERNER / 2 + 2)), strahl_e[i] = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 2 * STRAHLEN * 7); }
	haus_formen(); for (int i = 0; i < LAMPEN; i++) { const u8 *l = raum.lampe[i]; LAMPE[i][0] = l[0] + .5f; LAMPE[i][1] = l[1]; LAMPE[i][2] = l[2] + .5f; }
	for (int i = 0; i < STRAHLEN; i++) { heil[i] = oeffnung_heil(i); glanz[i] = heil[i] * (i < raum.oeff_n && O[i].ganz ? .8f : 1); } for (int i = 0; i < LAMPEN; i++) { lampe[i].x = lampe[i].z = lampe[i].vx = lampe[i].vz = 0; lampe[i].da = i < raum.lampe_n && steht(LAMPE[i][0], LAMPE[i][1], LAMPE[i][2]); }
}
void innen_tick(int last)
{
	static float nx, nz; float kx = (neig_x - nx) * 26, kz = (neig_z - nz) * 26; nx = neig_x; nz = neig_z;
	for (int i = 0; i < STRAHLEN; i++) {
		if (heil[i] && (ab.tick + i) % 4 == 0 && !oeffnung_heil(i)) { heil[i] = false; if (i < raum.oeff_n && O[i].kreuz) splitter_von(O[i].art ? O[i].e + .5f : (O[i].a0 + O[i].a1 + 1) * .5f, O[i].b0 + 1.5f, O[i].art ? (O[i].a0 + O[i].a1 + 1) * .5f : O[i].e + .5f, M_HOLZ, 8, .1f); }
		if (!heil[i] || ab.gefallen == 2) glanz[i] *= .8f;
	}
	for (int i = 0; i < LAMPEN; i++) if (lampe[i].da) {
		typeof(lampe[0]) *l = &lampe[i]; if (!steht(LAMPE[i][0], LAMPE[i][1], LAMPE[i][2])) { l->da = false; splitter_von(LAMPE[i][0], LAMPE[i][1] - .7f, LAMPE[i][2], M_GLAS, 8, .1f); continue; }
		l->vx += kx * .2f + zf(-1, 1) * beben * .02f - l->x * .016f - l->vx * .014f; l->vz += kz * .2f + zf(-1, 1) * beben * .02f - l->z * .016f - l->vz * .014f; l->x += l->vx; l->z += l->vz;
		if (l->x > .8f || l->x < -.8f) { l->x = l->x > 0 ? .8f : -.8f; l->vx *= -.4f; } if (l->z > .8f || l->z < -.8f) { l->z = l->z > 0 ? .8f : -.8f; l->vz *= -.4f; }
	}
	/* Ueber der Figur rieselt es, sobald tragende Teile ueber 80 % haben: je mehr Last, desto oefter. Auch im ruhigen Haus loest sich ab und zu etwas Putz */
	if (!figur_drin() || figur.tot) return;
	int oft = last > 122 ? 3 : last > 110 ? 9 : 160; if (zufall() % oft) return;
	int x = figur.x + zf(-6, 6), z = figur.z + zf(-6, 6), y = figur.y + 3.5f; if (y < 0 || y >= NY) return; if ((unsigned)x >= NX || (unsigned)z >= NZ || !(raum.unter[y][z] >> x & 1)) return;
	if (last > 110 && heiss >= 0 && zufall() & 1) { int a = heiss % NX + (int)zf(-2, 3), b = heiss / NX % NZ + (int)zf(-2, 3); if ((unsigned)a < NX && (unsigned)b < NZ && !block[I(a, y, b)]) { x = a; z = b; } }      /* jede zweite Stelle dort, wo die Last am hoechsten ist: das Rieseln zeigt die Richtung */
	while (y < NY && !block[I(x, y, z)]) y++; if (y >= NY || y - figur.y > 6) return;
	float px = x + zf(.1f, .9f), pz = z + zf(.1f, .9f); rieseln(px, y - .05f, pz, last > 122 ? 5 : 3); if (last > 122 && !(zufall() & 3)) { staubstoss(px, y - .3f, pz, 0, -.03f, 0, .4f, 70); splitter_von(px, y - .2f, pz, M_PUTZ, 1, .01f); }
	if (last > 110 ? !(zufall() & 3) : 1) { float o[3] = {px, y, pz}; klang(TON_RIESELN, last > 110 ? 70 : 34, o); }
}
void innen_ausblasen(float w, const float o[3])
{
	int x = (int)floorf(o[0]), y = (int)floorf(o[1]) + 1, z = (int)floorf(o[2]); if ((unsigned)x >= NX || (unsigned)z >= NZ || (unsigned)y >= NY || !(raum.grund[z] >> x & 1)) return;
	for (int i = 0; i < raum.oeff_n; i++) {
		const oeffnung_t *q = &O[i]; if (q->art > 1 || y < q->boden - 2 || y > q->boden + 8) continue; for (int n = 2 + w * 4; n > 0; n--) {
		float a = q->a0 + zf(.2f, q->a1 - q->a0 + .8f), b = q->b0 + zf(.2f, q->b1 - q->b0 + .6f), v = (.07f + w * .16f) * zf(.5f, 1.6f), seit = zf(-.05f, .05f);      /* Schwaden verschieden schnell: sonst nur ein Ball vor dem Loch */
		if (q->art == 0) staubstoss(a, b, q->e - .3f, seit, .012f, -v, 1.1f + w * .8f, 190); else staubstoss(q->e + 1.3f, b, a, v, .012f, seit, 1.1f + w * .8f, 190); }
	}
}
/* Matrix aus drei Achsen, Ort in Bloecken, Formen in 1/64 */
static void achsen(T3DMat4FP *m, const float s[3], const float u[3], const float n[3], const float o[3], float gr)
{
	T3DMat4 g; g.m[0][3] = g.m[1][3] = g.m[2][3] = 0; g.m[3][3] = 1; for (int i = 0; i < 3; i++) { g.m[0][i] = s[i] * gr * E / FEIN; g.m[1][i] = u[i] * gr * E / FEIN; g.m[2][i] = n[i] * gr * E / FEIN; g.m[3][i] = o[i] * E; } t3d_mat4_to_fixed_3x4(m, &g);
}
static void glied(T3DMat4FP *m, const float r[3], const float v[3], float seite_, float hoch, float w, int ab_, int n, float kipp)
{
	float c = fm_cosf(w), s = fm_sinf(w), u[3] = {-v[0] * s, c, -v[2] * s}, q[3] = {v[0] * c, s, v[2] * c}, o[3] = {figur.x + r[0] * seite_, figur.auge + hoch, figur.z + r[2] * seite_}, sr[3] = {r[0], kipp, r[2]};
	achsen(m, sr, u, q, o, 1); t3d_matrix_push(m); malen(teil_e + ab_ * 2, n); t3d_matrix_pop(1);
}
int innen_fest(T3DMat4FP *mat, int max, const float a[3], const float v[3], const float r[3])
{
	int nm = 0; if (!FUSSHAUS || max < 16) return 0; static const float X[3] = {1, 0, 0}, Y[3] = {0, 1, 0}, Z[3] = {0, 0, 1}, N[3] = {0, 0, 0};
	/* Kreuze und Saecke: Formen sind schon durch 4 geteilt, also vierfach vergroessern. Schwankt mit dem Haus */
	float u[3] = {neig_x, 1 - setzung, neig_z}; achsen(&mat[nm], X, u, Z, N, 4); t3d_matrix_push(&mat[nm++]);
	for (int i = 0; i < STRAHLEN; i++) if (heil[i] && kreuz_ab[i + 1] > kreuz_ab[i]) malen(kreuz_e + kreuz_ab[i] * 2, kreuz_ab[i + 1] - kreuz_ab[i]);
	t3d_matrix_pop(1); float dx = deckung_x - a[0], dz = deckung_z - a[2]; if (dx * v[0] + dz * v[2] > -5) { achsen(&mat[nm], X, Y, Z, N, 4); t3d_matrix_push(&mat[nm++]); malen(sack_e, nsack * 12); t3d_matrix_pop(1); }
	for (int i = 0; i < LAMPEN; i++) if (lampe[i].da && fabsf(LAMPE[i][1] - 3 - a[1]) < 4.5f && figur_drin()) { float cx = fm_cosf(lampe[i].x), sx = fm_sinf(lampe[i].x), sz = fm_sinf(lampe[i].z), up[3] = {-sx, cx, -sz}, s[3] = {cx, sx, 0}, n[3] = {0, sz, 1}; achsen(&mat[nm], s, up, n, LAMPE[i], 1); t3d_matrix_push(&mat[nm++]); malen(lampe_e, 18); t3d_matrix_pop(1); }
	if (innen.figur_da && !figur.tot) {
		float w = fm_sinf(figur.schritt) * .7f * figur.tempo, g[3] = {-fm_sinf(figur.winkel), 0, fm_cosf(figur.winkel)}, q[3] = {fm_cosf(figur.winkel), 0, fm_sinf(figur.winkel)}; (void)r;
		glied(&mat[nm++], q, g, 0, 0, 0, T_KOPF, 30, 0); glied(&mat[nm++], q, g, .2f, 1.62f, w, T_BEIN, 6, 0); glied(&mat[nm++], q, g, -.2f, 1.62f, -w, T_BEIN, 6, 0); glied(&mat[nm++], q, g, .52f, 2.68f, -w * .8f + .25f, T_ARM, 6, 0); glied(&mat[nm++], q, g, -.52f, 2.68f, w * .8f, T_ARM, 6, 0);
	}
	return nm;
}
/* Werkzeug in der Hand: ohne Tiefe, zuletzt gemalt, damit es nie in der Wand steckt */
void innen_hand(T3DMat4FP *mat, const float a[3], const float v[3], const float r[3])
{
	if (!innen.hand || figur.tot) return;
	float o[3] = {r[1] * v[2] - r[2] * v[1], r[2] * v[0] - r[0] * v[2], r[0] * v[1] - r[1] * v[0]}; if (o[1] < 0) for (int i = 0; i < 3; i++) o[i] = -o[i];      /* oben im Bild */
	float wipp = figur.geht ? figur.tempo : 0, wx = fm_sinf(figur.schritt) * .05f * wipp, wy = -fabsf(fm_cosf(figur.schritt)) * .05f * wipp, h, vor, re, w, gr;
	if (innen.werkzeug == LV_HAMMER) { float s = innen.schwung, k = innen.schlag; w = -.25f - s * .95f + k * 1.15f; vor = 1.75f - s * .25f + k * .75f; re = .80f - k * .45f; h = -.35f + s * .30f - k * .05f; gr = .42f; }
	else { w = .45f; vor = 1.5f + innen.schlag * .4f; re = .74f - innen.schlag * .4f; h = -.50f + innen.schlag * .2f; gr = .50f; }
	float c = fm_cosf(w), s = fm_sinf(w), u[3], n[3], q[3]; for (int i = 0; i < 3; i++) { u[i] = o[i] * c + v[i] * s; n[i] = -v[i] * c + o[i] * s; q[i] = a[i] + v[i] * vor + r[i] * (re + wx) + o[i] * (h + wy); }
	const float li[3] = {-r[0], -r[1], -r[2]}; achsen(mat, li, u, n, q, gr); t3d_matrix_push(mat); if (innen.werkzeug == LV_HAMMER) { malen(hammer_form() + 36, 6); malen(hammer_form(), 18); } else malen(ladung_form(), 36); t3d_matrix_pop(1);
}
static bool in_hoehe(int i, float y) { return y > O[i].boden - .5f && y < O[i].boden + 7; }      /* nur das Licht im Stockwerk des Auges */
float strahl_kraft = 1; bool strahl_wenig;
void innen_strahlen(const float a[3])
{
	satz = (satz + 1) % BILDER; T3DVertPacked *v = strahl_e[satz]; int n = 0; const float L[3] = {-sonne_richtung[0], -sonne_richtung[1], -sonne_richtung[2]}; if (!FUSSHAUS || strahl_kraft < .08f) return;
	for (int i = 0; i < raum.oeff_n; i++) {
		if (glanz[i] < .03f || !in_hoehe(i, a[1])) continue; float a0 = O[i].a0, a1 = O[i].a1 + 1, b0 = O[i].b0, b1 = O[i].b1 + 1, F = O[i].boden; if (b0 < F + .02f) b0 = F + .02f;
		for (int k = strahl_wenig ? 3 : 0; k < 6; k++) {      /* drei Scheiben quer zur Oeffnung, drei laengs, jede mit weichem Rand */
			float p[4][3]; bool laengs = k >= 3; float ta = .2f + k * .3f, tb = .2f + (k - 3) * .3f;
			for (int c = 0; c < 2; c++) {
				float u = laengs ? (c ? a1 : a0) : a0 + (a1 - a0) * ta, w = laengs ? b0 + (b1 - b0) * tb : c ? b1 : b0; float *s = p[c], *e = p[c + 2];
				if (O[i].art == 0) { s[0] = u; s[1] = w; s[2] = O[i].e + .6f; } else if (O[i].art == 1) { s[0] = O[i].e + .4f; s[1] = w; s[2] = u; } else { s[0] = u; s[1] = O[i].e + .3f; s[2] = w; }
				float t = (s[1] - F - .02f) / -L[1], th = (O[i].hinten - s[2]) / L[2]; if (t > th) t = th; if (t < 0) t = 0; for (int j = 0; j < 3; j++) e[j] = s[j] + L[j] * t;
			}
			int st = 62 * glanz[i] * strahl_kraft * (strahl_wenig ? 1.6f : 1); uint32_t f0 = 0xFFE4AC00 | st, f1 = 0xFFD89000 | (st / 5);
			for (int h = 0; h < 2; h++) { float *A = p[h * 2], *B = p[h * 2 + 1]; uint32_t f = h ? f1 : f0; v[h] = (T3DVertPacked){.posA = {A[0] * E, A[1] * E, A[2] * E}, .posB = {B[0] * E, B[1] * E, B[2] * E}, .stA = {0, h * 480}, .stB = {511, h * 480}, .rgbaA = f, .rgbaB = f}; }
			v += 2; n++;
		}
	}
	if (n) { surface_t t = surface_make_linear(weich, FMT_I8, 16, 16); rdpq_tex_upload(TILE0, &t, NULL); malen(strahl_e[satz], n); t3d_tri_sync(); }
}
/* Staubkoerner, die in den Lichtbahnen treiben. Ort nur aus Zeit und Nummer, kein eigener Zustand */
void innen_koerner(int p)
{
	TPXParticleS16 *t = korn[p]; int n = 0; nkorn[p] = 0; if (!t || !figur_drin() || !raum.oeff_n) return; static uint32_t zeit; zeit++; const float L[3] = {-sonne_richtung[0], -sonne_richtung[1], -sonne_richtung[2]};
	for (int k = 0; k < KOERNER * 2 && n < KOERNER; k++) {
		int i = k % raum.oeff_n; if (glanz[i] < .5f || !in_hoehe(i, figur.y + FIGUR_AUGE)) continue; uint32_t h = (k + 1) * 2654435761u; float q1 = (h >> 8 & 255) / 256.f, q2 = (h >> 16 & 255) / 256.f, q3 = (h >> 24) / 256.f, z = zeit * (.0006f + q1 * .0006f) + q3; z -= floorf(z);
		float a = O[i].a0 + (O[i].a1 + 1 - O[i].a0) * (q1 + .06f * fm_sinf(zeit * .021f + k)), b = O[i].b0 + (O[i].b1 + 1 - O[i].b0) * q2, p[3]; if (O[i].art == 0) { p[0] = a; p[1] = b; p[2] = O[i].e + 1; } else if (O[i].art == 1) { p[0] = O[i].e; p[1] = b; p[2] = a; } else { p[0] = a; p[1] = O[i].e; p[2] = b; }
		float w = (p[1] - O[i].boden) / -L[1], th = (O[i].hinten - p[2]) / L[2]; if (w > th) w = th; for (int j = 0; j < 3; j++) p[j] += L[j] * w * z; p[1] += .1f * fm_sinf(zeit * .017f + k * 2);
		{ float dx = p[0] - figur.x, dy = p[1] - figur.y - FIGUR_AUGE, dz = p[2] - figur.z; if (dx * dx + dy * dy + dz * dz < 5) continue; }
		int hell_ = 170 + 85 * fm_sinf(zeit * .05f + k * 1.7f); uint32_t f = (uint32_t)hell_ << 24 | (hell_ * 15 / 16) << 16 | (hell_ * 3 / 4) << 8 | 255; int16_t *q = n & 1 ? t[n >> 1].posB : t[n >> 1].posA; q[0] = p[0] * E; q[1] = p[1] * E; q[2] = p[2] * E;
		if (n & 1) { t[n >> 1].sizeB = 40 + (h & 31); *(uint32_t *)t[n >> 1].colorB = f; } else { t[n >> 1].sizeA = 40 + (h & 31); *(uint32_t *)t[n >> 1].colorA = f; } n++;
	}
	if (n & 1) { t[n >> 1].sizeB = 0; t[n >> 1].posB[1] = -9999; n++; } nkorn[p] = n;
}
void innen_koerner_malen(int p) { if (nkorn[p]) { tpx_state_from_t3d(); tpx_state_set_base_size(1); tpx_state_set_scale(.28f, .28f); tpx_particle_draw_s16(korn[p], nkorn[p]); } }
