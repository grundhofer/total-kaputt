#include "abriss.h"
#include "schaden.h"
#include <stdlib.h>
#include <string.h>
#ifdef AB_MESSEN
#include "messen.h"
MESS_PLATZ(statik); MESS_PLATZ(koerper); MESS_PLATZ(holen);
#else
#define MESS_AN(n) ((void)0)
#define MESS_AUS(n) ((void)0)
#endif

AbStand ab; HausBau ab_bau;
static const u8 GEWICHT[ST_STOFFE] = {0, 16, 4, 20, 2, 6};                 /* wie stoffe.h */
static const u16 ENERGIE[ST_STOFFE] = {0, 60, 40, 240, 4, 600};
/* Zwei Sicherungen des Statikkerns (Anfang und letzter Zug). Er ist fast ueberall null: gepackt sind es rund 20 bis 30 statt 131 KB [G].
 * Aufbau: Kopf (Nullen << 16 | Woerter), dann die Woerter, bis alles da ist */
static AbStand anfang_ab, zug_ab; static LvFeuer zug_feuer; static u8 zug_da, fertig, sh_frisch; static int schwung;
typedef u32 __attribute__((may_alias)) wort_t; static u32 *anfang, *zug;
static u32 *packen(const wort_t *z, u32 g)
{
	u32 n = g / 4, platz = 0; for (u32 i = 0; i < n;) { while (i < n && !z[i]) i++; u32 a = i; while (i < n && z[i]) i++; platz += 1 + i - a; }
	u32 *p = malloc(platz * 4), *q = p; if (!p) return 0;
	for (u32 i = 0; i < n;) { u32 a = i; while (i < n && !z[i]) i++; u32 k = i - a; a = i; while (i < n && z[i]) i++; *q++ = k << 16 | (i - a); for (; a < i; a++) *q++ = z[a]; }
	return p;
}
static int nah_n = -1; static s32 nah_ort[3]; static u8 nah_wer[KOE_KOERPER];      /* siehe koerper_nah */
static void auspacken(wort_t *z, const u32 *q, u32 g) { for (u32 i = 0, n = g / 4; i < n;) { u32 k = *q++, w = k & 65535; for (k >>= 16; k--;) z[i++] = 0; while (w--) z[i++] = *q++; } }
static void zug_weg(void) { free(zug); zug = 0; zug_da = 0; }
static struct { s32 ort[3]; u8 an; } druck;                               /* Druckwelle wirkt einen Tick nach dem Knall, wenn die Stuecke da sind */
static u32 stand[30];                                                      /* stehende Masse der letzten Sekunde */

