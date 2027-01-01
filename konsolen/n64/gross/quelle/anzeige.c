#include "anzeige.h"
#include "schrift_daten.h"
const uint16_t *karten_bild(int i);      /* karten.c */
#include "stahl_daten.h"
#include <string.h>
#include <stdio.h>
int sprache;
typedef struct { int16_t x, y; uint8_t nr; uint32_t f; } zeichen_t;
typedef struct { int16_t x0, y0, x1, y1; uint32_t f; } kasten_t;
typedef struct { int16_t x, y; uint8_t art, nr; uint32_t f; float g; } bild_t;
static zeichen_t kl[560], gr[90]; static kasten_t ka[400]; static bild_t bi[90]; static int nk, ng, nka, nb;
static int8_t platz[128];

const char *t(int n) { return TEXT[sprache][n]; }
const char *tn(int n, int zahl)
{
	static char p[4][48]; static int w; char *o = p[w = (w + 1) & 3], *q = o; for (const char *s = t(n); *s; s++) { if (*s == '#') q += sprintf(q, "%d", zahl); else *q++ = *s; }
	*q = 0; return o;
}
static int nummer(unsigned char c)
{
	if (!platz['B']) { memset(platz, -1, sizeof platz); for (int i = 0; i < ZEICHEN; i++) platz[(int)ZEICHEN_REIHE[i]] = i; }
	return c < 128 ? platz[c] : -1;
}
int text_breite(const char *s, bool g) { int b = 0; for (; *s; s++) { unsigned char c = *s; b += c == ' ' ? (g ? 9 : 5) : c == 8 ? text_breite("START", false) : c < 10 ? 16 : nummer(c) < 0 ? 0 : (ZEICHEN_BREIT[nummer(c)] + 1) * (g ? 2 : 1); } return b; }
static void schreiben(int x, int y, int anker, uint32_t f, const char *s, bool g)
{
	if (anker) x -= anker == MITTE ? text_breite(s, g) / 2 : text_breite(s, g);
	for (; *s; s++) {
		unsigned char c = *s; if (c == ' ') { x += g ? 9 : 5; continue; }
		if (c == 8) { schreiben(x, y, LINKS, F_ROT, "START", false); x += text_breite("START", false); continue; }
		if (c < 9) { zeichenbild(BI_KNOPF, c - 1, x, y - 2, ~0u, 1); x += 16; continue; }
		if (c == 9) { zeichenbild(BI_STERN, 0, x - 1, y - 4, ~0u, 1); x += 16; continue; }
		int n = nummer(c); if (n < 0) continue;
		if (g) { if (ng < 90) gr[ng++] = (zeichen_t){x - 2, y - 2, n, f}; } else if (nk < 560) kl[nk++] = (zeichen_t){x - 1, y - 1, n, f};
		x += (ZEICHEN_BREIT[n] + 1) * (g ? 2 : 1);
	}
}
void text(int x, int y, int a, uint32_t f, const char *s) { schreiben(x, y, a, f, s, false); }
void text_gross(int x, int y, int a, uint32_t f, const char *s) { schreiben(x, y, a, f, s, true); }
void kasten(int x0, int y0, int x1, int y1, uint32_t f) { if (nka < 400 && x1 > x0 && y1 > y0) ka[nka++] = (kasten_t){x0, y0, x1, y1, f}; }
void tafel(int x0, int y0, int x1, int y1)
{
	kasten(x0, y0, x1, y1, 0x14101CC0); kasten(x0, y0 - 3, x1, y0, 0xF4BE28FF); for (int x = x0; x < x1; x += 14) kasten(x, y0 - 3, x + 7 > x1 ? x1 : x + 7, y0, 0x1C1820FF);
	kasten(x0, y1, x1, y1 + 1, 0xF4BE28FF);
}
void zeichenbild(int art, int nr, int x, int y, uint32_t f, float g) { if (nb < 90) bi[nb++] = (bild_t){x, y, art, nr, f, g}; }
void anzeige_leeren(void) { nk = ng = nka = nb = 0; }

static color_t farbe(uint32_t f) { return RGBA32(f >> 24, f >> 16 & 255, f >> 8 & 255, f & 255); }
void anzeige_zeichnen(void)
{
	static const struct { const void *d; int b, h, z; } B[6] = {{b_knopf, B_KNOPF_B, B_KNOPF_H, B_KNOPF_Z}, {b_stern, B_STERN_B, B_STERN_H, B_STERN_Z}, {b_stern_gross, B_STERN_GROSS_B, B_STERN_GROSS_H, B_STERN_GROSS_Z}, {b_werkzeug, B_WERKZEUG_B, B_WERKZEUG_H, B_WERKZEUG_Z}, {NULL, 36, 28, 36}, {b_stahl, 24, 24, 24}};
	if (nka || nb || nk || ng) rdpq_sync_tile();      /* die Szene davor benutzt TILE1, libdragon weiss davon nichts */
	if (nka) {
		rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_FLAT); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); uint32_t alt = 0;
		for (int i = 0; i < nka; i++) { if (ka[i].f != alt || !i) rdpq_set_prim_color(farbe(alt = ka[i].f)); rdpq_fill_rectangle(ka[i].x0, ka[i].y0, ka[i].x1, ka[i].y1); }
	}
	if (!nb && !nk && !ng) return;
	rdpq_set_mode_standard(); rdpq_mode_combiner(RDPQ_COMBINER_TEX_FLAT); rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY); rdpq_mode_alphacompare(1); uint32_t alt = 0;
	int geladen = -1; for (int i = 0; i < nb; i++) {
		bild_t *q = &bi[i]; int b = B[q->art].b, h = B[q->art].h, k = q->art << 8 | q->nr; if (!i || q->f != alt) rdpq_set_prim_color(farbe(alt = q->f));
		if (k != geladen) { if (q->art == BI_KARTE && !karten_bild(q->nr)) continue; surface_t s = surface_make_linear(q->art == BI_KARTE ? (char *)karten_bild(q->nr) : (char *)B[q->art].d + q->nr * h * B[q->art].z * 2, FMT_RGBA16, B[q->art].z, h); rdpq_tex_upload(TILE0, &s, NULL); geladen = k; }
		rdpq_texture_rectangle_scaled(TILE0, q->x, q->y, q->x + b * q->g, q->y + h * q->g, 0, 0, b, h);
	}
	if (nk) {
		surface_t s = surface_make_linear((void *)schrift_klein, FMT_IA4, 128, 60); rdpq_tex_upload(TILE0, &s, NULL); alt = 0;
		for (int i = 0; i < nk; i++) { zeichen_t *q = &kl[i]; int u = q->nr % 12 * 10, v = q->nr / 12 * 10; if (!i || q->f != alt) rdpq_set_prim_color(farbe(alt = q->f)); rdpq_texture_rectangle(TILE0, q->x, q->y, q->x + ZEICHEN_BREIT[q->nr] + 2, q->y + 10, u, v); }
	}
	int da = -1; for (int i = 0; i < ng; i++) {
		zeichen_t *q = &gr[i]; if (q->nr != da) { surface_t s = surface_make_linear((void *)schrift_gross[q->nr], FMT_IA4, 32, 20); rdpq_tex_upload(TILE0, &s, NULL); da = q->nr; }
		if (!i || q->f != alt) rdpq_set_prim_color(farbe(alt = q->f)); rdpq_texture_rectangle(TILE0, q->x, q->y, q->x + ZEICHEN_BREIT[q->nr] * 2 + 4, q->y + 20, 0, 0);
	}
}
