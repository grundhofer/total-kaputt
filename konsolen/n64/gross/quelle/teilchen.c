/* Splitter, Staub, Feuer. Nur Schmuck, wirkt nie auf den Spielkern zurueck. Maße: Block und Tick (1/30 s) */
#include "welt.h"
#include "schaden.h"
#include "innen.h"
#include "zufuss.h"
#include <malloc.h>
#include <string.h>

TPXParticleS16 *splitter[BILDER], *wolken_dichte[BILDER], *wolken_hell[BILDER], *flammen[BILDER];
int staub_flaeche; static int takt_staub;
int nwolken, nflammen, nball, nschein, nsplitter;
float beben; brand_t brand[8]; extern float bl_v[3], bl_r[3], bl_w;      /* Blickrichtung des letzten Bildes, bild.c */
MESS_PLATZ(teilchen);

enum { SP_FREI, SP_FLIEGT, SP_LIEGT };
typedef struct { float x, y, z, vx, vy, vz; uint32_t farbe; uint8_t g, an, art, lage; } split_t;      /* art: 0 Brocken, 1 Glas, 2 Funke, 3 Korn (rieselt); lage: Drehung in Achteln */
typedef struct { float x, y, z, vx, vy, vz, r, vr, zug; int16_t alter, dauer; uint8_t dicht, form; } wolke_t;
static split_t sp[SPLITTER]; static int sp_naechst;
static wolke_t wo[WOLKEN]; static int wo_naechst;
static struct { float o[3]; int alter; } ball[2] = {{.alter = 99}, {.alter = 99}}; static int ball_n;      /* zwei Feuerbaelle: Ladungen zuenden oft kurz nacheinander */
void feuerball(float x, float y, float z) { int b = ball_n++ & 1; ball[b].o[0] = x; ball[b].o[1] = y; ball[b].o[2] = z; ball[b].alter = 0; }
#define G 0.0218f
void brand_legen(float x, float y, float z, int dauer)
{
	int b = 0; for (int i = 0; i < 8; i++) { if (!brand[i].rest) { b = i; break; } if (brand[i].rest < brand[b].rest) b = i; }
	brand[b] = (brand_t){x, y, z, dauer};
}
void teilchen_leeren(void)
{
	if (!splitter[0]) for (int i = 0; i < BILDER; i++) {
		splitter[i] = memalign(16, sizeof(TPXParticleS16) * (SPLITTER / 2 + 2)); wolken_dichte[i] = memalign(16, sizeof(TPXParticleS16) * (WOLKEN / 2 + 2));
		wolken_hell[i] = memalign(16, sizeof(TPXParticleS16) * (WOLKEN + 2)); flammen[i] = memalign(16, sizeof(TPXParticleS16) * FLAMMEN);
	}
	memset(sp, 0, sizeof sp); memset(wo, 0, sizeof wo); memset(brand, 0, sizeof brand); beben = 0; ball[0].alter = ball[1].alter = 99; nwolken = nflammen = nball = nschein = nsplitter = staub_flaeche = 0;
}

uint8_t splitter_farbe[M_ZAHL][3][3] = {{{0}}, {{196,92,62},{150,62,44},{206,182,158}}, {{236,204,140},{196,92,62},{206,186,150}}, {{206,196,178},{160,154,146},{120,116,112}},
	{{190,128,72},{232,184,122},{120,78,46}}, {{150,180,196},{216,226,228},{108,140,160}}, {{196,156,104},{232,196,140},{120,88,56}}, {{236,204,140},{150,180,196},{206,186,150}}, {{150,180,196},{216,226,228},{108,140,160}}, {{186,82,60},{150,62,48},{190,128,72}}, {{186,82,60},{150,62,48},{190,128,72}}, {{70,68,78},{200,64,48},{168,172,184}}, {{120,190,226},{190,230,246},{84,150,206}}, {{150,164,186},{96,108,128},{196,206,220}}};      /* letzte drei: M_DING, M_WASSER, M_STAHL */

