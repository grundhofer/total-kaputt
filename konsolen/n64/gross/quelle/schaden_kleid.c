/* Erklaerung: schaden_kleid.h. Texturen der Haeuser: werkzeuge/kleider.txt, @101 und @102. Alle Formen sind Kaesten und Ringe aus Farbflaechen in 1/64 Block, fest an ihrem Ort in der Szene: eine Matrix fuer alle */
#include "schaden_kleid.h"
#include "schaden_kleid_tab.h"
#include <malloc.h>
#include <string.h>
enum { FEIN = 64, VIERECKE = 1100, PFUETZEN = 2, ECKEN = 12 };
static T3DVertPacked *form, *schild_e, *pfuetze_e[BILDER], *schatten_e; static T3DMat4FP *klein; static int nform, nschatten;
typedef struct { uint16_t ab, n, wrack, nw; float ort[3]; uint8_t fest; } modell_t; static modell_t mo[SH_MAX];
static struct { float x, z, r, weit; uint8_t an; } pf[PFUETZEN]; static uint8_t hin[SH_MAX]; static uint16_t brennt[SH_MAX], laeuft_aus; static float leck[3];

/* ---- Formen ---- */
static uint32_t licht(uint32_t f, float h) { if (h < 0) h = 0; int r = (f >> 24) * h, g = (f >> 16 & 255) * h, b = (f >> 8 & 255) * (h * .85f + .15f); if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255; return (uint32_t)r << 24 | g << 16 | b << 8 | 255; }
/* Ecken gegen den Uhrzeigersinn wie quader() in requisiten.c; Helligkeit fest eingerechnet nach der Richtung n zur Sonne */
static void flaeche(const float p[4][3], const float n[3], uint32_t f)
{
	if (nform >= VIERECKE) return; float h = .62f + .42f * (n[0] * sonne_richtung[0] + n[1] * sonne_richtung[1] + n[2] * sonne_richtung[2]) + .10f * n[1]; T3DVertPacked *v = form + nform++ * 2; f = licht(f, h);
	for (int q = 0; q < 2; q++) { const float *A = p[q * 2], *B = p[q * 2 + 1]; v[q] = (T3DVertPacked){.posA = {A[0] * FEIN, A[1] * FEIN, A[2] * FEIN}, .posB = {B[0] * FEIN, B[1] * FEIN, B[2] * FEIN}, .rgbaA = f, .rgbaB = f}; }
}
static float um[3]; static bool laengs;      /* Mitte der Form; laengs: Wagen steht entlang z statt x */
static void punkt(float o[3], float x, float y, float z) { o[0] = um[0] + (laengs ? -z : x); o[1] = um[1] + y; o[2] = um[2] + (laengs ? x : z); }
/* Kasten x0..x1, y0..y1, z +-b; oben um eng schmaler und um vo/hi vorn und hinten kuerzer */
static void kasten_(float x0, float x1, float y0, float y1, float z, float b, float eng, float vo, float hi, uint32_t f)
{
	static const int8_t R[6][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0}};
	for (int d = 0; d < 6; d++) {
		if (d == 4 && y0 < .3f) continue; float p[4][3], n[3]; for (int c = 0; c < 4; c++) {
			int e = (d == 1 || d == 2 || d == 5) ? c ^ 1 : c, a1 = e & 1, b1 = e >> 1, X = d < 2 ? d : a1, Y = d < 4 ? b1 : d & 1, Z = d < 2 ? a1 : d < 4 ? d & 1 : b1;
			punkt(p[c], X ? x1 - Y * hi : x0 + Y * vo, Y ? y1 : y0, z + (Z ? 1 : -1) * (b - Y * eng));
		}
		n[0] = laengs ? -R[d][2] : R[d][0]; n[1] = R[d][1]; n[2] = laengs ? R[d][0] : R[d][2]; flaeche(p, n, f);
	}
}
/* Stehender Ring um die Achse y (oder liegend entlang x): r0 unten, r1 oben */
static void ring(float x, float z, float y0, float y1, float r0, float r1, int ecken, uint32_t f, bool liegt)
{
	for (int i = 0; i < ecken; i++) {
		float p[4][3], n[3]; for (int c = 0; c < 4; c++) { float w = (i + ((c & 1) ^ 1)) * 6.2831853f / ecken, r = c >> 1 ? r1 : r0, a = c >> 1 ? y1 : y0; if (liegt) punkt(p[c], a, z + r * cosf(w), -r * sinf(w)); else punkt(p[c], x + r * cosf(w), a, z + r * sinf(w)); }
		float w = (i + .5f) * 6.2831853f / ecken, s = (r0 - r1) / (fabsf(y1 - y0) + fabsf(r0 - r1)), c = 1 - fabsf(s); if (liegt) { float m[3] = {s, c * cosf(w), -c * sinf(w)}; n[0] = laengs ? -m[2] : m[0]; n[1] = m[1]; n[2] = laengs ? m[0] : m[2]; } else { n[0] = c * cosf(w); n[1] = s; n[2] = c * sinf(w); if (laengs) { float t_ = n[0]; n[0] = -n[2]; n[2] = t_; } } flaeche(p, n, f);
	}
}
static void rad(float x, float z, float r) { float s = z > 0 ? 1 : -1; kasten_(x - r, x + r, r * .3f, r * 1.7f, z, .07f, 0, 0, 0, 0x26242AFF); kasten_(x - r * .7f, x + r * .7f, 0, r * 2, z, .068f, 0, 0, 0, 0x26242AFF); kasten_(x - r * .4f, x + r * .4f, r * .6f, r * 1.4f, z + s * .03f, .06f, 0, 0, 0, 0xC8CCD4FF); }
static void wagen(uint32_t f, bool wrack)      /* Sportwagen, 2 Bloecke lang, Schnauze nach links */
{
	if (wrack) {
		kasten_(-.92f, .95f, .06f, .24f, 0, .43f, .03f, .1f, .02f, 0x4A3A3CFF); kasten_(-.8f, -.1f, .24f, .32f, .05f, .38f, .1f, .2f, .1f, licht(f, .55f)); kasten_(-.05f, .7f, .22f, .36f, -.06f, .33f, .12f, .1f, .25f, 0x2C262CFF); kasten_(.45f, .95f, .24f, .34f, .02f, .36f, .04f, .02f, .02f, licht(f, .42f));
		kasten_(-1.05f, -.75f, .0f, .16f, .52f, .10f, 0, 0, 0, 0x201E22FF); kasten_(.55f, .85f, .0f, .16f, -.5f, .09f, 0, 0, 0, 0x201E22FF); return;
	}
	kasten_(-.96f, .96f, .16f, .30f, 0, .44f, 0, .02f, .02f, licht(f, .8f)); kasten_(-.97f, -.30f, .30f, .43f, 0, .43f, .03f, .30f, 0, f); kasten_(-.30f, .97f, .30f, .47f, 0, .43f, .03f, 0, .03f, f);
	kasten_(-.42f, .52f, .45f, .72f, 0, .37f, .08f, .30f, .22f, 0x3C5878FF); kasten_(-.10f, .30f, .715f, .75f, 0, .285f, .01f, .02f, .02f, f); kasten_(.70f, .93f, .52f, .57f, 0, .40f, 0, 0, 0, licht(f, .85f));
	kasten_(.76f, .82f, .46f, .53f, .28f, .03f, 0, 0, 0, 0x282830FF); kasten_(.76f, .82f, .46f, .53f, -.28f, .03f, 0, 0, 0, 0x282830FF); kasten_(-.70f, -.2f, .405f, .445f, 0, .07f, 0, .02f, 0, 0xF6F0E0FF);
	for (int s = -1; s < 2; s += 2) { rad(-.58f, s * .41f, .165f); rad(.58f, s * .41f, .165f); kasten_(-.99f, -.88f, .27f, .35f, s * .30f, .09f, 0, 0, 0, 0xFFF8D0FF); kasten_(.93f, .985f, .33f, .41f, s * .30f, .10f, 0, 0, 0, 0xFF3020FF); }
}
static void tankwagen(bool wrack)      /* steht entlang z, 2 lang, 1 breit, 1,7 hoch */
{
	if (wrack) { kasten_(-.95f, .95f, .05f, .3f, 0, .40f, .02f, 0, .05f, 0x3A3032FF); kasten_(-.9f, -.35f, .3f, .7f, .05f, .34f, .1f, .15f, .1f, 0x5A2C28FF); kasten_(-.2f, .3f, .28f, .55f, .1f, .36f, .2f, .1f, .2f, 0x443C40FF); kasten_(.35f, .95f, .28f, .42f, -.08f, .33f, .1f, .1f, 0, 0x332C30FF); return; }
	kasten_(-.98f, .98f, .22f, .34f, 0, .40f, 0, 0, 0, 0x3A3840FF); kasten_(-.98f, -.42f, .30f, .82f, 0, .45f, 0, 0, 0, 0xE04030FF); kasten_(-.98f, -.42f, .82f, 1.22f, 0, .45f, .05f, .12f, 0, 0xE04030FF); kasten_(-1.0f, -.86f, .84f, 1.12f, 0, .37f, .02f, .06f, 0, 0x4C6C90FF);
	for (int s = -1; s < 2; s += 2) { kasten_(-.82f, -.52f, .84f, 1.10f, s * .43f, .035f, 0, 0, 0, 0x4C6C90FF); kasten_(-1.0f, -.95f, .40f, .54f, s * .3f, .09f, 0, 0, 0, 0xFFF8D0FF); rad(-.66f, s * .38f, .2f); rad(.30f, s * .38f, .2f); rad(.72f, s * .38f, .2f); }
	ring(0, .84f, -.34f, .22f, .43f, .43f, 10, 0xE8E8ECFF, true); ring(0, .84f, .22f, .42f, .435f, .435f, 10, 0xE04030FF, true); ring(0, .84f, .42f, .92f, .43f, .43f, 10, 0xE8E8ECFF, true); ring(0, .84f, .92f, 1.0f, .43f, .0f, 10, 0xC8C8D0FF, true); ring(0, .84f, -.42f, -.34f, .0f, .43f, 10, 0xC8C8D0FF, true); kasten_(.18f, .46f, 1.24f, 1.36f, 0, .12f, .02f, 0, 0, 0x50505AFF);
}
static void kessel(float x, float z, float r, float h, uint32_t f, uint32_t band, int e)
{
	ring(x, z, .02f, h * .42f, r, r, e, f, false); ring(x, z, h * .42f, h * .62f, r * 1.02f, r * 1.02f, e, band, false); ring(x, z, h * .62f, h, r, r, e, f, false); ring(x, z, h, h + r * .32f, r, r * .55f, e, f, false); ring(x, z, h + r * .32f, h + r * .42f, r * .55f, 0, e, licht(f, 1.05f), false); kasten_(x - .08f, x + .08f, h + r * .38f, h + r * .42f + .14f, z, .08f, .02f, 0, 0, 0xD0A030FF);
}
static void kesselrest(float x, float z, float r, int e)      /* aufgerissener Sockel */
{
	for (int i = 0; i < e; i += 2) { float w = (i + .5f) * 6.2831853f / e; kasten_(x + r * .86f * cosf(w) - .12f, x + r * .86f * cosf(w) + .12f, 0, .16f + (i * 7 % 5) * .09f, z + r * .86f * sinf(w), .10f, .05f, .08f, .02f, i % 4 ? 0x3A3034FF : 0x5C4038FF); }
	kasten_(x - r * .7f, x + r * .7f, 0, .07f, z, r * .7f, .1f, .1f, .1f, 0x1C181CFF);
}
static void stapler(bool wrack)
{
	if (wrack) { kasten_(-.36f, .36f, .05f, .34f, 0, .3f, .06f, .1f, .05f, 0x4A3A28FF); kasten_(-.1f, .3f, .34f, .5f, .05f, .2f, .06f, .1f, 0, 0x2A262AFF); return; }
	kasten_(-.26f, .44f, .16f, .52f, 0, .30f, .02f, 0, .06f, 0xF0A828FF); kasten_(.14f, .44f, .52f, .66f, 0, .28f, .03f, 0, .05f, 0x44424AFF); for (int s = -1; s < 2; s += 2) { kasten_(-.24f, -.19f, .5f, 1.18f, s * .26f, .025f, 0, 0, 0, 0x34343CFF); kasten_(.30f, .35f, .6f, 1.18f, s * .26f, .025f, 0, 0, 0, 0x34343CFF); kasten_(-.36f, -.30f, .08f, 1.3f, s * .16f, .035f, 0, 0, 0, 0x5A5A64FF); kasten_(-.88f, -.34f, .08f, .12f, s * .16f, .06f, 0, 0, 0, 0xA0A0ACFF); rad(-.14f, s * .28f, .15f); rad(.32f, s * .28f, .13f); }
	kasten_(-.26f, .38f, 1.18f, 1.22f, 0, .30f, 0, 0, 0, 0x34343CFF); kasten_(-.02f, .12f, .52f, .80f, 0, .2f, .02f, 0, 0, 0x3868B0FF); kasten_(-.86f, -.36f, .13f, .55f, 0, .27f, 0, 0, 0, 0xC89058FF);
}
static void rohre(bool wrack)      /* Verteiler: zwei stehende Rohre, Raeder zum Zudrehen */
{
	if (wrack) { for (int s = -1; s < 2; s += 2) kesselrest(s * .5f, 0, .34f, 8); return; }
	for (int s = -1; s < 2; s += 2) { ring(s * .5f, 0, 0, 1.55f, .2f, .2f, 8, 0xE8C840FF, false); ring(s * .5f, 0, .5f, .66f, .27f, .27f, 8, 0x505058FF, false); ring(s * .5f, 0, 1.1f, 1.26f, .27f, .27f, 8, 0x505058FF, false); ring(s * .5f, 0, 1.55f, 1.66f, .26f, .0f, 8, 0xD03828FF, false); }
	kasten_(-.4f, .4f, .78f, .98f, 0, .1f, 0, 0, 0, 0xE8C840FF); kasten_(-.12f, .12f, .66f, 1.1f, -.14f, .05f, 0, 0, 0, 0xD03828FF); kasten_(-.12f, .12f, .66f, 1.1f, .14f, .05f, 0, 0, 0, 0xD03828FF);
}

