#include "duell.h"
#include "speicher.h"
#include "zuzweit.h"
#include "welt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Zahlen der Partie: Einsturz ab 50 %, hoechstens 60 Zuege, je zwei Kanonenkugeln und eine Ladung (erweiterung/inhalt/zuzweit) */
enum { ZZ_ZIEL = 50, ZZ_ZUEGE = 60, ZZ_KUGELN = 2, ZZ_LADUNGEN = 1, SIEGE = 2 };
static const uint32_t FARBE[2] = {0xFF9234FF, 0x58BCFFFF}, MATT[2] = {0x9A5820FF, 0x346C90FF};
static Zuzweit zz; static uint8_t punkte[2], runde, beginnt = 1, neu = 1, zu_ende, ansage, schuss, zwang, treffbar = 1, zwei; static int ansage_zeit, seit_ende, haelt, zug_zeit, spannung;
static uint8_t kurve[66]; static uint8_t kurve_farbe[66]; static int kurve_n, kurve_takt;      /* Schreiber: echte Last und echte Erschuetterung */
volatile int pruef_zz_phase, pruef_zz_dran, pruef_zz_zug, pruef_zz_sieger = 2, pruef_zz_runde, pruef_zz_p1, pruef_zz_p2, pruef_zz_karte, pruef_zz_pads, pruef_zz_prozent;

static bool ein_pad(void) { return !sp_pad_da(1); }
static void pads(void) { sp_pads(ein_pad() ? 1 : zz.phase == ZZ_ENDE || ansage == 2 ? 3 : zz.dran ? 2 : 1); }
void duell_neu(void) { neu = 1; beginnt = 1; }

/* Protokoll fuer duell.mjs */
#define SAG(was, wer) do { if (pruef_schreiben) debugf("ZZ %s %d %d %d %d %d %u\n", was, wer, zz.zug, zz.gefallen, punkte[0], punkte[1], sp_vi()); } while (0)
extern volatile int pruef_schreiben;

/* ansage: 0 = keine, 1 = Wechsel des Spielers, 2 = Regeln zu Beginn der Partie */
static void beginnen(const platz_t *p)
{
	(void)p; if (neu || zu_ende || zz.phase != ZZ_ENDE) {      /* auch nach "neu aufbauen" mitten in einer Runde */
		if (!neu && !zu_ende) beginnt = 1; punkte[0] = punkte[1] = 0; runde = 0; neu = 0; zu_ende = 0; ansage = 2; } else ansage = 1;
	runde++; beginnt ^= 1; zz_start(&zz, beginnt, ZZ_ZIEL, ZZ_ZUEGE, ZZ_KUGELN, ZZ_LADUNGEN); ansage_zeit = seit_ende = haelt = zug_zeit = 0; zwang = schuss = 0; spannung = 0; treffbar = 1; kurve_n = 0; memset(kurve, 0, sizeof kurve); pads(); sp_werkzeug_setzen(LV_HAMMER);
}

static int art(int w) { return w == LV_KANONE ? ZZ_KANONE : w == LV_LADUNG ? ZZ_LADUNG : ZZ_HAMMER; }
static int rest(int w) { int v = zz.vorrat[zz.dran][art(w)]; return v == ZZ_ENDLOS ? -1 : v; }
static bool am_haus(const treffer_t *z) { return z->art == 1 && !ab_bau.nachbar[ST_IDX(z->z[0], z->z[1], z->z[2])]; }
static uint8_t darf(int w, const treffer_t *z)
{
	if (zz.phase != ZZ_WAHL || ansage) return 0;
	if (!am_haus(z)) { sp_ton(TON_MENUE_WAHL); sp_melden(T_ZZ_HAUS, F_HELL, 60); return 0; }
	if (!rest(w)) { sp_ton(TON_MENUE_WAHL); sp_melden(T_ZZ_LEER, F_ROT, 70); return 0; }
	if (!zz_darf(&zz, art(w), z->z[1])) { sp_ton(TON_MENUE_WAHL); sp_melden(T_ZZ_HOCH, F_ROT, 70); return 0; }
	schuss = z->z[1]; return 2;
}
static void getan(int w) { zz_zug(&zz, art(w), schuss); SAG("ZUG", zz.letzter); if (w == LV_LADUNG) sp_zuenden(); zug_zeit = 0; spannung = 0; haelt = 0; }