static void uebernehmen(void)                                             /* Raster der Stuecke aus dem Statikkern neu fuellen */
{
	nah_n = -1; koe_start(); lv_ue_start(); for (int c = 0; c < ST_ZELLEN; c++) { u8 s = st_zelle(c); if (s) koe_steht(c, s); }
	druck.an = 0; for (int i = 0; i < 30; i++) stand[i] = ab.masse_steht;
	while (st_aenderung() != ST_KEINE) {}
}
static void zaehlen(void)
{
	u32 m = 0, n = 0; for (int i = 0; i < ab_bau.nh; i++) m += GEWICHT[st_zelle(ab_bau.hz[i])];
	for (int i = 0; i < ab_bau.nn; i++) n += st_zelle(ab_bau.nz[i]) != 0;
	ab.masse_steht = m; ab.nachbar_steht = n;
}
void ab_laden(int nr, u8 frei)
{
	sh_an = nr >= SH_HAUS && nr < ZF_AB ? nr - SH_HAUS + 1 : 0; sh_laeuft = 0; if (sh_an) sh_karte = &SH_KARTE[sh_an - 1]; haus_bauen(&ab_bau, nr); StHaus h = {ST_NX, ST_NY, ST_NZ, 0, 0, ab_bau.stoff}; st_laden(&h); stahl_laden();
	memset(&ab, 0, sizeof ab); ab.haus = nr; ab.frei = frei; lv_feuer.n = 0; zaehlen(); ab.masse_anfang = ab.masse_steht; ab.nachbar_anfang = ab.nachbar_steht;
	zug_weg(); fertig = 0; sh_frisch = 0; schwung = 0; uebernehmen(); m_alles_neu();
}
u8 ab_einschwingen(int ticks)
{
	if (fertig) return 1;
	StEreignis e; while (ticks-- && !st_ruht() && schwung++ < 3000) { st_tick(65535); while (st_ereignis(&e)) {} }
	if (!st_ruht() && schwung < 3000) return 0;
	while (st_aenderung() != ST_KEINE) {}
	u32 g; void *z = st_zustand(&g); free(anfang); anfang = packen(z, g); while (!anfang || g > 65535 * 4 || g & 3) {}      /* kein Platz: hier stehenbleiben statt falsch weiterspielen */
	anfang_ab = ab; fertig = 1; if (sh_an) sh_start(sh_an - 1); return 1;
}
static void zurueckholen(const u32 *q, const AbStand *a, const LvFeuer *f) { nah_n = -1; u32 g; void *z = st_zustand(&g); auspacken(z, q, g); ab = *a; if (f) lv_feuer = *f; else lv_feuer.n = 0; uebernehmen(); m_alles_neu(); }
void ab_neustart(void) { while (!ab_einschwingen(1000)) {} zug_weg(); zurueckholen(anfang, &anfang_ab, 0); sh_frisch = 1; if (sh_an) sh_start(sh_an - 1); }
static void merken(void) { u32 g; zug_weg(); if (ab.gefallen) return; void *z = st_zustand(&g); zug = packen(z, g); zug_ab = ab; zug_feuer = lv_feuer; zug_da = zug != 0; }
void ab_merken(void) { merken(); }
u8 ab_zurueck(void) { if (!zug_da || ab.gefallen || sh_laeuft) return 0; zurueckholen(zug, &zug_ab, &zug_feuer); zug_weg(); return 1; }

/* Was ein Werkzeug zerschlaegt, ist weg: Staub und Splitter zeichnet die Anzeige. Als lose Bloecke fuellten die Reste
 * genau die Luecke und stuetzten das Haus wieder ab [G: Vierbeiner blieb nach dem Bruch aufrecht stehen] */
static void weg_melden(void)
{
	u16 c;
	while ((c = st_aenderung()) != ST_KEINE) {
		if (sh_laeuft && !st_zelle(c)) sh_weg(c);
		if (koe_wem(c) != 1) continue;
		if (st_zelle(c)) { m_riss(c, st_riss(c)); continue; }
		ab.zerstoert++; m_zerstoert(c, koe_stoff(c)); koe_weg(c);
	}
}
static void gemeldet(const StStueck *s)
{
	ab.stuecke++; if (s->bloecke > ab.groesstes) ab.groesstes = s->bloecke;
	if (s->bloecke > LV_BROESEL && !ab.gefallen) { ab.erst_tick = ab.tick; ab.gefallen = 1; }
	if (!ab.gross_tick && s->masse * 10 >= ab.masse_anfang) { ab.gross_tick = ab.tick; ab.kipp_x = s->kx; ab.kipp_z = s->kz; }
	if (ab.gefallen < 2 && s->masse * 5 >= ab.masse_anfang) { ab.lupe = AB_LUPE; ab.gefallen = 2; }
}

