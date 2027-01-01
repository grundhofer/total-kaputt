/* "Zu Fuss". Die Hauswahl ist die gemeinsame Levelwahl (geruest.h). Zustaende: Auftakt, Gehen (mit eigenen Augen oder von aussen), Pause, Tod, Ergebnis. Zeiten in VI (1/60 s), wo nichts anderes steht.
 * Der Spielkern merkt vom Fussgaenger nichts: seine Eingriffe sind dieselben wie im Hauptspiel, im Protokoll stehen dieselben TAT-Zeilen */
#include "zufuss.h"
#include "modus.h"
#include "anzeige.h"
#include "innen.h"
#include "klang.h"
#include "ziel.h"
#include <stdio.h>
#include <string.h>
enum { Z_AUFTAKT = 1, Z_GEHEN, Z_PAUSE, Z_TOT, Z_ENDE };
#define REICHWEITE 4.4f      /* 2,2 m vom Auge */
/* Nur fuer das Pruefprogramm */
volatile int zf_zustand = -1, zf_haus, zf_drin, zf_ziel, zf_weg, zf_tot, zf_sicher, zf_lunte, zf_aussen, zf_lehre, zf_urteil, zf_neu_sterne, zf_last, zf_ladungen, zf_werkzeug, zf_schmerz, zf_gedrueckt;
volatile int zf_ort = -1, zf_blick, zf_leer;      /* Eingabe: Ort x*10000+y*100+z in halben Bloecken, Blick in Grad (Winkel + 1000 * (90 + Neigung)), ohne Schrift. Nur fuer Ansichten */
volatile float zf_x, zf_y, zf_z, zf_w, zf_n;
extern volatile int pruef_schreiben; extern volatile unsigned pruef_abdruck;
#define TAT(...) do { if (pruef_schreiben) debugf("TAT " __VA_ARGS__); } while (0)

static int st = -1, zt, geladen, zeile; static bool aussen, will_aussen, los_gelassen;
static int werkzeug, stufe = 1, tun, zuenden, sperre, schlag, start_h, lunte, meldung, meldung_zeit, geh_zeit, urteil, neue_sterne, fall_zeit, drin_seit, knarrt_ab, knarrt_last, blitz_staub; static uint32_t meldung_farbe;
static bool gezuendet, stern_an, war_drin, ladung_da, ziel_nah; static treffer_t ziel; static float dunst_, finster, roll, puls;
static zf_haupt_t *U; static uint32_t gelernt;
enum { E_LAUFEN = 1, E_SEHEN = 2, E_LAST = 4, E_WERKZEUG = 8, E_KLEBEN = 16, E_SPRUNG = 32 };      /* Einweisung */

static int sturz_zeit;
static bool im_sturz(void) { return ab.gefallen && sturz_zeit > 0; }      /* gerade faellt etwas Schweres */
/* Schleier vor dem ganzen Bild: erst zusammenrechnen, dann einmal malen. Jede Flaeche einzeln kostet den Grafikchip 2 ms und mehr */
static float sf[3], sd = 1, enge; static bool besuch;      /* gewonnen und noch einmal hineingegangen: es wird nicht mehr gewertet */
static void schleier(uint32_t farbe, int a) { float w = (a > 255 ? 255 : a) / 255.f; for (int i = 0; i < 3; i++) sf[i] = sf[i] * (1 - w) + (farbe >> (16 - i * 8) & 255) * w; sd *= 1 - w; }
static void schleier_malen(void) { float w = 1 - sd; if (w > .025f) kasten(BILD_SEITE, bild_rand, 320 - BILD_SEITE, 240 - bild_rand, (uint32_t)(sf[0] / w) << 24 | (uint32_t)(sf[1] / w) << 16 | (uint32_t)(sf[2] / w) << 8 | (uint32_t)(w * 255)); sf[0] = sf[1] = sf[2] = 0; sd = 1; }
static void melden(int t, uint32_t f, int d) { meldung = t; meldung_farbe = f; meldung_zeit = d; }
static void ton(int nr) { klang(nr, 127, NULL); }
static float dreh(float v, float n, float f) { return v + (n - v) * f; }
static void gehe(int z) { st = z; zt = 0; tun = zuenden = 0; zeile = 0; los_gelassen = false; zeiger3d.an = false; innen.hand = false; }
bool zf_ich(void) { return st == Z_GEHEN ? !aussen : (st == Z_TOT && zt < 90) || (st == Z_PAUSE && !aussen); }
static void von_aussen(bool an) { aussen = an; if (an) { *U->zt = 0; ton(TON_MENUE_WAHL); } }

static void neu_beginnen(void)
{
	TAT("%lu N %d 0\n", ab.tick, ZF_AB + geladen); ab_neustart(); klang_aus(); figur_start(&ZF_REGEL[geladen]); const LvLevel *l = ab_bau.l;
	gezuendet = stern_an = war_drin = ladung_da = aussen = false; besuch = false; neue_sterne = geh_zeit = enge = 0; strahl_kraft = 1; fall_zeit = drin_seit = knarrt_ab = knarrt_last = blitz_staub = sturz_zeit = 0; urteil = AB_OFFEN; meldung_zeit = sperre = schlag = lunte = 0; dunst_ = finster = roll = 0;
	werkzeug = l->ladung ? LV_LADUNG : LV_HAMMER; stufe = 1; *U->blende = 255; gehe(Z_GEHEN); start_h = 0; musik_neu(MUSIK_PLANUNG);
}
void zf_beginnen(zf_haupt_t *u, int h) { U = u; geladen = u->naechstes = h; figur_start(&ZF_REGEL[h]); TAT("0 N %d 0\n", ZF_AB + h); ab_neustart(); *U->blende = 160; gehe(Z_AUFTAKT); klang_fuss = true; }
static void verlassen(void) { enge = bild_rand = 0; strahl_kraft = 1; klang_fuss = false; bild_fx = BILD_FX_FERN; bild_nah = 40; bild_roll = 0; zeiger3d.nur_rahmen = false; innen.hand = innen.figur_da = false; licht_modus = 0; saat_an = false; st = -1; klang_aus(); }

