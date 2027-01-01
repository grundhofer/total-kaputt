/* Pilot fuer "Zu Fuss", wie pilot.c nur fuer das Pruefprogramm: laeuft einen Plan ab, indem er Stick und Tasten bewegt. Er kennt den Ort der Figur und was vor
 * ihr liegt, sonst nichts. Seine Tasten stehen im Protokoll, pruefung/zufuss.mjs macht daraus ein Skript. Der Beweis ist der zweite Lauf, ohne Pilot.
 * Plan: Schritte als Zahl, Art * 10000000 + Wert. Orte a, b: (Block + 20) * 10 */
#include "zufuss.h"
#include <math.h>
volatile int zf_plan[96], zf_schritt, zf_plan_irr; extern volatile int zf_zustand, zf_ziel, zf_sicher;
enum { P_ENDE, P_GEHE, P_ZIELE, P_LEER, P_HALTE, P_WARTE, P_SCHAU, P_FALL, P_SICHER, P_RENNE, P_STICK, P_ERGEBNIS };
/* HALTE: Dauer in VI * 20000 + Taste */
static float winkel(float w) { while (w > 3.14159f) w -= 6.28318f; while (w < -3.14159f) w += 6.28318f; return w; }
static int stoss(float e) { float f = fabsf(e), b = 0, s = 0; int n = 0; if (f < .035f) return 0; do { b += (.043f - b) * .12f; if (b < .012f) b = .012f; s += b; n++; } while (s < f * .92f && n < 14); return e > 0 ? n : -n; }
void zf_pilot(pad_t *a)
{
	static int zeit, alt = -1; int jetzt = zf_plan[zf_schritt] / 10000000; if (zf_zustand != 2 && !(zf_zustand == 5 && (jetzt == P_ERGEBNIS || jetzt == P_HALTE || jetzt == P_WARTE))) { a->halten = 0; a->ny = a->nx = a->nw = a->nn = 0; if (zf_zustand < 1) zf_schritt = 0; return; }
	int p = zf_plan[zf_schritt], art = p / 10000000, w = p % 10000000, x = w / 1000, z = w % 1000; if (zf_schritt != alt) { alt = zf_schritt; zeit = 0; } zeit++; a->halten = 0; bool fertig = false;
	switch (art) {
	case P_GEHE: case P_RENNE: {
		float dx = x * .1f - 20 - figur.x, dz = z * .1f - 20 - figur.z, d = sqrtf(dx * dx + dz * dz), e = winkel(-fm_atan2f(dx, dz) - figur.winkel); if (d < (art == P_RENNE ? .9f : .35f)) { a->ny = 0; fertig = true; break; }
		if (!a->nw) a->nw = -stoss(e); if (fabsf(e) < (d < 2 ? .25f : .6f)) { a->sy = d < 1 && art == P_GEHE ? 46 : 85; a->ny = 5; } else a->ny = 0;
		/* An einer Kante haengengeblieben: kurz zur Seite, abwechselnd links und rechts */
		static float vx, vz; static int fest, seite; if (zeit < 2 || fabsf(figur.x - vx) + fabsf(figur.z - vz) > .04f || a->nw) { if (fest < 60) fest = 0; } else fest++; vx = figur.x; vz = figur.z; if (zeit < 2) fest = 0; if (fest == 20) { fest = 60; seite = seite > 0 ? -1 : 1; } if (fest >= 60) { a->sx = seite * 80; a->nx = 5; if (++fest > 76) { fest = 0; a->nx = 0; a->sx = 0; } }
		if (zeit > 700) { zf_plan_irr = zf_schritt + 1; fertig = true; } break; }
	case P_ZIELE: {      /* Block x*10000 + y*100 + z, Seite Zufall des Blicks */
		if (zf_ziel == w) { a->nw = a->nn = 0; fertig = true; break; } float dx = w / 10000 + .5f - figur.x, dy = w / 100 % 100 + .5f - figur.auge - FIGUR_AUGE, dz = w % 100 + .5f - figur.z, d = sqrtf(dx * dx + dz * dz);
		if (!a->nw) a->nw = -stoss(winkel(-fm_atan2f(dx, dz) - figur.winkel)); if (!a->nn) a->nn = -stoss(-fm_atan2f(dy, d) - figur.neigung); if (zeit > 240) { zf_plan_irr = zf_schritt + 1; fertig = true; } break; }
	case P_HALTE: a->halten = zeit * 2 <= w / 20000 ? w % 20000 : 0; fertig = zeit * 2 > w / 20000 + 14; break;
	case P_WARTE: fertig = zeit * 2 > w; break;
	case P_SCHAU: { if (!a->nw) a->nw = -stoss(winkel(x * .0174533f - figur.winkel)); if (!a->nn) a->nn = -stoss((z - 90) * .0174533f - figur.neigung); fertig = (!a->nw && !a->nn) || zeit > 200; break; }      /* Winkel, 90 + Neigung in Grad */
	case P_FALL: fertig = ab.gefallen == 2; break;
	case P_SICHER: fertig = zf_sicher || zeit > 300; break;
	case P_ERGEBNIS: fertig = zf_zustand == 5; break;
	case P_STICK: a->sy = 85; a->ny = 5; fertig = zeit * 2 > w; break;      /* blind geradeaus: Kanten, Schutt */
	}
	if (fertig && art) zf_schritt++;
}