/* Bedenkzeit um: der Hammer schlaegt dort zu, wo das Kreuz steht. Steht es daneben, am naechsten erreichbaren Block */
static void zwingen(const kamera_t *k)
{
	zwang = 0; sp_melden(T_ZZ_ZEIT, F_ROT, 100); sp_werkzeug_setzen(LV_HAMMER); treffer_t *z = sp_ziel(); if (!am_haus(z) || z->z[1] >= ZZ_HOCH) sp_ziel_heim(k);
	if (am_haus(z) && z->z[1] < ZZ_HOCH) { sp_anwenden(k, true); if (zz.phase == ZZ_WIRKT) return; }
	static const int8_t R[4][3] = {{0, -1, ST_ZM}, {-1, 0, ST_XM}, {1, 0, ST_XP}, {0, 1, ST_ZP}};
	for (int j = 0; j < 4; j++) for (int i = 0; i < ab_bau.nh; i++) {
		int c = ab_bau.hz[i], x = c % NX, y = c / ST_LAGE, zt = c / NX % NZ; if (y >= ZZ_HOCH || !st_zelle(c) || block[I(x + R[j][0], y, zt + R[j][1])]) continue;
		*z = (treffer_t){.art = 1, .z = {x, y, zt}, .vor = {x + R[j][0], y, zt + R[j][1]}, .koerper = -1, .seite = R[j][2], .weg = 20}; sp_anwenden(k, true); return;
	}
}
static void tasten(const kamera_t *k)
{
	pad_t *p = sp_pad(); int vis = sp_vis(); if (zwei != !ein_pad()) zwei = !ein_pad();
	pads(); ansage_zeit = ansage ? ansage_zeit + vis : 0; if (haelt) haelt = haelt > vis ? haelt - vis : 0;
	if (ansage) {
		/* ein Pad: der Naechste meldet sich selbst. Zwei Pads: nach anderthalb Sekunden geht es weiter */
		bool weiter = ansage_zeit > 20 && p->neu & TA; if (ansage == 1 && !ein_pad() && ansage_zeit > 90) weiter = true;
		p->neu &= ~(TA | TB | TZ | CU); sp_schauen(k); if (weiter && !haelt) { ansage = 0; zz.takt = 0; sp_ton(TON_MENUE_OK); pads(); }
		return;
	}
	p->neu &= ~CU;      /* einen Zug zuruecknehmen gibt es hier nicht */
	if (zz.phase == ZZ_WAHL) { sp_spielen(k); if (zwang && zz.phase == ZZ_WAHL) zwingen(k); } else sp_schauen(k);
}
static void tick(void)
{
	if (zz.phase == ZZ_WAHL) {
		if (ansage) zz.takt = 0; if (!(ab.tick & 15)) { treffbar = rest(LV_KANONE) || rest(LV_LADUNG); for (int i = 0; i < ab_bau.nh && !treffbar; i++) treffbar = ab_bau.hz[i] / ST_LAGE < ZZ_HOCH && st_zelle(ab_bau.hz[i]); }
		int s = (ZZ_BEDENK - zz.takt) / 30; if (!ansage && zz.takt % 30 == 0 && s <= 10 && s > 0) ton_piep(s <= 3 ? 5 : 0);
	} else zug_zeit++;
	int m = zz_takt(&zz, ab_anteil() / 10, ab_ruht(), treffbar);
	if (m == ZZ_WECHSEL) { ansage = 1; ansage_zeit = 0; haelt = 70; sp_ton(TON_MENUE_OK); sp_ruhe(); pads(); SAG("WECHSEL", zz.dran); }
	if (m == ZZ_ZWANG) zwang = 1;
	if (m == ZZ_SIEG) { punkte[zz.sieger]++; if (punkte[zz.sieger] >= SIEGE) { zu_ende = 1; if (stand.siege[zz.sieger] < 65535) stand.siege[zz.sieger]++; speicher_schreiben(); } }
	if (m == ZZ_SIEG || m == ZZ_REMIS) { seit_ende = 1; ansage = 0; SAG("ENDE", zz.sieger); } else if (seit_ende) seit_ende++;
	int l = sp_last() * 100 / 128; if (l > 100) l = 100; spannung = zz.phase == ZZ_WIRKT ? (spannung * 7 + l) / 8 : 0;
	if (++kurve_takt >= 3) { kurve_takt = 0; float b = beben > 1 ? 1 : beben; int h = l * 5 / 100 + (int)(b * 15); if (h > 12) h = 12; memmove(kurve, kurve + 1, 65); memmove(kurve_farbe, kurve_farbe + 1, 65); kurve[65] = h; kurve_farbe[65] = l > 95 ? 2 : l > 74 ? 1 : 0; }
}
/* Fertig, wenn es liegt und man es gesehen hat: mindestens 3 s nach der Entscheidung, spaetestens nach 6 s, wie im Einzelspiel */
static uint8_t werten(void) { if (zz.phase != ZZ_ENDE || (seit_ende < 180 && (seit_ende < 90 || ab.ruhig < 20))) return 0; pads(); SAG("ERGEBNIS", zz.sieger); musik_neu(zz.sieger == ZZ_NIEMAND ? MUSIK_VERLOREN : MUSIK_GEWONNEN); return 1; }