/* ---- Werkzeug anwenden, nur in Reichweite ---- */
static int offene(void);
static void leer(void) { int n = offene() ? T_HILF_ZUENDEN : ab_rest(LV_HAMMER) || ab_rest(LV_LADUNG) ? T_HILF_WERKZEUG : T_MEL_AUFGEBRAUCHT; ton(TON_MENUE_WAHL); melden(n, n == T_MEL_AUFGEBRAUCHT ? F_ROT : F_GELB, 90); }
static void anwenden(bool stark)
{
	if (werkzeug == LV_HAMMER) schlag = 22;
	if (!ziel_nah) { if (werkzeug == LV_LADUNG) { ton(TON_MENUE_WAHL); melden(T_GEH_WEIT, F_HELL, 50); } return; }
	float o[3]; for (int i = 0; i < 3; i++) o[i] = zeiger3d.ort[i];
	if (werkzeug == LV_HAMMER) {
		if (!ab_rest(LV_HAMMER)) { leer(); return; } beben += stark ? .16f : .06f; figur.ruck = stark ? .25f : .12f;
		if (ziel.art == 2) { s32 r[3] = {ziel.d[0] * 16384, ziel.d[1] * 16384, ziel.d[2] * 16384}; klang_hammer(koe_koerper(ziel.koerper)->stoff, stark, o); TAT("%lu S %d %ld %ld %ld %d\n", ab.tick, ziel.koerper, r[0], r[1], r[2], stark); ab_hammer_koerper(ziel.koerper, r, stark); splitter_von(o[0], o[1], o[2], M_BETON, 4, .1f); return; }
		if (ziel.art != 1) return; u16 c = ST_IDX(ziel.z[0], ziel.z[1], ziel.z[2]); klang_hammer(st_zelle(c), stark, o); splitter_von(o[0] + ziel.vor[0] * .1f - ziel.z[0] * .1f, o[1], o[2] + ziel.vor[2] * .1f - ziel.z[2] * .1f, block[I(ziel.z[0], ziel.z[1], ziel.z[2])], stark ? 9 : 5, .09f);
		if (stark) staubstoss(o[0] + zeiger3d.n[0] * .3f, o[1], o[2] + zeiger3d.n[2] * .3f, zeiger3d.n[0] * .03f, -.01f, zeiger3d.n[2] * .03f, .35f, 90);
		TAT("%lu H %d %d %d\n", ab.tick, c, ziel.seite ^ 1, stark); if (ab_hammer(c, ziel.seite ^ 1, stark)) { gezuendet = true; getroffen(c); if (!st_zelle(c)) sperre = 12; }
		return;
	}
	if (ziel.art != 1) { melden(T_N64_NICHTS, F_HELL, 50); return; }
	if (ab_bau.l->zuendungen && ab.zuendungen >= ab_bau.l->zuendungen) { melden(T_MEL_SCHONMAL, F_ROT, 80); return; }
	u16 c = ST_IDX(ziel.z[0], ziel.z[1], ziel.z[2]); TAT("%lu L %d %d %d\n", ab.tick, c, ziel.seite, stufe); int r = ab_ladung(c, ziel.seite, stufe); if (r) { klang(TON_LADUNG, 127, o); ladung_da = true; schlag = 12; if (r == 1) gelernt |= E_KLEBEN; } else leer();
}
static int offene(void) { int n = 0; for (int i = 0; i < ab.nladung; i++) n += ab.ladung[i].zeit < 0; return n; }
/* Weit genug weg von jeder Ladung (gerechnet wie der Knall selbst) und vom Haus? */
static bool sicher(void)
{
	if (figur_drin() || (raum_abstand(figur.x, figur.z) < 8 && !figur_deckung())) return false;
	for (int i = 0; i < ab.nladung; i++) { int c = ab.ladung[i].zelle; if (figur_wucht(c % NX + .5f, c / ST_LAGE + .5f, c / NX % NZ + .5f) < GEFAHR) return false; } return true;
}
static bool gesprengt(void) { return ab.gefallen || (ab.zuendungen && !offene()); }      /* erst jetzt darf man das Haus von aussen ansehen */
static void los(void) { TAT("%lu Z\n", ab.tick); lunte = 0; if (ab_zuenden()) { gezuendet = true; if (klang_an) ton_spiele(TON_PIEP, 127, 8, 5); } else melden(T_MEL_SCHONMAL, F_ROT, 80); }

