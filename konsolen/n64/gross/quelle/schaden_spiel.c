/* Erklaerung: schaden_spiel.h. Alles hier liest den Kern nur. Einzige Eingriffe: ab_ladung und die Zuendung */
#include "schaden_spiel.h"
#include "schaden_kleid.h"
#include "speicher.h"
#include <stdio.h>
#include <string.h>
extern volatile int pruef_schreiben;
#define TAT(...) do { if (pruef_schreiben) debugf("TAT " __VA_ARGS__); } while (0)
volatile int pruef_sh_geld, pruef_sh_kette, pruef_sh_marken, pruef_sh_ende, pruef_sh_wichtig, pruef_sh_gesehen, pruef_sh_sofort, pruef_sh_geldbild, pruef_sh_knalle, pruef_sh_best, pruef_sh_film, pruef_sh_zeilen; volatile unsigned pruef_sh_abdruck; volatile int pruef_sh_reihe;

enum { FLUEGE = 12, PUNKTE = 24, FILM = 64, HINWEISE = 4 };
static AbLadung alt[AB_LADUNGEN]; static uint8_t nalt, alt_karte; static kamera_t alt_kam; static float alt_x, alt_y;             /* die Ladungen des letzten Versuchs, fuer das schnelle Nochmal */
static bool hinten;      /* Ladung auf die abgewandte Seite: der Spalt zum Kaufhaus ist zu eng fuer das Zielkreuz */
static int stufe, halten, von_selbst, schluss, zeilen, zeile_zeit, urteil_sterne; static bool lief, neubest, gemeldet, wiederholung;
static float zahl;                                                             /* angezeigtes Geld, laeuft dem echten nach */
static struct { float o[3]; uint32_t geld; uint8_t alter, gross; } flug[FLUEGE]; static int flug_n;
static struct { uint32_t geld; float o[3]; } sammel[SH_MAX];
static struct { int text, name; uint32_t geld, f; int zeit; } schrift; static int kette_zeit, lupe;
/* Film: was beim letzten Mal wann geschah. Gleiche Ladungen geben denselben Ablauf, also weiss die Regie beim zweiten Mal vorher Bescheid */
static struct { float o[3]; uint16_t tick; uint8_t w; } film[FILM]; static int film_n; static uint32_t film_von; static bool film_kennt;

/* ---- Hilfen ---- */
static void mitte_von(const ShDing *d, float o[3]) { o[0] = (d->x0 + d->x1 + 1) * .5f; o[1] = (d->y0 + d->y1 + 1) * .5f; o[2] = (d->z0 + d->z1 + 1) * .5f; }
static uint32_t wert_von(int i) { const ShDing *d = &sh_karte->ding[i]; return d->ganz + (uint32_t)d->block * sh_stand[i].da + d->nass; }
/* 1.190.900 € oder €1,190,900. g in 100 Euro. $ ist in schrift.py das Eurozeichen */
static const char *euro(uint32_t g)
{
	static char p[4][20]; static int w; char *b = p[w = (w + 1) & 3], z[14]; int n = snprintf(z, sizeof z, "%lu", (unsigned long)g * 100), j = 0; if (sprache) b[j++] = '$';
	for (int i = 0; i < n; i++) { if (i && (n - i) % 3 == 0) b[j++] = sprache ? ',' : '.'; b[j++] = z[i]; } if (!sprache) { b[j++] = ' '; b[j++] = '$'; } b[j] = 0; return b;
}
static int betrag(int x, int y, int anker, uint32_t f, uint32_t g, bool gross) { const char *b = euro(g); if (gross) text_gross(x, y, anker, f, b); else text(x, y, anker, f, b); return text_breite(b, gross); }
static void streifen(int x0, int x1, int y0, int y1) { kasten(x0, y0, x1, y1, 0x14101CC8); }
static uint32_t kennung(void) { uint32_t h = sh_an; for (int i = 0; i < ab.nladung; i++) h = (h * 31 + ab.ladung[i].zelle) * 31 + ab.ladung[i].stufe; return h; }

