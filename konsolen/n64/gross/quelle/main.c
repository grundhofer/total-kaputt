/* Bruchlast N64. Ablauf: Titel, Menue, Optionen, Levelwahl, Auftakt, Spiel, Pause, Ergebnis.
 * Je Bild: Tasten, Zustand, Spielkern (abriss.c), Teilchen, Netz oder Licht, Zeichnen. Zeiten in VBlanks (1/60 s), wo nichts anderes steht. */
#include "pad.h"
#include "anzeige.h"
#include "klang.h"
#include "modus.h"
#include "speicher.h"
#include "karten.h"
#include "duell.h"
#include "schaden_spiel.h"
#include "zufuss.h"
#include "innen.h"
#include "stahl_bild.h"
#include "kleid.h"
#include "schaden_kleid.h"
#include <malloc.h>
#include <stdio.h>
#include <string.h>

/* Nur fuer das Pruefprogramm: Ausgaben ... */
volatile int pruef_bereit, pruef_zustand, pruef_haus, pruef_bild, pruef_tick, pruef_liegt, pruef_nachbar, pruef_stuecke, pruef_wach, pruef_ruht, pruef_kosten, pruef_sterne, pruef_urteil, pruef_frei, pruef_speicher, pruef_neustart_vi, pruef_fehlversuche, pruef_menue, pruef_sprache, pruef_werkzeug, pruef_nladung, pruef_ladezeit, pruef_lupe, pruef_stille, pruef_band;
volatile unsigned pruef_abdruck; volatile float pruef_zx, pruef_zy, pruef_winkel; volatile int pruef_sx, pruef_sy;
/* ... und Eingabe: 1 = Tasten ins Protokoll */
volatile int pruef_schreiben, pruef_ohne_frage;      /* ohne_frage: die Sprachfrage beim ersten Start weglassen, gesetzt von pruefung/emu.sh */
MESS_PLATZ(netz); MESS_PLATZ(licht); MESS_PLATZ(spiel); MESS_PLATZ(kern); MESS_PLATZ(pflege); MESS_PLATZ(arbeit); MESS_PLATZ(laden); MESS_PLATZ(ton); MESS_PLATZ(anzeige); MESS_PLATZ(schmuck); MESS_PLATZ(knall); MESS_PLATZ(mischen);

extern mess_t mess_stueckbau, mess_teilchen;
static int platz;      /* Nummer in der Levelliste der Spielart; haus ist die Nummer in LV */
static int zustand, zt, haus, wunsch, wunsch_zeit, frei, zeile, werkzeug, stufe = 1, tun, zuenden, sperre, schlag, start_h, blende = 255, vis = 2;      /* zt: Zeit im Zustand */
static bool eingeschwungen, start_weg, blick_neu, will_los; static uint8_t fehl[MERK_PLAETZE + 1]; static int neue_sterne, neue_punkte, urteil, wertung_liegt;
static uint8_t an_wackeln = 1, an_ruettler = 1, an_regie = 1;
static float zx = 160, zy = 120; static kamera_t kam; static float grund_abstand; static bool nah;
static int meldung, meldung_zeit; static uint32_t meldung_farbe; static uint16_t gesehen[TEXTE];      /* so lange stand jeder Hinweis schon da, in VI */
static bool nachbar_gewollt;      /* seit dem letzten gebrochenen Block wurde neu gezielt: erst dann trifft ein Schlag auch den Nachbarn */
static int liegt, last_max, neustart_bei = -1, draussen; static bool geschossen, stern_an;
static treffer_t ziel; static pad_t pad;
volatile unsigned vi_nr; static unsigned vi_los; 
/* Der Controller wird in jedem VI abgetastet, nicht je Bild: Zeiger und Kamera laufen auch bei schwankender Bildrate gleich weit, kurze Taps gehen nicht verloren */
typedef struct { uint16_t halten; int8_t sx, sy; } probe_t; static volatile probe_t probe[32]; static volatile uint8_t pad_wer = 1; static volatile bool pilot_an, pilot_fuss; static volatile pad_t pilot_aus; static bool pad_bereit;
static void vi_zaehlen(void)
{
	volatile probe_t *p = &probe[++vi_nr & 31]; if (!pad_bereit) return;
	if (pilot_an) {      /* Stoesse von abgezaehlter Laenge */
		volatile pad_t *q = &pilot_aus; p->halten = q->halten; p->sx = p->sy = 0; if (q->nx) { q->nx--; p->sx = q->sx; } if (q->ny) { q->ny--; p->sy = q->sy; }
		if (q->nw) { p->halten |= q->nw > 0 ? CR : CL; q->nw += q->nw > 0 ? -1 : 1; } if (q->nn) { p->halten |= q->nn > 0 ? pilot_fuss ? CO : SO : pilot_fuss ? CU : SU; q->nn += q->nn > 0 ? -1 : 1; }
		return;
	}
	joypad_poll(); int q = pad_wer == 2 ? JOYPAD_PORT_2 : JOYPAD_PORT_1; joypad_buttons_t h = joypad_get_buttons(q); joypad_inputs_t in = joypad_get_inputs(q);
	if (pad_wer == 3) { h.raw |= joypad_get_buttons(JOYPAD_PORT_2).raw; joypad_inputs_t j = joypad_get_inputs(JOYPAD_PORT_2); if (abs(j.stick_x) + abs(j.stick_y) > abs(in.stick_x) + abs(in.stick_y)) in = j; }
	p->halten = h.a * TA | h.b * TB | h.z * TZ | h.l * TL | h.r * TR | h.start * TSTART | h.d_up * SO | h.d_down * SU | h.d_left * SL | h.d_right * SR | h.c_up * CO | h.c_down * CU | h.c_left * CL | h.c_right * CR; p->sx = in.stick_x; p->sy = in.stick_y;
}
static void takt_warten(int n) { static unsigned soll; while ((int)(vi_nr - soll) < 0) {} soll += n; if ((int)(vi_nr - soll) >= n) soll = vi_nr; }
static void melden(int t, uint32_t f, int d) { meldung = t; meldung_farbe = f; meldung_zeit = d; }
static void leer(void);
static void stahl_melden(void) { if (stahl_meldung == T_MEL_AUFGEBRAUCHT) leer(); else if (stahl_meldung) melden(stahl_meldung, stahl_meldung_gut ? F_GRUEN : F_ROT, 70); stahl_meldung = 0; }
static void ton(int nr) { klang(nr, 127, NULL); }
static float dreh(float v, float n, float f) { return v + (n - v) * f; }
static bool los_gelassen;      /* A und Z zaehlen im Spiel erst, wenn sie nach dem Bildwechsel einmal los waren */
static void regie_weg(void);
static void gehe(int z) { zustand = z; zt = 0; los_gelassen = false; tun = zuenden = 0; zeile = 0; zeiger3d.an = false; }

#define TAT(...) do { if (pruef_schreiben) debugf("TAT " __VA_ARGS__); } while (0)      /* fuer pruefung/spiel/mac.c nach: dieselben Eingriffe am selben Tick */

/* ---- Tasten ---- */
static probe_t proben[32]; static int probe_n;      /* die Abtastungen seit dem letzten Bild */
static void tasten_lesen(const kamera_t *k)
{
	static uint16_t alt; static int stick_alt; static unsigned bis; static pad_t sp; pad_t p = {0}; unsigned jetzt = vi_nr; if (jetzt - bis > 31) bis = jetzt - 31;
	for (probe_n = 0; bis != jetzt;) {
		volatile probe_t *q = &probe[++bis & 31]; probe_t a = {q->halten, q->sx, q->sy}; proben[probe_n++] = a; p.neu |= a.halten & ~alt; p.los |= alt & ~a.halten; alt = a.halten;
		if (pruef_schreiben && (a.halten != sp.halten || a.sx != sp.sx || a.sy != sp.sy)) { sp = (pad_t){.halten = a.halten, .sx = a.sx, .sy = a.sy}; debugf("PAD %u %u %d %d %d\n", bis - vi_los, a.halten, a.sx, a.sy, pad_wer); }
	}
	if (probe_n) { p.halten = alt; p.sx = proben[probe_n - 1].sx; p.sy = proben[probe_n - 1].sy; } else { p.halten = alt; p.sx = pad.sx; p.sy = pad.sy; }
	int will = !pruef_pilot ? 0 : modus->nr == MO_ZUZWEIT ? duell_pilot(zustand, zt) : zustand == FUSS ? 3 : zustand == SPIEL ? 2 : 0;      /* 1 = A druecken, 2 = der Pilot spielt, 3 = der Pilot laeuft */
	pilot_fuss = will == 3; if (will == 1) { disable_interrupts(); pilot_aus = (pad_t){.halten = zt / 6 % 8 == 0 ? TA : 0}; enable_interrupts(); pilot_an = true; }
	else if (will == 3) { pilot_an = true; disable_interrupts(); pad_t a = pilot_aus; zf_pilot(&a); pilot_aus = a; enable_interrupts(); }
	else if (will == 2) { blick_t b = {k, zx, zy, werkzeug, stufe, sperre + schlag, nah}; static int still; still = pilot_aus.nx || pilot_aus.ny || pilot_aus.nw || pilot_aus.nn ? 0 : still + 1; if (still >= 3) { pad_t a = pilot(&b, kam.winkel, kam.neigung); if (a.nx || a.ny || a.nw || a.nn) still = 0; disable_interrupts(); pilot_aus = a; enable_interrupts(); } pilot_an = true; } else pilot_an = false;
	/* in den Listen gilt der Stick auch als Steuerkreuz */
	int st = 0; if (zustand != SPIEL && zustand != ERGEBNIS) { st = p.sy > 45 ? SO : p.sy < -45 ? SU : p.sx > 45 ? SR : p.sx < -45 ? SL : 0; if (st && st == stick_alt) st = 0; else if (st || (abs(p.sx) < 25 && abs(p.sy) < 25)) stick_alt = st; }
	p.neu |= st; pad = p; pruef_sx = p.sx; pruef_sy = p.sy;
}