/* ---- Gehen ---- */
static void figur_lauf(uint16_t *halten, uint16_t *neu, int *getan)
{
	static uint16_t alt; *halten = *neu = 0;
	if (zf_ort >= 0) { figur.x = zf_ort / 10000 * .5f; figur.auge = figur.y = zf_ort / 100 % 100 * .5f; figur.z = zf_ort % 100 * .5f; figur.winkel = zf_blick % 1000 * .0174533f; figur.neigung = (zf_blick / 1000 - 90) * .0174533f; zf_ort = -1; }
	for (int i = 0; i < U->n; i++) {      /* je VI */
		uint16_t h = U->h[i], n = h & ~alt; alt = h; *halten = h; *neu |= n; if (!aussen) figur_vi(U->sx[i], U->sy[i], !!(h & CR) - !!(h & CL), !!(h & CO) - !!(h & CU), n & TL);
		if (n & TL) gelernt |= E_SPRUNG; if (sperre) sperre--; if (schlag) schlag--;
		if (!(h & (TA | TZ))) los_gelassen = true;
		if (los_gelassen && h & TA && !aussen) { if (!sperre && !schlag) tun++; } else if (tun) { *getan = tun; tun = 0; }
	}
	if (!U->n) *halten = alt; if (!los_gelassen) *halten &= ~(TA | TZ);
	if (figur.weg > 5) gelernt |= E_LAUFEN; if (figur.gedreht > 1) gelernt |= E_SEHEN;
}
static void werkzeuge(uint16_t h, uint16_t n, int getan)
{
	kamera_t k; figur_kamera(&k); ziel_suchen(&k, 160, 120, &ziel); ziel_nah = (ziel.art == 1 || (ziel.art == 2 && werkzeug == LV_HAMMER)) && ziel.weg < REICHWEITE;
	zeiger3d.an = ziel_nah && !schlag && ziel.weg > 1.3f; zeiger3d.nur_rahmen = true; zeiger3d.werkzeug = werkzeug; zeiger3d.leer = !ab_rest(werkzeug); zeiger3d.schwung = tun >= 15 && werkzeug == LV_HAMMER;
	if (ziel.art == 1) ziel_flaeche(ziel.z[0], ziel.z[1], ziel.z[2], ziel.seite, zeiger3d.ort, zeiger3d.n); else if (ziel.art == 2) { float a[3], m[3]; kamera_ort(&k, a, m); for (int i = 0; i < 3; i++) { zeiger3d.n[i] = -ziel.d[i]; zeiger3d.ort[i] = a[i] + ziel.d[i] * ziel.weg; } }
	innen.werkzeug = werkzeug; innen.schwung = dreh(innen.schwung, tun ? tun > 15 ? 1 : tun / 15.f : 0, .5f); innen.schlag = werkzeug == LV_HAMMER ? schlag > 16 ? 1 : schlag / 16.f : schlag / 12.f; innen.hand = ab_rest(werkzeug) != 0 && figur.klettern == 0 && (!gezuendet || ziel_nah || tun || schlag);
	if (figur.tot) return;
	const LvLevel *l = ab_bau.l; if (n & TB && l->hammer && l->ladung) { werkzeug = werkzeug == LV_HAMMER ? LV_LADUNG : LV_HAMMER; gelernt |= E_WERKZEUG; ton(TON_MENUE_WAHL); tun = 0; }
	if (n & SO && werkzeug == LV_LADUNG) { stufe = stufe % 4 + 1; ton(TON_MENUE_WAHL); }
	if (n & SU) { TAT("%lu U\n", ab.tick); if (ab_zurueck()) { ton(TON_MENUE_OK); klang_aus(); lunte = 0; } else { ton(TON_MENUE_WAHL); melden(ab.gefallen ? T_MEL_KEINZURUECK : T_N64_KEINZUG, F_HELL, 60); } return; }
	if (getan) anwenden(getan >= 15);
	/* Zuenden: Z halten. In Sicherheit sofort, sonst brennt eine Lunte, so lang, dass man es gerade hinausschafft */
	int off = offene(); if (h & TZ && off && zuenden >= 0) {
		int v = zuenden; zuenden += U->vis; if (v < 1 || (v < 10 && zuenden >= 10)) ton(TON_PIEP);
		if (zuenden >= 18) { zuenden = -1; if (sicher()) los(); else if (!lunte) { lunte = ZF_REGEL[geladen].lunte * 60; melden(T_ZF_LUNTE, F_ROT, 90); } }
	} else if (!(h & TZ)) zuenden = 0;
	if (lunte) { if (!off) lunte = 0; else { int v = lunte, s = v > 180 ? 60 : v > 60 ? 30 : 12; lunte -= U->vis; if (v / s != lunte / s && klang_an && lunte > 0) ton_spiele(TON_PIEP, 110, 8, v > 180 ? 0 : v > 60 ? 2 : 5); if (lunte <= 0) los(); } }
}