static split_t *neuer_splitter(float x, float y, float z, uint32_t farbe, int g, int art)
{
	/* Was als Schutt am Boden liegt, bleibt liegen: Koerner und Funken nehmen den naechsten freien Platz */
	for (int i = art >= 2 ? 40 : 12; i && sp[sp_naechst].an >= SP_LIEGT; i--) sp_naechst = (sp_naechst + 1) % SPLITTER;
	split_t *s = &sp[sp_naechst]; sp_naechst = (sp_naechst + 1) % SPLITTER; uint32_t q = zufall();
	*s = (split_t){x, y, z, 0, 0, 0, farbe, g, SP_FLIEGT, art, q >> 20}; return s;
}
void splitter_von(float x, float y, float z, int m, int n, float w)
{
	bool glas = m == M_GLAS || m == M_SCHERBE;
	for (int i = 0; i < n; i++) {
		const uint8_t *f = splitter_farbe[m][zufall() % 3]; float h = zf(.85f, 1.25f); int r = f[0] * h, g = f[1] * h, b = f[2] * h;
		split_t *s = neuer_splitter(x + zf(-.5f, .5f), y + zf(-.5f, .5f), z + zf(-.5f, .5f), (r > 255 ? 255 : r) << 24 | (g > 255 ? 255 : g) << 16 | (b > 255 ? 255 : b) << 8 | 255, glas ? 4 + zufall() % 5 : (zufall() & 7) == 0 ? 14 + zufall() % 9 : 5 + zufall() % 7, glas);
		s->vx = zf(-w, w); s->vy = zf(-.2f * w, 1.3f * w); s->vz = zf(-w, w);
	}
}
/* Funken: hell, klein, gluehen in rund einer Sekunde aus */
void funken(float x, float y, float z, int n, float w)
{
	for (int i = 0; i < n; i++) { split_t *s = neuer_splitter(x, y, z, 0xFFF0B0FF, 2 + (zufall() & 1), 2); float a = zf(0, 6.283f), v = zf(.3f, 1) * w; s->vx = fm_cosf(a) * v; s->vz = fm_sinf(a) * v; s->vy = zf(.1f, 1.1f) * w; }
}
/* Putz und Sand rieseln in einem duennen Strahl: kuendigt den Bruch an und klingt nach dem Fall aus */
void rieseln(float x, float y, float z, int n)
{
	for (int i = 0; i < n; i++) { split_t *s = neuer_splitter(x + zf(-.12f, .12f), y - zf(0, .8f), z + zf(-.12f, .12f), 0xE6D4B4FF, 2 + (zufall() & 1), 3); s->vy = zf(-.12f, 0); s->vx = zf(-.012f, .012f); s->vz = zf(-.012f, .012f); }
}
/* Wasser, Korn: faellt etwas langsamer und verschwindet am Boden */
void tropfen(float x, float y, float z, float vx, float vy, float vz, uint32_t farbe, int g) { split_t *s = neuer_splitter(x, y, z, farbe, g, 3); s->vx = vx; s->vy = vy; s->vz = vz; }
static wolke_t *neue_wolke(float x, float y, float z, float r, int dicht, int dauer)
{
	wolke_t *q = &wo[wo_naechst]; wo_naechst = (wo_naechst + 1) % WOLKEN;
	*q = (wolke_t){x, y < .3f ? .3f : y, z, 0, 0, 0, r, zf(.022f, .046f), .94f, 0, dauer, dicht, zufall() >> 9 & 3}; return q;
}
void staub(float x, float y, float z, float r, int n, float w)
{
	if (staub_flaeche > 22000) n = (n + 1) / 2;
	for (int i = 0; i < n; i++) {
		float a = zf(0, 6.283f), v = zf(.3f, 1.f) * w;
		wolke_t *q = neue_wolke(x + zf(-r, r) * .6f, y + zf(-r, r) * .4f, z + zf(-r, r) * .6f, zf(.7f, 1.3f) * (.7f + r * .35f), 70 + zufall() % 80, 80 + zufall() % 90);
		q->vx = fm_cosf(a) * v; q->vz = fm_sinf(a) * v; q->vy = zf(.0f, .35f) * w + .012f;
	}
}
/* Ein gerichteter Stoss: aus einem Fenster, aus einer Fuge, vor einer Unterkante */
void staubstoss(float x, float y, float z, float vx, float vy, float vz, float r, int dicht)
{
	if (staub_flaeche > 24000 && zufall() & 1) return;
	wolke_t *q = neue_wolke(x, y, z, r * zf(.8f, 1.25f), dicht, 50 + zufall() % 60); float h = zf(.7f, 1.2f); q->vx = vx * h; q->vy = vy * h; q->vz = vz * h; q->zug = .91f; q->vr = zf(.035f, .06f);
}
void rauch(float x, float y, float z, float r, float auf)
{
	if (staub_flaeche > 30000) return;
	wolke_t *q = neue_wolke(x + zf(-.4f, .4f), y, z + zf(-.4f, .4f), r, 70 + zufall() % 60, 60 + zufall() % 50); q->form |= 128; q->vy = auf * zf(.7f, 1.2f); q->vx = zf(-.02f, .02f); q->vz = zf(-.02f, .02f); q->vr = .05f;
}
/* Staubwalze: die Luft unter dem Stueck wird herausgedrueckt. Beginnt am Rand der Aufschlagflaeche und laeuft am Boden nach aussen */
void walze(float x, float y, float z, float hx, float hz, int n, float w)
{
	if (staub_flaeche > 24000) n = (n + 1) / 2;
	for (int i = 0; i < n; i++) {
		float a = (i + zf(-.4f, .4f)) * 6.2832f / n, c = fm_cosf(a), s = fm_sinf(a), v = w * zf(.55f, 1.15f);
		wolke_t *q = neue_wolke(x + c * hx, y + zf(.1f, .8f), z + s * hz, zf(.8f, 1.3f) + w * 1.2f, 120 + zufall() % 90, 70 + zufall() % 80);
		q->vx = c * v; q->vz = s * v; q->vy = zf(.0f, .10f) * w + .008f; q->zug = .925f; q->vr = zf(.03f, .055f);
	}
}