/* ---- Haus laden, neu beginnen ---- */
static void blick_heim(void)
{
	const LvLevel *l = ab_bau.l; float b[3] = {l->blick_x * .5f, l->blick_y * .5f, l->blick_z * .5f}; kam = (kamera_t){l->winkel * (6.2831853f / 4096), l->neigung * (6.2831853f / 4096), l->abstand, b[0], b[1], b[2]}; grund_abstand = l->abstand; nah = false;
	float p[3] = {l->start_x + .5f, l->start_y + .5f, l->start_z}; if (!ziel_punkt(&kam, p, &zx, &zy)) { zx = 160; zy = 120; }
}
/* Neigen und Absperrband sagt das Spiel nur einmal: in jedem Haus wieder standen sie elf Sekunden lang vor den Dachschildern (AUTO, HOTEL) */
static void gesehen_leeren(void) { uint16_t a = gesehen[T_N64_NEIGEN], b = gesehen[T_N64_BANDREGEL]; memset(gesehen, 0, sizeof gesehen); gesehen[T_N64_NEIGEN] = a; gesehen[T_N64_BANDREGEL] = b; }
static int merk(void) { int m = platz_nr(modus, platz)->merk; return m < MERK_PLAETZE ? m : MERK_PLAETZE; }      /* der letzte zaehlt nur Fehlversuche */
static int bestwert(void) { int m = merk(); return m < MERK_PLAETZE ? stand.best[m] : neue_punkte; }
static void laden(int p)
{
	int h = platz_nr(modus, p)->haus, f = modus->frei; platz = p; MESS_AN(laden); klang_takt(vi_nr); klang_aus(); ab_laden(h, f); haus = h >= SH_HAUS ? 0 : h; frei = f; eingeschwungen = false; gesehen_leeren(); regie_weg(); blick_heim(); klang_takt(vi_nr); MESS_AUS(laden);
	heap_stats_t s; sys_get_heap_stats(&s); pruef_speicher = (s.total - s.used) / 1024;
}
static void neu_beginnen(void)
{
	unsigned v = vi_nr; TAT("%lu N %d %d\n", ab.tick, ab.haus, frei); ab_neustart(); klang_aus(); regie_weg(); if (!haus) gesehen_leeren(); nachbar_gewollt = false; eingeschwungen = true; geschossen = stern_an = false; neue_sterne = 0; urteil = AB_OFFEN; liegt = 0; meldung_zeit = 0; neustart_bei = -1; tun = zuenden = sperre = schlag = 0; pilot_start(); gehe(SPIEL); musik_neu(MUSIK_PLANUNG); blick_neu = true; pruef_neustart_vi = -(int)v; if (modus->start) modus->start(platz_nr(modus, platz));
}
static void nochmal(void) { if (zustand != ERGEBNIS && !frei && ab.gefallen) if (fehl[merk()] < 99) fehl[merk()]++; neu_beginnen(); }

/* ---- Kamera im Spiel: Spieler, Regie beim grossen Einsturz, Blick folgt den Stuecken ---- */
static struct { float w, n, a, m[3], mix; bool an, aus; float zw, zn; int suche; float best, wunsch, w0, bw, bn; } regie;      /* suche: 0 = keine, sonst naechste Sicht + 1 */ enum { NAH = 1 };
static float folge[4]; static kamera_t zuletzt_k;      /* folge: dem Schwerpunkt der Stuecke nach; zuletzt_k: Blick des vorigen Bildes */
/* Neuer Versuch: sofort zurueck zum Blick des Spielers. Frueher hing das an der Zeit im Zustand; dadurch sprang die Kamera auch beim Ergebnis und in der Pause, und nach NOCHMAL blieb die Regie manchmal an */
static void regie_weg(void) { memset(&regie, 0, sizeof regie); memset(folge, 0, sizeof folge); }
static float naeher;      /* Ruck der Kamera auf das Haus zu, beim grossen Aufschlag */
static void regie_suchen(void);
static void regie_start(void)
{
	/* wunsch: quer zur Fallrichtung, von zwei Moeglichkeiten die naehere, nicht weiter als 0,7 vom jetzigen Blick. Faellt es gerade, bleibt der Blick */
	float fx = ab.kipp_x, fz = ab.kipp_z, b = 0;
	if (fx * fx + fz * fz >= 400) { float w = atan2f(fz, fx); b = 9; for (int i = 0; i < 2; i++) { float d = w + i * 3.14159f - kam.winkel; while (d > 3.14159f) d -= 6.28318f; while (d < -3.14159f) d += 6.28318f; if (fabsf(d) < fabsf(b)) b = d; } b = b > .7f ? .7f : b < -.7f ? -.7f : b; }
	/* Kein Nachbar darf davor stehen: neun Punkte des Hauses und vier dort, wo es aufschlaegt, anpeilen, die Sicht mit den meisten freien Punkten gewinnt. Tiefer Blick nahe am Wunsch ist im Zweifel besser */
	regie.suche = 1; regie.best = -99; regie.wunsch = b; regie.w0 = kam.winkel; regie.bw = b; regie.bn = .1f;
}
static void regie_suchen(void)      /* 360 Strahlen in einem Bild dauerten 80 ms und gaben genau beim Bruch einen Aussetzer: jetzt vier Sichten je Bild, zehn Bilder lang, zu Fuss zwei */
{
	static const float N[4] = {.10f, .26f, .55f, 1.0f}; float b = regie.wunsch;
	float fl = sqrtf((float)ab.kipp_x * ab.kipp_x + (float)ab.kipp_z * ab.kipp_z), fx = fl < 20 ? 0 : ab.kipp_x / fl, fz = fl < 20 ? 0 : ab.kipp_z / fl;
	for (int e = zustand == FUSS ? 2 : 0; e < 4 && regie.suche <= 40; e++, regie.suche++) {
		int n = (regie.suche - 1) / 10, i = (regie.suche - 1) % 10 - 1;
		float v = i < 0 ? b : (i - 4) * .3f; kamera_t k = {regie.w0 + v, N[n], grund_abstand + NAH, haus_mitte[0], 3, haus_mitte[2]}; float a[3], m[3], c = fm_cosf(k.winkel) * haus_halb * .8f, q = fm_sinf(k.winkel) * haus_halb * .8f, g = -N[n] * 3 - fabsf(v - b) * .8f; kamera_ort(&k, a, m);
		for (int h = 0; h < 3; h++) for (int o = -1; o < 2; o++) { float z[3] = {haus_mitte[0] + o * c, h == 0 ? 1.5f : h == 1 ? haus_mitte[1] : haus_mitte[1] * 2 - 1.5f, haus_mitte[2] + o * q}; if (ziel_frei(a, z, true)) g += h == 2 ? .8f : 1.2f; }
		if (fl >= 20) for (int h = 0; h < 4; h++) { float w = haus_halb + haus_mitte[1] * (h & 1 ? 1.5f : .7f), z[3] = {haus_mitte[0] + fx * w, h & 2 ? haus_mitte[1] * 1.3f : 1.2f, haus_mitte[2] + fz * w}; if (ziel_frei(a, z, true)) g += 1; }
		if (g > regie.best) { regie.best = g; regie.bw = v; regie.bn = N[n]; }
	}
	if (regie.suche > 40) { regie.suche = 0; regie.zw = regie.w0 + regie.bw; regie.zn = regie.bn; regie.an = an_regie; }
}
static kamera_t spielkamera(void)
{
	bool haelt = zustand == PAUSE; float f = haelt ? 0 : vis * .5f;
	/* Der Spieler uebernimmt genau den Blick, den er gerade sieht */
	bool taste = !haelt && (pad.halten & (CL | CR | SO | SU | SL | SR | TL) || (zustand == ERGEBNIS && abs(pad.sx) > 20)); if (taste && (regie.an || regie.suche)) { if (!regie.aus && regie.mix > .01f) { kam = zuletzt_k; kam.mx -= folge[0]; kam.my -= folge[1]; kam.mz -= folge[2]; kam.abstand -= folge[3]; regie.mix = 0; } regie.aus = true; regie.suche = 0; }
	kamera_t k = kam;
	/* Das Haus gehoert in die Bildmitte, nicht der Punkt, auf den zuletzt gezielt wurde */
	k.mx += (haus_mitte[0] - kam.mx) * regie.mix; k.mz += (haus_mitte[2] - kam.mz) * regie.mix;
	if (haelt) {} else if (regie.suche) regie_suchen(); else if (ab.gefallen == 2 && !regie.an && !regie.aus && an_regie) regie_start();
	/* Der Blick der Regie bleibt bis zum Ergebnis und dahinter stehen. Zurueck zum Spieler geht es nur, wenn alles ruht und das Spiel weitergeht */
	bool lauf = regie.an && !regie.aus && (zustand == ERGEBNIS || ab.lupe || wach > 0 || ab.ruhig < AB_RUHE + 15);
	float z = lauf ? 1 : 0; regie.mix = dreh(regie.mix, z, (z > regie.mix ? .055f : .04f) * f);
	/* Schwerpunkt der grossen Stuecke */
	float zi[4] = {0}, mm = 0; int gross = 0; for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *q = koe_koerper(i); if ((q->zustand != KOE_WACHT && q->zustand != KOE_RUHT) || q->n < 12) continue; float w = q->masse; mm += w; gross += q->n; for (int j = 0; j < 3; j++) zi[j] += (q->pos[j] * (1.f / 65536) - k.mx * (j == 0) - k.my * (j == 1) - k.mz * (j == 2)) * w; }
	if (mm > 0 && gross > 60 && an_regie && !regie.aus) { for (int j = 0; j < 3; j++) zi[j] = zi[j] / mm * (j == 1 ? .45f : .7f); float e = fabsf(zi[0]) + fabsf(zi[2]); zi[3] = 1 + (e > 8 ? 8 : e); } else for (int j = 0; j < 4; j++) zi[j] = 0;
	for (int j = 0; j < 4; j++) folge[j] = dreh(folge[j], zi[j], .045f * f);
	k.mx += folge[0]; k.my += folge[1]; k.mz += folge[2]; k.abstand += folge[3];
	if (regie.mix > .002f) { float m = regie.mix * regie.mix * (3 - 2 * regie.mix); k.winkel = dreh(k.winkel, regie.zw, m); k.neigung = dreh(k.neigung, regie.zn, m); k.abstand = dreh(k.abstand, grund_abstand + NAH, m); }
	zuletzt_k = k; k.abstand -= naeher * 1.6f;
	return k;
}
/* Nie im Mauerwerk: weiter weg, bis ringsum Luft ist */
static void kamera_frei(kamera_t *k)
{
	for (int i = 0; i < 24; i++) {
		float a[3], m[3]; kamera_ort(k, a, m); bool frei_ = true;
		for (int j = 0; j < 27 && frei_; j++) { int x = (int)floorf(a[0] + (j % 3 - 1) * 2.2f), y = (int)floorf(a[1] + (j / 3 % 3 - 1) * 1.2f), z = (int)floorf(a[2] + (j / 9 - 1) * 2.2f); if ((unsigned)x < NX && (unsigned)y < NY && (unsigned)z < NZ && block[I(x, y, z)]) frei_ = false; }
		if (frei_) return;
		k->abstand += 1;
	}
}