static void bauen_formen(void)
{
	nform = nschatten = 0; for (int i = 0; i < sh_karte->n; i++) {
		const ShDing *d = &sh_karte->ding[i]; modell_t *m = &mo[i]; memset(m, 0, sizeof *m); if (d->art != SH_AUTO && d->art != SH_ROT && d->art != SH_GAS) continue;
		float bx = d->x1 - d->x0 + 1, bz = d->z1 - d->z0 + 1; um[0] = d->x0 + bx / 2; um[1] = 0; um[2] = d->z0 + bz / 2; laengs = bz > bx; for (int j = 0; j < 3; j++) m->ort[j] = um[j];
		/* Schatten: Grundflaeche, zur sonnenfernen Seite verschoben und vergroessert */
		float h = d->name == SN_SPORTWAGEN ? .5f : d->name == SN_STAPLER ? .9f : 1.4f, vx = -.41f * h, vz = .52f * h, hx = bx * .46f + .33f * h, hz = bz * .44f + .40f * h; T3DVertPacked *v = schatten_e + nschatten++ * 2; int16_t x0 = (um[0] + vx - hx) * FEIN, x1 = (um[0] + vx + hx) * FEIN, z0 = (um[2] + vz - hz) * FEIN, z1 = (um[2] + vz + hz) * FEIN;
		v[0] = (T3DVertPacked){.posA = {x0, 0, z0}, .posB = {x1, 0, z0}, .rgbaA = 0x1A142078, .rgbaB = 0x1A142078}; v[1] = (T3DVertPacked){.posA = {x0, 0, z1}, .posB = {x1, 0, z1}, .rgbaA = 0x1A142050, .rgbaB = 0x1A142050};
		for (int w = 0; w < 2; w++) {
			int ab = nform; switch (d->name) {
			case SN_SPORTWAGEN: wagen(0x2C74E0FF, w); break; case SN_TANKWAGEN: tankwagen(w); break; case SN_STAPLER: laengs = false; stapler(w); break; case SN_ROHRLEITUNG: rohre(w); break;
			case SN_TANK: if (w) kesselrest(0, 0, .95f, 12); else kessel(0, 0, .96f, 1.5f, 0xF0F0ECFF, 0xD83828FF, 12); break;
			default: for (int s = -1; s < 2; s += 2) { if (w) kesselrest(s * .5f, 0, .45f, 8); else kessel(s * .5f, 0, .46f, 1.55f, 0xE84838FF, 0xF8D040FF, 10); } }
			if (w) { m->wrack = ab; m->nw = nform - ab; } else { m->ab = ab; m->n = nform - ab; }
		}
	}
	data_cache_hit_writeback(form, nform * 2 * sizeof *form);
}

