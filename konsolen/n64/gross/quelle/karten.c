#include "karten.h"
#include "schaden.h"
#include <string.h>
static uint16_t bild[WAHL_SEITE][KARTE_H][KARTE_B] __attribute__((aligned(16))); static uint8_t szene[LV_NX * LV_NY * LV_NZ], neben[LV_NX * LV_NY * LV_NZ]; static int fuer = -1, fertig;
void karten_leeren(void) { fuer = -1; }
const uint16_t *karten_bild(int i) { return i < fertig ? &bild[i][0][0] : NULL; }

#define F(r, g, b) ((r) >> 3 << 11 | (g) >> 3 << 6 | (b) >> 3 << 1 | 1)
/* je Stoff: vorn, Seite, oben */
static const uint16_t FARBE[6][3] = {{0}, {F(196, 92, 62), F(128, 54, 44), F(226, 132, 92)}, {F(170, 116, 62), F(112, 72, 40), F(206, 150, 88)}, {F(160, 158, 156), F(104, 102, 112), F(200, 198, 190)}, {F(120, 178, 200), F(84, 130, 158), F(170, 214, 226)}, {F(146, 150, 172), F(104, 108, 132), F(186, 190, 206)}};
static const uint16_t NACHBAR_FARBE[3] = {F(86, 84, 104), F(62, 60, 80), F(108, 106, 126)};

/* Ein Strahl je Punkt: vorn hinein, je Block nach hinten 0,42 nach rechts und 0,30 nach oben. Feste Kommastelle 1/256 */
enum { SX = 108, SY = 77 };
static void karte_malen(const LvLevel *l, uint16_t *aus)
{
	memset(szene, 0, sizeof szene); memset(neben, 0, sizeof neben); lv_bauen(l->nachbar, l->nachbar_n, neben); lv_bauen(l->haus, l->haus_n, szene);
	int u0 = 1 << 30, u1 = -u0, v1 = 0; for (int i = 0; i < l->haus_n; i++) { const LvKasten *k = &l->haus[i]; if (!(k->stoff & ~LV_WAND)) continue; int a = k->x0 * 256 + k->z0 * SX, b = (k->x1 + 1) * 256 + (k->z1 + 1) * SX, h = (k->y1 + 1) * 256 + (k->z1 + 1) * SY; if (a < u0) u0 = a; if (b > u1) u1 = b; if (h > v1) v1 = h; }
	int v0 = 1 << 30; for (int i = 0; i < l->haus_n; i++) { int h = l->haus[i].z0 * SY; if (h < v0) v0 = h; }
	/* Das Haus fuellt das Bild fast, der Nachbar darf abgeschnitten sein. Lieber zu klein als zu gross: hoechstens drei Punkte je Block */
	int s = (u1 - u0) / (KARTE_B - 4), t = (v1 - v0) / (KARTE_H - 5); if (t > s) s = t; if (s < 85) s = 85;
	int um = (u0 + u1) / 2, unten = v0 - 3 * s;
	for (int y = 0; y < KARTE_H; y++) for (int x = 0; x < KARTE_B; x++) {
		int u = um + (x * 2 + 1 - KARTE_B) * s / 2, v = unten + (KARTE_H - 1 - y) * s + s / 2, treffer = 0, ax = -99, ay = -99; uint16_t f = 0; bool haus = false;
		for (int z = 0; z < LV_NZ * 2 && !treffer; z++) {      /* halbe Bloecke */
			int cx = (u - z * SX / 2) >> 8, cy = (v - z * SY / 2) >> 8, cz = z >> 1; if (cy < 0 && z) { f = F(74, 66, 76); break; }
			if ((unsigned)cx < LV_NX && (unsigned)cy < LV_NY) { int c = LV_IDX(cx, cy, cz), st = szene[c] ? szene[c] : neben[c]; if (st) { haus = szene[c]; treffer = cx != ax && z ? 2 : cy != ay && z ? 3 : 1; if (st > 5) st = 5; f = haus ? FARBE[st][treffer - 1] : NACHBAR_FARBE[treffer - 1]; } }
			ax = cx; ay = cy;
		}
		aus[y * KARTE_B + x] = f;
	}
}
void karten_takt(const modus_t *m, int seite)
{
	int k = m->nr * 16 + seite, ab = karten_ab(platz_zahl(m), seite), n = platz_zahl(m) - ab; if (n > WAHL_SEITE) n = WAHL_SEITE; if (k != fuer) { fuer = k; fertig = 0; }
	if (fertig < n) { karte_malen(haus_level(platz_nr(m, ab + fertig)->haus), &bild[fertig][0][0]); fertig++; }
}