/* ---- Werkzeug anwenden ---- */
/* Auf eine Wand schiesst sie immer gerade, egal wie die Kamera steht: so rechnen es die Loesungen, und so kann man den Schuss planen. Frueher flog die Kugel in Blickrichtung;
 * aus der schraegen Startansicht ging jeder Schuss auf das rechte Bein von Level 1 hindurch in den Nachbarn. Steht etwas im Weg, steht die Kanone davor */
static void kugelbahn(const kamera_t *k, s32 o[3], s32 g[3])
{
	if (ziel.art == 1 && ziel.seite < ST_UNTEN) {
		float p[3], n[3]; ziel_flaeche(ziel.z[0], ziel.z[1], ziel.z[2], ziel.seite, p, n); int a = n[0] ? 0 : 2, s = n[a] > 0 ? 1 : -1, z[3] = {ziel.z[0], ziel.z[1], ziel.z[2]}, w = 0;
		while (w < 20) { z[a] += s; if ((unsigned)z[a] < NX && st_zelle(ST_IDX(z[0], z[1], z[2]))) break; w++; }
		if (w < 20 && (unsigned)z[a] < NX) {      /* gegenueber steht Mauer: die Flaeche liegt in einem Loch. Dann in Blickrichtung schiessen, nicht quer */
			a = fabsf(ziel.d[0]) > fabsf(ziel.d[2]) ? 0 : 2; s = ziel.d[a] > 0 ? -1 : 1; for (int i = 0; i < 3; i++) z[i] = ziel.z[i]; w = 0; while (w < 20) { z[a] += s; if ((unsigned)z[a] < NX && st_zelle(ST_IDX(z[0], z[1], z[2]))) break; w++; }
		}
		for (int i = 0; i < 3; i++) { o[i] = ziel.z[i] * 65536 + 32768; g[i] = 0; } o[a] += s * w * 65536; g[a] = -s * 78000; return;
	}
	float a[3], m[3]; kamera_ort(k, a, m); float von[3]; for (int i = 0; i < 3; i++) von[i] = a[i] + ziel.d[i] * 5 - (i == 1 ? 1.2f : 0);
	float w = ziel.art && ziel.weg > 6 ? ziel.weg : 30; fm_vec3_t r = {{a[0] + ziel.d[0] * w - von[0], a[1] + ziel.d[1] * w - von[1], a[2] + ziel.d[2] * w - von[2]}};
	if (ziel.art == 1) r = (fm_vec3_t){{ziel.z[0] + .5f - von[0], ziel.z[1] + .5f - von[1], ziel.z[2] + .5f - von[2]}};
	fm_vec3_norm(&r, &r); for (int i = 0; i < 3; i++) { o[i] = von[i] * 65536; g[i] = r.v[i] * 78000; }
}
/* Filmbalken im Bild oder Ziel erreicht: Schlaege wuerden nur noch Geld kosten, ohne dass der Spieler es sieht */
static bool zuschauen(void) { return ab.lupe || regie.mix > .5f || (!frei && ab.gefallen && stern_an); }
/* Nicht nur, dass nichts mehr da ist, sondern was jetzt geht: zuenden, sonst das Werkzeug wechseln */
static void leer(void)
{
	int n = T_MEL_AUFGEBRAUCHT; for (int i = 0; i < WERKZEUGE; i++) if (werkzeug_dabei(WERKZEUG[i]) && werkzeug_rest(WERKZEUG[i])) n = T_HILF_WERKZEUG; for (int i = 0; i < ab.nladung; i++) if (ab.ladung[i].zeit < 0) n = T_HILF_ZUENDEN;
	ton(TON_MENUE_WAHL); melden(n, n == T_MEL_AUFGEBRAUCHT ? F_ROT : F_GELB, 90);
}
static void erster_schuss(void) { if (!geschossen) { geschossen = true; musik(-1); } }
static void eingriff(const kamera_t *k, bool stark);
static void anwenden(const kamera_t *k, bool stark)      /* die Spielart darf ablehnen und erfaehrt, was angenommen wurde */
{
	int d = modus->darf ? modus->darf(werkzeug, &ziel) : 1; if (!d) return; const werkzeug_t *w = werkzeug_mit(werkzeug); uint32_t vor = ab.hammer + ab.kanone + ab.nladung;
	if (w->tun) w->tun(k, stark); else if (w->nr <= LV_LADUNG) eingriff(k, stark || d == 2); if (modus->getan && (w->tun || vor != ab.hammer + ab.kanone + ab.nladung)) modus->getan(werkzeug);
}
static void eingriff(const kamera_t *k, bool stark)
{
	if (werkzeug == LV_KANONE) { if (!ab_rest(LV_KANONE)) { leer(); return; } if (ab.kugel.an) { ton(TON_MENUE_WAHL); melden(T_N64_KUGEL, F_HELL, 40); return; } s32 o[3], g[3]; kugelbahn(k, o, g); TAT("%lu K %ld %ld %ld %ld %ld %ld\n", ab.tick, o[0], o[1], o[2], g[0], g[1], g[2]); if (ab_schuss(o, g)) { erster_schuss(); float q[3] = {o[0] / 65536.f, o[1] / 65536.f, o[2] / 65536.f}; klang(TON_KANONE, 127, q); staubstoss(q[0], q[1], q[2], g[0] / 1e6f, .01f, g[2] / 1e6f, .8f, 120); funken(q[0], q[1], q[2], 12, .2f); beben += .35f; blitz = blitze_an ? 70 : 0; } return; }
	if (ziel.art != 1 && !(ziel.art == 2 && werkzeug == LV_HAMMER)) { melden(ziel.art == 2 ? T_N64_LIEGT : T_N64_NICHTS, F_HELL, 50); return; }
	if (ziel.art == 1 && !frei && !nachbar_gewollt && ab_bau.nachbar[ST_IDX(ziel.z[0], ziel.z[1], ziel.z[2])]) { ton(TON_MENUE_WAHL); melden(T_N64_VORSICHT, F_ROT, 70); return; }      /* wer nur weitertippt, trifft nicht aus Versehen, was dahinter steht */
	if (werkzeug == LV_HAMMER) {
		if (!ab_rest(LV_HAMMER)) { leer(); return; } schlag = 14; stillstand = 1; beben += stark ? .16f : .06f; float o[3]; for (int i = 0; i < 3; i++) o[i] = zeiger3d.ort[i];
		if (ziel.art == 2) { s32 r[3] = {ziel.d[0] * 16384, ziel.d[1] * 16384, ziel.d[2] * 16384}; klang_hammer(koe_koerper(ziel.koerper)->stoff, stark, o); TAT("%lu S %d %ld %ld %ld %d\n", ab.tick, ziel.koerper, r[0], r[1], r[2], stark); if (ab_hammer_koerper(ziel.koerper, r, stark)) erster_schuss(); splitter_von(o[0], o[1], o[2], M_BETON, 4, .1f); return; }
		u16 c = ST_IDX(ziel.z[0], ziel.z[1], ziel.z[2]); klang_hammer(st_zelle(c), stark, o); splitter_von(o[0] + ziel.vor[0] * .1f - ziel.z[0] * .1f, o[1], o[2] + ziel.vor[2] * .1f - ziel.z[2] * .1f, block[I(ziel.z[0], ziel.z[1], ziel.z[2])], stark ? 9 : 5, .12f);
		TAT("%lu H %d %d %d\n", ab.tick, c, ziel.seite ^ 1, stark); if (ab_hammer(c, ziel.seite ^ 1, stark)) { erster_schuss(); getroffen(c); if (!st_zelle(c)) { sperre = 18; nachbar_gewollt = false; } }
		return;
	}
	if (ab_bau.l->zuendungen && !frei && ab.zuendungen >= ab_bau.l->zuendungen) { melden(T_MEL_SCHONMAL, F_ROT, 80); return; }
	u16 c = ST_IDX(ziel.z[0], ziel.z[1], ziel.z[2]); TAT("%lu L %d %d %d\n", ab.tick, c, ziel.seite, stufe); int r = ab_ladung(c, ziel.seite, stufe); if (r) klang(TON_LADUNG, 127, zeiger3d.ort); else leer();
}

/* ---- Hilfe: eine Zeile, bis der Spieler sie einmal befolgt hat, aber jede nur ein paar Sekunden: dann kommt die naechste dran. Sonst haelt eine, die keiner braucht, alle anderen auf ---- */
static uint32_t gelernt; static int hilfe_nr;
static void lernen(int t) { gelernt |= 1u << (t - T_HILF_TUN); }
static bool kennt_neigen;
static bool kennt(int t) { return t == T_N64_NEIGEN ? kennt_neigen : t == T_N64_BANDREGEL ? (merk() < MERK_PLAETZE && stand.sterne[merk()] >> 2 & 1) : gelernt >> (t - T_HILF_TUN) & 1; }
static int naechster(const int *r, int n) { for (int i = 0; i < n; i++) if (!kennt(r[i]) && gesehen[r[i]] < (r[i] == T_HILF_TUN ? 60000 : 330)) return r[i]; return -1; }
static int hilfe(void)
{
	if (frei || ab.gefallen) return -1;
	static const int EINS[] = {T_HILF_TUN, T_HILF_HALTEN, T_N64_NEIGEN, T_HILF_DREHEN, T_N64_BANDREGEL, T_HILF_LAST, T_HILF_WERKZEUG, T_HILF_ZURUECK}, SONST[] = {T_N64_NEIGEN, T_N64_BANDREGEL};
	if (haus == 0) { static const int K = T_HILF_KANONE; int h = werkzeug == LV_KANONE ? naechster(&K, 1) : -1; return h >= 0 ? h : naechster(EINS + (werkzeug == LV_KANONE ? 2 : 0), werkzeug == LV_KANONE ? 6 : 8); }
	if (haus == 1 && werkzeug == LV_LADUNG && !kennt(T_HILF_ZUENDEN)) { if (ab_rest(LV_LADUNG) > 0) return T_HILF_LEGEN; if (ab.nladung) return T_HILF_ZUENDEN; }
	if (haus == 5 && ab.nladung && !kennt(T_HILF_STUFE)) return T_HILF_STUFE;
	int h = stahl_hilfe(werkzeug, pad.halten & TR); if (h >= 0 && gesehen[h] < 330) return h;      /* welche Strebe traegt, hilft mehr als die Kamera */
	h = naechster(SONST, 2); if (h >= 0) return h;
	if (haus == 1 && werkzeug != LV_LADUNG && (!kennt(T_HILF_WERKZEUG) || !kennt(T_HILF_LEGEN))) return T_HILF_WERKZEUG;
	return stahl_hilfe(werkzeug, pad.halten & TR);
}