/* ---- Bild ---- */
static void rahmen(uint32_t f, int d) { kasten(0, 0, 320, d, f); kasten(0, 240 - d, 320, 240, f); kasten(0, d, d, 240 - d, f); kasten(320 - d, d, 320, 240 - d, f); }
static void seite(int i, bool dran)
{
	int x0 = i ? 226 : 8, x1 = x0 + 86; kasten(x0, 8, x1, 32, dran ? FARBE[i] : 0x14101CC0); if (!dran) kasten(x0, 8, x1, 10, MATT[i]);
	text(x0 + 6, 13, LINKS, dran ? F_HELL : FARBE[i], tn(T_ZZ_SPIELER, i + 1)); for (int j = 0; j < SIEGE; j++) { int x = x0 + 6 + j * 12; kasten(x, 24, x + 9, 29, 0x14101CFF); if (punkte[i] > j) kasten(x + 1, 25, x + 8, 28, dran ? 0xFFF6DEFF : FARBE[i]); }
}
static void band(int y, uint32_t f, const char *s) { kasten(0, y, 320, y + 40, 0x14101CD8); kasten(0, y, 320, y + 3, f); kasten(0, y + 37, 320, y + 40, f); text_gross(160, y + 11, MITTE, f, s); }
static void zeichnen(const kamera_t *k)
{
	(void)k; bool film = sp_film(); int d = zz.phase == ZZ_ENDE ? zz.sieger : zz.dran;
	if (film || zz.phase == ZZ_ENDE) { if (zz.phase == ZZ_ENDE && zz.sieger < 2 && seit_ende > 8) { text_gross(160, 30, MITTE, FARBE[zz.sieger], t(T_ZZ_FAELLT)); text(160, 54, MITTE, F_HELL, tn(T_ZZ_SPIELER, zz.sieger + 1)); } return; }
	/* es wird eng: der Rand wird dunkler, im Takt der wirklichen Last */
	if (zz.phase == ZZ_WIRKT && spannung > 55) { int a = (spannung - 55) * 2; for (int i = 0; i < 5; i++) { int b = 5 + i * 5; kasten(0, 0, b, 240, a); kasten(320 - b, 0, 320, 240, a); kasten(0, 0, 320, b, a); kasten(0, 240 - b, 320, 240, a); } }
	rahmen(FARBE[d], 3); seite(0, d == 0); seite(1, d == 1);
	char b[32]; snprintf(b, sizeof b, "%s", tn(T_ZZ_RUNDE, runde)); text(160, 10, MITTE, F_HELL, b);
	/* wie weit es schon ist: Balken bis zur Einsturzmarke */
	{ int w = zz.gefallen * 100 / ZZ_ZIEL; if (w > 100) w = 100; kasten(108, 22, 212, 31, 0x14101CE0); kasten(110, 24, 210, 29, 0x4A4654FF); if (w) kasten(110, 24, 110 + w, 29, 0xF08428FF); }
	if (ansage == 2) {
		tafel(34, 62, 286, 186); text_gross(160, 70, MITTE, F_HELL, t(T_N64_MO_ZUZWEIT)); text(160, 98, MITTE, F_HELL, t(T_ZZ_REGEL1)); text(160, 112, MITTE, F_HELL, t(T_ZZ_REGEL2)); text(160, 126, MITTE, F_HELL, t(T_ZZ_REGEL3));
		text(160, 144, MITTE, F_GRAU, t(ein_pad() ? T_ZZ_EINPAD : T_ZZ_ZWEIPADS)); text(160, 158, MITTE, FARBE[d], tn(T_ZZ_DRAN, d + 1)); if (ansage_zeit % 64 < 44) text(160, 172, MITTE, F_GELB, t(T_ZZ_BEREIT)); return;
	}
	if (ansage && haelt) { text_gross(160, 100, MITTE, F_GRUEN, t(T_ZZ_HAELT)); return; }
	if (ansage) { band(88, FARBE[d], tn(T_ZZ_DRAN, d + 1)); if (ein_pad()) { kasten(60, 132, 260, 164, 0x14101CD8); text(160, 136, MITTE, F_HELL, t(T_ZZ_GEBEN)); if (ansage_zeit % 64 < 44) text(160, 150, MITTE, F_GELB, t(T_ZZ_BEREIT)); } return; }
	if (zz.phase == ZZ_WIRKT) {
		/* Schreiber: Ausschlag = Last und Erschuetterung aus dem Kern */
		static const uint32_t F[3] = {0x74C858FF, 0xF0C020FF, 0xF04028FF}; kasten(58, 207, 262, 235, 0x14101CD0); kasten(61, 220, 259, 221, 0x4A4654FF);
		for (int i = 0; i < 66; i++) if (kurve[i]) kasten(61 + i * 3, 220 - kurve[i], 63 + i * 3, 221 + kurve[i], F[kurve_farbe[i]]);
		const char *s = t(spannung > 95 ? T_ZZ_KNARRT : T_ZZ_ARBEITET); int br = text_breite(s, false) / 2 + 8; kasten(160 - br, 192, 160 + br, 207, 0x14101CC8); text(160, 196, MITTE, spannung > 95 ? F_ROT : spannung > 74 ? F_GELB : F_HELL, s); return;
	}
	/* am Zug: Werkzeuge mit dem eigenen Vorrat, Bedenkzeit, Tasten */
	int x = 14; for (int i = 0; i < 3; i++) { const werkzeug_t *w = WERKZEUG[i]; bool g = sp_werkzeug() == w->nr; int r = rest(w->nr); kasten(x - 1, 195, x + 33, 229, g ? FARBE[d] : 0x14101C90); kasten(x + 1, 197, x + 31, 227, g ? 0x3A3448F0 : 0x282430A0); zeichenbild(w->art, w->bild, x + 3, 198, r ? g ? ~0u : 0xB0B0B8FF : 0x605C68FF, 1); if (r >= 0) { snprintf(b, sizeof b, "%d", r); text(x + 30, 218, RECHTS, r ? F_HELL : F_ROT, b); } x += 37; }
	text(x + 1, 208, LINKS, F_HELL, "\3"); text(304, 217, RECHTS, F_HELL, t(sp_werkzeug() == LV_HAMMER ? T_HILF_TUN : sp_werkzeug() == LV_KANONE ? T_N64_SCHUSS : T_HILF_LEGEN)); text(304, 203, RECHTS, F_GRAU, t(T_HILF_LAST));
	{ int s = ZZ_BEDENK - zz.takt; kasten(108, 35, 212, 39, 0x14101CE0); kasten(110, 36, 110 + s * 100 / ZZ_BEDENK, 38, s < 300 ? F_ROT : FARBE[d]); if (s < 300) { snprintf(b, sizeof b, "%d", (s + 29) / 30); text_gross(226, 30, MITTE, F_ROT, b); } }      /* neben dem Balken: darunter stehen die Meldungen */
	sp_meldung_zeichnen();
	pruef_zz_prozent = zz.gefallen;
}
static void ergebnis(void)
{
	int zt = sp_zeit(), s = zz.sieger; pad_t *p = sp_pad(); pads(); kamera_t *k = sp_kamera(); if (p->halten & (CL | CR)) k->winkel += (p->halten & CL ? -.03f : .03f) * sp_vis() * .5f; else k->winkel += .003f * sp_vis();
	uint32_t f = s < 2 ? FARBE[s] : F_HELL; kasten(0, 0, 320, zu_ende ? 104 : 84, 0x14101CC0); kasten(0, zu_ende ? 101 : 81, 320, zu_ende ? 104 : 84, f); if (s < 2) rahmen(f, 4);
	if (s == ZZ_NIEMAND) { text_gross(160, 16, MITTE, F_HELL, t(T_ZZ_REMIS)); text(160, 40, MITTE, F_GRAU, t(T_ZZ_REMIS2)); }
	else if (zu_ende) { text_gross(160, 14, MITTE, f, tn(T_ZZ_SIEGER, s + 1)); static int gezeigt; if (zt <= sp_vis()) gezeigt = 0; for (int i = 0; i < 3; i++) { int q = zt - 20 - i * 14; if (q < 0) continue; if (gezeigt <= i) { gezeigt = i + 1; sp_ton(TON_STERN); } float g = q < 12 ? 2 - q / 12.f : 1; zeichenbild(BI_STERN_GROSS, 0, 160 + (i - 1) * 40 - 16 * g, 54 - 16 * g, ~0u, g); } }
	else { text_gross(160, 16, MITTE, f, tn(T_ZZ_GEWINNT, s + 1)); text(160, 40, MITTE, F_HELL, tn(T_ZZ_ZUEGE, zz.zug + 1)); }
	/* Spielstand der Partie: grosse Zahlen in den Farben der beiden */
	{ int y = zu_ende ? 78 : 56; char b[8]; snprintf(b, sizeof b, "%d", punkte[0]); text_gross(138, y, MITTE, FARBE[0], b); text_gross(160, y, MITTE, F_GRAU, ":"); snprintf(b, sizeof b, "%d", punkte[1]); text_gross(182, y, MITTE, FARBE[1], b); text(112, y + 6, RECHTS, FARBE[0], tn(T_ZZ_SPIELER, 1)); text(208, y + 6, LINKS, FARBE[1], tn(T_ZZ_SPIELER, 2)); }
	if (zt < 60) return;
	kasten(0, 208, 320, 240, 0x14101CC0); if (zu_ende) { text(16, 217, LINKS, F_HELL, t(T_ZZ_REVANCHE)); text(304, 217, RECHTS, F_HELL, t(T_ZZ_ANDERES)); } else text(160, 217, MITTE, F_HELL, t(T_ZZ_NAECHSTE));
	if (p->neu & (TA | TSTART)) { sp_ton(TON_MENUE_OK); sp_nochmal(); } else if (zu_ende && p->neu & TZ) { sp_ton(TON_MENUE_OK); duell_neu(); sp_wahl(); }
}
static void wahl(const platz_t *p) { (void)p; text(160, 186, MITTE, F_GELB, t(T_N64_MS_ZUZWEIT)); text(160, 200, MITTE, sp_pad_da(1) ? F_GRUEN : F_HELL, t(sp_pad_da(1) ? T_ZZ_ZWEIPADS : T_ZZ_EINPAD)); }
static void ende(void) { duell_neu(); sp_pads(1); }

const modus_t modus_zuzweit = {.nr = MO_ZUZWEIT, .name = T_N64_MO_ZUZWEIT, .satz = T_N64_MS_ZUZWEIT, .liste = {&liste_zweit}, .frei = 2, .wahl = wahl, .start = beginnen, .tasten = tasten, .darf = darf, .getan = getan, .rest = rest, .tick = tick, .werten = werten, .zeichnen = zeichnen, .ergebnis = ergebnis, .ende = ende};
int duell_pilot(int z, int zeit) { return z == ERGEBNIS ? (zeit > 150 && !zu_ende) : z != SPIEL ? 0 : ansage ? (!haelt && ansage_zeit > 40 && (ein_pad() || ansage == 2)) : zz.phase == ZZ_WAHL ? 2 : 0; }
void duell_pruef(void) { pruef_zz_phase = zz.phase; pruef_zz_dran = zz.dran; pruef_zz_zug = zz.zug; pruef_zz_sieger = zz.sieger; pruef_zz_runde = runde; pruef_zz_p1 = punkte[0]; pruef_zz_p2 = punkte[1]; pruef_zz_karte = ansage; pruef_zz_pads = sp_pad_da(1); }
