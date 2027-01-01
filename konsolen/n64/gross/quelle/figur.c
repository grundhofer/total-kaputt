#include "figur.h"
#include "ziel.h"
#include "klang.h"
#include <string.h>
figur_t figur; deckung_t deckung[2]; float deckung_x, deckung_z; static int schonzeit;

void figur_start(const ZfRegel *r)
{
	memset(&figur, 0, sizeof figur); schonzeit = 0; figur.x = r->start_x * .25f; figur.z = r->start_z * .25f; figur.boden = true; figur.neigung = -.04f;
	float mx = (raum.lo[0] + raum.hi[0] + 1) * .5f, mz = (raum.lo[2] + raum.hi[2] + 1) * .5f; figur.winkel = -fm_atan2f(mx - figur.x, mz - figur.z);
	/* Deckung: eine Mauer zum Haus hin, eine zweite auf der Seite, auf der das Haus nicht steht. Offen bleibt der Weg, auf dem man gelaufen kommt */
	float x = deckung_x = r->deckung_x * .25f, z = deckung_z = r->deckung_z * .25f, dx = mx - x, dz = mz - z; const float D = .9f, H = 2.3f, W = 1.45f, L = 2.75f; float s = dx > 0 ? 1 : -1, t = dz > 0 ? 1 : -1;
	#define K(a, b, c, d) (deckung_t){(a) < (b) ? (a) : (b), (a) < (b) ? (b) : (a), (c) < (d) ? (c) : (d), (c) < (d) ? (d) : (c), H}
	if (fabsf(dz) >= fabsf(dx)) { deckung[0] = K(x - L, x + L, z + t * W, z + t * (W + D)); deckung[1] = K(x - s * L, x - s * (L + D), z + t * (W + D), z + t * (W - 3)); }
	else { deckung[0] = K(x + s * W, x + s * (W + D), z - L, z + L); deckung[1] = K(x + s * (W + D), x + s * (W - 3), z - t * L, z - t * (L + D)); }
	#undef K
}
static inline float schraeg(int m, float t) { return m == M_DACHV ? t : m == M_DACHH ? 1 - t : 1; }      /* Oberkante einer Stufe an dieser Stelle */
/* Ist dieser Punkt in etwas Festem? Rueckgabe 0 Luft, 1 Mauer oder Deckung, sonst Koerper + 2 */
static int stueck_bei(float x, float y, float z) { s32 o[3] = {x * 65536, y * 65536, z * 65536}; int k = koerper_bei(o); return k < 0 || (koe_koerper(k)->n <= KLEIN && koe_koerper(k)->zustand == KOE_RUHT) ? 0 : k + 2; }
static int fest_bei(float x, float y, float z, bool koerper)
{
	int a = (int)floorf(x), b = (int)floorf(y), c = (int)floorf(z); if (y < 0) return 1;
	if ((unsigned)a < NX && (unsigned)b < NY && (unsigned)c < NZ) { int m = block[I(a, b, c)]; if (m && y - b < schraeg(m, z - c)) return 1; }
	for (int i = 0; i < 2; i++) { const deckung_t *d = &deckung[i]; if (y < d->h && x > d->x0 && x < d->x1 && z > d->z0 && z < d->z1) return 1; }
	return koerper ? stueck_bei(x, y, z) : 0;
}
static bool truemmer_da(void) { for (int i = 0; i < KOE_KOERPER; i++) { int z = koe_koerper(i)->zustand; if (z == KOE_WACHT || z == KOE_RUHT) return true; } return false; }
static bool stoesst(float x, float y, float z, bool ko)
{
	static const float H[4] = {1.12f, 1.9f, 2.7f, FIGUR_HOCH}, R[8][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-.7f, -.7f}, {.7f, -.7f}, {-.7f, .7f}, {.7f, .7f}};
	for (int h = 0; h < 4; h++) for (int i = 0; i < 8; i++) if (fest_bei(x + R[i][0] * FIGUR_BREIT, y + H[h], z + R[i][1] * FIGUR_BREIT, ko && !(i & 1))) return true;
	return false;
}
/* Hoechste Flaeche unter der Figur, von rauf ueber den Fuessen abwaerts bis tief */
static float boden_bei(float x, float z, float y, float rauf, float tief, bool ko)
{
	int s = koe_schutt((int)floorf(x), (int)floorf(z)); float best = s / 16.f; if (best > y + rauf) best = y + rauf;
	static const float P[5][2] = {{0, 0}, {-.3f, -.3f}, {.3f, -.3f}, {-.3f, .3f}, {.3f, .3f}};
	for (int i = 0; i < 5; i++) {
		float px = x + P[i][0], pz = z + P[i][1]; int a = (int)floorf(px), c = (int)floorf(pz); if ((unsigned)a >= NX || (unsigned)c >= NZ) continue;
		for (int b = (int)floorf(y + rauf); b >= 0 && b + 1 > best && b + 1 > y - tief; b--) if (b < NY && block[I(a, b, c)]) { float o = b + schraeg(block[I(a, b, c)], pz - c); if (o <= y + rauf && o > best) best = o; break; }
	}
	if (ko) for (float h = y + rauf - .1f; h > best && h > y - tief; h -= .2f) if (stueck_bei(x, h, z)) { best = h; break; }
	return best;
}
/* Liegender Kleinschutt weicht den Fuessen aus. Nur die Anzeige: im Kern bleibt er liegen, und die Figur geht durch ihn hindurch */
static void schieben(float px, float pz, float *sx, float *sz) { float dx = px + *sx - figur.x, dz = pz + *sz - figur.z, d = sqrtf(dx * dx + dz * dz); if (d > .95f) return; if (d < .05f) { dx = 1; dz = 0; d = 1; } float w = (.95f - d) * .5f; *sx += dx / d * w; *sz += dz / d * w; }
static void schutt_beiseite(void)
{
	for (int i = 0; i < KOE_BROCKEN; i++) { const KoeBrocken *b = koe_brocken(i); if (b->art != 2 || fabsf(b->pos[1] / 65536.f - figur.y - .4f) > 1.2f) continue; schieben(b->pos[0] / 65536.f, b->pos[2] / 65536.f, &schub_b[i][0], &schub_b[i][1]); }
	for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (k->zustand != KOE_RUHT || k->n > KLEIN || fabsf(k->pos[1] / 65536.f - figur.y - .6f) > 1.6f) continue; schieben(k->pos[0] / 65536.f, k->pos[2] / 65536.f, &schub_k[i][0], &schub_k[i][1]); }
}
static void treffer(float w, int wie) { figur.schmerz += w; if (w > .15f) { figur.ruck = 1; beben += .5f; } if (figur.schmerz >= 1) { figur.schmerz = 1; figur.tot = wie; } }
static bool am_rand(float *x, float *z) { float a = *x, b = *z; if (a < -11.2f) *x = -11.2f; if (a > 35) *x = 35; if (b < -10.8f) *z = -10.8f; if (b > 34) *z = 34; return a != *x || b != *z; }
/* Vor einer Kante bis zwei Bloecke: wer eine Viertelsekunde dagegen laeuft, zieht sich hoch */
static void kante(float dx, float dz, bool ko)
{
	figur_t *f = &figur; static int druck_; float l = sqrtf(dx * dx + dz * dz); if (l < .04f || !f->boden) { druck_ = 0; return; } if (++druck_ < 15) return; druck_ = 0;
	float x = f->x + dx / l * .95f, z = f->z + dz / l * .95f, g = boden_bei(x, z, f->y, 2.15f, .5f, ko); if (g < f->y + 1.05f || stoesst(x, g, z, ko) || fest_bei(f->x, g + FIGUR_HOCH, f->z, ko)) return;
	f->klettern = .001f; f->k_ab = f->y; f->k_zu = g; f->k_x = x; f->k_z = z; klang(TON_RIESELN, 40, NULL);
}
void figur_vi(int sx, int sy, int bx, int by, bool sprung)
{
	figur_t *f = &figur; if (f->tot) return;
	/* Umsehen: laeuft in einer Viertelsekunde an, haelt sofort */
	f->blick_h = bx ? f->blick_h + (bx * .043f - f->blick_h) * .12f : 0; if (bx && f->blick_h * bx < .012f) f->blick_h = bx * .012f;
	f->blick_v = by ? f->blick_v + (by * .030f - f->blick_v) * .12f : 0; if (by && f->blick_v * by < .009f) f->blick_v = by * .009f;
	f->winkel -= f->blick_h; f->neigung -= f->blick_v; f->gedreht += fabsf(f->blick_h) + fabsf(f->blick_v); if (f->neigung > 1.25f) f->neigung = 1.25f; if (f->neigung < -1.2f) f->neigung = -1.2f;
	f->ruck *= .90f; if (f->schmerz > 0) f->schmerz -= .0006f; else f->schmerz = 0;
	if (f->klettern > 0) {      /* erst hoch, dann hinueber */
		f->klettern += .035f; float t = f->klettern > 1 ? 1 : f->klettern, h = t < .7f ? t / .7f : 1, v = t > .5f ? (t - .5f) * .16f : 0; f->y = f->k_ab + (f->k_zu - f->k_ab) * h * h * (3 - 2 * h); f->x += (f->k_x - f->x) * v; f->z += (f->k_z - f->z) * v; f->auge += (f->y - f->auge) * .3f; f->geht = false; f->vy = 0;
		if (t >= 1) { f->klettern = 0; f->x = f->k_x; f->z = f->k_z; f->y = f->k_zu; f->boden = true; } return;
	}
	/* Laufen: Stick vor und zurueck, seitwaerts Schritte zur Seite. Hoechstens 3,4 m/s */
	float a = abs(sx) < 8 ? 0 : sx / 80.f, b = abs(sy) < 8 ? 0 : sy / 80.f, l = sqrtf(a * a + b * b); if (l > 1) { a /= l; b /= l; l = 1; } if (b < 0) b *= .75f;
	f->tempo += (l - f->tempo) * .14f; if (l < .05f && f->tempo < .04f) f->tempo = 0;
	static float ra, rb; ra += (a - ra) * .18f; rb += (b - rb) * .18f; if (!f->tempo) ra = rb = 0;
	float s = fm_sinf(f->winkel), c = fm_cosf(f->winkel), v = .113f * (1 - f->schmerz * .35f) * (1 - f->druck * .6f), dx = (c * ra - s * rb) * v + f->stoss_x, dz = (s * ra + c * rb) * v + f->stoss_z; f->stoss_x *= .88f; f->stoss_z *= .88f;
	bool ko = truemmer_da(), fest = stoesst(f->x, f->y, f->z, ko);      /* steckt sie schon fest, darf sie sich herausarbeiten */
	if (fest) { dx *= .4f; dz *= .4f; } float x = f->x + dx, z = f->z + dz; am_rand(&x, &z); float weg = 0; bool zu = false;
	if (fest || !stoesst(x, f->y, f->z, ko)) { weg += fabsf(x - f->x); f->x = x; } else zu = true;
	if (fest || !stoesst(f->x, f->y, z, ko)) { weg += fabsf(z - f->z); f->z = z; } else zu = true;
	kante(zu && l > .4f ? dx : 0, zu && l > .4f ? dz : 0, ko); f->weg += weg;
	/* Boden: Stufen bis 1 Block steigt sie, darunter faellt sie */
	float g = boden_bei(f->x, f->z, f->y, 1.1f, f->boden ? 1.05f : .3f, ko);
	if (sprung && f->boden && f->y <= g + .1f) { f->boden = false; f->vy = .112f; f->fall_ab = f->y; f->y += .03f; }
	if (f->vy > 0 && !f->boden) { if (fest_bei(f->x, f->y + FIGUR_HOCH + f->vy, f->z, ko)) f->vy = 0; f->y += f->vy; f->vy -= .0055f; if (f->y > f->fall_ab) f->fall_ab = f->y; if (f->y < g) { f->y = g; f->boden = true; f->vy = 0; } }
	else {
		if (f->y > g + (f->boden ? 1.05f : .02f)) { if (f->boden) f->fall_ab = f->y; f->boden = false; f->vy -= .0055f; if (f->vy < -.45f) f->vy = -.45f; f->y += f->vy; if (f->y < g) f->y = g; }
		if (!f->boden && f->y <= g + .02f) {
			float tief = f->fall_ab - g; f->boden = true; f->vy = 0; if (tief > 1.5f) f->ruck = tief * .16f; if (f->ruck > 1) f->ruck = 1;
			if (tief > 1.5f) klang(TON_AUFPRALL_KLEIN, 90, NULL); if (tief > 4.5f) { f->schmerz += .4f; if (tief > 9 || ab.gefallen == 2 || f->schmerz >= 1) f->tot = TOD_STURZ; }
		} else if (f->boden) f->y = g;
	}
	f->auge += (f->y - f->auge) * (f->boden ? .22f : .8f);
	f->geht = f->boden && weg > .02f; float alt = f->schritt; if (f->geht) f->schritt += weg * 1.55f;
	/* Schritt hoerbar: auf Holz, Stein oder Sand mit den vorhandenen Klaengen, sehr leise */
	if ((int)(alt * .3183f) != (int)(f->schritt * .3183f)) {
		schutt_beiseite(); int m = f->y > .5f && f->y < NY ? block[I((int)floorf(f->x), (int)floorf(f->y - .1f), (int)floorf(f->z))] : 0; bool haus = figur_drin();
		if ((unsigned)(int)floorf(f->x) < NX && (unsigned)(int)floorf(f->z) < NZ) klang(m == M_HOLZ || m == M_DACHV || m == M_DACHH ? TON_HAMMER_HOLZ : haus ? TON_HAMMER_BETON : TON_RIESELN, haus || m ? 20 : 26, NULL); else klang(TON_RIESELN, 20, NULL);
	}
}
void figur_tick(void)
{
	figur_t *f = &figur; if (f->tot) return; koerper_nah((s32[3]){f->x * 65536, (f->y + 2) * 65536, f->z * 65536}); if (schonzeit) schonzeit--; f->blind = false; float weg_x = 0, weg_z = 0; bool klemmt = false;
	/* Bewegte Stuecke: Tempo am Ort der Beruehrung. Kopf und Rumpf zaehlen, die Beine schieben sich weg */
	static const float P[7][3] = {{0, 3.4f, 0}, {.4f, 2.9f, 0}, {-.4f, 2.9f, 0}, {0, 2.9f, .4f}, {0, 2.9f, -.4f}, {0, 2.1f, 0}, {0, 1.4f, 0}};
	for (int i = 0; i < 7; i++) {
		s32 o[3] = {(f->x + P[i][0]) * 65536, (f->y + P[i][1]) * 65536, (f->z + P[i][2]) * 65536}; int k = koerper_bei(o); if (k < 0) continue;
		const KoeKoerper *q = koe_koerper(k); if (q->n <= KLEIN && q->zustand == KOE_RUHT) continue; float r[3], w[3], v = 0; for (int j = 0; j < 3; j++) { r[j] = (o[j] - q->pos[j]) / 65536.f; w[j] = q->w[j] / 262144.f; }
		for (int j = 0; j < 3; j++) { int a = (j + 1) % 3, b = (j + 2) % 3; float t = q->v[j] / 65536.f + w[a] * r[b] - w[b] * r[a]; v += t * t; } v = q->zustand == KOE_WACHT ? sqrtf(v) : 0;
		if (v < .035f) { klemmt = true; float l = sqrtf(r[0] * r[0] + r[2] * r[2]) + .01f; weg_x += r[0] / l - P[i][0] * 2; weg_z += r[2] / l - P[i][2] * 2; continue; }
		if (q->masse >= 90 || v * q->masse > 14) treffer(1, TOD_VERSCHUETTET); else if (!schonzeit) { treffer(.3f + v, TOD_VERSCHUETTET); schonzeit = 12; } if (f->tot) return;
	}
	/* Ein Stueck, das langsam nachrutscht, schiebt sie vor sich her. Das Auge steht so nie darin. Kann sie nicht weg, wird sie eingeklemmt: gut eine halbe Sekunde bleibt */
	if (klemmt) {
		float l = sqrtf(weg_x * weg_x + weg_z * weg_z); bool ging = false; if (l > .01f) for (int i = 0; i < 5 && !ging; i++) { static const float D[5] = {0, .8f, -.8f, 1.6f, -1.6f}; float c = fm_cosf(D[i]), s = fm_sinf(D[i]), x = f->x + (weg_x * c - weg_z * s) / l * .3f, z = f->z + (weg_x * s + weg_z * c) / l * .3f; if (stoesst(x, f->y, z, true)) continue; f->x = x; f->z = z; ging = true; }
		if (ging) { f->ruck = .25f; f->druck *= .8f; } else { f->druck += .055f; if (f->druck >= 1) treffer(1, TOD_VERSCHUETTET); }
	} else f->druck *= .85f;
	{ kamera_t k; figur_kamera(&k); float a[3], m[3]; kamera_ort(&k, a, m); f->blind = fest_bei(a[0], a[1], a[2], false) || stueck_bei(a[0], a[1], a[2]); }
	/* Lose Bloecke, je rund 200 kg. Hinter den Saecken faengt die Mauer sie ab */
	if (figur_deckung()) return;
	for (int i = 0; i < KOE_BROCKEN; i++) {
		const KoeBrocken *b = koe_brocken(i); if (b->art != 1 || schonzeit) continue; float dx = b->pos[0] / 65536.f - f->x, dy = b->pos[1] / 65536.f - f->y, dz = b->pos[2] / 65536.f - f->z;
		if (dy < .8f || dy > 4 || dx * dx + dz * dz > .8f) continue; float v = (abs(b->v[0]) + abs(b->v[1]) + abs(b->v[2])) / 16384.f; if (v > .08f) { treffer(.35f + v * .8f, TOD_VERSCHUETTET); schonzeit = 10; f->stoss_x -= dx * .05f; f->stoss_z -= dz * .05f; }
	}
}
float figur_wucht(float x, float y, float z)
{
	float a[3] = {figur.x, figur.y + 2.4f, figur.z}, d[3] = {x - a[0], y - a[1], z - a[2]}, l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), w = l; int n = l * 3 + 1, wand = 0; bool drin = false, sack = false, haus = false;
	for (int i = 1; i < n; i++) {
		float t = (float)i / n, p[3] = {a[0] + d[0] * t, a[1] + d[1] * t, a[2] + d[2] * t}; int u = (int)floorf(p[0]), b = (int)floorf(p[1]), c = (int)floorf(p[2]); bool in = (unsigned)u < NX && (unsigned)b < NY && (unsigned)c < NZ, m = in && block[I(u, b, c)] && l * (1 - t) > 1.2f;      /* die Wand, an der die Ladung klebt, schuetzt nicht */
		if (m && !drin) wand++; drin = m; if (in && raum.unter[b][c] >> u & 1) haus = true;
		for (int j = 0; j < 2; j++) if (p[1] < deckung[j].h && p[0] > deckung[j].x0 && p[0] < deckung[j].x1 && p[2] > deckung[j].z0 && p[2] < deckung[j].z1) sack = true;
	}
	w += (wand > 2 ? 2 : wand) * 3 + (sack || figur_deckung() ? 6 : 0); return figur_drin() && haus ? w * .8f : w;      /* im Haus kann der Druck nirgends hin */
}
void figur_knall(float x, float y, float z)
{
	figur_t *f = &figur; if (f->tot) return; float d = figur_wucht(x, y, z), dx = f->x - x, dz = f->z - z, l = sqrtf(dx * dx + dz * dz) + .1f;
	if (d < TOEDLICH) { treffer(1, TOD_KNALL); return; } float w = d < GEFAHR ? (GEFAHR - d) / (GEFAHR - TOEDLICH) : 0; if (w > 0) { float s = f->schmerz + .12f + w * .8f; f->ruck = 1; beben += .5f; f->schmerz = f->schmerz > .92f ? f->schmerz : s > .92f ? .92f : s; }      /* Nebenan: schwer verletzt, aber am Leben, bis das Haus kommt. Toedlich ist nur, wer dabei steht */
	f->ruck = d < 16 ? 1 : 16 / d; f->stoss_x += dx / l * w * .16f; f->stoss_z += dz / l * w * .16f;
}
static bool ueber(float x, float y, float z) { int a = (int)floorf(x), b = (int)floorf(y), c = (int)floorf(z); return (unsigned)a < NX && (unsigned)c < NZ && raum.unter[b < 0 ? 0 : b > NY - 1 ? NY - 1 : b][c] >> a & 1; }
bool figur_drin(void) { return ueber(figur.x, figur.y + 2.5f, figur.z); }
bool figur_deckung(void) { float dx = figur.x - deckung_x, dz = figur.z - deckung_z; return dx * dx + dz * dz < 2.6f * 2.6f; }
bool figur_kopffrei(void) { int a = (int)floorf(figur.x), c = (int)floorf(figur.z); if ((unsigned)a < NX && (unsigned)c < NZ) for (int b = (int)(figur.y + 3.6f); b < NY; b++) if (block[I(a, b, c)]) return false; for (float h = 4; h < 14; h += 1) { s32 o[3] = {figur.x * 65536, (figur.y + h) * 65536, figur.z * 65536}; if (koerper_bei(o) >= 0) return false; } return true; }
void figur_kamera(kamera_t *k)
{
	const figur_t *f = &figur; float cn = fm_cosf(f->neigung), v[3] = {-fm_sinf(f->winkel) * cn, -fm_sinf(f->neigung), fm_cosf(f->winkel) * cn}, r[3] = {fm_cosf(f->winkel), 0, fm_sinf(f->winkel)};
	float wipp = f->geht ? f->tempo : 0, hoch = f->auge + FIGUR_AUGE + fm_sinf(f->schritt * 2) * .055f * wipp - f->ruck * .5f * fm_sinf(f->ruck * 3.1f) - f->druck * .8f, quer = fm_sinf(f->schritt) * .05f * wipp;
	float a[3] = {f->x + r[0] * quer, hoch, f->z + r[2] * quer}; *k = (kamera_t){f->winkel, f->neigung, 1, a[0] + v[0], a[1] + v[1], a[2] + v[2]};
}