/* Kurze Meldungen passen oben zwischen GEFALLEN und ZIEL und verdecken nichts. Lange nehmen den Platz des Hinweises ein, nie stehen zwei Kaesten auf dem Haus */
static bool meldung_lang(void) { return meldung_zeit && text_breite(t(meldung), false) > 104; }

/* ---- Spieltasten ---- */
/* Am Anfang gehoert das Zielkreuz auf das Haus. Steht dort ein Nachbar davor, zum naechsten Punkt, an dem das Haus zu sehen ist */
static bool auf_haus(void) { return ziel.art == 1 && !ab_bau.nachbar[ST_IDX(ziel.z[0], ziel.z[1], ziel.z[2])]; }
/* Mitten drauf: auch ein Stueck links und rechts davon kein Nachbar und nicht daneben. Sonst trifft der zweite Schlag schon, was dahinter steht (Level 3) */
static bool satt(const kamera_t *k, float x, float y, int rand) { for (int i = -1; i < 2 && rand; i += 2) { ziel_suchen(k, x + i * rand, y, &ziel); if (!auf_haus()) return false; } ziel_suchen(k, x, y, &ziel); return auf_haus(); }
static void ziel_heim(const kamera_t *k)
{
	float x0 = zx, y0 = zy;
	for (int rand = 16; rand >= 0; rand -= 8) { if (satt(k, x0, y0, rand)) return;
	for (int r = 8; r < 120; r += 8) for (int i = 0; i < 16; i++) { float w = i * .3927f, x = x0 + fm_sinf(w) * r, y = y0 - fm_cosf(w) * r; if (x < 14 || x > 306 || y < 40 || y > 190) continue; if (satt(k, x, y, rand)) { zx = x; zy = y - (y < y0 ? 5 : -5) * (fm_cosf(w) > .3f || fm_cosf(w) < -.3f); ziel_suchen(k, zx, zy, &ziel); if (auf_haus()) return; } } }
	zx = x0; zy = y0; ziel_suchen(k, zx, zy, &ziel);
}
static bool nur_schauen;      /* zu zweit, solange der Zug wirkt */
static void spielen(const kamera_t *k)
{
	bool regie_laeuft = regie.mix > .5f && !regie.aus;
	uint16_t h = pad.halten, n = pad.neu; int getan = 0; const float f = .5f; if (n & TL) nah = !nah;
	float za = nah ? grund_abstand * .62f : grund_abstand; static float za_alt;
	for (int i = 0; i < probe_n; i++) {      /* je VI */
		probe_t s = proben[i]; if (nur_schauen) s.halten &= ~(TA | TZ);
		/* Stick: fein in der Mitte, schnell aussen. Am Rand dreht die Kamera */
		if (!sperre && tun == 0) {
			float a = s.sx / 85.f, b = s.sy / 85.f; if (abs(s.sx) < 7) a = 0;
			if (abs(s.sy) < 7) b = 0;
			zx += (a * fabsf(a) * 4.6f + a * 1.6f) * f; zy -= (b * fabsf(b) * 4.6f + b * 1.6f) * f;
			if (zx < 14) { zx = 14; if (a < -.2f) kam.winkel -= .022f * f; }
			if (zx > 306) { zx = 306; if (a > .2f) kam.winkel += .022f * f; }
			if (zy < 14) { zy = 14; if (b > .2f && kam.neigung < 1.3f) kam.neigung += .012f * f; }
			if (zy > 226) { zy = 226; if (b < -.2f && kam.neigung > .03f) kam.neigung -= .012f * f; }
		}
		if (abs(s.sx) >= 7 || abs(s.sy) >= 7 || s.halten & (CL | CR | SO | SU | SL | SR | TL)) nachbar_gewollt = true;
		if (s.halten & CL) kam.winkel -= .035f * f;
		if (s.halten & CR) kam.winkel += .035f * f;
		if (s.halten & SO && kam.neigung < 1.35f) kam.neigung += .02f * f;
		if (s.halten & SU && kam.neigung > .02f) kam.neigung -= .02f * f;
		if (s.halten & SL && kam.abstand < 46) kam.abstand += .4f * f;
		if (s.halten & SR && kam.abstand > 15) kam.abstand -= .4f * f;
		if (za != za_alt) { kam.abstand = dreh(kam.abstand, za, .2f * f); if (fabsf(kam.abstand - za) < .2f) za_alt = za; }
		if (sperre) sperre--;
		if (schlag) schlag--;
		if (!(s.halten & (TA | TZ))) los_gelassen = true;
		if (los_gelassen && s.halten & TA) { if (!sperre && !schlag) tun++; } else if (tun) { getan = tun; tun = 0; }
	}
	if (!los_gelassen) h &= ~(TA | TZ);
	if (nur_schauen) { h &= ~(TA | TZ); n &= ~(TA | TB | TZ | CO | CU); getan = 0; }
	if (h & (CL | CR)) lernen(T_HILF_DREHEN);
	if (h & (SO | SU)) kennt_neigen = true;
	if (n & TR) lernen(T_HILF_LAST);
	if (meldung_zeit) meldung_zeit = meldung_zeit > vis ? meldung_zeit - vis : 0;
	hilfe_nr = hilfe(); if (hilfe_nr >= 0 && zt > 60 && !zuenden && !meldung_lang() && gesehen[hilfe_nr] < 60000) gesehen[hilfe_nr] += vis;
	ziel_suchen(k, zx, zy, &ziel);
	if (blick_neu) { blick_neu = false; if (!frei) ziel_heim(k); }
	zeiger3d.an = !regie_laeuft && (ziel.art == 1 || (ziel.art == 2 && werkzeug == LV_HAMMER)) && !(sperre && !schlag); zeiger3d.werkzeug = werkzeug; if (!schlag) { zeiger3d.oben = zy > 135; zeiger3d.gross = ziel.weg < 26 ? ziel.weg / 26 : 1; } zeiger3d.leer = !werkzeug_rest(werkzeug_mit(werkzeug)); if (nur_schauen && !schlag) zeiger3d.an = false;
	stahl_zielen(k, zx, zy, &ziel, werkzeug); if (zuschauen()) stahl_werkzeug = 0; if (werkzeug >= LV_BRENNER) zeiger3d.an &= stahlziel.art >= SZ_BLOCK && !ab.stahl.b.phase;
	if (!schlag) { if (ziel.art == 1) ziel_flaeche(ziel.z[0], ziel.z[1], ziel.z[2], ziel.seite, zeiger3d.ort, zeiger3d.n); else if (ziel.art == 2) { float a[3], m[3]; kamera_ort(k, a, m); for (int i = 0; i < 3; i++) { zeiger3d.n[i] = -ziel.d[i]; zeiger3d.ort[i] = a[i] + ziel.d[i] * ziel.weg; } } } else zeiger3d.an = true;
	float sz = schlag ? 0 : tun * 60 / 60 >= 15 ? 1 : .35f + tun * .04f; zeiger3d.schwung = schlag ? 0 : dreh(zeiger3d.schwung, sz, .5f);
	if (n & TB) { int j = 0; while (WERKZEUG[j] != werkzeug_mit(werkzeug)) j++; for (int i = 0; i < WERKZEUGE; i++) { j = (j + 1) % WERKZEUGE; if (werkzeug_dabei(WERKZEUG[j])) { werkzeug = WERKZEUG[j]->nr; break; } } ton(TON_MENUE_WAHL); lernen(T_HILF_WERKZEUG); tun = 0; }
	if (n & CO) { if (werkzeug == LV_LADUNG) { stufe = stufe % 4 + 1; ton(TON_MENUE_WAHL); lernen(T_HILF_STUFE); } }
	if (n & CU) { TAT("%lu U\n", ab.tick); if (ab_zurueck()) { ton(TON_MENUE_OK); lernen(T_HILF_ZURUECK); klang_aus(); meldung_zeit = 0; } else { ton(TON_MENUE_WAHL); if (ab.gefallen) melden(T_MEL_KEINZURUECK, F_ROT, 80); else melden(T_N64_KEINZUG, F_HELL, 50); } return; }
	if (zuschauen()) { if (frei && (n & (TA | TZ)) && regie.an) regie.aus = true; getan = 0; zuenden = 0; h &= ~TZ; }      /* im freien Spiel bringt A oder Z das Bild gleich zurueck */
	{ const werkzeug_t *w = werkzeug_mit(werkzeug); if (w->halten && tun) { w->halten(k, tun); getan = 0; } }
	if (stahl_bedienen(werkzeug, werkzeug >= LV_BRENNER ? tun : 0, werkzeug >= LV_BRENNER ? getan : 0, n & TZ && werkzeug == LV_SEIL, zuschauen())) erster_schuss();
	stahl_melden(); if (werkzeug >= LV_BRENNER) getan = 0;
	if (getan) { bool stark = getan >= 15; bool fertig = false; if (werkzeug == LV_HAMMER) { lernen(T_HILF_TUN); if (stark) lernen(T_HILF_HALTEN); } else if (werkzeug == LV_KANONE) lernen(T_HILF_KANONE); else if (ziel.art == 1) { int v = ab.nladung; anwenden(k, 0); if (ab.nladung > v) lernen(T_HILF_LEGEN); if (ab.nladung < v) lernen(T_HILF_NEHMEN); fertig = true; } if (!fertig) anwenden(k, stark); }
	/* Zuenden: 0,3 s halten, Loslassen bricht ab */
	int offen = 0; for (int i = 0; i < ab.nladung; i++) offen += ab.ladung[i].zeit < 0;
	if (h & TZ && offen && zuenden >= 0) {
		int v = zuenden; zuenden += vis; if (v < 1 || (v < 10 && zuenden >= 10)) ton(TON_PIEP);
		if (zuenden >= 18) { zuenden = -1; TAT("%lu Z\n", ab.tick); if (ab_zuenden()) { lernen(T_HILF_ZUENDEN); erster_schuss(); if (klang_an) ton_spiele(TON_PIEP, 127, 8, 5); } else melden(T_MEL_SCHONMAL, F_ROT, 80); }
	} else if (h & TZ) { if (n & TZ && !offen && ab_bau.l->zuendungen && !frei && ab.zuendungen) melden(T_MEL_SCHONMAL, F_ROT, 80); } else zuenden = 0;
}
/* nach jedem Tick: Countdown der spaeteren Stufen, Meldungen */
static void nach_tick(void)
{
	static uint16_t nachbar_alt; static uint8_t feuer_alt; int nw = ab_nachbar_weg(); if (nw > nachbar_alt && zustand == SPIEL) melden(T_MEL_NACHBAR, F_ROT, 100); nachbar_alt = nw;
	static uint16_t anbau_alt; int aw = stahl_rette_weg(NULL); if (aw > anbau_alt && zustand == SPIEL) melden(T_STAHL_ANBAU, F_ROT, 100); anbau_alt = aw; stahl_melden();
	if (lv_feuer.n && !feuer_alt && zustand == SPIEL) melden(T_MEL_BRENNT, F_GELB, 110);
	feuer_alt = lv_feuer.n;
	bool p = false; for (int i = 0; i < ab.nladung; i++) { int z = ab.ladung[i].zeit; if (z == 15 || z == 30) { if (klang_an) ton_spiele(TON_PIEP, 120, 8, z == 15 ? 5 : 0); p = true; } if (p) break; }
	/* Braende: die Flammen stehen auf den Bloecken, die im Spielkern brennen */
	/* Im Block selbst verdeckt ihn seine eigene Wand: die Flamme schlaegt auf der freien Seite heraus, die zur Kamera zeigt */
	for (int i = 0; i < lv_feuer.n && i < 8; i++) {
		static const int8_t R[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}}; int c = lv_feuer.b[i].zelle, x = c % NX, y = c / ST_LAGE, z = c / NX % NZ, r = -1; float b = -9, kx = fm_sinf(kam.winkel), kz = -fm_cosf(kam.winkel);
		for (int j = 0; j < 4; j++) { float v = R[j][0] * kx + R[j][1] * kz; if (!block[I(x + R[j][0], y, z + R[j][1])] && v > b) { b = v; r = j; } }
		brand[i] = (brand_t){x + .5f + (r < 0 ? 0 : R[r][0] * .85f), y + .1f, z + .5f + (r < 0 ? 0 : R[r][1] * .85f), 40};
	}
}