/* ---- Regie: folgt der Kette. Punkte mit Gewicht: was gerade Geld kostet, brennende Lunten, grosse fallende Stuecke, bekannter Film ---- */
typedef struct { float o[3], w; int16_t alter, dauer; } punkt_t;
static punkt_t pu[PUNKTE]; static int pu_n;
static struct { float o[3], w, n, a, vo[3], vw, vn, va; float zw, zn; float best, bw, bn; int suche; punkt_t sicht[5]; int nsicht; float fo[3], fa, eilig, hand; } re;
static struct { float o[3]; uint32_t geld; uint8_t rest, sofort; } blick[16]; static int blick_n; static uint32_t geld_alles, geld_bild; static kamera_t letzte;
static void merke(const float o[3], float w, int dauer)
{
	for (int i = 0; i < PUNKTE; i++) if (pu[i].dauer && fabsf(pu[i].o[0] - o[0]) + fabsf(pu[i].o[1] - o[1]) + fabsf(pu[i].o[2] - o[2]) < 3.5f) { if (w > pu[i].w) pu[i].w = w; pu[i].alter = 0; if (dauer > pu[i].dauer) pu[i].dauer = dauer; return; }
	int b = pu_n++ % PUNKTE; pu[b] = (punkt_t){{o[0], o[1], o[2]}, w, 0, dauer};
}
static float anteil(const punkt_t *p) { float f = 1 - (float)p->alter / p->dauer; return p->w * (f > .5f ? 1 : f * 2); }
/* Wie ziel_frei, aber mit ganzen Zahlen (16.16) und halben Bloecken als Schritt: die Regie braucht viele Strahlen je Bild */
static bool strahl(const float a[3], const float b[3])
{
	int p[3], d[3]; float l = 0, f; for (int i = 0; i < 3; i++) l += (b[i] - a[i]) * (b[i] - a[i]); int n = sqrtf(l) * 2; if (n < 2) return true; f = 65536.f / n;
	for (int i = 0; i < 3; i++) { p[i] = a[i] * 65536; d[i] = (b[i] - a[i]) * f; }
	for (int i = 1; i < n; i++) { p[0] += d[0]; p[1] += d[1]; p[2] += d[2]; unsigned x = p[0] >> 16, y = p[1] >> 16, z = p[2] >> 16; if (x < NX && y < NY && z < NZ && block[I(x, y, z)]) return false; }
	return true;
}
/* Sicht auf einen Punkt; die letzten anderthalb Bloecke davor zaehlen nicht, dort steht das Ding selbst */
static bool offen(const float a[3], const float o[3]) { float d[3], l = 0; for (int i = 0; i < 3; i++) { d[i] = a[i] - o[i]; l += d[i] * d[i]; } l = sqrtf(l); if (l < 4) return true; float b[3]; for (int i = 0; i < 3; i++) b[i] = o[i] + d[i] * 1.8f / l; if (b[1] < .4f) b[1] = .4f; return strahl(a, b); }
static bool im_bild(const kamera_t *k, const float o[3]) { float x, y; return ziel_punkt(k, o, &x, &y) && x > 8 && x < 312 && y > 14 && y < 214; }
static bool zu_sehen(const kamera_t *k, const float o[3]) { float a[3], m[3], h[3] = {o[0], o[1] + 1.6f, o[2]}; if (!im_bild(k, o)) return false; kamera_ort(k, a, m); return offen(a, o) || offen(a, h); }
static void frei_stellen(kamera_t *k)      /* nie im Mauerwerk: weiter weg, bis ringsum Luft ist */
{
	for (int i = 0; i < 24; i++) {
		float a[3], m[3]; kamera_ort(k, a, m); bool gut = true; if (a[0] < -1.8f || a[0] > NX + 1.8f || a[1] > NY + 1.2f || a[2] < -1.8f || a[2] > NZ + 1.8f) return;
		for (int j = 0; j < 27 && gut; j++) { int x = (int)floorf(a[0] + (j % 3 - 1) * 1.8f), y = (int)floorf(a[1] + (j / 3 % 3 - 1) * 1.2f), z = (int)floorf(a[2] + (j / 9 - 1) * 1.8f); if ((unsigned)x < NX && (unsigned)y < NY && (unsigned)z < NZ && block[I(x, y, z)]) gut = false; }
		if (gut) return; k->abstand += .8f;
	}
}
static void regie_beginnen(void)
{
	kamera_t *k = sp_kamera(); float t[3] = {0}; memset(&re, 0, sizeof re); memset(pu, 0, sizeof pu); pu_n = blick_n = 0; geld_alles = geld_bild = 0; memset(blick, 0, sizeof blick);
	re.o[0] = k->mx; re.o[1] = k->my; re.o[2] = k->mz; re.w = re.zw = re.bw = k->winkel; re.n = re.zn = re.bn = k->neigung; re.a = k->abstand; letzte = *k;
	for (int i = 0; i < ab.nladung; i++) { int c = ab.ladung[i].zelle; float o[3] = {c % NX + .5f, c / ST_LAGE + 1.5f, c / NX % NZ + .5f}; merke(o, 6, 40 + ab.ladung[i].zeit); }
	for (int i = 0; i < sh_karte->n; i++) if (sh_karte->ding[i].art == SH_ZIEL) { mitte_von(&sh_karte->ding[i], t); t[1] = 5; pu[PUNKTE - 1] = (punkt_t){{t[0], t[1], t[2]}, 3, 0, 30000}; break; }
}
/* je Tick: Punkte altern, Stuecke und Lunten vorausschauend dazu */
static void regie_tick(void)
{
	for (int i = 0; i < PUNKTE; i++) if (pu[i].dauer && ++pu[i].alter >= pu[i].dauer) pu[i].dauer = 0;
	if (ab.gefallen && pu[PUNKTE - 1].dauer > 29000) { pu[PUNKTE - 1].dauer = 100; pu[PUNKTE - 1].alter = 0; }
	uint32_t j = sh_uhr(); if (film_kennt) for (int i = 0; i < film_n; i++) if (film[i].tick > j && film[i].tick <= j + 28) merke(film[i].o, film[i].w, 40);
	re.eilig = re.eilig > .02f ? re.eilig * .96f : 0; int n = sh_naechster(); if (n >= 0) { float o[3]; mitte_von(&sh_karte->ding[n], o); merke(o, 14, 44); if (re.eilig < .5f) re.suche = 0; re.eilig = 1; }
	if (ab.gefallen && j % 6 == 0) for (int i = 0; i < sh_karte->n; i++) { const ShDing *d = &sh_karte->ding[i]; if ((d->art == SH_GAS || d->art == SH_ROT) && !sh_stand[i].ganz) { float o[3]; mitte_von(d, o); merke(o, n >= 0 ? 7 : 2, 20); } }      /* was noch hochgehen kann, gleich mit ins Bild: die Kette ist schneller als die Kamera */
	for (int i = 0; i < 16; i++) if (blick[i].rest) { bool s = zu_sehen(&letzte, blick[i].o); if (s) { pruef_sh_gesehen++; blick[i].rest = 0; } else if (!--blick[i].rest && pruef_schreiben) debugf("VERPASST t%lu %d/%d/%d %s\n", sh_uhr(), (int)blick[i].o[0], (int)blick[i].o[1], (int)blick[i].o[2], im_bild(&letzte, blick[i].o) ? "verdeckt" : "ausserhalb"); }
}
/* Ziel der Kamera aus allen Punkten */
static void regie_ziel(void)
{
	punkt_t l[PUNKTE + 12]; int n = 0; for (int i = 0; i < PUNKTE; i++) if (pu[i].dauer) { l[n] = pu[i]; l[n++].w = anteil(&pu[i]); }
	for (int i = 0; i < KOE_KOERPER && n < PUNKTE + 12; i++) {
		const KoeKoerper *q = koe_koerper(i); if (q->zustand != KOE_WACHT || q->n < 10) continue; float v = fabsf(q->v[0]) + fabsf(q->v[1]) + fabsf(q->v[2]); if (v < 5000) continue;
		float w = q->n / 22.f; if (w > 6) w = 6; for (int j = 0; j < 3; j++) l[n].o[j] = (q->pos[j] + q->v[j] * 8.f) / 65536; if (l[n].o[1] < 1) l[n].o[1] = 1; if (l[n].o[0] < -6) l[n].o[0] = -6; if (l[n].o[0] > 30) l[n].o[0] = 30; if (l[n].o[2] < -6) l[n].o[2] = -6; if (l[n].o[2] > 30) l[n].o[2] = 30; l[n++].w = w;
	}
	if (!n) return; float s = 0, f[3] = {0}, r = 0; for (int i = 0; i < n; i++) { s += l[i].w; for (int j = 0; j < 3; j++) f[j] += l[i].o[j] * l[i].w; } if (s < .05f) return; for (int j = 0; j < 3; j++) f[j] /= s;
	for (int i = 0; i < n; i++) { float d = 0; for (int j = 0; j < 3; j++) d += (l[i].o[j] - f[j]) * (l[i].o[j] - f[j]); r += d * l[i].w; } r = sqrtf(r / s);
	for (int j = 0; j < 3; j++) re.fo[j] = f[j]; if (re.fo[1] > 9) re.fo[1] = 9; re.fa = 20.5f + r * 2.1f; if (re.fa > 34) re.fa = 34;
	re.nsicht = 0; for (int k = 0; k < 5; k++) { int b = -1; for (int i = 0; i < n; i++) if (l[i].w > .3f && (b < 0 || l[i].w > l[b].w)) b = i; if (b < 0) break; re.sicht[re.nsicht++] = l[b]; l[b].w = 0; }
}
/* Blickrichtung: 15 Winkel mal 3 Neigungen um den jetzigen Blick, je Bild zwei. Es gewinnt, wer die schwersten Punkte unverdeckt sieht, mit moeglichst wenig Drehung */
static void regie_suchen(void)
{
	static const float N[3] = {.20f, .46f, .86f}; for (int e = 0; e < (re.eilig > .5f ? 4 : 2); e++) {
		if (!re.suche) re.best = -1e9f; int i = re.suche / 3, d = (i + 1) / 2 * (i & 1 ? 1 : -1); float w = re.w + d * .24f, n = N[re.suche % 3], g = -fabsf(d * .24f) * 2.4f - (n > .8f ? 1.6f : n < .3f ? .3f : 0) - fabsf(n - re.zn) * 1.5f - fabsf(w - re.zw) * 1.2f;
		kamera_t k = {w, n, re.fa, re.fo[0], re.fo[1], re.fo[2]}; float a[3], m[3]; frei_stellen(&k); g -= (k.abstand - re.fa) * .5f; kamera_ort(&k, a, m);
		for (int j = 0; j < re.nsicht; j++) { if (!im_bild(&k, re.sicht[j].o)) g -= re.sicht[j].w * .5f; else if (offen(a, re.sicht[j].o)) g += re.sicht[j].w; }
		/* Freie Mitte: steht auf der vorderen Haelfte des Weges ein Haus im Bild, sieht man vor allem dessen Dach */
		float rx = -(a[2] - re.fo[2]), rz = a[0] - re.fo[0], rl = 4.5f / (sqrtf(rx * rx + rz * rz) + .1f); for (int j = 0; j < 4; j++) { float s = j < 3 ? (j - 1) * rl : 0, b[3] = {(a[0] + re.fo[0]) * .5f + rx * s, (a[1] + re.fo[1]) * .5f - (j == 3 ? 3 : 0), (a[2] + re.fo[2]) * .5f + rz * s}; if (b[1] < .4f) b[1] = .4f; if (!strahl(a, b)) g -= 3.5f; }
		if (g > re.best) { re.best = g; re.bw = w; re.bn = n; }
		if (++re.suche >= 45) { re.suche = 0; re.zw = re.bw; re.zn = re.bn; }
	}
}
static void feder(float *x, float *v, float ziel, float k, float f) { *v += ((ziel - *x) * k * k - 2 * k * *v) * f; *x += *v * f; }      /* kritisch gedaempft: weich an, weich aus */
static kamera_t regie(void)
{
	float f = sp_vis() * .5f; if (f > 2) f = 2; regie_ziel(); regie_suchen(); float s = .075f + .07f * re.eilig;
	for (int j = 0; j < 3; j++) feder(&re.o[j], &re.vo[j], re.fo[j], s, f);
	feder(&re.a, &re.va, re.fa, s * .8f, f); feder(&re.w, &re.vw, re.zw, s * .62f, f); feder(&re.n, &re.vn, re.zn, s * .62f, f);
	pad_t *p = sp_pad(); if (sp_zustand() == SPIEL) { if (p->halten & CL) re.hand -= .035f * f; if (p->halten & CR) re.hand += .035f * f; }
	kamera_t k = {re.w + re.hand, re.n, re.a, re.o[0], re.o[1], re.o[2]}; frei_stellen(&k); return letzte = k;
}
static kamera_t kamera(void) { if (sh_laeuft) return regie(); kamera_t k = *sp_kamera(); frei_stellen(&k); return k; }