/* ---- Laden ---- */
static int fuer;
void schaden_bild_weg(void)
{
	fuer = 0; if (!form) return; free(form); free_uncached(schild_e); free_uncached(schatten_e); form = schild_e = schatten_e = NULL; for (int i = 0; i < BILDER; i++) { free_uncached(pfuetze_e[i]); pfuetze_e[i] = NULL; }
}
void schaden_laden_bild(void)
{
	/* Fahrzeuge und Tanks sind im Kern Holzbloecke, gezeichnet werden ihre Formen */
	if (sh_an) for (int i = 0; i < SH_KARTE[sh_an - 1].n; i++) { const ShDing *d = &SH_KARTE[sh_an - 1].ding[i]; if (d->art == SH_AUTO || d->art == SH_ROT || d->art == SH_GAS) for (int y = d->y0; y <= d->y1; y++) for (int z = d->z0; z <= d->z1; z++) for (int x = d->x0; x <= d->x1; x++) if (ab_bau.stoff[ST_IDX(x, y, z)]) ab_bau.sicht[ST_IDX(x, y, z)] = M_DING; }
	memset(hin, 0, sizeof hin); memset(brennt, 0, sizeof brennt); memset(pf, 0, sizeof pf); laeuft_aus = 0;
	if (fuer == sh_an) return; fuer = sh_an; if (!sh_an) return;
	int k = sh_an - 1; if (!form) {
		form = memalign(16, VIERECKE * 2 * sizeof *form); assertf(form, "Speicher fuer Formen"); for (int i = 0; i < BILDER; i++) pfuetze_e[i] = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 2 * PFUETZEN * ECKEN); schild_e = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 2); schatten_e = malloc_uncached_aligned(16, sizeof(T3DVertPacked) * 2 * SH_MAX);
		if (!klein) klein = malloc_uncached(sizeof *klein); float g = (float)E / FEIN; t3d_mat4fp_from_srt_euler(klein, (float[3]){g, g, g}, (float[3]){0}, (float[3]){0});
	}
	rspq_wait(); bauen_formen(); const float *o = SCHILD[k]; static const uint8_t F[4] = {0, 1, 2, 3};      /* Schild vor der Wand, 7 breit, 1 hoch */
	for (int h = 0; h < 2; h++) { T3DVertPacked *v = &schild_e[h]; int A = F[h * 2], B = F[h * 2 + 1]; *v = (T3DVertPacked){.rgbaA = ~0u, .rgbaB = ~0u}; for (int e = 0; e < 2; e++) { int c = (e ? B : A) ^ 1; float x = o[0] + (c & 1 ? 3.6f : -3.6f), y = o[1] + (c & 2 ? .52f : -.52f); int16_t *p = e ? v->posB : v->posA, *st = e ? v->stB : v->stA; p[0] = x * FEIN; p[1] = y * FEIN; p[2] = (o[2] - .06f) * FEIN; st[0] = (c & 1 ? 122 : 6) * 32; st[1] = (c & 2 ? 0 : 16) * 32; } }
}