/* ---- Anzeige ---- */
static void sternreihe(int x, int y, int s) { for (int i = 0; i < 3; i++) zeichenbild(BI_STERN, s >> i & 1 ? 0 : 1, x + i * 18, y, ~0u, 1); }
static void punkt3(int x, int y, int r, uint32_t f) { kasten(x - r, y - r, x + r, y + r, 0x201820FF); kasten(x - r + 1, y - r + 1, x + r, y + r, f); }
static void meldung_zeichnen(void)
{
	if (!meldung_zeit) return; const char *s = t(meldung); bool l = meldung_lang(); int br = text_breite(s, false) / 2 + (l ? 8 : 5), x = l ? 160 : 180, y = l ? 42 : 27;
	kasten(x - br, y, x + br, y + (l ? 17 : 15), 0x14101CC8); text(x, y + (l ? 5 : 4), MITTE, meldung_farbe, s);
}
static void hud(const kamera_t *k)
{
	const LvLevel *l = ab_bau.l; char b[24];
	/* oben links: gefallener Anteil mit Zielmarke und erstem Stern */
	kasten(15, 13, 143, 25, 0x14101CE0); kasten(17, 15, 141, 23, 0x4A4654FF); int w = liegt * 124 / 100; bool da = !frei && liegt >= l->ziel; if (w) { kasten(17, 15, 17 + w, 23, da ? 0x6CC83CFF : 0xF08428FF); kasten(17, 15, 17 + w, 17, da ? 0xB4F080FF : 0xFFC070FF); }
	if (!frei) { int m = 17 + l->ziel * 124 / 100; kasten(m - 1, 11, m + 1, 27, 0xFFF6DEFF); zeichenbild(BI_STERN, da ? 0 : 1, 146, 11, ~0u, 1); }
	text(17, 30, LINKS, F_HELL, tn(T_HUD_GEFALLEN, liegt)); if (!frei) text(304, 30, RECHTS, da ? F_GRUEN : F_GELB, tn(T_HUD_ZIEL, l->ziel));
	/* oben rechts: Kosten und zweiter Stern */
	if (!frei) { snprintf(b, sizeof b, "%s/%d", tn(T_HUD_KOSTEN, ab.kosten), l->sparsam); bool ok = ab.kosten <= l->sparsam; text(284, 16, RECHTS, ok ? F_HELL : F_ROT, b); zeichenbild(BI_STERN, ok ? 0 : 1, 288, 11, da ? ~0u : 0x90909CFF, 1); }
	/* unten links: Werkzeuge mit Rest */
	int x = 16; for (int i = 0; i < WERKZEUGE; i++) {
		const werkzeug_t *w = WERKZEUG[i]; if (!werkzeug_dabei(w)) continue;
		bool g = werkzeug == w->nr; int r = werkzeug_rest(w); kasten(x - 1, 195, x + 33, 229, g ? 0xF4BE28FF : 0x14101C90); kasten(x + 1, 197, x + 31, 227, g ? 0x3A3448F0 : 0x282430A0); zeichenbild(w->art, w->bild, x + 3, 198, r ? g ? ~0u : 0xB0B0B8FF : 0x605C68FF, 1);
		if (r >= 0) { snprintf(b, sizeof b, "%d", r); text(x + 30, 218, RECHTS, r ? F_HELL : F_ROT, b); } x += 37;
	}
	stahl_hud(k, zx, zy, -1, werkzeug, tun);
	if (x > 53) text(x + 1, 208, LINKS, F_HELL, "\3");
	/* unten rechts: was die Tasten jetzt tun */
	int y = x > 200 ? 178 : 217, offen = 0; for (int i = 0; i < ab.nladung; i++) offen += ab.ladung[i].zeit < 0;
	bool auf = false; if (ziel.art == 1) { u16 c = ST_IDX(ziel.z[0], ziel.z[1], ziel.z[2]); for (int i = 0; i < ab.nladung; i++) auf |= ab.ladung[i].zelle == c && ab.ladung[i].zeit < 0; }
	if (offen) { text(304, y, RECHTS, F_GELB, t(T_HILF_ZUENDEN)); y -= 14; }
	if (!werkzeug_rest(werkzeug_mit(werkzeug)) && !auf && !stahl_weiter(werkzeug)) {}      /* nichts mehr da: keine Hilfe, die nichts bewirkt */
	else if (werkzeug == LV_LADUNG) { char s[32]; snprintf(s, sizeof s, "\4 %s", tn(T_HUD_STUFE, stufe)); text(304, y, RECHTS, F_HELL, s); y -= 14; text(304, y, RECHTS, F_HELL, t(auf ? T_HILF_NEHMEN : T_HILF_LEGEN)); }
	else if (werkzeug >= LV_BRENNER) { text(304, y, RECHTS, F_HELL, t(stahl_hinweis(werkzeug))); if (werkzeug == LV_SEIL && ab.stahl.seil) text(304, y - 14, RECHTS, F_HELL, t(T_STAHL_LOESEN)); }
	else text(304, y, RECHTS, F_HELL, t(werkzeug_mit(werkzeug)->hilfe));
	if (werkzeug_mit(werkzeug)->zeichnen) werkzeug_mit(werkzeug)->zeichnen(k);
	/* Ziffer auf jeder Ladung, die man sieht */
	float a[3], m[3]; kamera_ort(k, a, m); for (int i = 0; i < ab.nladung; i++) { const AbLadung *q = &ab.ladung[i]; float o[3], n[3], p[3], sx, sy; ziel_flaeche(q->zelle % NX, q->zelle / ST_LAGE, q->zelle / NX % NZ, q->seite, o, n); for (int j = 0; j < 3; j++) p[j] = o[j] + n[j] * .45f; if (ziel_punkt(k, p, &sx, &sy) && ziel_frei(a, p, false)) { snprintf(b, sizeof b, "%d", q->stufe); text(sx + 1, sy - 4, MITTE, q->zeit >= 0 ? F_ROT : F_GELB, b); } }
	/* Flugbahn der Kanone, solange A gehalten wird */
	if (werkzeug == LV_KANONE && tun && ab_rest(LV_KANONE)) { s32 o[3], g[3]; kugelbahn(k, o, g); for (int i = 0; i < 40; i++) { float p[3], x1, y1, v = i * .8f; for (int j = 0; j < 3; j++) p[j] = (o[j] + g[j] * v) / 65536.f; float da_[3] = {p[0] - a[0], p[1] - a[1], p[2] - a[2]}; if (ziel.art && da_[0] * ziel.d[0] + da_[1] * ziel.d[1] + da_[2] * ziel.d[2] > ziel.weg) break; if (ziel_punkt(k, p, &x1, &y1)) { float w = da_[0] * da_[0] + da_[1] * da_[1] + da_[2] * da_[2]; int r = w < 200 ? 3 : w < 700 ? 2 : 1; punkt3(x1, y1, r, 0xFFE850FF); } }
		/* Die Kugel geht durch: gestrichelt weiter bis dorthin, wo sie liegen bleibt. Rot, wenn das der Nachbar ist */
		if (ziel.art == 1 && ziel.seite < ST_UNTEN) { s32 e[3]; bool nb_ = ab_durchschuss(o, g, e); if (nb_) melden(T_N64_TRIFFT, F_ROT, 4); int a_ = g[0] ? 0 : 2; float von = ziel.z[a_] + .5f, bis = e[a_] / 65536.f, l = fabsf(bis - von); for (float v = 1; v < l; v += .8f) { float p[3], x1, y1; for (int j = 0; j < 3; j++) p[j] = o[j] / 65536.f; p[a_] = von + (bis > von ? v : -v); if (ziel_punkt(k, p, &x1, &y1)) punkt3(x1, y1, nb_ ? 2 : 1, nb_ ? 0xFF4030FF : 0xF0A040FF); } } }
	/* Zuendschnur */
	if (zuenden > 0) { int r = 140 - zuenden * 140 / 18; kasten(89, 157, 231, 163, 0x14101CC0); kasten(90, 159, 90 + r, 161, 0xE8D8A8FF); zeichenbild(BI_STERN, 0, 82 + r, 152, ~0u, 1); zeichenbild(BI_WERKZEUG, 2, 66, 148, ~0u, 1); text(160, 170, MITTE, F_HELL, t(T_N64_LOSLASSEN)); }
	else if (hilfe_nr >= 0 && zt > 60 && !meldung_lang() && licht_modus != 1) { const char *s = t(hilfe_nr); int br = text_breite(s, false) / 2 + 9; kasten(160 - br, 42, 160 + br, 59, 0x14101CC8); kasten(160 - br, 42, 160 - br + 3, 59, 0xF4BE28FF); text(162, 47, MITTE, F_GELB, s); }
	meldung_zeichnen();
	if (licht_modus == 1) { kasten(212, 44, 308, 92, 0x14101CC8); text(218, 48, LINKS, F_HELL, t(T_LAST_KOPF)); static const uint32_t F[3] = {0x3C9C50FF, 0xF0C020FF, 0xF03820FF}; static const int T[3] = {T_LAST_GRUEN, T_LAST_GELB, T_LAST_ROT}; for (int i = 0; i < 3; i++) { kasten(218, 60 + i * 10, 226, 67 + i * 10, F[i]); text(231, 60 + i * 10, LINKS, F_HELL, t(T[i])); } }
}
static void liste(const int *t_, int n, int y, int x0, int x1)
{
	for (int i = 0; i < n; i++) { bool g = i == zeile; if (g) { kasten(x0, y + i * 17 - 4, x1, y + i * 17 + 12, 0xF4BE28FF); } text((x0 + x1) / 2, y + i * 17, MITTE, g ? F_HELL : F_GRAU, t(t_[i])); }
}
static bool waehlen(int n)      /* Liste bewegen; true = bestaetigt */
{
	int a = zeile; if (pad.neu & SO) zeile = (zeile + n - 1) % n;
	if (pad.neu & SU) zeile = (zeile + 1) % n;
	if (a != zeile) ton(TON_MENUE_WAHL);
	if (pad.neu & (TA | TSTART)) { ton(TON_MENUE_OK); return true; }
	return false;
}