/* ---- Beginn und Zuendung ---- */
static void legen(int c, int seite, int st) { TAT("%lu L %d %d %d\n", ab.tick, c, seite, st); ab_ladung(c, seite, st); }
static void beginnen(const platz_t *p)
{
	(void)p; sp_werkzeug_setzen(LV_LADUNG); stufe = 1; halten = schluss = zeilen = zeile_zeit = lupe = kette_zeit = 0; lief = neubest = gemeldet = false; zahl = 0; memset(flug, 0, sizeof flug); memset(sammel, 0, sizeof sammel); schrift.zeit = 0;
	if (alt_karte == sh_an && nalt) { *sp_kamera() = alt_kam; sp_zeiger_setzen(alt_x, alt_y); }
	if (alt_karte == sh_an) for (int i = 0; i < nalt; i++) legen(alt[i].zelle, alt[i].seite, alt[i].stufe);      /* die letzten Ladungen kleben schon wieder */
	von_selbst = wiederholung ? 40 : 0; pruef_sh_wichtig = pruef_sh_gesehen = pruef_sh_sofort = pruef_sh_ende = pruef_sh_marken = pruef_sh_geldbild = pruef_sh_zeilen = 0; pruef_sh_film = wiederholung;
}
static void gezuendet(void)      /* erstes Bild nach der Zuendung */
{
	lief = true; memcpy(alt, ab.ladung, sizeof alt); nalt = ab.nladung; alt_karte = sh_an; alt_kam = *sp_kamera(); sp_zeiger(&alt_x, &alt_y); uint32_t k = kennung(); film_kennt = film_n && film_von == k; if (!film_kennt) { film_von = k; film_n = 0; } regie_beginnen();
}
/* Zelle, die eine Ladung jetzt bekaeme: die getroffene oder die gegenueber, am anderen Ende des Sprengziels */
static bool gemeint(const treffer_t *z, int o[3], int *seite)
{
	static const int8_t R[6][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0}}; if (z->art != 1) return false; for (int i = 0; i < 3; i++) o[i] = z->z[i]; *seite = z->seite; if (!hinten || !sh_erlaubt(ST_IDX(o[0], o[1], o[2])) || z->seite >= ST_UNTEN) return true;
	const int8_t *r = R[z->seite ^ 1]; int p[3] = {o[0], o[1], o[2]}; for (int i = 0; i < 12; i++) { for (int j = 0; j < 3; j++) p[j] += r[j]; if ((unsigned)p[0] >= NX || (unsigned)p[2] >= NZ) break; if (sh_erlaubt(ST_IDX(p[0], p[1], p[2]))) for (int j = 0; j < 3; j++) o[j] = p[j]; } *seite = z->seite ^ 1; return true;
}
static uint8_t darf(int w, const treffer_t *z)
{
	int o[3], seite; if (gemeint(z, o, &seite)) { treffer_t *q = sp_ziel(); for (int i = 0; i < 3; i++) q->z[i] = o[i]; q->seite = seite; }
	(void)w; if (z->art != 1) return 1; u16 c = ST_IDX(z->z[0], z->z[1], z->z[2]); for (int i = 0; i < ab.nladung; i++) if (ab.ladung[i].zelle == c) return 1;
	if (!sh_erlaubt(c)) { sp_ton(TON_MENUE_WAHL); sp_melden(T_SH_NURDORT, F_ROT, 60); return 0; } if (!ab_rest(LV_LADUNG)) { sp_ton(TON_MENUE_WAHL); sp_melden(T_SH_LEER, F_ROT, 60); return 0; } return 1;
}
/* Nur Pruefung: pruef_sh_reihe zufaellige Plaene ohne Bild durchrechnen, Ergebnis ins Protokoll. mac.sh nach vergleicht mit dem Mac */
static void reihe(void)
{
	for (; pruef_sh_reihe > 0; pruef_sh_reihe--) {
		ab_neustart(); TAT("0 R\n"); int n = 1 + zufall() % sh_karte->ladungen; for (int i = 0; i < n; i++) { int c; do c = zufall() % (11 * ST_LAGE); while (!sh_erlaubt(c)); int st = 1 + zufall() % 4; bool da = false; for (int j = 0; j < ab.nladung; j++) da |= ab.ladung[j].zelle == c; if (!da) legen(c, 0, st); }
		ab_zuenden(); TAT("0 Z\n"); ShEreignis e; while (!sh_ende) { ab_tick(); while (sh_ereignis(&e)) {} } TAT("%lu G %lu %u %d\n", ab.tick, sh_summe(), (unsigned)ab_abdruck(), sh_kette);
	}
	debugf("ENDE_REIHE\n"); sp_nochmal();
}
static void tasten(const kamera_t *k)
{
	pad_t *p = sp_pad(); if (pruef_sh_reihe > 0 && !sh_laeuft) { reihe(); return; }
	if (sh_laeuft) { zeiger3d.an = false; if (p->neu & TB) { wiederholung = false; sp_ton(TON_MENUE_OK); sp_nochmal(); } return; }
	if (von_selbst) { zeiger3d.an = false; von_selbst -= sp_vis(); if (von_selbst <= 0) { von_selbst = 0; sp_zuenden(); if (sh_laeuft) gezuendet(); } return; }
	wiederholung = false; if (p->neu & TB) { if (ab.nladung) { AbLadung q = ab.ladung[ab.nladung - 1]; legen(q.zelle, q.seite, q.stufe); sp_ton(TON_MENUE_OK); } else sp_ton(TON_MENUE_WAHL); }
	if (p->neu & CO) stufe = stufe % 4 + 1;
	if (p->neu & CU) { hinten = !hinten; sp_ton(TON_MENUE_WAHL); }
	p->neu &= ~(TB | CU); halten = p->halten & TZ && ab.nladung ? halten + sp_vis() : 0; sp_spielen(k); if (hinten) zeiger3d.werkzeug = 255; if (sh_laeuft && !lief) gezuendet();      /* hinten: nur der Rahmen, die Ladung selbst zeichnet planen() */
}

