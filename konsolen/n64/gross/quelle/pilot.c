#include "pad.h"
#include "stahl_bild.h"
#include <stdio.h>
#include <string.h>
volatile int pruef_pilot, pruef_pilot_schritt, pruef_pilot_irr;
static int schritt, phase, zeit, suche, rest, irr; static float zw, zn, bg; static bool gefunden, will_nah; static int tausch, neu; static uint8_t vorher_zelle; static int warten_auf;
void pilot_start(void) { schritt = phase = zeit = suche = irr = 0; rest = -1; gefunden = will_nah = false; tausch = neu = 0; warten_auf = 45; pruef_pilot_schritt = pruef_pilot_irr = 0; }
static const LvWeg *weg(void) { for (int i = 0; i < ab_bau.l->weg_n; i++) if (ab_bau.l->weg[i].name == pruef_pilot) return &ab_bau.l->weg[i]; return NULL; }

/* Stahlwerkzeuge: der Punkt gilt, wenn das Zielkreuz dort und drei Punkte daneben dasselbe meldet wie beim Spieler */
static int werkzeug_fuer(int art) { return art == LV_SCHNITT ? LV_BRENNER : art == LV_FORT ? LV_STUETZE : art; }
static bool trifft(const kamera_t *k, const LvSchritt *q, float x, float y)
{
	stahlziel_t alt = stahlziel; int w = stahl_werkzeug; treffer_t t; u16 c = ST_IDX(q->x, q->y, q->z); ziel_suchen(k, x, y, &t); stahl_zielen(k, x, y, &t, werkzeug_fuer(q->art)); stahlziel_t z = stahlziel; stahlziel = alt; stahl_werkzeug = w;
	return q->art == LV_SCHNITT ? z.art == SZ_STAB && z.nr == q->richtung : q->art == LV_BRENNER ? z.art == SZ_BLOCK && z.zelle == c : z.art == SZ_ZELLE && z.zelle == c && ((q->art != LV_SEIL && q->art != LV_BIRNE) || z.r == q->richtung);
}
static bool stab_punkt(const kamera_t *k, const LvSchritt *q, float *x, float *y)
{
	const StStab *s = st_stab_lesen(q->richtung); if (!s) return false; static const float N[3] = {0, 0, 0}, T[6] = {.3f, .7f, .2f, .8f, .4f, .6f}; float a[3], b[3], p[3]; stahl_punkt(s->a, N, a); stahl_punkt(s->b, N, b);
	for (int i = 0; i < 6; i++) { for (int j = 0; j < 3; j++) p[j] = a[j] + (b[j] - a[j]) * T[i]; if (ziel_punkt(k, p, x, y) && *x > 24 && *x < 296 && *y > 24 && *y < 190 && trifft(k, q, *x, *y) && trifft(k, q, *x + 2, *y) && trifft(k, q, *x - 2, *y) && trifft(k, q, *x, *y + 2) && trifft(k, q, *x, *y - 2)) return true; }
	return false;
}
/* Punkt der Flaeche, der mit Abstand ringsum dieselbe Zelle trifft */
static bool punkt(const kamera_t *k, const LvSchritt *q, int seite, float *x, float *y)
{
	if (q->art == LV_SCHNITT) return stab_punkt(k, q, x, y);
	float o[3], n[3]; ziel_flaeche(q->x, q->y, q->z, seite, o, n); int a = n[0] ? 2 : 0, b = n[1] ? 2 : 1;
	static const int8_t R[5] = {0, 1, -1, 2, -2};
	int fein = q->art >= LV_BRENNER ? 3 : 5;      /* die Stabsuche ist teuer: weniger Punkte, damit der Bildtakt bleibt */
	for (int j = 0; j < fein; j++) for (int i = 0; i < fein; i++) {
		float p[3] = {o[0], o[1], o[2]}; p[a] += R[i] * .19f; p[b] += R[j] * .19f; if (!ziel_punkt(k, p, x, y) || *x < 24 || *x > 296 || *y < 24 || *y > 214) continue;
		bool gut = true; for (int c = 0; c < 5 && gut; c++) { static const int8_t D[5][2] = {{0, 0}, {-3, 0}, {3, 0}, {0, -3}, {0, 3}}; treffer_t t; ziel_suchen(k, *x + D[c][0] * .7f, *y + D[c][1] * .7f, &t); gut = t.art == 1 && t.z[0] == q->x && t.z[1] == q->y && t.z[2] == q->z && t.seite == seite; }
		if (gut && q->art >= LV_BRENNER) gut = trifft(k, q, *x, *y);
		if (gut) return true;
	}
	return false;
}
/* Blickwinkel suchen: je Bild 16 Kandidaten, die naechsten zuerst. Erst die Seite aus der Tabelle, dann jede andere */
static bool suchen(const blick_t *b, const LvSchritt *q, float w0, float n0)
{
	static const float NE[7] = {.153f, .30f, .06f, .45f, .62f, .80f, .98f}; enum { VOLL = 63 * 7 * 6 };      /* erst von weitem, dann aus der Naehe (Taste L) */
	/* billig vorsieben (Flaeche zugewandt? Mitte getroffen?), damit der Pilot den Bildtakt nicht veraendert: hoechstens zwei genaue Pruefungen je Bild */
	int genau = 0; for (int i = 0; i < 90 && genau < (q->art >= LV_BRENNER ? 1 : 2) && suche < VOLL * 2; i++, suche++) {
		int s = suche % VOLL / (63 * 7), r = suche / 63 % 7, w = suche % 63; if (s && (q->art == LV_SCHNITT || q->art == LV_SEIL || q->art == LV_BIRNE)) { suche += 62; continue; } int seite = q->art >= LV_BRENNER && !s ? (q->art == LV_SEIL || q->art == LV_BIRNE ? q->richtung : ST_ZM) : q->art >= LV_BRENNER ? s - 1 : !s ? q->richtung ^ 1 : (s - 1) >= (q->richtung ^ 1) ? s : s - 1;
		float o[3], n[3]; ziel_flaeche(q->x, q->y, q->z, seite, o, n); if (q->art == LV_SCHNITT) n[1] = 1; else if (seite == ST_UNTEN) { suche += 62; continue; } { int a = q->x + (int)n[0], b_ = q->y + (int)n[1], c = q->z + (int)n[2]; if (q->art != LV_SCHNITT && block[I(a, b_, c)]) { suche = suche / 63 * 63 + 62; continue; } }
		kamera_t k = *b->k; k.winkel = w0 + ((w + 1) >> 1) * (w & 1 ? .1f : -.1f); if (n[0] * fm_sinf(k.winkel) - n[2] * fm_cosf(k.winkel) < .12f && !n[1]) continue;
		k.neigung = NE[r]; if ((suche >= VOLL) != b->nah) k.abstand *= b->nah ? 1 / .62f : .62f;
		float x, y; genau++;
		if (punkt(&k, q, seite, &x, &y)) { zw = k.winkel; zn = k.neigung; will_nah = suche >= VOLL; bg = seite; gefunden = true; return true; }
	}
	(void)n0; return suche < VOLL * 2;
}
/* Weg in Bildpunkten -> Stickausschlag und Dauer in VI (Zeigertempo wie in main.c) */
static int8_t stick(float d, int *n)
{
	float a = fabsf(d); int v = a < .5f ? 0 : a < 10 ? 30 : a < 40 ? 46 : 85; float s = v / 85.f, t = (s * s * 4.6f + s * 1.6f) * .5f; *n = v ? (int)(a / t + .5f) : 0; if (!*n) v = 0;
	return d < 0 ? -v : v;
}