/* ---- Titel: Schriftzug aus den eigenen Ziffern, faellt beim Knall Buchstabe fuer Buchstabe ---- */
static void schriftzug(int zeit)
{
	const char *s = t(T_TITEL_NAME); int n = strlen(s), x = 160 - (text_breite(s, true) + 2 * n) / 2; for (int i = 0; i < n; i++) { char c[2] = {s[i], 0}; float y = 34; int f = zeit - i * 5 - 12; if (f > 0) y += f * f * .11f; if (y < 250) { text_gross(x + 2, y + 2, LINKS, 0x501810FF, c); text_gross(x, y, LINKS, i < 5 ? 0xFF7848FF : i < n - 2 ? F_HELL : F_GELB, c); } x += text_breite(c, true) + 2; }
}
static zf_haupt_t fuss = {.zt = &zt, .blende = &blende, .kam = &kam, .regie = spielkamera, .frei = kamera_frei};      /* Zu Fuss: Zugang fuer zufuss.c */
#include "geruest.h"      /* Menue, Optionen, Levelwahl, Zugriff fuer die Spielarten */
static void auftakt(void)
{
	int m = zt < 24 ? 0 : zt < 58 ? 2 : zt < 72 ? 0 : zt < 110 ? 3 : 0; if (m != licht_modus) { licht_modus = m; licht_blende(); }
	const platz_t *q = platz_nr(modus, platz); kasten(0, 0, 320, q->satz2 ? 60 : 56, 0x14101CB0); text_gross(160, 14, MITTE, F_HELL, t(q->name)); if (q->satz) text(160, q->satz2 ? 36 : 40, MITTE, F_GELB, t(q->satz)); if (q->satz2) text(160, 47, MITTE, F_GELB, t(q->satz2));
	bool band = modus->nr == MO_AUFTRAG; kasten(0, band ? 188 : 204, 320, 240, 0x14101CB0); if (band) text(160, 195, MITTE, F_GELB, t(T_N64_BANDREGEL)); text(150, 214, RECHTS, F_HELL, tn(T_WAHL_ZIEL, ab_bau.l->ziel)); text(170, 214, LINKS, F_HELL, tn(T_WAHL_SPARSAM, ab_bau.l->sparsam)); if (ab_bau.l->zuendungen == 1) text(160, 227, MITTE, F_ROT, t(T_N64_EINE));
	if (zt > 120 || (zt > 6 && pad.neu)) { if (licht_modus) { licht_modus = 0; licht_blende(); } int mu = MUSIK_PLANUNG; TAT("0 N %d %d\n", haus, frei); ab_neustart(); pilot_start(); regie_weg(); nachbar_gewollt = false; geschossen = stern_an = false; neue_sterne = 0; urteil = AB_OFFEN; liegt = 0; meldung_zeit = 0; gehe(SPIEL); musik(mu); blick_neu = true; if (modus->start) modus->start(q); }
}
static void pause(void)
{
	bool tipp = !frei && fehl[merk()] >= 2 && platz_nr(modus, platz)->tipp; static const int F[] = {T_PAUSE_WEITER, T_FREI_NEU, T_FREI_ANDERES}, N[] = {T_PAUSE_WEITER, T_PAUSE_NOCHMAL, T_PAUSE_WAHL}; bool ok = waehlen(3);
	if (pad.neu & TB) { ok = true; zeile = 0; }
	if (ok && (zeile == 0 || pad.neu & TSTART)) { zustand = SPIEL; zt = 100; los_gelassen = false; return; }
	if (ok && zeile == 1) { nochmal(); return; }
	if (ok) { sp_wahl(); return; }
	int h = tipp ? 34 : 0; tafel(70, 22, 250, 108 + h); text_gross(160, 30, MITTE, F_HELL, t(T_PAUSE_KOPF)); liste(frei ? F : N, 3, 57, 80, 240);
	/* Kameratasten: die Neigung hat sonst niemand gefunden */
	tafel(40, 154, 280, 226); text(50, 160, LINKS, F_GELB, t(T_N64_KAMERA)); static const int K[4] = {T_N64_K1, T_N64_K2, T_N64_K3, T_N64_K4}, W[4] = {T_N64_F1, T_N64_F2, T_N64_F3, T_N64_F4}; for (int i = 0; i < 4; i++) { text(50, 173 + i * 13, LINKS, F_HELL, t(K[i])); text(270, 173 + i * 13, RECHTS, F_GRAU, t(W[i])); }
	if (tipp) { text(160, 110, MITTE, F_GELB, t(T_PAUSE_TIPP)); const char *s = t(platz_nr(modus, platz)->tipp); int b = text_breite(s, false) / 2 + 6; if (b > 90) kasten(160 - b, 121, 160 + b, 138, 0x14101CE0); text(160, 126, MITTE, F_HELL, s); }
}
static void ergebnis(void)
{
	bool gut = neue_sterne & 1; static const int T[3] = {T_ERG_GEFALLEN, T_ERG_SPARSAM, T_ERG_HEIL}; int fertig = gut ? 150 : 50;
	if (pad.halten & (CL | CR)) kam.winkel += (pad.halten & CL ? -.03f : .03f) * vis * .5f;
	bool sehen = pad.halten & (CL | CR) || (abs(pad.sx) > 20); if (abs(pad.sx) > 20) kam.winkel += pad.sx * .0004f * vis * .5f;
	if (zt > fertig && pad.neu & TA) { ton(TON_MENUE_OK); nochmal(); return; }
	if (zt > fertig && pad.neu & (TZ | TSTART)) { ton(TON_MENUE_OK); wunsch = gut && platz < platz_zahl(modus) - 1 ? platz + 1 : platz; laden(wunsch); wunsch_zeit = 0; gehe(WAHL); musik(MUSIK_TITEL); blende = 255; return; }
	static int gezeigt; if (zt <= vis) gezeigt = 0;
	if (zt > 420) musik(MUSIK_TITEL);      /* nach dem Schlussstueck nicht in die Stille */
	if (!sehen) {
		kasten(0, 0, 320, gut ? 112 : 66, 0x14101CB0); text_gross(160, 14, MITTE, gut ? F_GELB : F_ROT, t(gut ? T_ERG_GESCHAFFT : urteil == AB_NACHBAR ? stahl_rette_weg(NULL) && !ab_nachbar_weg() ? T_STAHL_ANBAU : T_ERG_NACHBAR : T_ERG_STEHT));
		if (gut) {
			for (int i = 0; i < 3; i++) {
				int x = 60 + i * 100; bool da = neue_sterne >> i & 1 && zt > 36 + i * 26; if (da && gezeigt < i + 1 && !(i && gezeigt < i && neue_sterne >> (i - 1) & 1)) { gezeigt = i + 1; ton(TON_STERN); }
				float g = 1; int s = zt - 36 - i * 26; if (da && s < 12) g = 2 - s / 12.f; zeichenbild(BI_STERN_GROSS, da ? 0 : 1, x - 16 * g, 54 - 16 * g, ~0u, g); const char *w = t(i == 2 && !da && !ab_nachbar_weg() && ab_lehnt() >= AB_LEHNT ? T_N64_LEHNT : i == 2 && band_ab && !ab_nachbar_weg() ? T_N64_BAND : T[i]); if (*w == 9) w += 2; text(x, 74, MITTE, da ? F_HELL : F_DUNKEL, w);
			}
			if (zt > 120) { int p = (zt - 120) * 40; if (p > neue_punkte) p = neue_punkte; text(150, 94, RECHTS, F_HELL, tn(T_ERG_PUNKTE, p)); text(170, 94, LINKS, neue_punkte >= bestwert() ? F_GELB : F_GRAU, tn(T_ERG_BESTWERT, bestwert())); }
			if (zt > 36 + 2 * 26 && band_ab && !ab_nachbar_weg()) { kasten(0, 112, 320, 129, 0x14101CB0); text(160, 115, MITTE, F_ROT, tn(T_N64_DRAUSSEN, draussen)); }      /* warum der dritte Stern fehlt */
			if (platz == platz_zahl(modus) - 1) { char b[40]; alle_sterne(b); kasten(0, 180, 320, 200, 0x14101CB0); text(160, 186, MITTE, F_GELB, b); }
		} else { text(150, 44, RECHTS, F_HELL, tn(T_HUD_GEFALLEN, wertung_liegt)); text(170, 44, LINKS, F_GELB, tn(T_HUD_ZIEL, ab_bau.l->ziel)); }
	}
	if (zt > fertig) { kasten(0, 208, 320, 240, 0x14101CB0); text(16, 217, LINKS, F_HELL, t(T_ERG_NOCHMAL)); text(160, 217, MITTE, F_HELL, t(T_ERG_WEITER)); text(304, 217, RECHTS, F_HELL, t(T_ERG_ANSEHEN)); }
}
/* Das Band reisst, wenn der dritte Stern sicher weg ist: Nachbar beschaedigt, oder draussen liegt schon mehr, als selbst dann erlaubt waere, wenn der Rest des Hauses drinnen landet. ende: mit dem Ergebnis, dann gilt die genaue Regel */
static void band_pruefen(bool ende)
{
	if (band_ab || (!ab.gefallen && !ab_nachbar_weg())) return; float a_[3], m_[3]; kamera_ort(&zuletzt_k, a_, m_); if (ab_nachbar_weg()) { for (int i = 0; i < ab_bau.nn; i++) { int c = ab_bau.nz[i]; if (!st_zelle(c)) { band_reissen(c % NX + .5f, c / NX % NZ + .5f, a_); break; } } }
	else { s32 o[2]; u32 d, g = ab_schutt(&d, o), n = ab_bau.nh * 16; if (g < n && ab_liegt() < ab_bau.l->ziel) g = n; static int lang; lang = d * 100 > g * LV_DRAUSSEN ? lang + 1 : 0; if (ende ? d > 0 : lang > 3) band_reissen(o[0] / 16.f, o[1] / 16.f, a_); }      /* viermal hintereinander: was gerade darueber hinwegfliegt, zaehlt nicht. Bis das Ziel erreicht ist, zaehlt der Anteil am ganzen Haus, danach wie in der Wertung der am Schutt: so reisst es im Fall und nicht erst hinter dem Ergebnis */
	if (band_ab && !frei && zustand == SPIEL && !ab_nachbar_weg()) melden(T_N64_BAND, F_ROT, 150);
}
static void werten(void)
{
	urteil = ab_urteil(); if (urteil == AB_OFFEN) return;
	wertung_liegt = ab_liegt(); neue_sterne = urteil == AB_NACHBAR ? 0 : lv_sterne(ab_bau.l, wertung_liegt, ab.kosten, ab_nachbar_weg()); neue_punkte = neue_sterne & 1 ? lv_punkte(ab_bau.l, wertung_liegt, ab.kosten, ab_nachbar_weg()) : 0;
	{ u32 d, g = ab_schutt(&d, 0); draussen = g ? (d * 100 + g - 1) / g : 0; }
	if (!ab_band_heil()) { if (neue_sterne & 4) { neue_sterne &= ~4; neue_punkte = neue_punkte > 500 ? neue_punkte - 500 : 0; } band_pruefen(true); }      /* die 500 Punkte gibt es fuer denselben Stern */
	if (neue_sterne & 1) { sp_sterne(merk(), neue_sterne, neue_punkte); musik_neu(MUSIK_GEWONNEN); } else { if (fehl[merk()] < 99) fehl[merk()]++; musik_neu(MUSIK_VERLOREN); }
	pruef_abdruck = ab_abdruck(); TAT("%lu E %u %d %d\n", ab.tick, pruef_abdruck, wertung_liegt, neue_sterne); if (pruef_schreiben) debugf("ENDE %u\n", vi_nr - vi_los); gehe(ERGEBNIS);
}
/* Das Ergebnis steht, sobald nichts Grosses mehr faellt. Knirscht der Haufen danach noch weiter zusammen, zaehlt auch das: die Punkte steigen nach, bis alles ruht */
static void nachwerten(void)
{
	if (!(neue_sterne & 1)) return; int l = ab_liegt(); if (l <= wertung_liegt) return;
	int p = lv_punkte(ab_bau.l, l, ab.kosten, ab_nachbar_weg()); if (!ab_nachbar_weg() && !(neue_sterne & 4)) p = p > 500 ? p - 500 : 0;
	wertung_liegt = l; if (p > neue_punkte) { neue_punkte = p; if (merk() < MERK_PLAETZE && p > stand.best[merk()]) stand.best[merk()] = p; }
}