/* ---- Werkzeuge ---- */
int ab_rest(int w)
{
	const LvLevel *l = ab_bau.l; int unlit = 0; if (ab.frei) return -1;
	if (w == LV_HAMMER) return l->hammer - ab.hammer;
	if (w == LV_KANONE) return l->kanone - ab.kanone;
	if (w > LV_RUHE) return stahl_rest(w);
	for (int i = 0; i < ab.nladung; i++) unlit += ab.ladung[i].zeit < 0;
	return l->ladung - ab.ladungen - unlit;
}
static u8 schlagen(u8 *stark) { int r = ab_rest(LV_HAMMER); if (!r) return 0; if (r == 1) *stark = 0; merken(); ab.hammer += *stark + 1; ab.kosten += (*stark + 1) * LV_K_HAMMER; ab.ruhig = 0; return 1; }
u8 ab_hammer(u16 c, u8 r, u8 stark) { if (!st_zelle(c) || !schlagen(&stark)) return 0; st_treffer(c, r, stark ? LV_E_STARK : LV_E_LEICHT); return 1; }
u8 ab_schuss(const s32 o[3], const s32 v[3])
{
	AbKugel *k = &ab.kugel; if (!ab_rest(LV_KANONE) || k->an) return 0; merken();
	ab.kosten += LV_K_KANONE; ab.kanone++; ab.ruhig = 0; for (int i = 0; i < 3; i++) { k->ort[i] = o[i]; k->v[i] = v[i]; } k->energie = LV_E_KANONE; k->an = 1; k->alter = 0; return 1;
}
u8 ab_hammer_koerper(u8 k, const s32 r[3], u8 stark)
{
	s32 dv[3], dw[3] = {0, 0, 0}; if (!schlagen(&stark)) return 0;
	s32 m = koe_koerper(k)->masse, w = (stark ? 60 : 30) * 1200; if (m < 32) m = 32;
	for (int i = 0; i < 3; i++) dv[i] = r[i] * (w / m * 4) / 16384 * 4;
	koe_anstoss(k, dv, dw); return 1;
}
/* Welcher Koerper hat an diesem Ort einen Block?
 * Zu Fuss fragt die Figur das bis zu hundertmal je Tick: koerper_nah merkt sich vorher, welche Koerper bis zehn Bloecke um sie herum ueberhaupt in Frage kommen. Gilt bis zum naechsten Tick, das Ergebnis ist dasselbe */