/* ---- Ereignisse ---- */
static void anschreiben(int text_, int name, uint32_t geld, uint32_t f, int zeit, bool vor) { if (schrift.zeit > 20 && !vor && geld < schrift.geld) return; schrift.text = text_; schrift.name = name; schrift.geld = geld; schrift.f = f; schrift.zeit = zeit; }
static void fliegen(const float o[3], uint32_t g, bool gross) { int b = flug_n++ % FLUEGE; for (int i = 0; i < 3; i++) flug[b].o[i] = o[i]; flug[b].geld = g; flug[b].alter = 1; flug[b].gross = gross; }
static void wichtig(const float o[3], uint32_t geld, int w)
{
	pruef_sh_wichtig++; bool s = zu_sehen(&letzte, o); if (pruef_schreiben) debugf("WICHTIG t%lu %d/%d/%d gew %d: %s%s\n", sh_uhr(), (int)o[0], (int)o[1], (int)o[2], w, s ? "gesehen" : im_bild(&letzte, o) ? "verdeckt" : "ausserhalb", film_kennt ? " (Film)" : ""); if (s) { pruef_sh_sofort++; pruef_sh_gesehen++; } else { static int n; int b = n++ & 15; memcpy(blick[b].o, o, 12); blick[b].rest = 15; }
	if (!film_kennt && film_n < FILM) { memcpy(film[film_n].o, o, 12); film[film_n].tick = sh_uhr(); film[film_n++].w = w; }
}
static void tick(void)
{
	if (!sh_laeuft) return; if (!lief) gezuendet(); static uint8_t kette; if (sh_uhr() <= 1) kette = 0; ShEreignis e; if (lupe > 0) lupe--;
	while (sh_ereignis(&e)) {
		const ShDing *d = &sh_karte->ding[e.ding]; float o[3], m[3]; o[0] = e.zelle % NX + .5f; o[1] = e.zelle / ST_LAGE + .5f; o[2] = e.zelle / NX % NZ + .5f; mitte_von(d, m); schaden_bild_takt(e.ding, e.art);
		if (e.geld) { geld_alles += e.geld; if (im_bild(&letzte, o)) geld_bild += e.geld; }
		switch (e.art) {
		case SE_GELD: { float a = sammel[e.ding].geld, s = a + e.geld; for (int i = 0; i < 3; i++) sammel[e.ding].o[i] = (sammel[e.ding].o[i] * a + o[i] * e.geld) / s; sammel[e.ding].geld += e.geld; float w = .6f + e.geld / 30.f; if (d->art != SH_ZIEL) merke(o, w > 3 ? 3 : w, 45); break; }
		case SE_TOTAL: fliegen(m, e.geld, true); anschreiben(T_SH_TOTAL, d->name, e.geld, F_GELB, 100, e.geld >= 1000); merke(m, 3 + e.geld / 400.f > 9 ? 9 : 3 + e.geld / 400.f, 60); wichtig(m, e.geld, 9); if (e.geld >= 1000) lupe = lupe > 14 ? lupe : 14; sp_ton(TON_STERN); break;
		case SE_LUNTE: anschreiben(T_SH_GAS, d->name, 0, F_ROT, 50, false); merke(m, 14, 50); break;
		case SE_KNALL: anschreiben(T_SH_KNALL, d->name, 0, F_ROT, 60, true); merke(m, 14, 46); wichtig(m, 0, 14); lupe = 16; re.eilig = 1; break;
		case SE_LECK: anschreiben(T_SH_LECK, d->name, 0, 0x8CD0FFFF, 80, true); m[1] = 3; merke(m, 8, 60); wichtig(m, 0, 9); lupe = lupe > 16 ? lupe : 16; break;
		case SE_NASS: fliegen(m, e.geld, true); merke(m, 3, 40); break;
		}
	}
	if (sh_uhr() % 7 == 0) for (int i = 0; i < SH_MAX; i++) if (sammel[i].geld) { fliegen(sammel[i].o, sammel[i].geld, sammel[i].geld >= 200); sammel[i].geld = 0; }
	if (sh_kette > kette) { kette = sh_kette; kette_zeit = 40; } regie_tick(); schaden_bild_tick();
	if (sh_ende && !gemeldet) { gemeldet = true; pruef_sh_abdruck = ab_abdruck(); TAT("%lu G %lu %u %d\n", ab.tick, sh_summe(), pruef_sh_abdruck, sh_kette); if (pruef_schreiben) debugf("ENDE_SH\n"); }
}
int schaden_tempo(int preis) { if (!sh_laeuft || sh_ende) return preis; if (sh_offen() || lupe > 0) return preis > 4 ? preis : 4; return preis; }
/* War einer der letzten acht Bilder rechenschwer? Dann nur ein Tick je Bild: das Spiel laeuft kurz langsamer, statt zu stottern */
bool schaden_schwer(uint32_t kern) { static uint8_t n; if (kern > TICKS_FROM_MS(7)) n = 8; else if (n) n--; return n > 0; }