/* ---- Zu Fuss: alles Weitere in zufuss.c ---- */
static bool fuss_bild(kamera_t *k, int bild)
{
	fuss.pad = &pad; fuss.n = probe_n; for (int i = 0; i < probe_n; i++) { fuss.h[i] = proben[i].halten; fuss.sx[i] = proben[i].sx; fuss.sy[i] = proben[i].sy; }
	fuss.vis = vis; fuss.bild = bild; fuss.last_max = last_max; fuss.liegt = liegt; fuss.wackeln = an_wackeln; if (zf_bild(&fuss, k)) return fuss.laeuft;
	platz = fuss.naechstes; sp_wahl(); *k = kam; return false;
}
int main(void)
{
	debug_init_isviewer(); dfs_init(DFS_DEFAULT_LOCATION);
	display_init(RESOLUTION_320x240, DEPTH_16_BPP, BILDER, GAMMA_NONE, FILTERS_RESAMPLE_ANTIALIAS_DEDITHER);
	register_VI_handler(vi_zaehlen);
	rdpq_init(); joypad_init(); pad_bereit = true; t3d_init((T3DInitParams){}); tpx_init((TPXInitParams){}); klang_start();
	licht_anlegen(); teilchen_leeren(); bild_anlegen();
	stand_anwenden(speicher_lesen()); modus = &modus_frei; laden(0); while (!ab_einschwingen(20)) klang_takt(vi_nr); ab_neustart(); eingeschwungen = true; musik(MUSIK_TITEL);
	int guthaben = 0; unsigned vi_alt = vi_nr; kamera_t k = kam; bool gluehte = false, licht_faellig = false; int netz_stand = 0, takt20 = 0;
	for (int bild = 0;; bild++) {
		vis = vi_nr - vi_alt; vi_alt = vi_nr; if (vis < 2) vis = 2; if (vis > 5) vis = 5;
		netz_aufraeumen(bild); rueckrufe_bild(); anzeige_leeren();
		MESS_AN(ton); klang_takt(vi_nr); MESS_AUS(ton);
		MESS_AN(arbeit); MESS_AN(spiel);
		tasten_lesen(&k); zt += vis; int kreuz = -1, licht_alt = licht_modus; bool laeuft = false;
		MESS_AN(anzeige);
		switch (zustand) {
		case TITEL:
			kam.winkel = -.55f + .16f * fm_sinf(bild * .006f); kam.neigung = .13f; if (frage && !pruef_ohne_frage) { k = kam; k.my += 2; sprache_fragen(); break; } frage = false;
			laeuft = start_weg; licht_modus = !start_weg && zt % 420 > 270; k = kam; k.my += 2; schriftzug(start_weg ? zt : 0);
			if (!start_weg) { text(160, 214, MITTE, F_HELL, t(T_TITEL_LEER)); if (zt % 64 < 44) text(160, 194, MITTE, F_GELB, t(T_TITEL_START)); if (pad.neu & (TSTART | TA)) { start_weg = true; zt = 0; ton(TON_MENUE_OK); licht_modus = 0; } }
			else { int a = zt - vis; if (a < 14 && zt >= 14) ab_sprengen(ST_IDX(5, 1, 2), 5, 300); if (a < 24 && zt >= 24) ab_sprengen(ST_IDX(10, 1, 2), 5, 300); if (zt > 190) gehe(MENUE); }
			break;
		case MENUE: laeuft = true; kam.winkel += .0012f * vis; k = kam; menue(); break;
		case OPTIONEN: laeuft = true; kam.winkel += .0012f * vis; k = kam; optionen(); break;
		case WAHL: if (licht_modus) licht_modus = 0; wahl(); if (zustand == WAHL) { kam.winkel += .0035f * vis; k = kam; k.abstand += 3; wahl_blick(&k); } else k = kam; kamera_frei(&k); break;
		case AUFTAKT: k = kam; auftakt(); licht_alt = licht_modus; break;
		case SPIEL:
			laeuft = true; licht_modus = (pad.halten & TR) != 0; k = modus->kamera ? modus->kamera() : spielkamera(); if (!modus->kamera) kamera_frei(&k); if (modus->tasten) modus->tasten(&k); else spielen(&k); kreuz = ab.lupe || regie.mix > .5f || nur_schauen || (sh_an && sh_laeuft) ? -1 : (int)zx;
			/* Start: kurz = Pause beim Loslassen, 0,5 s halten = nochmal */
			if (pad.halten & TSTART) { if (start_h >= 0 && (start_h += vis) >= 30) { start_h = -1; nochmal(); break; } } else { if (pad.los & TSTART && (start_h > 0 || pad.neu & TSTART)) { ton(TON_MENUE_OK); gehe(PAUSE); } start_h = 0; }
			if (zustand == SPIEL) { if (modus->werten) { if (modus->werten()) gehe(ERGEBNIS); } else if (!frei) werten(); }
			if (ab.lupe || regie.mix > .5f) { int h = (regie.mix > .5f ? 1 : regie.mix * 2) * 22; if (h < 4) h = 4; kasten(0, 0, 320, h, 0x000000FF); kasten(0, 240 - h, 320, 240, 0x000000FF); if (meldung_zeit && h > 19 && (meldung == T_N64_BAND || meldung == T_MEL_NACHBAR)) text(160, 221, MITTE, F_ROT, t(meldung)); }
			else if (!modus->zeichnen) hud(&k);
			if (modus->zeichnen && zustand == SPIEL) modus->zeichnen(&k);
			if (!frei && zustand == SPIEL && ab.gefallen && ab.ruhig > 60 && !meldung_zeit && neustart_bei != ab.kosten) { neustart_bei = ab.kosten; melden(T_MEL_NEUSTART, F_GELB, 180); }      /* einmal nach jedem Zug, nicht dauernd: es geht ja weiter */
			break;
		case PAUSE: k = modus->kamera ? modus->kamera() : spielkamera(); if (!modus->kamera) kamera_frei(&k); pause(); if (zustand == PAUSE) { start_h = 0; } else start_h = -1; break;
		case ERGEBNIS: laeuft = true; k = kam; { kamera_t s = spielkamera(); k = s; } kamera_frei(&k); if (modus->ergebnis) modus->ergebnis(); else ergebnis(); break;
		case FUSS: laeuft = fuss_bild(&k, bild); if (zustand == FUSS) kreuz = fuss.kreuz; break;
		}
		if (blende) { kasten(0, 0, 320, 240, blende); blende = blende > 14 * vis ? blende - 14 * vis : 0; }
		MESS_AUS(anzeige);
		/* Spielkern: 30 Ticks je Sekunde Spielzeit, in der Zeitlupe 15. Hoechstens zwei je Bild, bei schweren Ticks (ueber 10 ms) einer: dann laeuft das Spiel lieber langsamer als ruckelnd */
		/* Gewicht: kurzer Halt, wenn es losgeht, halbes Tempo bis zum ersten schweren Aufschlag, dort noch ein Halt, danach kurz Zeitlupe. Alles nur Anzeige, der Kern merkt davon nichts */
		static int fall, fall_seit, nachlupe, wisch_pause; if (!ab.gefallen || alles_neu) fall = nachlupe = 0; if (alles_neu) wisch = naeher = 0;
		if (ab.gefallen == 2 && !fall) { fall = 1; fall_seit = ab.tick; stillstand = 3; beben += .3f; ruck = 4; }
		if (fall && einschlag > (fall == 1 ? .30f : .55f) && ab.tick > wisch_pause) { stillstand = fall == 1 ? 2 : 1; nachlupe = fall == 1 ? 14 : 6; fall = 2; wisch = einschlag > .6f ? 1 : .4f + einschlag; naeher = wisch; beben = 1; wisch_pause = ab.tick + 24; }
		if (alles_neu) wisch_pause = 0;
		if (zustand == FUSS) { zf_einschlag(einschlag, einschlag_ort); if (zf_ich()) { stillstand = 0; naeher = 0; } }
		einschlag = 0; if (stillstand <= 0) { wisch *= .72f; naeher *= .86f; }
		int schritte = 0, preis = ab.lupe || nachlupe > 0 || (fall == 1 && ab.tick - fall_seit < 50) ? 4 : 2; if (sh_an) preis = schaden_tempo(preis); if (zustand == FUSS) preis = zf_preis(preis); if (alles_neu) guthaben = 0;
		if (laeuft && stillstand <= 0 && !alles_neu && !stueck_wartet(-1)) { guthaben += vis;      /* auch im Warten auf den Fall: das Knarren davor ist die Spannung, es wird nicht verkuerzt */
			if (guthaben > 2 * preis + 1) guthaben = 2 * preis + 1; int hoechstens = mess_kern.letzte > TICKS_FROM_MS(zustand == FUSS ? 7 : 10) || (sh_an && schaden_schwer(mess_kern.letzte)) ? 1 : 2; while (guthaben >= preis && schritte < hoechstens) { guthaben -= preis; schritte++; } }
		if (stillstand > 0) stillstand--;
		klang_winkel = k.winkel; klang_mitte[0] = k.mx; klang_mitte[1] = k.my; klang_mitte[2] = k.mz;
		for (int i = 0; i < schritte; i++) { MESS_AN(kern); ab_tick(); MESS_AUS(kern); MESS_AN(schmuck); if (nachlupe > 0) nachlupe--; haus_arbeitet(); haus_schwingen(); stuecke_staub(); MESS_AUS(schmuck); klang_tick(); nach_tick(); if (modus->tick && zustand == SPIEL) modus->tick(); if (zustand == FUSS) zf_tick(last_max); }
		if (guthaben > preis + 1) guthaben = preis + 1;
		zwischen = (guthaben + 1.f) / preis; if (zwischen > 1 || !laeuft) zwischen = 1;
		if (!(bild & 3)) { liegt = ab_liegt(); if (!stern_an && !frei && zustand == SPIEL && liegt >= ab_bau.l->ziel) { stern_an = true; ton(TON_STERN); } int l = 0; if (!(bild & 15)) { for (int c = 0; c < ab_bau.nh; c++) { int q = st_zelle(ab_bau.hz[c]) ? st_last(ab_bau.hz[c]) : 0; if (q > l) l = q; } if (l > 122 && zustand == SPIEL && geschossen && ab.gefallen < 2 && !meldung_zeit) melden(T_MEL_KNARRT, F_GELB, 70); last_max = l; } }
		MESS_AN(knall); knall_nachholen(); MESS_AUS(knall); if (!schritte) stuecke_warteschlange();      /* nie im selben Bild wie der Bruch */
		bool neu = alles_neu;
		if (neu) { alles_neu = false; rspq_wait(); stuecke_leeren(); eisen_leeren(); teilchen_leeren(); { static const LvLevel *war; static int war_frei; if (war != ab_bau.l || war_frei != ab.frei) { war = ab_bau.l; war_frei = ab.frei; netz_leeren(bild); stahl_bild_weg(); wi_weg(); innen_weg(); schaden_bild_weg(); } } welt_bauen(); innen_bauen(); stahl_bild_neu(); memset(schein1, 0, sizeof schein1); memset(schein2, 0, sizeof schein2); blitz = 0; klang_takt(vi_nr); }
		{ bool ja = false; for (int i = 0; i < 8; i++) ja |= brand[i].rest > 0; if (gluehte && !ja) { memset(schein1, 0, sizeof schein1); memset(schein2, 0, sizeof schein2); licht_noetig = true; } gluehte = ja; }
		MESS_AN(pflege); stuecke_pflegen(); MESS_AUS(pflege);
		if (zustand != SPIEL) stahl_werkzeug = 0; stahl_bewegen(schritte); teilchen_rechnen(bild % BILDER, schritte);
		if (!(bild & 7)) klang_schleifen(nwolken, lv_feuer.n + (stahl_glut() ? 4 : 0), zustand >= SPIEL);
		if (zustand == SPIEL && geschossen && !frei && !ab.gefallen && ab.ruhig > 150 && !lv_feuer.n) { geschossen = false; musik(MUSIK_PLANUNG); }      /* fuenf Sekunden nichts passiert: die Planung geht weiter, der naechste Schlag blendet wieder aus */
		{ static bool ruettelt; bool r = an_ruettler && (beben > .45f || ruck > 0) && laeuft; if (ruck > 0) ruck--; if (r != ruettelt) { joypad_set_rumble_active(JOYPAD_PORT_1, ruettelt = r); if (modus->nr == MO_ZUZWEIT) joypad_set_rumble_active(JOYPAD_PORT_2, r); } }
		MESS_AUS(spiel);
		if (beben > 1) beben = 1;
		if (laeuft && last_max > 122 && geschossen && ab.gefallen < 2 && beben < .09f) beben = .05f + .04f * fm_sinf(bild * .13f);      /* es arbeitet: leises Zittern, bis es faellt */
		if (beben > .02f && an_wackeln && !(zustand == FUSS && zf_ich())) { k.mx += fm_sinf(bild * 2.3f) * beben * .22f; k.my += fm_sinf(bild * 3.1f + 1) * beben * .30f; }
		float a[3], m[3]; kamera_ort(&k, a, m); if (zustand == FUSS) zf_sicht(a);
		/* Netz sofort, Licht ab dem naechsten Bild in Scheiben und nie zusammen mit einem schweren Netz */
		 MESS_AN(netz); netz_rechnen(a, neu); MESS_AUS(netz);
		if (licht_alt != licht_modus) licht_blende();
		if (neu) klang_takt(vi_nr);
		if (neu || licht_faellig) { if (neu || (mess_netz.letzte < TICKS_FROM_MS(6) && (bild & 1 || mess_kern.letzte < TICKS_FROM_MS(9)))) { MESS_AN(licht); if (licht_rechnen(neu)) licht_faellig = false; MESS_AUS(licht); } if (neu) netz_stand = bloecke_jetzt; }
		else if (bloecke_jetzt != netz_stand || licht_noetig) { licht_faellig = true; licht_noetig = false; netz_stand = bloecke_jetzt; }
		MESS_AN(mischen); licht_blende_schritt(); MESS_AUS(mischen);
		data_cache_writeback_invalidate_all();
		/* 30 Bilder je Sekunde, auch im Einsturz. Nur wenn kurz hintereinander zwei Bilder zu spaet kommen, laeuft es zwanzig Bilder lang gleichmaessig mit 20 statt zu stottern */
		static int spaet; if (takt20) { takt20--; spaet = 0; } else { spaet = vis > 2 ? spaet + 10 : spaet ? spaet - 1 : 0; if (spaet > 14 && !sh_an) takt20 = 20; }
		MESS_AUS(arbeit); static uint32_t mal[11]; extern mess_t mess_liste; mess_t *const M[11] = {&mess_kern, &mess_netz, &mess_licht, &mess_pflege, &mess_stueckbau, &mess_teilchen, &mess_anzeige, &mess_schmuck, &mess_knall, &mess_mischen, &mess_liste};      /* Protokoll: woran ein langes Bild lag */
		if (pruef_schreiben && mess_arbeit.letzte > TICKS_FROM_MS(33) && zustand >= SPIEL) { debugf("LANG %d t%lu %d:", bild, ab.tick, (int)(mess_arbeit.letzte / TICKS_FROM_MS(1))); static const char *const N[11] = {"kern", "netz", "licht", "pflege", "bau", "teil", "anz", "schmuck", "knall", "mischen", "zeichnen davor"}; for (int i = 0; i < 11; i++) if (M[i]->anzahl != mal[i]) debugf(" %s %d", N[i], (int)(M[i]->letzte / TICKS_FROM_MS(1))); debugf("\n"); }
		for (int i = 0; i < 11; i++) mal[i] = M[i]->anzahl; takt_warten(takt20 ? 3 : 2);
		bild_zeichnen(&k, bild, bild_rand ? -1 : kreuz, zustand == FUSS ? 120 : zy, blitz);
		if (pruef_neustart_vi < 0) { rspq_wait(); pruef_neustart_vi = vi_nr + pruef_neustart_vi; }
		 blitz = blitz > 60 ? blitz * 2 / 5 : 0;
		if (laeuft && zustand >= SPIEL && !sh_an && !(bild & 7)) { band_pruefen(false); if (zustand == ERGEBNIS && !modus->werten) nachwerten(); }
		band_bewegen(vis); speicher_takt(); nur_schauen = false; pruef_werte(); { extern char *__heap_end; static char *hoch; if (pruef_schreiben && __heap_end > hoch + 4095) { hoch = __heap_end; debugf("HALDE bis %p\n", hoch); } }      /* mit 4 MB muss das unter 803F0000 bleiben, darueber liegt der Stapel */
		pruef_zustand = zustand; pruef_haus = haus; pruef_bild = bild; pruef_tick = ab.tick; pruef_liegt = liegt; pruef_nachbar = ab_nachbar_weg(); pruef_stuecke = ab.stuecke; pruef_wach = wach; pruef_ruht = ab_ruht(); pruef_kosten = ab.kosten; pruef_sterne = neue_sterne; pruef_urteil = urteil; pruef_frei = frei; pruef_fehlversuche = fehl[merk()]; pruef_menue = zeile; pruef_sprache = sprache; pruef_werkzeug = werkzeug; pruef_nladung = ab.nladung; pruef_zx = zx; pruef_zy = zy; pruef_winkel = kam.winkel; pruef_lupe = ab.lupe; pruef_stille = still_max; pruef_band = band_ab;
		if (pruef_bereit != PRUEF_LOS) { vi_los = vi_nr; pruef_bereit = PRUEF_LOS; }
	}
}