/* ---- Bild aus den eigenen Augen: Schraeglage, Zittern, Staub vor den Augen, Finsternis ---- */
static void augen(kamera_t *k)
{
	bool drin = figur_drin(), stuerzt = im_sturz(); float r = (neig_x * fm_cosf(figur.winkel) + neig_z * fm_sinf(figur.winkel)) * (drin ? 5 : 0), v = (-neig_x * fm_sinf(figur.winkel) + neig_z * fm_cosf(figur.winkel)) * (drin ? 3 : 0);
	if (r > .16f) r = .16f; if (r < -.16f) r = -.16f; roll = dreh(roll, r, .12f); figur_kamera(k); k->neigung += v; 
	float b = beben; if (drin && stuerzt && b < .4f) b = beben = .4f; if (gezuendet && drin && ab.gefallen < 2 && U->last_max > 122 && b < .10f) b = beben = .06f + .05f * fm_sinf(U->bild * .13f);      /* es arbeitet: leises Zittern, bis es faellt */
	if (b > .02f && U->wackeln) { float w = b * (drin ? .13f : .08f); k->mx += fm_sinf(U->bild * 2.3f) * w; k->my += fm_sinf(U->bild * 3.1f + 1) * w; k->mz += fm_sinf(U->bild * 1.7f + 2) * w; k->neigung += fm_sinf(U->bild * 2.7f) * b * .016f; bild_roll = roll + fm_sinf(U->bild * 1.9f + .5f) * b * .035f; } else bild_roll = U->wackeln ? roll : 0;
	float s = staub_bei(figur.x, figur.y + FIGUR_AUGE, figur.z); float klar = fall_zeit > 110 ? (fall_zeit - 110) * .0025f : 0; if (klar > .26f) klar = .26f; if (stuerzt && drin && s < .36f - klar) s = .36f - klar;      /* der erste Schlag nimmt alle Sicht, danach reissen Luecken auf */ dunst_ = dreh(dunst_, s, s > dunst_ ? .12f : .025f);
	float f = figur.blind ? 1 : stuerzt && drin ? .40f - klar : figur.druck > .1f ? .5f + figur.druck * .4f : 0; finster = dreh(finster, f, f > finster ? .10f : .03f); enge = dreh(enge, stuerzt && drin && !figur.tot ? 20 : 0, stuerzt ? .10f : .04f); bild_rand = (int)enge & ~1; strahl_kraft = dreh(strahl_kraft, drin && (stuerzt || (ab.gefallen && staub_flaeche > 9000)) ? 0 : 1, stuerzt ? .15f : .02f);
	int d = dunst_ * (178 - klar * 160), g = finster * 200; if (d > 6) schleier(0x8A7458, d); if (g > 6) schleier(0x0A0706, g);      /* Staub zuerst: im Dunkeln leuchtet er nicht */
	if (blitz_staub > 0) { schleier(0xC8B490, blitz_staub * 5 > 150 ? 150 : blitz_staub * 5); blitz_staub -= U->vis; }
	if (figur.schmerz > .02f) schleier(0xA01000, figur.schmerz * 22); schleier_malen();
}
/* Woher die Gefahr kommt: Schein am Bildrand auf der Seite, auf der das am staerksten belastete Teil liegt. Vor Augen braucht es keinen Hinweis, dort rieselt und reisst es sichtbar */
static void richtung(void)
{
	if (heiss < 0 || heiss_last < 110 || !gezuendet || ab.gefallen == 2 || !figur_drin()) { puls = 0; return; }
	float dx = heiss % NX + .5f - figur.x, dz = heiss / NX % NZ + .5f - figur.z, l = sqrtf(dx * dx + dz * dz) + .1f, q = (dx * fm_cosf(figur.winkel) + dz * fm_sinf(figur.winkel)) / l, v = (-dx * fm_sinf(figur.winkel) + dz * fm_cosf(figur.winkel)) / l; puls += .16f; if (v > .80f) return;
	float s = .6f + .4f * fm_sinf(puls * (heiss_last > 122 ? 1.8f : 1)); uint32_t f = heiss_last > 122 ? 0xF0301000 : 0xF0A01800; bool hinten = v < -.6f;
	for (int i = 0; i < 5; i++) { int a = s * (105 - i * 17), b = 5 + i * 5, h = 74 - i * 10; if (hinten) kasten(160 - h * 3 / 2, 240 - bild_rand - b, 160 + h * 3 / 2, 240 - bild_rand - b + 5, f | a); if (!hinten || fabsf(q) > .4f) { if (q > 0) kasten(320 - BILD_SEITE - b, 120 - h, 325 - BILD_SEITE - b, 120 + h, f | a); else kasten(BILD_SEITE + b - 5, 120 - h, BILD_SEITE + b, 120 + h, f | a); } }
}