#define NAH (10 << 16)
void koerper_nah(const s32 o[3])
{
	nah_n = 0; for (int j = 0; j < 3; j++) nah_ort[j] = o[j];
	for (int i = 0; i < KOE_KOERPER; i++) {
		const KoeKoerper *k = koe_koerper(i); if (k->zustand != KOE_WACHT && k->zustand != KOE_RUHT) continue;
		s32 w = ((s32)(k->radius + 2) << 8) + NAH; int nah = 1; for (int j = 0; j < 3; j++) { s32 d = o[j] - k->pos[j]; if (d > w || d < -w) nah = 0; }
		if (nah) nah_wer[nah_n++] = i;
	}
}
int koerper_bei(const s32 o[3])
{
	int kurz = nah_n >= 0; for (int j = 0; kurz && j < 3; j++) { s32 d = o[j] - nah_ort[j]; if (d > NAH || d < -NAH) kurz = 0; }
	for (int l = 0, m = kurz ? nah_n : KOE_KOERPER; l < m; l++) {
		int i = kurz ? nah_wer[l] : l; const KoeKoerper *k = koe_koerper(i); if (k->zustand != KOE_WACHT && k->zustand != KOE_RUHT) continue;
		s32 d[3]; int nah = 1; for (int j = 0; j < 3; j++) { d[j] = (o[j] - k->pos[j]) >> 8; if (d[j] > k->radius || d[j] < -k->radius) nah = 0; }
		if (!nah) continue;
		int c[3]; for (int j = 0; j < 3; j++) c[j] = ((k->R[0][j] * d[0] + k->R[1][j] * d[1] + k->R[2][j] * d[2]) / 4096 + k->cm[j]) >> 10;
		if ((u32)c[0] < ST_NX && (u32)c[1] < ST_NY && (u32)c[2] < ST_NZ && koe_wem(ST_IDX(c[0], c[1], c[2])) == i + 2) return i;
	}
	return -1;
}
int ab_koerper_bei(const s32 o[3]) { return koerper_bei(o); }
static void kugel_flug(void)
{
	AbKugel *k = &ab.kugel; if (!k->an) return;
	for (int s = 0; s < 8 && k->an; s++) {                                /* in Achtelschritten, damit kein Block uebersprungen wird */
		for (int i = 0; i < 3; i++) k->ort[i] += k->v[i] / 8;
		int x = k->ort[0] >> 16, y = k->ort[1] >> 16, z = k->ort[2] >> 16;
		if (y < 0) { k->ort[1] = 0; m_kugel(k->ort, 0); k->an = 0; break; }
		int kk = koerper_bei(k->ort); if (kk >= 0) { s32 m = koe_koerper(kk)->masse, dv[3], dw[3] = {0, 0, 0}; if (m < 48) m = 48; for (int i = 0; i < 3; i++) dv[i] = k->v[i] / m * 24; koe_anstoss(kk, dv, dw); m_kugel(k->ort, koe_koerper(kk)->stoff); k->an = 0; break; }
		if ((u32)x >= ST_NX || y >= ST_NY || (u32)z >= ST_NZ) continue;
		u16 c = ST_IDX(x, y, z); u8 st = st_zelle(c); if (!st) continue;
		m_kugel(k->ort, st); st_treffer(c, 255, k->energie);              /* Richtung 255: nur dieser Block, der Rest fliegt weiter */
		if (st_zelle(c)) { k->an = 0; break; }
		k->energie -= ENERGIE[st]; if (k->energie <= 0) k->an = 0; else for (int i = 0; i < 3; i++) k->v[i] -= k->v[i] / 5;
	}
	if (++k->alter > 90) k->an = 0;
}
u8 ab_durchschuss(const s32 o[3], const s32 v[3], s32 ende[3])
{
	s16 e = LV_E_KANONE; u8 nb = 0; int alt = -1; for (int i = 0; i < 3; i++) ende[i] = o[i];
	for (int s = 0; s < 480 && e > 0; s++) {
		for (int i = 0; i < 3; i++) ende[i] += v[i] / 8;
		int x = ende[0] >> 16, y = ende[1] >> 16, z = ende[2] >> 16; if (y < 0) break; if ((u32)x >= ST_NX || y >= ST_NY || (u32)z >= ST_NZ) continue;
		u16 c = ST_IDX(x, y, z); u8 st = st_zelle(c); if (!st || c == alt) continue; alt = c; nb |= ab_bau.nachbar[c]; e -= ENERGIE[st];
	}
	return nb;
}
u8 ab_ladung(u16 c, u8 seite, u8 stufe)
{
	for (int i = 0; i < ab.nladung; i++) if (ab.ladung[i].zelle == c && ab.ladung[i].zeit < 0) { merken(); ab.ladung[i] = ab.ladung[--ab.nladung]; return 2; }
	if (sh_an && (sh_laeuft || !sh_erlaubt(c))) return 0;
	if (ab.nladung == AB_LADUNGEN || !st_zelle(c) || !ab_rest(LV_LADUNG)) return 0;
	if (ab_bau.l->zuendungen && !ab.frei && ab.zuendungen >= ab_bau.l->zuendungen) return 0;
	merken(); ab.ladung[ab.nladung++] = (AbLadung){c, seite, stufe < 1 ? 1 : stufe > 4 ? 4 : stufe, -1}; return 1;
}
/* Schadensmodus: immer vom gesicherten Anfang bei Tick 0 zuenden, Ladungen nach Stufe und Zelle geordnet (siehe schaden.h) */
static void sh_zuenden(void)
{
	AbLadung l[AB_LADUNGEN]; int n = ab.nladung; for (int i = 0; i < n; i++) { AbLadung q = ab.ladung[i]; int j = i; while (j && (l[j - 1].stufe > q.stufe || (l[j - 1].stufe == q.stufe && l[j - 1].zelle > q.zelle))) { l[j] = l[j - 1]; j--; } l[j] = q; }
	if (!sh_frisch) ab_neustart();      /* sonst steht der Anfang noch unveraendert da: kein neues Bild, kein Aussetzer */
	memcpy(ab.ladung, l, sizeof l); ab.nladung = n; sh_laeuft = 1;
}
u8 ab_zuenden(void)
{
	if (sh_an) { if (sh_laeuft || !ab.nladung) return 0; sh_zuenden(); }
	u8 n = 0, da = 0; for (int i = 0; i < ab.nladung; i++) da |= ab.ladung[i].zeit < 0; if (!da) return 0;
	if (ab_bau.l->zuendungen && !ab.frei && ab.zuendungen >= ab_bau.l->zuendungen) return 0;
	merken(); ab.zuendungen++; ab.ruhig = 0;
	for (int i = 0; i < ab.nladung; i++) if (ab.ladung[i].zeit < 0) { ab.ladung[i].zeit = (ab.ladung[i].stufe - 1) * LV_STUFE; ab.kosten += LV_K_LADUNG; ab.ladungen++; n++; }
	return n;
}
static void knall(u16 c, u8 seite, u8 radius, u16 energie)
{
	st_sprengung(c, radius, energie); if (ab_bau.l->feuer || ab.frei == 1) lv_feuer_an(c); m_knall(c, seite); ab.ruhig = 0;
	druck.ort[0] = (c % ST_NX) * 65536 + 32768; druck.ort[1] = (c / ST_LAGE) * 65536 + 16384; druck.ort[2] = (c / ST_NX % ST_NZ) * 65536 + 32768; druck.an = 1;
	weg_melden();
}
static void sh_knallen(u16 c, u8 radius, u16 energie) { knall(c, ST_ZM, radius, energie); }
void ab_sprengen(u16 c, u8 radius, u16 energie) { knall(c, ST_ZM, radius, energie); }
static void ladungen(void)      /* hoechstens zwei je Tick, die uebrigen einen Tick spaeter: fuenf auf einmal dauerten 49 ms [G] */
{
	int n = 0;
	for (int i = 0; i < ab.nladung; i++) {
		AbLadung *l = &ab.ladung[i]; if (l->zeit < 0) continue; if (l->zeit > 0) { l->zeit--; continue; } if (++n > 2) continue;
		u16 c = l->zelle; u8 seite = l->seite; ab.ladung[i--] = ab.ladung[--ab.nladung]; knall(c, seite, ab_bau.l->ladung_radius, LV_E_LADUNG);
	}
}