pad_t pilot(const blick_t *b, float winkel, float neigung)
{
	pad_t t = {0}; const LvWeg *w = weg(); if (!w) return t;
	pruef_pilot_schritt = schritt; if (warten_auf > 0) { warten_auf--; return t; }
	if (schritt >= w->anzahl) return t;
	static LvSchritt ersatz; const LvSchritt *q = &w->schritt[schritt]; if (tausch) q = &ersatz;
	if (q->art == LV_RUHE) { if (ab.ruhig > 20) schritt++; return t; }
	if (q->art == LV_ZUENDEN) {
		if (phase == 0) { t.halten = TZ; if (++zeit > 16) { phase = 1; zeit = 0; } } else if (++zeit > 20 && ab.ruhig > 25) { phase = zeit = 0; schritt++; }
		return t;
	}
	if (rest < 0) { rest = q->art == LV_HAMMER ? (q->wert + 1) / 2 : 1; phase = zeit = suche = 0; gefunden = false; }
	u16 c = ST_IDX(q->x, q->y, q->z);
	if (q->art == LV_HAMMER && (!st_zelle(c) || !block[I(q->x, q->y, q->z)])) { rest = -1; phase = zeit = 0; schritt++; return t; }
	if (b->werkzeug != werkzeug_fuer(q->art)) { zeit++; if (zeit % 8 < 3) t.halten = TB; return t; }
	if (q->art == LV_LADUNG && b->stufe != q->wert) { zeit++; if (zeit % 8 < 3) t.halten = CO; return t; }
	if (phase == 0) { if (!gefunden) {
			if (!suchen(b, q, winkel, neigung)) {      /* aus keiner Richtung zu treffen: Ladung an eine Nachbarzelle desselben Pfeilers */
				suche = 0; static const int8_t D[6][3] = {{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}, {0, 0, 1}};      /* die letzte nur fuer die Kanone: hat der erste Schuss beide Zellen mitgenommen, trifft der zweite den Pfeiler darueber */ const LvSchritt *o = &w->schritt[schritt]; debugf("PILOT: Zelle %d %d %d ist nicht zu sehen\n", q->x, q->y, q->z);
				int ende = o->art == LV_KANONE ? 6 : 5; bool darf = o->art == LV_LADUNG || o->art == LV_KANONE; do tausch++; while (tausch < ende && darf && !st_zelle(ST_IDX(o->x + D[tausch][0], o->y + D[tausch][2], o->z + D[tausch][1])));
				if (tausch >= ende || !darf) { tausch = 0; irr++; pruef_pilot_irr = irr; rest = -1; schritt++; } else { ersatz = *o; ersatz.x += D[tausch][0]; ersatz.z += D[tausch][1]; ersatz.y += D[tausch][2]; }
			} return t; } phase = 1; }
	if (phase == 1) {      /* drehen und neigen */
		float dw = zw - winkel, dn = zn - neigung; while (dw > 3.1416f) dw -= 6.2832f; while (dw < -3.1416f) dw += 6.2832f; float x, y;
		if (fabsf(dw) > .03f) t.nw = dw / .0175f;
		if (fabsf(dn) > .02f) t.nn = dn / .01f;
		bool dreht = t.nw || t.nn; if (!dreht && b->nah != will_nah) { if (++zeit % 40 < 3) t.halten = TL; return t; }
		if (!dreht) { if (punkt(b->k, q, bg, &x, &y)) { phase = 2; zeit = 0; } else { gefunden = false; phase = 0; suche++; } }
		return t;
	}
	if (phase == 2) {      /* zielen */
		float x, y; static int frei_seit; if (b->sperre) { frei_seit = 0; return t; } if (++frei_seit < 5) return t; if (!punkt(b->k, q, bg, &x, &y)) { if (++zeit > 20) { gefunden = false; phase = 0; suche = 7 * ++neu; zeit = 0; } return t; }
		float dx = x - b->zx, dy = b->zy - y; t.sx = stick(dx, &t.nx); if (!t.sx) t.sy = stick(dy, &t.ny);      /* nie schraeg: der Stick laeuft in einem Achteck */
		if (!t.sx && !t.sy) { if (++zeit > 3) { if ((q->art == LV_SCHNITT && (stahlziel.art != SZ_STAB || stahlziel.nr != q->richtung)) || (q->art == LV_BRENNER && (stahlziel.art != SZ_BLOCK || stahlziel.zelle != c))) { gefunden = false; phase = zeit = 0; suche++; return t; }      /* daneben gezielt: nichts Falsches schneiden */ phase = 3; zeit = 0; vorher_zelle = st_zelle(c); } } else zeit = 0;
		return t;
	}
	if (phase == 3 && q->art >= LV_BRENNER) {      /* halten, bis es durch ist, die Winde genug zieht oder die Birne den Schwung hat */
		bool h = zeit < 4, fertig = !h; if (q->art == LV_SCHNITT) fertig = !st_stab_lesen(q->richtung); else if (q->art == LV_BRENNER) fertig = !st_zelle(c);
		if (q->art == LV_SEIL) { fertig = zeit > 20 && (!ab.stahl.seil || ab.stahl.zug >= q->wert * 32); h = zeit < 4 || (zeit > 20 && !fertig); }
		if (q->art == LV_BIRNE) { fertig = zeit > 10 && (!ab.stahl.b.phase || ab.stahl.b.alter >= q->wert - 1); h = !fertig; } else if (q->art == LV_SCHNITT || q->art == LV_BRENNER) h = !fertig;
		zeit++; if (fertig || zeit > 1200) { rest = -1; tausch = phase = zeit = 0; warten_auf = 12; schritt++; return t; } if (h) t.halten = TA; return t;
	}
	if (phase == 3) {      /* druecken, halten, los */
		int lang = q->art == LV_LADUNG ? 4 : q->art == LV_HAMMER && q->wert < 2 ? 4 : 13; if (zeit++ < lang) { t.halten = TA; return t; }
		if (zeit > lang + 12) { rest--; phase = 0; zeit = 0; if (rest <= 0) { rest = -1; tausch = 0; schritt++; } else phase = 2; }
	}
	return t;
}