/* ---- Anzeige: wenig, am Rand ---- */
static void balken(void)
{
	const LvLevel *l = ab_bau.l; int liegt = U->liegt; kasten(15, 13, 143, 25, 0x14101CE0); kasten(17, 15, 141, 23, 0x4A4654FF); int w = liegt * 124 / 100; bool da = liegt >= l->ziel; if (w) kasten(17, 15, 17 + w, 23, da ? 0x6CC83CFF : 0xF08428FF);
	int m = 17 + l->ziel * 124 / 100; kasten(m - 1, 11, m + 1, 27, 0xFFF6DEFF); zeichenbild(BI_STERN, da ? 0 : 1, 146, 11, ~0u, 1); text(17, 30, LINKS, F_HELL, tn(T_HUD_GEFALLEN, liegt));
}
static void zeile_mitte(int y, uint32_t f, const char *s) { int br = text_breite(s, false) / 2 + 9; kasten(160 - br, y - 5, 160 + br, y + 12, 0x14101CC0); text(160, y, MITTE, f, s); }
static void rechts(int *y, uint32_t f, const char *s) { kasten(300 - text_breite(s, false) - 4, *y - 3, 308, *y + 11, 0x14101CB0); text(304, *y, RECHTS, f, s); *y -= 15; }
static int einweisung(bool s, int off)      /* der naechste Schritt; im ersten Haus auch die Tasten. -1: keiner */
{
	bool erst = geladen == 0; const LvLevel *l = ab_bau.l; if (gesprengt()) return -1; if (lunte) return figur_drin() ? T_GEH_RAUS : s ? -1 : T_GEH_DECKUNG;
	if (erst && !ladung_da && !(gelernt & E_LAUFEN)) return T_ZF_E_LAUFEN; if (erst && !ladung_da && !(gelernt & E_SEHEN)) return T_ZF_E_SEHEN;
	if (off && !lunte) return s ? T_ZF_E_ZUENDEN : ab_rest(LV_LADUNG) > 0 && geladen ? -1 : T_GEH_DECKUNG;
	if (!war_drin) return T_ZF_E_HINEIN; if (gezuendet) return -1; if (!(gelernt & E_LAST)) return T_ZF_E_LAST; if (erst && !(gelernt & E_WERKZEUG) && l->hammer) return T_ZF_E_WERKZEUG;
	if (!ladung_da) return erst ? T_ZF_E_KLEBEN : T_GEH_PFEILER; return -1;
}
static void hud(void)
{
	const LvLevel *l = ab_bau.l; char b[24]; bool mitten = im_sturz() && figur_drin(); if (U->liegt && !mitten) balken(); richtung();      /* mitten im Einsturz keine Anzeige: nur Dunkel, Staub und Krach */
	if (figur.schmerz > .02f && !bild_rand) { int d = figur.schmerz * 95; kasten(0, 0, 10, 240, 0xB0100000 | d); kasten(310, 0, 320, 240, 0xB0100000 | d); kasten(10, 0, 310, 8, 0xB0100000 | d); kasten(10, 232, 310, 240, 0xB0100000 | d); }
	if (mitten) { zf_lehre = -1; if (fall_zeit < 90 && meldung_zeit && meldung == T_GEH_RAUS && meldung_zeit % 24 > 7) zeile_mitte(60, F_ROT, t(meldung)); return; }
	static const uint8_t WN[2] = {LV_HAMMER, LV_LADUNG}; int x = 16; for (int i = 0; i < 2; i++) {
		int v = i ? l->ladung : l->hammer; if (!v) continue; bool g = werkzeug == WN[i]; int r = ab_rest(WN[i]);
		if (g) kasten(x - 1, 195, x + 33, 229, 0xF4BE28FF); kasten(x + 1, 197, x + 31, 227, g ? 0x3A3448F0 : 0x282430A0); zeichenbild(BI_WERKZEUG, i * 2, x + 3, 198, r ? g ? ~0u : 0xB0B0B8FF : 0x605C68FF, 1); snprintf(b, sizeof b, "%d", r); text(x + 30, 218, RECHTS, r ? F_HELL : F_ROT, b); x += 37;
	}
	int off = offene(), y = 217; bool s = off && sicher(), auf = false; zf_sicher = s; if (ziel_nah && ziel.art == 1) { u16 c = ST_IDX(ziel.z[0], ziel.z[1], ziel.z[2]); for (int i = 0; i < ab.nladung; i++) auf |= ab.ladung[i].zelle == c && ab.ladung[i].zeit < 0; }
	if (off) { if (!lunte) rechts(&y, F_GELB, s ? t(T_GEH_ZUENDEN) : tn(T_ZF_LUNTE_TASTE, ZF_REGEL[geladen].lunte)); rechts(&y, s ? F_GRUEN : F_ROT, t(s ? T_GEH_SICHER : T_GEH_NAH)); }
	if (ziel_nah && (ab_rest(werkzeug) || auf)) rechts(&y, F_HELL, t(werkzeug == LV_HAMMER ? T_HILF_TUN : auf ? T_GEH_AB : T_GEH_KLEBEN));
	if (werkzeug == LV_LADUNG && stufe > 1) rechts(&y, F_GELB, tn(T_GEH_STUFE, stufe));
	if (gesprengt()) rechts(&y, F_GRAU, t(T_ZF_AUSSEN));
	if (lunte) { snprintf(b, sizeof b, "%d", lunte / 60 + 1); bool rot = lunte < 240 && lunte % 30 > 14; kasten(136, 8, 184, 36, 0x14101CD0); text_gross(160, 13, MITTE, rot ? F_ROT : F_GELB, b); }
	if (zuenden > 0) { int r = 140 - zuenden * 140 / 18; kasten(89, 157, 231, 163, 0x14101CC0); kasten(90, 159, 90 + r, 161, 0xE8D8A8FF); zeichenbild(BI_STERN, 0, 82 + r, 152, ~0u, 1); zeichenbild(BI_WERKZEUG, 2, 66, 148, ~0u, 1); text(160, 170, MITTE, F_HELL, t(T_N64_LOSLASSEN)); }
	/* Ein Hinweis nach dem anderen, bis er befolgt ist */
	int q = einweisung(s, off); static int q_alt, q_zeit; if (q != q_alt) { q_alt = q; q_zeit = 0; } else q_zeit += U->vis; zf_lehre = q; if (q >= 0 && !meldung_zeit && figur.schmerz < .5f && licht_modus != 1 && q_zeit < (geladen ? 420 : 2400)) zeile_mitte(52, F_GELB, t(q));
	if (meldung_zeit && (meldung != T_GEH_RAUS || meldung_zeit % 24 > 7)) zeile_mitte(meldung == T_GEH_RAUS ? 60 : 72, meldung_farbe, t(meldung));
	if (licht_modus == 1) { kasten(212, 44, 308, 92, 0x14101CC8); text(218, 48, LINKS, F_HELL, t(T_LAST_KOPF)); static const uint32_t F[3] = {0x3C9C50FF, 0xF0C020FF, 0xF03820FF}; static const int T[3] = {T_LAST_GRUEN, T_LAST_GELB, T_LAST_ROT}; for (int i = 0; i < 3; i++) { kasten(218, 60 + i * 10, 226, 67 + i * 10, F[i]); text(231, 60 + i * 10, LINKS, F_HELL, t(T[i])); } }
}
static void werten(void)
{
	if (besuch) return; urteil = ab_urteil(); if (urteil == AB_OFFEN || figur.tot) return; int w = ab_liegt();
	neue_sterne = urteil == AB_NACHBAR ? 0 : lv_sterne(ab_bau.l, w, ab.kosten, ab_nachbar_weg()); if (!ab_band_heil()) neue_sterne &= ~4; if (neue_sterne & 1) sp_sterne(MERK_ZUFUSS + geladen, neue_sterne, 0); musik_neu(neue_sterne & 1 ? MUSIK_GEWONNEN : MUSIK_VERLOREN);
	pruef_abdruck = ab_abdruck(); TAT("%lu E %u %d %d\n", ab.tick, pruef_abdruck, w, neue_sterne); if (!aussen) von_aussen(true); gehe(Z_ENDE);
}
/* Ist nur innen etwas eingestuerzt, stehen die Aussenwaende noch: das Ergebnis zeigt das Haus dann von oben, sonst steht EINGESTUERZT ueber einem heilen Haus */
static kamera_t draussen(void)
{
	static float oben; U->pad->halten &= ~(CL | CR | SO | SU | SL | SR | TL); kamera_t k = U->regie();
	if (st != Z_ENDE) oben = 0; else if (neue_sterne & 1 && U->liegt < 60) { oben = dreh(oben, 1, .06f); k.neigung = dreh(k.neigung, 1.15f, oben); }
	U->frei(&k); return k;
}