static int wache(void) { int n = 0; for (int i = 0; i < KOE_KOERPER; i++) n += koe_koerper(i)->zustand == KOE_WACHT; return n; }
void ab_tick(void)
{
	nah_n = -1;
	StEreignis e; KoeEreignis k; KoeLast l; int n; if (sh_an && !sh_laeuft) return; sh_frisch = 0;      /* Schadensmodus: vor der Zuendung rechnet nichts */
	if (druck.an && ++druck.an > 2) { koe_druck(druck.ort, 6, 15000); druck.an = 0; }
	kugel_flug(); stahl_tick();
	ab.tick++; if (sh_an) sh_takt(sh_knallen); ladungen(); if (lv_feuer.n) lv_feuer_tick();
	while (koe_last(&l)) if (st_zelle(l.zelle)) { if (sh_an) sh_last(l.zelle, l.gewicht, l.energie); ab.lasten++; st_auflast(l.zelle, l.gewicht, l.dauer); if (l.energie) { ab.lasttreffer++; st_treffer(l.zelle, l.richtung, l.energie); } }
	/* Stuecke des letzten Ticks abholen. Kommt viel auf einmal, setzt die Statik diesen Tick aus: beides zusammen dauert zu lang */
	MESS_AN(holen); lv_ue_grenze = AB_BLOCK_JE_TICK; n = lv_uebergabe(ab_bau.l, gemeldet); MESS_AUS(holen);
	if (n < AB_VIEL) { MESS_AN(statik); st_tick(!ab.gefallen ? AB_BUDGET_VOR : wache() >= AB_VOLL ? AB_BUDGET_VOLL : AB_BUDGET); MESS_AUS(statik); }
	weg_melden(); while (st_ereignis(&e)) m_ereignis(&e);
	m_vor_tick(); MESS_AN(koerper); koe_tick(0); lv_ue_danach(); MESS_AUS(koerper);
	while (koe_ereignis(&k)) m_stoss(&k);
	zaehlen(); u32 *f = &stand[ab.tick % 30], alt = *f; *f = ab.masse_steht;
	if (ab.lupe) ab.lupe--; else if (ab.gefallen < 2 && (alt - ab.masse_steht) * 4 >= ab.masse_anfang) { ab.lupe = AB_LUPE; ab.gefallen = 2; }
	if (ab_ruht()) { if (ab.ruhig < 60000) ab.ruhig++; } else ab.ruhig = 0;
	if (sh_an) { u8 gross = 0; for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *q = koe_koerper(i); gross |= q->zustand == KOE_WACHT && q->n >= 12 && abs(q->v[0]) + abs(q->v[1]) + abs(q->v[2]) > 6000; } sh_fertig(ab.ruhig > 0, gross); }
	if (ab.gefallen && !(ab.tick & 7)) {
		int l = ab_liegt(), d = l - ab.fest_liegt; u16 s = ab.stuecke + ab_nachbar_weg() * 64; bool offen = ab.kugel.an || lv_feuer.n; for (int i = 0; i < ab.nladung; i++) offen |= ab.ladung[i].zeit >= 0;
		/* Solange noch etwas Grosses faellt oder rutscht, kein Urteil; hoechstens 14 s (zu Fuss 8 s, dort steht man im Staub), sonst haelt ein rollender Rest alles auf. Mit der frueheren Grenze (6 s, nur schnelle Stuecke) rutschten nach
		 * dem Ergebnis noch Stuecke ab zwoelf Bloecken bis zu fuenf Bloecke weit [G]. Kippt ein halbes Haus ganz langsam oder arbeitet es
		 * noch im getroffenen Nachbarn, wartet das Urteil laenger: sonst steht NACHBAR ZERSTOERT ueber einem Haus, das erst danach faellt (Level 3) */
		if (ab.tick < ab.gross_tick + 900) {
			bool frueh = ab.tick < ab.gross_tick + (ab.haus > 200 ? 240 : 420); offen |= ab_nachbar_weg() && !st_ruht();
			for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (k->zustand != KOE_WACHT || k->n < 12) continue; s32 v = abs(k->v[0]) + abs(k->v[1]) + abs(k->v[2]), w = ((abs(k->w[0]) + abs(k->w[1]) + abs(k->w[2])) >> 6) * (k->radius >> 4); if (v + w > 1500 && (frueh || k->n >= AB_GROSS)) offen = true; }
		}
		if (offen || d > 1 || d < -1 || s != ab.fest_stand) { ab.fest = 0; ab.fest_liegt = l; ab.fest_stand = s; } else if (ab.fest < 60000) ab.fest += 8;
	}
}
u8 ab_ruht(void)
{
	if (!st_ruht() || ab.kugel.an || druck.an || lv_feuer.n || stahl_laeuft()) return 0;
	for (int i = 0; i < ab.nladung; i++) if (ab.ladung[i].zeit >= 0) return 0;
	for (int i = 0; i < KOE_KOERPER; i++) { u8 z = koe_koerper(i)->zustand; if (z != KOE_FREI && z != KOE_RUHT) return 0; }
	for (int i = 0; i < KOE_BROCKEN; i++) if (koe_brocken(i)->art == 1) return 0;
	return 1;
}
u8 ab_urteil(void)
{
	const LvLevel *l = ab_bau.l; if (ab.frei || (ab.ruhig < AB_RUHE && !(ab.fest >= AB_FEST && ab_liegt() >= l->ziel))) return AB_OFFEN;
	if (ab_nachbar_weg() * 10 > ab.nachbar_anfang) return AB_NACHBAR;
	{ u16 alle, weg = stahl_rette_weg(&alle); if (weg * 20 > alle) return AB_NACHBAR; }      /* der Teil, der stehen bleiben soll, zaehlt wie ein Nachbar */
	if (ab_liegt() >= l->ziel) return AB_GEWONNEN;
	if ((l->zuendungen && ab.zuendungen >= l->zuendungen) || (!ab_rest(LV_HAMMER) && !ab_rest(LV_KANONE) && !ab_rest(LV_LADUNG) && !ab.nladung && !stahl_offen())) return AB_STEHT;
	return AB_OFFEN;
}
u16 ab_nachbar_weg(void) { return ab.nachbar_anfang - ab.nachbar_steht; }
u16 ab_anteil(void) { return ab.masse_anfang ? (u16)((ab.masse_anfang - ab.masse_steht) * 1000 / ab.masse_anfang) : 0; }
/* Dasselbe wie lv_liegt, aber nur ueber die Hausbloecke und mit einer Vorberechnung je Koerper (pruefung/spiel vergleicht beide) */
static u32 liegt_masse(int schraeg)      /* schraeg: auch alles in Stuecken, die um mehr als 25 Grad gekippt sind; steht hoechstens noch ein Zehntel, dann alles Abgebrochene */
{
	u32 m = 0; int rest = ab.masse_steht * 10 <= ab.masse_anfang;
	for (int n = 0; n < ab_bau.nh; n++) {
		u16 c = ab_bau.hz[n]; u8 w = koe_wem(c), g = GEWICHT[ab_bau.stoff[c]]; if (w == 1) continue; if (!w) { m += g; continue; }
		const KoeKoerper *q = koe_koerper(w - 2); s32 a[3] = {c % ST_NX, c / ST_LAGE, c / ST_NX % ST_NZ}, r[3], d[3]; if (schraeg && (rest || q->R[1][1] < 14848)) { m += g; continue; }
		for (int j = 0; j < 3; j++) r[j] = (a[j] * 1024 + 512 - q->cm[j]) >> 2;
		for (int i = 1, z = 0; z < 3; z++, i = i == 1 ? 0 : 2) {
			s32 v = (q->pos[i] >> 8) - (a[i] * 256 + 128); for (int j = 0; j < 3; j++) v += (q->R[i][j] * r[j]) >> 14; if (v > 20000) v = 20000; if (v < -20000) v = -20000; d[i] = v;
			if (!z && v <= -224) { m += g; goto weiter; }
		}
		if (d[0] * d[0] + d[2] * d[2] >= 512L * 512) m += g;
		weiter:;
	}
	return m;
}
/* Zehn Sekunden nach dem letzten Ruck zaehlt auch, was gekippt auf dem Schutt lehnt: daran ist nichts mehr zu tun, sonst bliebe Haus 4 bei 89 % haengen */
u8 ab_liegt(void) { return ab.masse_anfang ? liegt_masse(ab.gefallen && ab.ruhig >= 300) * 100 / ab.masse_anfang : 0; }
/* Wie viele Bloecke grosser Stuecke lehnen ab vier Bloecken Hoehe am stehenden Nachbarn? */
int ab_lehnt(void)
{
	int n = 0; if (!ab.gefallen || !ab_bau.nn) return 0;
	for (int h = 0; h < ab_bau.nh; h++) {
		u16 c = ab_bau.hz[h]; u8 w = koe_wem(c); if (w < 2) continue; const KoeKoerper *q = koe_koerper(w - 2); if (q->n < 12) continue;
		s32 a[3] = {c % ST_NX, c / ST_LAGE, c / ST_NX % ST_NZ}, r[3], p[3]; for (int j = 0; j < 3; j++) r[j] = (a[j] * 1024 + 512 - q->cm[j]) >> 2;
		for (int i = 0; i < 3; i++) { p[i] = q->pos[i] >> 8; for (int j = 0; j < 3; j++) p[i] += (q->R[i][j] * r[j]) >> 14; } if (p[1] < 1024) continue;      /* Schutt am Fuss der Wand zaehlt nicht */
		static const s16 D[5][2] = {{192, 0}, {-192, 0}, {0, 192}, {0, -192}, {0, 0}}; for (int d = 0; d < 5; d++) { int x = (p[0] + D[d][0]) >> 8, y = (p[1] - (d == 4 ? 192 : 0)) >> 8, z = (p[2] + D[d][1]) >> 8; if ((unsigned)x < ST_NX && (unsigned)y < ST_NY && (unsigned)z < ST_NZ && ab_bau.nachbar[ST_IDX(x, y, z)] && st_zelle(ST_IDX(x, y, z))) { n++; break; } }
	}
	return n;
}
u32 ab_abdruck(void)
{
	u32 h = 2166136261u;
	#define M(v) (h = (h ^ (u32)(v)) * 16777619u)
	for (int c = 0; c < ST_ZELLEN; c++) if (st_zelle(c)) { M(c | st_zelle(c) << 16 | st_riss(c) << 20); M(st_last(c) | st_fugen(c) << 8); }
	for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper(i); if (k->zustand > KOE_BAUT) { for (int j = 0; j < 3; j++) { M(k->pos[j]); M(k->R[j][0] | (u32)k->R[j][1] << 16); } M(k->n); } }
	M(ab.masse_steht); M(ab.nachbar_steht); M(ab.stuecke); M(ab.kosten);
	return h;
}
/* Zaehlt wie kern2/level/spieler.c: loser Schutt je Bodenfeld und jeder Block eines Stuecks dort, wo er gerade ist. Felder mit weniger als 1/4 Block zaehlen nicht */
u32 ab_schutt(u32 *draussen, s32 ort[2])
{
	static u16 f[KOE_SX * KOE_SZ]; static u8 frei[KOE_SX * KOE_SZ]; static const LvLevel *fuer; u32 g = 0, d = 0; s32 mx = 0, mz = 0;
	if (fuer != ab_bau.l) { fuer = ab_bau.l; for (int i = 0; i < KOE_SX * KOE_SZ; i++) frei[i] = lv_baustelle(fuer, i % KOE_SX - KOE_RAND, i / KOE_SX - KOE_RAND); }
	for (int i = 0; i < KOE_SX * KOE_SZ; i++) f[i] = koe_schutt(i % KOE_SX - KOE_RAND, i / KOE_SX - KOE_RAND);
	for (int c = 0; c < ST_ZELLEN; c++) {
		u8 w = koe_wem(c); if (w < 2) continue; const KoeKoerper *q = koe_koerper(w - 2); s32 r[3] = {(c % ST_NX) * 1024 + 512 - q->cm[0], (c / ST_LAGE) * 1024 + 512 - q->cm[1], (c / ST_NX % ST_NZ) * 1024 + 512 - q->cm[2]}; int x[2];
		for (int i = 0; i < 2; i++) { const s16 *R = q->R[i * 2]; s32 v = q->pos[i * 2] >> 6; v += (R[0] * (r[0] >> 1) >> 13) + (R[1] * (r[1] >> 1) >> 13) + (R[2] * (r[2] >> 1) >> 13); x[i] = (v >> 10) + KOE_RAND; }
		if (x[0] >= 0 && x[1] >= 0 && x[0] < KOE_SX && x[1] < KOE_SZ) f[x[0] + KOE_SX * x[1]] += 16;
	}
	for (int i = 0; i < KOE_SX * KOE_SZ; i++) if (f[i] > 3) { g += f[i]; if (!frei[i]) { d += f[i]; mx += f[i] * (i % KOE_SX - KOE_RAND); mz += f[i] * (i / KOE_SX - KOE_RAND); } }
	*draussen = d; if (ort && d) { ort[0] = mx * 16 / (s32)d + 8; ort[1] = mz * 16 / (s32)d + 8; } return g;
}
u8 ab_band_heil(void) { u32 d, g; if (ab_nachbar_weg() || (ab.haus < SH_HAUS && ab_lehnt() >= AB_LEHNT)) return 0; g = ab_schutt(&d, 0); return lv_sauber(g, d); }