/* ---- Anzeige ---- */
static uint32_t haus_wert(int i) { uint32_t g = wert_von(i); if (i && sh_karte->ding[i - 1].stoff) g += wert_von(i - 1); return g; }
static void preisschilder(const kamera_t *k)
{
	struct { int x, y, i; float w; } s[SH_MAX]; int n = 0; float a[3], m[3], zx, zy; kamera_ort(k, a, m); sp_zeiger(&zx, &zy); static uint8_t dran; static uint16_t frei_; dran = (dran + 1) % sh_karte->n; { float o[3]; mitte_von(&sh_karte->ding[dran], o); o[1] = sh_karte->ding[dran].y1 + 1.2f; frei_ = (frei_ & ~(1 << dran)) | offen(a, o) << dran; }
	for (int i = 0; i < sh_karte->n; i++) {
		const ShDing *d = &sh_karte->ding[i]; float o[3], x, y; mitte_von(d, o); o[1] = d->y1 + 1.3f; if (d->art == SH_ZIEL || d->stoff || wert_von(i) < 100) continue;      /* Scheiben zaehlen beim Haus mit */
		if (!ziel_punkt(k, o, &x, &y) || x < 20 || x > 300 || y < 34 || y > 186 || !(frei_ >> i & 1)) continue; float w = 0; for (int j = 0; j < 3; j++) w += (o[j] - a[j]) * (o[j] - a[j]); s[n].x = x; s[n].y = y - 12; s[n].i = i; s[n++].w = w;
	}
	for (int i = 1; i < n; i++) for (int j = i; j && s[j].w < s[j - 1].w; j--) { typeof(s[0]) t_ = s[j]; s[j] = s[j - 1]; s[j - 1] = t_; }
	int nah = -1; float best = 34 * 34; for (int i = 0; i < n; i++) { float dx = s[i].x - zx, dy = s[i].y - zy, q = dx * dx + dy * dy * 1.5f; if (q < best) { best = q; nah = i; } }
	for (int i = 0; i < n; i++) for (int r = 0; r < 6; r++) { bool eng = false; for (int j = 0; j < i; j++) if (abs(s[i].x - s[j].x) < 60 && abs(s[i].y - s[j].y) < 13) { s[i].y = s[j].y - 13; eng = true; } if (!eng) break; }
	for (int i = n - 1; i >= 0; i--) {
		if (s[i].y < (sp_meldung_da() ? 62 : 30)) continue; uint32_t g = haus_wert(s[i].i); bool z = i == nah; uint32_t f = g >= 2500 ? 0xFFB030FF : F_GELB; int h = 29; if (z) { const char *q = t(T_SH_N_TURM + sh_karte->ding[s[i].i].name); int b = text_breite(q, false) / 2 + 5; if (b > h) h = b; streifen(s[i].x - b, s[i].x + b, s[i].y - 12, s[i].y - 1); text(s[i].x, s[i].y - 10, MITTE, F_HELL, q); }
		kasten(s[i].x - 29, s[i].y - 1, s[i].x + 29, s[i].y + 11, z ? 0x3A3448F0 : 0x14101CB8); kasten(s[i].x - 29, s[i].y - 1, s[i].x - 27, s[i].y + 11, f); kasten(s[i].x, s[i].y + 11, s[i].x + 1, s[i].y + 17, f); betrag(s[i].x + 1, s[i].y + 1, MITTE, f, g, false);
	}
	/* Sprengziel: Pfeil, solange noch keine Ladung liegt */
	if (!ab.nladung) for (int i = 0; i < sh_karte->n; i++) if (sh_karte->ding[i].art == SH_ZIEL) {
		const ShDing *d = &sh_karte->ding[i]; float o[3], x, y; mitte_von(d, o); o[1] = d->y1 + 1.5f; if (!ziel_punkt(k, o, &x, &y)) break; int v = y - 6 - (sp_zeit() / 8 % 4); if (v < 58) v = 58; if (v < 78 && sp_meldung_da()) break; const char *q = t(T_SH_ZIEL); int b = text_breite(q, false) / 2 + 5; kasten(x - b, v - 14, x + b, v - 1, 0xE03C28FF); text(x, v - 11, MITTE, F_HELL, q); for (int j = 0; j < 6; j++) kasten(x - 6 + j, v - 1 + j, x + 6 - j, v + j, 0xE03C28FF); break; }
}
static uint32_t best(void) { const platz_t *p = platz_nr(&modus_schaden, sp_platz()); return p->merk < MERK_PLAETZE ? stand.best[p->merk] : 0; }
static void planen(const kamera_t *k)
{
	preisschilder(k); uint32_t alles = 0, b = best(); for (int i = 0; i < sh_karte->n; i++) alles += wert_von(i);
	streifen(0, 320, 0, b ? 40 : 27); text(16, 13, LINKS, F_HELL, t(T_SH_WERT)); betrag(20 + text_breite(t(T_SH_WERT), false), 13, LINKS, F_GELB, alles, false);
	int m = sh_marken(b), x = 304; if (m < 3) { x -= betrag(304, 13, RECHTS, F_GELB, sh_karte->marke[m], false) + 18; zeichenbild(BI_STERN, 1, x, 9, ~0u, 1); }      /* naechster Stern */
	if (b) { text(16, 27, LINKS, F_HELL, t(T_SH_BEST)); betrag(20 + text_breite(t(T_SH_BEST), false), 27, LINKS, F_GRUEN, b, false); for (int i = 0; i < 3; i++) zeichenbild(BI_STERN, i < m ? 0 : 1, 258 + i * 16, 24, ~0u, 1); }
	/* Ladungen als Bilder, Tasten */
	int n = sh_karte->ladungen; for (int i = 0; i < n; i++) { int x = 16 + i * 30; bool da = i >= ab.nladung; kasten(x - 1, 197, x + 27, 227, da ? 0x3A3448D0 : 0x14101C70); zeichenbild(BI_WERKZEUG, 2, x + 1, 200, da ? ~0u : 0x605C6880, 1); }
	const treffer_t *z = sp_ziel(); bool auf = false; int o_[3], s_; bool da_ = gemeint(z, o_, &s_) && sh_erlaubt(ST_IDX(o_[0], o_[1], o_[2])); if (da_) for (int i = 0; i < ab.nladung; i++) auf |= ab.ladung[i].zelle == ST_IDX(o_[0], o_[1], o_[2]);
	int y = 217; if (ab.nladung) { text(304, y, RECHTS, F_GELB, t(T_HILF_ZUENDEN)); y -= 13; text(304, y, RECHTS, F_HELL, t(T_SH_WEG)); y -= 13; }
	char q[32]; if (halten <= 0 && (ab_rest(LV_LADUNG) || auf)) { snprintf(q, sizeof q, "\4 %s", tn(T_HUD_STUFE, stufe)); text(304, y, RECHTS, F_HELL, q); y -= 13; text(304, y, RECHTS, hinten ? 0x8CD0FFFF : F_HELL, t(hinten ? T_SH_HINTEN : T_SH_VORN)); y -= 13; text(304, y, RECHTS, F_HELL, t(auf ? T_HILF_NEHMEN : T_HILF_LEGEN)); }
	/* Ziffer auf jeder Ladung */
	float a[3], mm[3]; kamera_ort(k, a, mm); for (int i = 0; i < ab.nladung; i++) { const AbLadung *l = &ab.ladung[i]; float o[3], nn[3], p[3], sx, sy; ziel_flaeche(l->zelle % NX, l->zelle / ST_LAGE, l->zelle / NX % NZ, l->seite, o, nn); for (int j = 0; j < 3; j++) p[j] = o[j] + nn[j] * .45f; if (!ziel_punkt(k, p, &sx, &sy)) continue; bool zu = !ziel_frei(a, p, false); if (zu) kasten(sx - 6, sy - 6, sx + 7, sy + 7, 0x1C3850D0); snprintf(q, sizeof q, "%d", l->stufe); text(sx + 1, sy - 4, MITTE, zu ? 0x8CD0FFFF : F_GELB, q); }      /* verdeckte blau hinterlegt */
	if (hinten && da_ && !auf && ab_rest(LV_LADUNG)) { float o[3], nn[3], sx, sy, zx, zy; ziel_flaeche(o_[0], o_[1], o_[2], s_, o, nn); sp_zeiger(&zx, &zy); if (ziel_punkt(k, o, &sx, &sy)) { for (int i = 1; i < 6; i++) { int x = zx + (sx - zx) * i / 6, v = zy + (sy - zy) * i / 6; kasten(x - 1, v - 1, x + 1, v + 1, 0x8CD0FFFF); } zeichenbild(BI_WERKZEUG, 2, sx - 8, sy - 8, 0xC8E8FFC0, .7f); } }
	if (halten > 0) { int r = 140 - halten * 140 / 18; if (r < 0) r = 0; kasten(89, 157, 231, 163, 0x14101CC0); kasten(90, 159, 90 + r, 161, 0xE8D8A8FF); zeichenbild(BI_STERN, 0, 82 + r, 152, ~0u, 1); text(160, 170, MITTE, F_HELL, t(T_N64_LOSLASSEN)); }
	else if (!ab.nladung && sp_zeit() < 420) { const char *s = t(T_SH_LEGE); int br = text_breite(s, false) / 2 + 9; kasten(160 - br, 172, 160 + br, 188, 0x14101CC8); kasten(160 - br, 172, 163 - br, 188, 0xF4BE28FF); text(162, 176, MITTE, F_GELB, s); }
	sp_meldung_zeichnen();
}
static void zaehler(void)
{
	float z = sh_summe(), d = z - zahl; zahl = d < 1 ? z : zahl + (d * .09f + 1.5f) * sp_vis() * .5f; if (zahl > z) zahl = z;
	bool l = d > 3; streifen(66, 254, 6, 36); kasten(66, 34, 254, 36, sh_marken(zahl) > 2 ? 0xFFB030FF : 0xF4BE28FF); betrag(160, 11, MITTE, l ? F_GELB : F_HELL, zahl, true);
	/* drei Sterne unter dem Zaehler, jeder an seiner Marke */
	for (int i = 0; i < 3; i++) zeichenbild(BI_STERN, zahl >= sh_karte->marke[i] ? 0 : 1, 134 + i * 18, 38, ~0u, 1);
}
static void zuschauen(const kamera_t *k)
{
	zaehler(); int v = sp_vis(), belegt[FLUEGE][3], nb = 0;
	for (int i = 0; i < FLUEGE; i++) if (flug[i].alter) {
		float x, y; int al = flug[i].alter; flug[i].alter = al + v > 95 ? 0 : al + v; if (!ziel_punkt(k, flug[i].o, &x, &y)) continue; x = x < 40 ? 40 : x > 280 ? 280 : x; y = y < 62 ? 62 : y > 172 ? 172 : y; y -= (al < 24 ? al : 24) * .9f; if (y < 64) y = 64;
		if (al > 66) { float s = (al - 66) / 29.f; s *= s; x += (160 - x) * s; y += (18 - y) * s; } bool g = flug[i].gross && al <= 66; if (al <= 66) { for (int r = 0; r < 5; r++) for (int j = 0; j < nb; j++) if (abs(belegt[j][0] - (int)x) < (g ? 100 : 78) && belegt[j][1] - (int)y < (g ? 20 : 12) && (int)y - belegt[j][1] < belegt[j][2]) y = belegt[j][1] + belegt[j][2] + 1; if (y > 166) continue; belegt[nb][0] = x; belegt[nb][2] = g ? 20 : 12; belegt[nb++][1] = y; } if (g) kasten(x - 48, y - 4, x + 48, y + 19, 0x14101C90); betrag(x, y, MITTE, g ? 0xFFB030FF : F_GELB, flug[i].geld, g);
	}
	if (sh_kette > 1) { if (kette_zeit > 0) kette_zeit -= v; bool g = kette_zeit > 0; const char *s = tn(T_SH_KETTE, sh_kette); int b = text_breite(s, false); kasten(12, 40, 20 + b, 55, g ? 0xE03C28FF : 0x14101CC8); text(16, 44, LINKS, F_HELL, s); }
	if (schrift.zeit > 0) {
		schrift.zeit -= v; const char *a = t(T_SH_N_TURM + schrift.name), *b = t(schrift.text); int w = text_breite(a, false), w2 = text_breite(b, true), h = (w > w2 ? w : w2) / 2 + 10; streifen(160 - h, 160 + h, 178, 214); kasten(160 - h, 178, 163 - h, 214, schrift.f); text(161, 182, MITTE, F_HELL, a); text_gross(161, 193, MITTE, schrift.f, b);
	}
	if (wiederholung) { const char *s = t(T_SH_FILMT); int b = text_breite(s, false); kasten(298 - b, 40, 308, 55, 0x14101CC8); if (sp_zeit() / 20 & 1) kasten(290 - b, 44, 296 - b, 51, 0xE03C28FF); text(303, 44, RECHTS, F_HELL, s); }
	text(304, 222, RECHTS, F_HELL, t(T_SH_SOFORT));
}
static void zeichnen(const kamera_t *k) { if (sh_laeuft) zuschauen(k); else planen(k); pruef_sh_geld = sh_summe(); pruef_sh_kette = sh_kette; pruef_sh_knalle = sh_knalle; pruef_sh_geldbild = geld_alles ? geld_bild * 100 / geld_alles : 0; pruef_sh_best = best(); }