static void gehen(kamera_t *k)
{
	uint16_t h, n; int getan = 0; geh_zeit += U->vis; if (meldung_zeit) meldung_zeit = meldung_zeit > U->vis ? meldung_zeit - U->vis : 0;
	figur_lauf(&h, &n, &getan); licht_modus = !aussen && h & TR ? 1 : 0; if (licht_modus) { static int lang; lang = n & TR ? 0 : lang + U->vis; if (lang > 40 && war_drin) gelernt |= E_LAST; }
	if (!aussen) werkzeuge(h, n, getan); else { zeiger3d.an = innen.hand = false; zuenden = tun = 0; }
	bool d = figur_drin(); if (d) war_drin = true; drin_seit = d ? drin_seit + U->vis : 0;
	if (drin_seit > 40 || gezuendet || ab.gefallen) musik(-1); else if (!d) musik(MUSIK_PLANUNG);      /* Drinnen keine Musik: man soll das Haus hoeren */
	/* Nach der Zuendung: eigene Augen oder Regie, die Wahl bleibt fuer die naechste Sprengung */
	if (n & (SL | SR) && gesprengt() && !(besuch && zt < 30)) { if (!besuch) will_aussen = !aussen; von_aussen(!aussen); if (!aussen) *U->blende = 120; }
	if (im_sturz()) { fall_zeit += U->vis; if (will_aussen && !aussen && fall_zeit > 26 && fall_zeit < 200 && !d && raum_abstand(figur.x, figur.z) > 4.5f) von_aussen(true); }
	if (h & TSTART) { if (start_h >= 0 && (start_h += U->vis) >= 30) { neu_beginnen(); start_h = -1; figur_kamera(k); return; } } else { if (start_h > 0 || (n & TSTART && !start_h)) { ton(TON_MENUE_OK); gehe(Z_PAUSE); } start_h = 0; }      /* auch ein Druck, der ganz in ein langes Bild faellt */
	if (aussen) { *k = draussen(); kasten(0, 0, 320, 22, 0x000000FF); kasten(0, 218, 320, 240, 0x000000FF); text(160, 226, MITTE, F_GRAU, t(T_ZF_INNEN)); bild_roll = 0; } else { augen(k); U->kreuz = zf_leer ? -1 : 160; if (!zf_leer) hud(); }
	if (bild_rand > 8) innen.hand = false;      /* im Dunkeln keine leuchtende Hand */
	if (st != Z_GEHEN) return;
	if (figur.tot) { licht_modus = 0; lunte = 0; for (int i = 0; i < 8; i++) staub(figur.x, figur.y + 2.5f, figur.z, 2, 3, .06f); beben = 1; bool a = aussen; gehe(Z_TOT); *U->blende = 0; if (a) zt = 90; musik(-1); TAT("%lu D %d\n", ab.tick, figur.tot); return; }
	if (!stern_an && U->liegt >= ab_bau.l->ziel) { stern_an = true; ton(TON_STERN); }
	werten();
}