/* ---- Ereignisse ---- */
void schaden_bild_takt(int i, int art)
{
	const ShDing *d = &sh_karte->ding[i]; float x = (d->x0 + d->x1 + 1) * .5f, y = d->y0 + .6f, z = (d->z0 + d->z1 + 1) * .5f;
	if (art == SE_TOTAL && mo[i].n) { hin[i] = 1; splitter_von(x, y, z, M_DING, 26, .2f); splitter_von(x, y + .3f, z, M_GLAS, 10, .16f); funken(x, y, z, 14, .22f); if (d->art == SH_AUTO) brennt[i] = 260; }
	if (art == SE_KNALL) { brennt[i] = 420; feuerball(x, y + 1.6f, z); funken(x, y + 1, z, 50, .5f); splitter_von(x, y + .5f, z, M_DING, 30, .42f); for (int j = 0; j < 5; j++) rauch(x + zf(-1, 1), y + zf(.5f, 3), z + zf(-1, 1), 1.6f, .10f); brand_legen(x, .1f, z, 420); beben = 1; }
	if (art == SE_LECK) { laeuft_aus = 75; leck[0] = x; leck[1] = d->y0; leck[2] = z; int b = pf[0].an ? 1 : 0; pf[b].an = 1; pf[b].x = x; pf[b].z = z; pf[b].r = .5f; pf[b].weit = (d->x1 - d->x0) * .5f + SH_FLUT + .5f; }
}
void schaden_bild_tick(void)
{
	for (int i = 0; i < SH_MAX; i++) if (brennt[i]) { brennt[i]--; const float *o = mo[i].ort; if (brennt[i] % 6 == 0) rauch(o[0] + zf(-.4f, .4f), .9f, o[2] + zf(-.4f, .4f), .8f + zf(0, .5f), .07f); if (brennt[i] % 100 == 60) brand_legen(o[0], .1f, o[2], 100); }
	if (laeuft_aus) {      /* erst als Schwall herunter, dann als Lache am Boden */
		laeuft_aus--; float s = laeuft_aus / 75.f; for (int j = 0; j < 3; j++) { float w = zf(0, 6.28f), r = zf(1, 3.4f), h = leck[1] * s; splitter_von(leck[0] + fm_cosf(w) * r, h > .4f ? zf(.4f, h) : .4f, leck[2] + fm_sinf(w) * r, M_WASSER, 3, .20f); }
		if (laeuft_aus % 3 == 0) staub(leck[0] + zf(-2, 2), .5f, leck[2] + zf(-2, 2), 1.2f, 1, .10f);
	}
	for (int b = 0; b < PFUETZEN; b++) if (pf[b].an) { pf[b].r += (pf[b].weit - pf[b].r) * .035f; if (pf[b].an < 200) pf[b].an++; }
}