/* ---- Ende: Rechnung. Kein Scheitern ---- */
typedef struct { uint8_t name, zahl; uint32_t geld, teil[4]; } posten_t; static posten_t po[SH_MAX]; static int npo;
static uint8_t werten(void)
{
	if (!sh_laeuft || !sh_ende) return 0; schluss += sp_vis(); if (schluss < 80 || zahl < sh_summe()) return 0;
	uint32_t g = sh_summe(); int m = sh_marken(g); urteil_sterne = m; bool erstes = !best(); neubest = sp_sterne(platz_nr(&modus_schaden, sp_platz())->merk, (1 << m) - 1, g) && !erstes; if (m) musik_neu(MUSIK_GEWONNEN); else musik_neu(MUSIK_PLANUNG);
	npo = 0; for (int i = 0; i < sh_karte->n; i++) if (sh_stand[i].geld) { int n = sh_karte->ding[i].name, j = 0; while (j < npo && po[j].name != n) j++; if (j == npo) po[npo++] = (posten_t){.name = n}; po[j].zahl++; po[j].geld += sh_stand[i].geld; for (int g_ = 0; g_ < 4; g_++) po[j].teil[g_] += sh_stand[i].teil[g_]; }
	for (int i = 1; i < npo; i++) for (int j = i; j && po[j].geld > po[j - 1].geld; j--) { posten_t q = po[j]; po[j] = po[j - 1]; po[j - 1] = q; }
	/* Blick auf das ganze Feld */
	kamera_t *k = sp_kamera(); const LvLevel *l = ab_bau.l; *k = (kamera_t){re.w + re.hand, .5f, 33, l->blick_x * .5f, 1.5f, l->blick_z * .5f}; pruef_sh_marken = m; pruef_sh_ende = 1; pruef_sh_best = best(); return 1;
}
static void ergebnis(void)
{
	static uint32_t t_alt; if (ab.tick != t_alt) { t_alt = ab.tick; schaden_bild_tick(); } int v = sp_vis(); sp_kamera()->winkel += .0016f * v; pad_t *p = sp_pad(); int fertig = npo + 3;
	if (sp_zeit() > 20) { zeile_zeit += v; if (zeilen < fertig && (zeile_zeit > 15 || p->neu & TA)) { if (p->neu & TA) { zeilen = fertig; sp_ton(TON_STERN); } else { zeilen++; sp_ton(zeilen <= npo ? TON_MENUE_WAHL : TON_STERN); } zeile_zeit = 0; p->neu = 0; } } else p->neu = 0;
	pruef_sh_zeilen = zeilen; tafel(16, 14, 304, 210); text_gross(160, 19, MITTE, F_HELL, t(T_SH_RECHNUNG)); static const int G[4] = {T_SH_G_TRUEMMER, T_SH_G_FEUER, T_SH_G_KNALL, T_SH_G_WASSER}; static const uint32_t GF[4] = {0xC8B8A0FF, 0xFF8040FF, 0xFF6A50FF, 0x8CD0FFFF};
	for (int i = 0; i < npo && i < zeilen; i++) {
		int y = 41 + i * 11, x; char b[36]; const char *n = t(T_SH_N_TURM + po[i].name); if (po[i].zahl > 1) { snprintf(b, sizeof b, "%d X %s", po[i].zahl, n); n = b; } text(24, y, LINKS, F_HELL, n); x = 0; for (int j = 1; j < 4; j++) if (po[i].teil[j] > po[i].teil[x]) x = j;      /* die Ursache, die am meisten gekostet hat */
		text(152, y, LINKS, GF[x], t(G[x])); betrag(297, y, RECHTS, F_GELB, po[i].geld, false);
	}
	if (zeilen > npo) { kasten(24, 154, 296, 155, 0xF4BE28FF); text(24, 163, LINKS, F_HELL, t(T_SH_SUMME)); betrag(297, 159, RECHTS, urteil_sterne > 2 ? 0xFFB030FF : F_GELB, sh_summe(), true); }
	if (zeilen > npo + 1) for (int i = 0; i < 3; i++) { int x = 24 + i * 92; zeichenbild(BI_STERN, i < urteil_sterne ? 0 : 1, x - 2, 179, ~0u, 1); betrag(x + 15, 183, LINKS, i < urteil_sterne ? F_HELL : F_GRAU, sh_karte->marke[i], false); }
	if (zeilen > npo + 2) {
		text(24, 198, LINKS, neubest && sp_zeit() / 16 & 1 ? F_GELB : F_GRUEN, t(neubest ? T_SH_NEUBEST : T_SH_BEST)); betrag(297, 198, RECHTS, F_GRUEN, best(), false);
		streifen(0, 320, 214, 240); text(16, 220, LINKS, F_HELL, t(T_SH_NOCHMAL)); text(160, 220, MITTE, F_HELL, t(T_SH_FILM)); text(304, 220, RECHTS, F_HELL, t(T_SH_ANDERE));
		if (p->neu & (TA | TSTART)) { wiederholung = false; sp_ton(TON_MENUE_OK); sp_nochmal(); } else if (p->neu & TZ) { wiederholung = true; sp_ton(TON_MENUE_OK); sp_nochmal(); } else if (p->neu & TB) { wiederholung = false; sp_ton(TON_MENUE_OK); sp_wahl(); }
	}
}
static int sh_stern_von(const ShKarte *q, uint32_t g) { int m = 0; while (m < 3 && g >= q->marke[m]) m++; return m; }
static void wahl(const platz_t *p)      /* Kartenwahl: Satz, Ladungen, Bestwert */
{
	text(160, 182, MITTE, F_GELB, t(p->satz)); const ShKarte *q = &SH_KARTE[p->haus - SH_HAUS]; uint32_t b = p->merk < MERK_PLAETZE ? stand.best[p->merk] : 0;
	if (!b) text(160, 203, MITTE, F_HELL, tn(T_SH_LADUNGEN, q->ladungen));
	else { text(16, 203, LINKS, F_HELL, t(T_SH_BEST)); betrag(20 + text_breite(t(T_SH_BEST), false), 203, LINKS, F_GRUEN, b, false); for (int i = 0; i < 3; i++) zeichenbild(BI_STERN, i < sh_stern_von(q, b) ? 0 : 1, 258 + i * 16, 200, ~0u, 1); }
}
static void ende(void) { wiederholung = false; }

static const platz_t P[] = {{SH_HAUS + 0, MERK_SCHADEN + 0, T_SH_K0, T_SH_K0_SATZ, 0, 0}, {SH_HAUS + 1, MERK_SCHADEN + 1, T_SH_K1, T_SH_K1_SATZ, 0, 0}};
static const liste_t LISTE = {P, SH_KARTEN};
const modus_t modus_schaden = {.nr = MO_SCHADEN, .name = T_N64_MO_SCHADEN, .satz = T_N64_MS_SCHADEN, .liste = {&LISTE}, .wahl = wahl, .start = beginnen, .kamera = kamera, .tasten = tasten, .darf = darf, .tick = tick, .werten = werten, .zeichnen = zeichnen, .ergebnis = ergebnis, .ende = ende};