/* ---- Listen und Tafeln ---- */
static bool waehlen(int n)
{
	const pad_t *p = U->pad; int a = zeile; if (p->neu & SO) zeile = (zeile + n - 1) % n; if (p->neu & SU) zeile = (zeile + 1) % n; if (a != zeile) ton(TON_MENUE_WAHL); if (p->neu & (TA | TSTART)) { ton(TON_MENUE_OK); return true; } return false;
}
static bool pause(void)      /* false = zur Hauswahl */
{
	static const int N[3] = {T_PAUSE_WEITER, T_PAUSE_NOCHMAL, T_PAUSE_WAHL}, L[7] = {T_ZF_T1, T_ZF_T2, T_ZF_T3, T_ZF_T4, T_ZF_T5, T_ZF_T6, T_ZF_T7}, R[7] = {T_ZF_U1, T_ZF_U2, T_ZF_U3, T_ZF_U4, T_ZF_U5, T_ZF_U6, T_ZF_U7};
	bool ok = waehlen(3); if (U->pad->neu & TB || (ok && U->pad->neu & TSTART)) { ok = true; zeile = 0; }
	if (ok) { int z = zeile; if (z == 0) { gehe(Z_GEHEN); start_h = -1; return true; } if (z == 1) { neu_beginnen(); return true; } return false; }
	tafel(70, 14, 250, 100); text_gross(160, 22, MITTE, F_HELL, t(T_PAUSE_KOPF)); for (int i = 0; i < 3; i++) { bool g = i == zeile; if (g) kasten(80, 45 + i * 17, 240, 61 + i * 17, 0xF4BE28FF); text(160, 49 + i * 17, MITTE, g ? F_HELL : F_GRAU, t(N[i])); }
	tafel(30, 112, 290, 228); for (int i = 0; i < 7; i++) { text(42, 122 + i * 14, LINKS, F_HELL, t(L[i])); text(278, 122 + i * 14, RECHTS, F_GRAU, t(R[i])); } return true;
}
static void auftakt(kamera_t *k)      /* das Haus von aussen, der Auftrag, dann die eigenen Augen */
{
	int q = T_ZF_H1_NAME + geladen * 2; U->kam->winkel += .0016f * U->vis; *k = *U->kam; k->abstand += 1; U->frei(k); kasten(0, 0, 320, 56, 0x14101CB0); text_gross(160, 14, MITTE, F_HELL, t(q)); text(160, 40, MITTE, F_GELB, t(q + 1));
	kasten(0, 196, 320, 240, 0x14101CB0); text(160, 204, MITTE, F_HELL, t(T_GEH_AUFTRAG)); if (zt > 60) text(160, 220, MITTE, F_GELB, t(T_GEH_AUFTRAG2)); if (zt > 190 || (zt > 10 && U->pad->neu & (TA | TB | TSTART))) neu_beginnen();
}
static bool ergebnis(void)      /* false = zur Hauswahl */
{
	bool gut = neue_sterne & 1, tot = figur.tot, sehen = abs(U->pad->sx) > 20; int fertig = tot ? 190 : gut ? 150 : 50; static int gezeigt; if (zt <= U->vis) gezeigt = 0; if (sehen) U->kam->winkel += U->pad->sx * .0004f * U->vis * .5f;
	if (zt > fertig && gut && !tot && U->pad->neu & (SL | SR)) { ton(TON_MENUE_OK); besuch = true; von_aussen(false); *U->blende = 160; gehe(Z_GEHEN); start_h = -1; return true; }
	if (zt > fertig && U->pad->neu & TA) { ton(TON_MENUE_OK); neu_beginnen(); return true; } if (zt > fertig && U->pad->neu & (TZ | TSTART | TB)) { ton(TON_MENUE_OK); if (gut && geladen < ZF_ANZAHL - 1) U->naechstes = geladen + 1; return false; }
	if (!sehen) {
		kasten(0, 0, 320, gut ? 92 : 66, 0x14101CB0);
		if (tot) { static const int T[4] = {0, T_GEH_TOT1, T_GEH_TOT2, T_GEH_TOT3}; text_gross(160, 14, MITTE, F_ROT, t(T[figur.tot])); if (!besuch) text(160, 44, MITTE, F_HELL, t(T_GEH_VERLOREN)); }
		else { text_gross(160, 14, MITTE, gut ? F_GELB : F_ROT, t(gut ? U->liegt < 60 ? T_ZF_EINGESTUERZT : T_ERG_GESCHAFFT : urteil == AB_NACHBAR ? T_ERG_NACHBAR : T_ERG_STEHT));
			if (gut) { static const int T[3] = {T_ERG_GEFALLEN, T_ERG_SPARSAM, T_ERG_HEIL}; for (int i = 0; i < 3; i++) { int x = 60 + i * 100; bool da = neue_sterne >> i & 1 && zt > 36 + i * 26; if (da && gezeigt <= i) { gezeigt = i + 1; ton(TON_STERN); } float g = 1; int s = zt - 36 - i * 26; if (da && s < 12) g = 2 - s / 12.f; zeichenbild(BI_STERN_GROSS, da ? 0 : 1, x - 16 * g, 54 - 16 * g, ~0u, g); const char *w = t(T[i]); if (*w == 9) w += 2; text(x, 74, MITTE, da ? F_HELL : F_DUNKEL, w); } }
			else { text(150, 44, RECHTS, F_HELL, tn(T_HUD_GEFALLEN, U->liegt)); text(170, 44, LINKS, F_GELB, tn(T_HUD_ZIEL, ab_bau.l->ziel)); } }
	}
	if (zt > fertig) { bool h = gut && !tot; kasten(0, h ? 192 : 208, 320, 240, 0x14101CB0); if (h) text(160, 200, MITTE, F_GELB, t(T_ZF_BESUCH)); text(16, 217, LINKS, F_HELL, t(T_ERG_NOCHMAL)); text(160, 217, MITTE, F_HELL, t(T_ERG_WEITER)); text(304, 217, RECHTS, F_HELL, t(T_GEH_ANSEHEN)); } return true;
}
/* Tod: umfallen, dann im Dunkeln nur noch hoeren, wie es ueber einem weitergeht, zuletzt das Haus von aussen */
static bool tot(kamera_t *k)
{
	if (zt < 90) { figur_kamera(k); float q = zt / 34.f; if (q > 1) q = 1; k->my -= q * q * 2.5f; bild_roll = U->wackeln ? q * q * .5f : 0; float b = beben * .1f; k->mx += fm_sinf(U->bild * 2.3f) * b; int d = figur.tot == TOD_VERSCHUETTET ? zt * 9 : zt * 5 - 20; kasten(0, 0, 320, 240, 0x0C080600 | (d < 0 ? 0 : d > 255 ? 255 : d)); return true; }
	static bool da; if (zt < 90 + U->vis + 1) da = false; if (!da) { da = true; von_aussen(true); musik_neu(MUSIK_VERLOREN); *U->blende = 255; } bild_roll = 0; *k = draussen(); return ergebnis();
}

bool zf_bild(zf_haupt_t *u, kamera_t *k)
{
	U = u; zt += u->vis; u->kreuz = -1; u->laeuft = st == Z_GEHEN || st == Z_TOT || st == Z_ENDE; bool bleibt = true; int alt = st; if (st != Z_GEHEN) licht_modus = 0;
	switch (st) {
	case Z_AUFTAKT: auftakt(k); break;
	case Z_GEHEN: gehen(k); break;
	case Z_PAUSE: if (aussen) *k = draussen(); else figur_kamera(k); bleibt = pause(); break;
	case Z_TOT: bleibt = tot(k); break;
	case Z_ENDE: *k = draussen(); bleibt = ergebnis(); break;
	}
	if (!bleibt) { verlassen(); *k = *u->kam; zf_zustand = -1; return false; }
	if (alt == Z_AUFTAKT && st == Z_GEHEN) figur_kamera(k);
	bool ich = zf_ich(); bild_fx = ich ? BILD_FX_FUSS : BILD_FX_FERN; bild_nah = ich ? 4 : 40; strahl_wenig = gesprengt(); if (!ich) { enge = bild_rand = 0; bild_roll = 0; innen.hand = zeiger3d.an = false; } innen.figur_da = !ich && (st == Z_GEHEN || st == Z_ENDE);
	zf_zustand = st; zf_haus = geladen; zf_drin = figur_drin(); zf_ziel = ziel_nah ? ziel.z[0] * 10000 + ziel.z[1] * 100 + ziel.z[2] : -1; zf_weg = ziel.art ? (int)(ziel.weg * 100) : -1; zf_tot = figur.tot; zf_lunte = lunte; zf_aussen = aussen; zf_urteil = urteil; zf_neu_sterne = neue_sterne; zf_last = u->last_max; zf_ladungen = ab.nladung; zf_werkzeug = werkzeug; zf_schmerz = figur.schmerz * 100; zf_gedrueckt = figur.druck * 100; zf_x = figur.x; zf_y = figur.y; zf_z = figur.z; zf_w = figur.winkel; zf_n = figur.neigung;
	return true;
}
int zf_preis(int p) { if (!zf_ich()) return p; return im_sturz() && fall_zeit < 80 && figur_drin() ? 4 : 2; }      /* Wer rennt, darf nicht stehenbleiben. Nur im Augenblick, in dem es ueber einem losbricht, laeuft das Haus halb so schnell, die Figur nicht */