/* Ein schwerer Aufschlag schiebt die Luft: was schon in der Luft haengt, wird nach aussen und oben geworfen und waechst schneller */
void staub_druck(float x, float z, float weit, float w)
{
	for (int i = 0; i < WOLKEN; i++) {
		wolke_t *q = &wo[i]; if (q->alter >= q->dauer) continue;
		float dx = q->x - x, dz = q->z - z, d = sqrtf(dx * dx + dz * dz); if (d > weit) continue;
		float v = w * .30f / (d + .5f); q->vx += dx * v; q->vz += dz * v; q->vy += w * .26f * (1 - d / weit * .6f); q->zug = .93f; if (q->alter > q->dauer / 4) q->alter -= q->dauer / 8;
	}
}

/* schritte: wie viele Ticks seit dem letzten Bild; mehrere werden nacheinander gerechnet, geschrieben wird nur der letzte */
static void schritt(int p, bool letzter);
void teilchen_rechnen(int p, int schritte)
{
	MESS_AN(teilchen);
	for (int i = 0; i < schritte - 1; i++) schritt(p, false);
	if (schritte) schritt(p, true);
	else { int q = (p + BILDER - 1) % BILDER;      /* Stillstand: Listen des letzten Bildes noch einmal */
		memcpy(splitter[p], splitter[q], sizeof(TPXParticleS16) * (SPLITTER / 2 + 2)); memcpy(wolken_dichte[p], wolken_dichte[q], sizeof(TPXParticleS16) * (WOLKEN / 2 + 2)); memcpy(wolken_hell[p], wolken_hell[q], sizeof(TPXParticleS16) * (WOLKEN + 2)); memcpy(flammen[p], flammen[q], sizeof(TPXParticleS16) * FLAMMEN); data_cache_writeback_invalidate_all(); }
	MESS_AUS(teilchen);
}
static void schritt(int p, bool letzter)
{
	/* Splitter */
	TPXParticleS16 *t = splitter[p]; int n = 0;
	const bool nah_dran = FUSSHAUS && zf_ich();
	for (int i = 0; i < SPLITTER; i++) {
		split_t *s = &sp[i]; if (!s->an) continue;
		if (s->an == SP_FLIEGT) {
			s->vy -= s->art == 3 ? G * .6f : G; s->x += s->vx; s->y += s->vy; s->z += s->vz; s->lage++;
			if (s->art == 2) { uint32_t r = s->farbe >> 24, g = s->farbe >> 16 & 255, b = s->farbe >> 8 & 255; if (g > 40) g -= 7; else r -= 9; b = b > 14 ? b - 14 : 0; if (r < 130) { s->an = 0; continue; } s->farbe = r << 24 | g << 16 | b << 8 | 255; }
			if (s->y < .08f) {
				if (s->art == 3) { s->an = 0; continue; }
				s->y = .08f; s->vy *= -.3f; s->vx *= .55f; s->vz *= .55f;
				if (s->vy < .03f && s->art != 2) { s->an = SP_LIEGT; if (boden_sonne(s->x, s->z) < 5) s->farbe = (s->farbe >> 1 & 0x7F7F7F00) + 0x00000800 | 0xFF; }
			}
		} else if (s->an < 250) { if ((zufall() & (sh_an ? 1 : 7)) == 0) s->an++; } else { s->an = 0; continue; }
		if (!letzter) continue;      /* gezeichnet wird nur der letzte Schritt */
		uint32_t fa = s->farbe; if (s->art == 1 && s->an == SP_FLIEGT && ((s->lage ^ i) & 3) == 0) fa = 0xFFFFFFFF;      /* Scherben blitzen */
		int g = s->g; if (nah_dran) { float a_ = s->x - figur.x, b_ = s->y - figur.auge - FIGUR_AUGE, c_ = s->z - figur.z, d_ = a_ * a_ + b_ * b_ + c_ * c_; if (d_ < .8f || (s->an != SP_FLIEGT && (i & 1 || d_ > 200))) continue; float t_ = a_ * bl_v[0] + b_ * bl_v[1] + c_ * bl_v[2], r_ = a_ * bl_r[0] + c_ * bl_r[2]; if (t_ < .4f || r_ < -t_ * bl_w - 1 || r_ > t_ * bl_w + 1) continue; if (d_ < 36) g *= sqrtf(d_) * (1 / 6.f); }      /* dicht vor dem Auge nicht mehr groesser werden: sonst sind es 200000 Punkte fuer fast nichts */
		int16_t *q = n & 1 ? t[n >> 1].posB : t[n >> 1].posA; q[0] = s->x * E; q[1] = s->y * E; q[2] = s->z * E; int form = (s->lage >> 1) << 5;
		if (n & 1) { t[n >> 1].sizeB = g; t[n >> 1].texOffsetB = form; *(uint32_t *)t[n >> 1].colorB = fa; } else { t[n >> 1].sizeA = g; t[n >> 1].texOffsetA = form; *(uint32_t *)t[n >> 1].colorA = fa; }
		n++;
	}
	if (n & 1) { t[n >> 1].sizeB = 0; t[n >> 1].posB[1] = -9999; n++; }
	nsplitter = n; data_cache_hit_writeback(t, sizeof *t * (n / 2 + 1));
	if (FUSSHAUS && letzter) innen_koerner(p);
	/* Staub: Dichte und Helligkeit getrennt */
	TPXParticleS16 *d = wolken_dichte[p], *h = wolken_hell[p]; n = 0; takt_staub++;
	for (int i = 0; i < WOLKEN; i++) {
		wolke_t *w = &wo[i]; if (!w->dauer) continue;
		w->alter += 1 + (staub_flaeche > 28000 ? 2 : staub_flaeche > 21000 && ((i + takt_staub) & 1)); /* zu viel Flaeche: schneller altern statt weglassen */
		if (w->alter >= w->dauer) { w->dauer = 0; continue; }
		w->vx *= w->zug; w->vz *= w->zug; w->vy = w->vy * .96f + .0004f; w->x += w->vx + .008f; w->y += w->vy; w->z += w->vz + .004f; w->r += w->vr; w->vr *= .985f;
		/* An der Wand des Nachbarn staut sich der Staub und steigt */
		if ((unsigned)(int)w->x < NX && (unsigned)(int)w->y < NY && (unsigned)(int)w->z < NZ && w->x >= 0 && w->z >= 0 && nachbarhaus(w->x, w->y, w->z)) { w->x -= w->vx * 1.2f; w->z -= w->vz * 1.2f; w->vy += (fabsf(w->vx) + fabsf(w->vz)) * .35f + .008f; w->vx *= .4f; w->vz *= .4f; }
		float a = (float)w->alter / w->dauer; if (w->y > 4 && w->vy > .004f) w->vy *= .93f;
		if (!letzter) continue;
		int di = w->dicht * (w->y > 3 ? 1 / (1 + (w->y - 3) * .10f) : 1) * (a < .06f ? a * 16.6f : (1 - a) * 1.06f), so = sonne_bei((int)w->x, (int)w->y, (int)w->z);
		/* Zwei Tupfer je Wolke: dunkler Grund, zur Sonne hin versetzt ein kleinerer heller. Das macht aus dem Fleck einen Ballen */
		int tief_ = 14 + so * 6 + (int)(w->y * 3), hoch_ = 78 + so * 21 + (i * 37 & 31); if (tief_ > 170) tief_ = 170;
		if (hoch_ > 255) hoch_ = 255;
		if (w->form & 128) { tief_ >>= 2; hoch_ = 12 + hoch_ / 4; }      /* Rauch */
		if (di > 255) di = 255;
		if (FUSSHAUS) di *= zf_klar(w->x, w->y, w->z);
		if (di < 10) continue;      /* fast unsichtbar, kostet aber volle Flaeche */
		int g = w->r * 21; if (g > 96) g = 96;
		int k = n >> 1, b = n & 1, form = (w->form & 3) << 5; int16_t *q = b ? d[k].posB : d[k].posA; TPXParticleS16 *l = &h[n]; float v = g * (.34f / 21 * E);
		q[0] = w->x * E; q[1] = w->y * E; q[2] = w->z * E; for (int j = 0; j < 3; j++) { l->posA[j] = q[j]; l->posB[j] = q[j] + sonne_richtung[j] * v; }
		if (b) { d[k].sizeB = g; d[k].texOffsetB = form; *(uint32_t *)d[k].colorB = 0xFFFFFF00 | di; } else { d[k].sizeA = g; d[k].texOffsetA = form; *(uint32_t *)d[k].colorA = 0xFFFFFF00 | di; }
		l->sizeA = g; l->sizeB = g * 5 / 8; l->texOffsetA = l->texOffsetB = form; int da = di > 150 ? 150 : di; *(uint32_t *)l->colorA = tief_ * 0x01010100 | da; *(uint32_t *)l->colorB = hoch_ * 0x01010100 | (da + 40);
		n++;
	}
	if (n & 1) { d[n >> 1].sizeB = 0; d[n >> 1].posB[1] = -9999; h[n].sizeA = h[n].sizeB = 0; h[n].posA[1] = h[n].posB[1] = -9999; n++; }
	nwolken = n; data_cache_hit_writeback(d, sizeof *d * (n / 2 + 1)); data_cache_hit_writeback(h, sizeof *h * (n + 1));
	/* Feuer. Drei Abschnitte derselben Liste: Zungen, Feuerball (beide verdeckt von Waenden), Schein (ohne Tiefe) */
	static int takt; takt++; TPXParticleS16 *f = flammen[p]; n = 0;
	#define FLAMME(X, Y, Z, G_, A_, F_) do { int16_t *q = n & 1 ? f[n >> 1].posB : f[n >> 1].posA; q[0] = (X) * E; q[1] = (Y) * E; q[2] = (Z) * E; int g_ = (G_), a_ = (A_); if (g_ > 120) g_ = 120; if (g_ < 0) g_ = 0; if (a_ > 255) a_ = 255; if (a_ < 0) a_ = 0; \
		if (n & 1) { f[n >> 1].sizeB = g_; f[n >> 1].texOffsetB = (F_) << 5; *(uint32_t *)f[n >> 1].colorB = 0xFFFFFF00 | a_; } else { f[n >> 1].sizeA = g_; f[n >> 1].texOffsetA = (F_) << 5; *(uint32_t *)f[n >> 1].colorA = 0xFFFFFF00 | a_; } n++; } while (0)
	#define GERADE() do { if (n & 1) { f[n >> 1].sizeB = 0; f[n >> 1].posB[1] = -9999; n++; } } while (0)
	for (int i = 0; i < 8; i++) if (brand[i].rest) {
		brand[i].rest--; float st = brand[i].rest < 60 ? brand[i].rest / 60.f : 1, bx = brand[i].x, by = brand[i].y, bz = brand[i].z;
		for (int j = 0; j < 4; j++) {      /* stehende Zungen: wechseln Form und Hoehe */
			int t_ = takt + j * 5 + i * 3; float h = .75f + .35f * fm_sinf(t_ * .61f) + .12f * fm_sinf(t_ * 1.7f);
			FLAMME(bx + ((j * 73 + i * 31) % 17 - 8) * .12f, by + (.35f + h * .45f) * st, bz + ((j * 41 + i * 13) % 17 - 8) * .12f, (13 + 9 * h) * st, 165 * st, t_ / 3 & 3);
		}
		for (int j = 0; j < 4; j++) {      /* abreissende: steigen in 16 Ticks und verloeschen */
			int ph = (takt + j * 4 + i * 5) % 16; float a = ph / 16.f, s = fm_sinf(takt * .2f + j * 2);
			FLAMME(bx + s * .25f + ((j * 29 + i * 7) % 11 - 5) * .1f, by + .9f + a * 2.1f, bz + ((j * 53 + i * 17) % 11 - 5) * .1f, (15 - a * 9) * st, 220 * (1 - a) * st, (j + ph / 4) & 3);
		}
		if ((takt + i * 5) % 6 == 0) funken(bx, by + 1, bz, 1, .13f);      /* Glut fliegt auf */
		if ((takt + i * 3) % 5 == 0 && st > .4f) rauch(bx, by + 2.2f, bz, .8f, .085f);
	}
	GERADE(); nflammen = n;
	/* Feuerball: Ballen laufen nach aussen, reissen auf und werden Rauch */
	for (int b = 0; b < 2; b++) if (ball[b].alter < 22) {
		const float *o = ball[b].o; int al = ball[b].alter++; float a = al / 22.f, w = 1 - (1 - a) * (1 - a) * (1 - a);
		for (int j = 0; j < 15; j++) {
			float ph = j * 2.4f + b, hh = (j * 11 % 15) / 15.f, rr = sqrtf(1 - hh * hh) * (2.4f + (j * 7 & 3) * .8f) * w, eigen = 1 - a * (.75f + (j * 13 & 7) * .10f); if (eigen < 0) eigen = 0;
			FLAMME(o[0] + fm_cosf(ph) * rr, o[1] + (hh * 1.35f - .15f) * 3.8f * w + a * a * 2.2f, o[2] + fm_sinf(ph) * rr, 17 + 25 * w * (.55f + (j * 5 & 3) * .2f), (a < .1f ? 220 : 128) * eigen, (j + al / 4) & 3);
		}
		if (al > 4 && al < 17) for (int j = 0; j < 2; j++) { float ph = zf(0, 6.28f), rr = zf(1, 2.6f); rauch(o[0] + fm_cosf(ph) * rr, o[1] + zf(.5f, 3.6f), o[2] + fm_sinf(ph) * rr, 1.5f, .05f); }
	}
	GERADE(); nball = n - nflammen;
	for (int i = 0; i < 8; i += 2) if (brand[i].rest) { float st = brand[i].rest < 60 ? brand[i].rest / 60.f : 1; FLAMME(brand[i].x, brand[i].y + 1, brand[i].z, 100, (34 + 10 * fm_sinf(takt * .9f + i) + (zufall() & 7)) * st, i >> 1 & 3); }
	GERADE(); nschein = n - nflammen - nball;
	data_cache_hit_writeback(f, sizeof *f * (n / 2 + 1));
	beben *= .90f;
}
/* Zu Fuss: wie dicht haengt der Staub um dieses Auge? 0 klar bis 1 nichts mehr zu sehen */
float staub_bei(float x, float y, float z)
{
	float s = 0; for (int i = 0; i < WOLKEN; i++) { const wolke_t *w = &wo[i]; if (!w->dauer) continue; float dx = w->x - x, dy = w->y - y, dz = w->z - z, r = w->r * 1.6f + 1.2f, d = dx * dx + dy * dy + dz * dz; if (d < r * r) s += (1 - d / (r * r)) * w->dicht * (1 - (float)w->alter / w->dauer); }
	return s > 520 ? 1 : s / 520;
}