/* ---- Zeichnen ---- */
void schaden_boden(int bild)      /* Schatten der Fahrzeuge, Pfuetzen: blau, halb durchsichtig, Rand unregelmaessig. Ohne Z, vor dem Haus */
{
	T3DVertPacked *v = pfuetze_e[bild]; int n = 0;
	for (int b = 0; b < PFUETZEN; b++) if (pf[b].an) for (int i = 0; i < ECKEN; i += 2) {
		float p[4][3]; for (int c = 0; c < 4; c++) { int e = i + (c == 0 ? 2 : c == 1 ? 1 : 0); float w = e % ECKEN * 6.2831853f / ECKEN, r = c == 3 ? 0 : pf[b].r * (.86f + .14f * fm_sinf(e % ECKEN * 2.4f + b)); p[c][0] = pf[b].x + r * fm_cosf(w); p[c][1] = 0; p[c][2] = pf[b].z + r * fm_sinf(w); }
		/* Viereck Mitte, i, i+1, i+2 */ { float q[4][3]; memcpy(q[0], p[3], 12); memcpy(q[1], p[0], 12); memcpy(q[2], p[2], 12); memcpy(q[3], p[1], 12); memcpy(p, q, sizeof p); }
		for (int h = 0; h < 2; h++) { const float *A = p[h * 2], *B = p[h * 2 + 1]; v[h] = (T3DVertPacked){.posA = {A[0] * FEIN, 0, A[2] * FEIN}, .posB = {B[0] * FEIN, 0, B[2] * FEIN}, .rgbaA = 0x4C94C8B0, .rgbaB = 0x86C4E4A0}; } v += 2; n++;
	}
	rdpq_sync_pipe(); rdpq_mode_begin(); rdpq_mode_combiner(RDPQ_COMBINER_SHADE); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_mode_end(); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_NO_LIGHT);
	t3d_matrix_push(klein); malen(schatten_e, nschatten); malen(pfuetze_e[bild], n); t3d_tri_sync(); t3d_matrix_pop(1);
	rdpq_mode_begin(); rdpq_mode_blender(0); rdpq_mode_combiner(RDPQ_COMBINER2((TEX0, 0, TEX1, SHADE), (TEX0, 0, TEX1, 0), (ENV, COMBINED, COMBINED_ALPHA, COMBINED), (0, 0, 0, 1))); rdpq_mode_end(); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_NO_LIGHT);
}
void schaden_szene(int bild)
{
	(void)bild; rdpq_sync_pipe(); rdpq_mode_combiner(RDPQ_COMBINER_SHADE); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_DEPTH | T3D_FLAG_CULL_FRONT | T3D_FLAG_NO_LIGHT); t3d_matrix_push(klein);
	for (int i = 0; i < sh_karte->n; i++) { modell_t *m = &mo[i]; if (hin[i]) malen(form + m->wrack * 2, m->nw); else malen(form + m->ab * 2, m->n); } t3d_tri_sync();
	/* Schild am Haus, solange die Wand dahinter steht */
	const float *o = SCHILD[sh_an - 1]; int c = ST_IDX((int)o[0], (int)o[1], (int)o[2]); if (st_zelle(c) && st_zelle(c - 1) && st_zelle(c + 1)) {
		surface_t s = surface_make_linear((void *)so_schild[sh_an - 1], FMT_I4, 128, 16); rdpq_sync_tile(); rdpq_sync_pipe(); rdpq_mode_begin(); rdpq_mode_combiner(RDPQ_COMBINER1((PRIM, ENV, TEX0, ENV), (0, 0, 0, 1))); rdpq_mode_filter(FILTER_BILINEAR); rdpq_mode_end();
		rdpq_set_prim_color(RGBA32(255, 246, 200, 255)); rdpq_set_env_color(sh_an == 1 ? RGBA32(140, 20, 34, 255) : RGBA32(24, 40, 66, 255)); rdpq_tex_upload(TILE0, &s, NULL); t3d_state_set_drawflags(T3D_FLAG_SHADED | T3D_FLAG_TEXTURED | T3D_FLAG_DEPTH | T3D_FLAG_NO_LIGHT); malen(schild_e, 1); t3d_tri_sync();
	}
	t3d_matrix_pop(1);
}