void zf_tick(int last)
{
	if (st != Z_GEHEN && st != Z_TOT && st != Z_ENDE) return; figur_tick(); innen_tick(last); bool drin = figur_drin() && !figur.tot; int gross = 0; if (sturz_zeit > 0) sturz_zeit--;
	for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *q = koe_koerper(i); if (q->zustand == KOE_WACHT && q->n >= 4) gross += q->n; } if (gross > (sturz_zeit ? 24 : 60)) sturz_zeit = 90;      /* zwischen zwei Stuecken nicht aufatmen */
	static uint16_t nachbar_alt; int nw = ab_nachbar_weg(); if (nw > nachbar_alt && st == Z_GEHEN) melden(T_MEL_NACHBAR, F_ROT, 100); nachbar_alt = nw;
	/* Vorboten in Worten: einmal ruhig, und laut nur, wenn es wirklich Zeit ist */
	if (st == Z_GEHEN && ab.gefallen < 2 && gezuendet && last > 110 && !(ab.tick & 3)) { if (last > 122 && drin) melden(T_GEH_RAUS, F_ROT, 48); else if (!meldung_zeit && (geh_zeit > knarrt_ab || last > knarrt_last + 5)) { melden(T_GEH_KNARRT, F_GELB, 80); knarrt_ab = geh_zeit + 1500; knarrt_last = last; } }
	if (!im_sturz() || !drin || st != Z_GEHEN) return;
	/* Mitten im Einsturz: das naechste schwere Stueck grollt aus seiner Richtung, von der Decke stuerzen Putz und Staub, der Boden bebt */
	static uint32_t groll; float best = 1e9f, o[3] = {figur.x, figur.y + 5, figur.z}; for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *q = koe_koerper(i); if (q->zustand != KOE_WACHT || q->n < 12) continue; float a = q->pos[0] / 65536.f, b = q->pos[1] / 65536.f, c = q->pos[2] / 65536.f, d = (a - figur.x) * (a - figur.x) + (b - figur.y) * (b - figur.y) + (c - figur.z) * (c - figur.z); if (d < best) { best = d; o[0] = a; o[1] = b; o[2] = c; } }
	if (gross && ab.tick - groll > 9) { groll = ab.tick; static int nr; static const u8 T[4] = {TON_AUFPRALL_GROSS, TON_AECHZEN_3, TON_KNALL_LANG, TON_BRUCH_BETON}; if (klang_an) { float dx = o[0] - figur.x, dz = o[2] - figur.z, l = sqrtf(dx * dx + dz * dz) + 1.5f; ton_spiele(T[nr & 3], 78 + (gross > 200 ? 40 : gross / 5), 8 + (dx * fm_cosf(figur.winkel) + dz * fm_sinf(figur.winkel)) / l * 7, -8 + (nr & 1) * 2); } nr++; }
	for (int i = 0; i < 2; i++) { float x = figur.x + zf(-4, 4), z = figur.z + zf(-4, 4), y = figur.y + zf(4.2f, 6); rieseln(x, y, z, 4); splitter_von(x, y, z, zufall() & 1 ? M_PUTZ : M_ZIEGEL, 1, .04f); if (staub_flaeche < 15000) staubstoss(x, y, z, zf(-.03f, .03f), -.10f, zf(-.03f, .03f), .7f, 120); }
}
void zf_einschlag(float w, const float o[3])
{
	if (st == Z_GEHEN && w > .15f) innen_ausblasen(w, o);
	if (st != Z_GEHEN || aussen || w < .08f) return; float dx = figur.x - o[0], dy = figur.y - o[1], dz = figur.z - o[2], d = sqrtf(dx * dx + dy * dy * .5f + dz * dz), n = w * (1.5f - d / 16); if (n <= 0) return; if (n > 1) n = 1;
	if (n > figur.ruck) figur.ruck = n; beben += n * .7f; float l = sqrtf(dx * dx + dz * dz) + .5f; figur.stoss_x += dx / l * n * .06f; figur.stoss_z += dz / l * n * .06f; if (n > .35f && d < 10) blitz_staub = 20 + n * 16;
}
void zf_sicht(const float a[3])
{
	int c[3]; for (int i = 0; i < 3; i++) c[i] = (int)floorf(a[i]); saat_an = st >= 0 && zf_ich() && (unsigned)c[0] < NX && (unsigned)c[1] < NY && (unsigned)c[2] < NZ && !(fest[c[1] + 1][c[2] + 1] >> (c[0] + 1) & 1);
}
float zf_klar(float x, float y, float z)
{
	if (!zf_ich()) return 1; float a = x - figur.x, b = y - figur.auge - FIGUR_AUGE, c = z - figur.z, d = (sqrtf(a * a + b * b + c * c) - 1.4f) * .45f; return d < 0 ? 0 : d > 1 ? 1 : d;
}
void zf_knall(float x, float y, float z) { if (st == Z_GEHEN) { if (figur_drin()) blitz_staub = 26; figur_knall(x, y, z); } }

/* ---- Eintrag in der Tabelle der Spielarten ---- */
#define H(n) {ZF_AB + n - 1, MERK_ZUFUSS + n - 1, T_ZF_H##n##_NAME, T_ZF_H##n##_SATZ, 0, 0}
static const platz_t P[ZF_ANZAHL] = {H(1), H(2), H(3), H(4), H(5), H(6)};
static const liste_t LISTE = {P, ZF_ANZAHL};
const modus_t modus_zufuss = {.nr = MO_ZUFUSS, .name = T_MENUE_ZUFUSS, .satz = T_ZF_MENUE_SATZ, .liste = {&LISTE}};
