/* Das Spiel ohne Anzeige auf dem Mac.
 *   mac.sh                    alle Loesungen und Fallen der Leveltabelle, je 1 Lauf nach Plan
 *   mac.sh alle 50            Loesungen A, B, C je 50-mal mit zufaelligen Eingabezeiten bis 1 s spaeter; Ende 1, wenn eine scheitert
 *   mac.sh 7 A v [k]          ein Lauf mit Verlauf; k = Nummer des Laufs aus „alle“
 *   mac.sh zerfall 60         wie lange bleibt das Haus nach dem Aufschlag ganz? Alle Wege und Fallen
 *   mac.sh eine 6 8          reicht eine einzige Ladung? Jede erreichbare Zelle bis Hoehe 9
 *   mac.sh rest 200 [v]       zufaellige Spiele bis zur Ruhe: wo bleibt das Urteil aus, was lehnt am Nachbarn?
 *   mac.sh titel              faellt das Haus im Titel?
 *   mac.sh nach protokoll.txt ...   Eingriffe aus Laeufen der ROM wiederholen, Pruefsumme vergleichen
 *   mac.sh abdruck 60         je Weg und Lauf eine Zeile mit Pruefsumme: zum Vergleich zweier Staende
 *   mac.sh stahl 12 [13]      Stahl-Level und Birne: A bis C gewinnen immer, alle anderen Wege nie (pruefung/stahl/mac_stahl.h)
 *   mac.sh stoer 500          zufaellige Bedienung in allen Haeusern, mit Pruefung der Zaehler */
#include "abriss.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int laut, wach, bruch, geteilt; static u8 lz_haus[ST_ZELLEN];
void m_alles_neu(void) {} void m_zerstoert(u16 z, u8 s) { (void)z; (void)s; } void m_riss(u16 z, u8 s) { (void)z; (void)s; } void m_ereignis(const StEreignis *e) { bruch += e->art == ST_E_BRUCH; }
void m_knall(u16 z, u8 s) { (void)z; (void)s; } void m_kugel(const s32 o[3], u8 s) { (void)o; (void)s; } void m_kruemel(const u16 *z, u16 n) { (void)z; (void)n; } void m_vor_tick(void) {}
static int t_auf, t_klein; static float wucht;      /* Aufschlag: ein Stueck ueber 40 % des Hauses verliert die Haelfte seiner groessten Bewegungsenergie; t_klein: ab dann ist keines mehr so gross */
void m_stoss(const KoeEreignis *e) { geteilt += e->art == KOE_E_GETEILT; if (laut && e->art == KOE_E_AUFPRALL && e->wert > 40) printf("  t%u Meldung Aufprall %d mit %d Bloecken\n", ab.tick, e->staerke, e->wert); }
static void grosses_stueck(void)
{
	const KoeKoerper *g = 0; for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *q = koe_koerper(i); if (q->zustand > KOE_BAUT && (!g || q->n > g->n)) g = q; }
	if (!g || g->n * 5 <= ab_bau.nh * 2) { if (t_auf && !t_klein) t_klein = ab.tick; return; } if (t_auf) return;
	float e = 0; for (int j = 0; j < 3; j++) { float v = g->v[j] / 65536.f, w = g->w[j] / 262144.f * g->radius / 256; e += v * v + w * w / 3; }
	if (e > wucht) wucht = e; if (wucht > .02f && e < wucht * .5f) { t_auf = ab.tick; if (laut) printf("  t%u Aufschlag, %d Bloecke, Neigung %d Grad\n", ab.tick, g->n, (int)(acosf(g->R[1][1] / 16384.f) * 57.3f)); }
}
void m_stueck(u8 k, const u16 *z, u16 n) { (void)z; if (laut) printf("  t%u Stueck %d mit %d Bloecken\n", ab.tick, k, n); }
static u32 zz; static u32 zu(void) { zz ^= zz << 13; zz ^= zz >> 17; zz ^= zz << 5; return zz; }
static int streu; static int spaeter(int n) { return n + (streu ? (int)(zu() % (streu + 1)) : 0); }
static int ungleich, wt, wf;
static void takt(void)
{
	ab_tick(); if (!wt && ab.gross_tick && (wf = ab_urteil())) wt = ab.tick;
	int w = 0; for (int i = 0; i < KOE_KOERPER; i++) w += koe_koerper(i)->zustand == KOE_WACHT; if (w > wach) wach = w;
	grosses_stueck();
	if (ab.tick % 16 == 0 && ab_liegt() != lv_liegt(ab_bau.l, lz_haus)) ungleich++;
	if (laut && ab.tick % 30 == 0) { int l = 0; for (int c = 0; c < ST_ZELLEN; c++) if (st_zelle(c) && st_last(c) > l) l = st_last(c); printf("t%4u geloest %3d %% liegt %3d %% Last %3d %% Stuecke %d wach %d Feuer %d Statik %s\n", ab.tick, ab_anteil() / 10, ab_liegt(), l * 100 / 128, ab.stuecke, w, lv_feuer.n, st_ruht() ? "ruht" : "rechnet"); }
}
static void warten(int n) { while (n-- > 0) takt(); }
static void ruhe(int max) { while (max-- && ab.ruhig < 30) takt(); }
#define STAHL_SCHRITTE
#include "../stahl/mac_stahl.h"
#undef STAHL_SCHRITTE
typedef struct { int draussen, ganzt, liegt, nb, ganz, urteil, tick, erst, gross, kosten, sterne, last, wach, blieb, wertung, frueh; u32 abdruck; } Erg;
static Erg spielen(int nr, const LvWeg *w)
{
	Erg r = {0}; ab_laden(nr, 0); while (!ab_einschwingen(100)) {} lv_bauen(ab_bau.l->haus, ab_bau.l->haus_n, (memset(lz_haus, 0, sizeof lz_haus), lz_haus));
	ab_neustart(); wach = wt = wf = t_auf = t_klein = wucht = 0; warten(30); r.blieb = !ab.stuecke && ab.masse_steht == ab.masse_anfang; for (int c = 0; c < ST_ZELLEN; c++) if (st_zelle(c) && !ab_bau.nachbar[c] && st_last(c) > r.last) r.last = st_last(c); r.last = r.last * 100 / 128;
	for (int i = 0; i < w->anzahl; i++) {
		const LvSchritt *q = &w->schritt[i]; u16 c = ST_IDX(q->x, q->y, q->z);
		if (stahl_schritt(q, c)) continue;
		switch (q->art) {
		case LV_HAMMER: warten(spaeter(15)); for (int s = q->wert; s > 0; s -= 2) { ab_hammer(c, q->richtung, s > 1); warten(12); } break;
		case LV_KANONE: { warten(spaeter(45)); s32 o[3] = {q->x * 65536 + 32768, q->y * 65536 + 32768, q->z * 65536 + 32768}, v[3] = {0}; int a = q->richtung >> 1, s = q->richtung & 1 ? 1 : -1; a = a == 0 ? 0 : a == 1 ? 2 : 1; v[a] = s * 78000; { static const int D[3] = {1, ST_LAGE, ST_NX}; int z[3] = {q->x, q->y, q->z}, n = 0; while (n < 8) { int t = z[a] - s * (n + 1); if (t >= 0 && t < (a == 1 ? ST_NY : ST_NX) && st_zelle(c - s * (n + 1) * D[a])) break; n++; } o[a] -= s * n * 65536; }      /* von so weit weg, wie nichts im Weg steht: neben dem Hotel sind es keine 8 Bloecke bis zum Nachbarn */ ab_schuss(o, v); break; }
		case LV_LADUNG: warten(spaeter(20)); ab_ladung(c, q->richtung ^ 1, q->wert); break;
		case LV_ZUENDEN: warten(spaeter(9)); ab_zuenden(); ruhe(3000); break;
		default: ruhe(3000);
		}
	}
	for (int i = 0; i < 3600 && ab.ruhig < AB_RUHE; i++) takt(); r.wertung = wt; r.frueh = wf; r.ganzt = !t_auf ? -1 : t_klein ? t_klein - t_auf : 999;
	r.liegt = ab_liegt(); r.nb = ab_nachbar_weg(); r.urteil = ab_urteil(); r.tick = ab.tick; r.erst = ab.erst_tick; r.gross = ab.gross_tick; r.kosten = ab.kosten; r.wach = wach; r.abdruck = ab_abdruck();
	for (int k = 0; k < KOE_KOERPER; k++) if (koe_koerper(k)->zustand > KOE_BAUT && koe_koerper(k)->n * 100 / ab_bau.nh > r.ganz) r.ganz = koe_koerper(k)->n * 100 / ab_bau.nh;
	{ u32 d, g = ab_schutt(&d, 0); r.draussen = g ? d * 100 / g : 0; } r.sterne = lv_sterne(ab_bau.l, r.liegt, ab.kosten, r.nb); if (!ab_band_heil()) r.sterne &= ~4; return r;
}
static int stoer(int runden)
{
	int fehler = 0, unruhig = 0, gefallen = 0; long ticks = 0; static int lauf[ST_ZELLEN];
	for (int r = 0; r < runden; r++) {
		zz = r * 7919 + 12345; for (int i = 0; i < 5; i++) zu();
		int hn = r % HAEUSER; while (!LV[hn].haus_n) hn = (hn + 1) % HAEUSER; ab_laden(hn, r / HAEUSER & 1); while (!ab_einschwingen(100)) {} ab_neustart(); int t, still = 0, zuege = 10 + zu() % 50, nl = 0; memset(lz_haus, 0, sizeof lz_haus); for (int i = 0; i < ab_bau.nh; i++) lz_haus[ab_bau.hz[i]] = ab_bau.stoff[ab_bau.hz[i]];
		for (int c = 0; c < ST_ZELLEN; c++) if (st_zelle(c)) lauf[nl++] = c;
		for (t = 0; t < 6000 && still < 20; t++) {
			if (zuege && zu() % 9 == 0) { zuege--; u16 c = lauf[zu() % nl]; if (stahl_stoer(c)) {} else switch (zu() % 12) {
				case 0: case 1: case 2: case 3: ab_hammer(c, zu() % 6, zu() & 1); break;
				case 4: case 5: { s32 o[3] = {(s32)(zu() % 40 - 8) * 65536, (s32)(zu() % 12) * 65536, -8 * 65536}, w[3] = {(s32)(zu() % 60000) - 30000, (s32)(zu() % 20000) - 10000, 70000}; ab_schuss(o, w); break; }
				case 6: case 7: case 8: ab_ladung(c, zu() % 6, 1 + zu() % 4); break;
				case 9: ab_zuenden(); break; case 10: ab_zurueck(); break;
				default: if (zu() % 4 == 0) ab_neustart(); else { int k = zu() % KOE_KOERPER; if (koe_koerper(k)->zustand == KOE_WACHT || koe_koerper(k)->zustand == KOE_RUHT) { s32 q[3] = {16384, 0, 0}; ab_hammer_koerper(k, q, 1); } } } }
			if (!zuege) stahl_loslassen(); takt(); if (ab_ruht() && !zuege) still++; else still = 0;
		}
		ticks += t; if (still < 20) { unruhig++; printf("Lauf %d Haus %d wird nicht ruhig: Feuer %d Statik %d\n", r, ab.haus, lv_feuer.n, st_ruht()); } gefallen += ab.gefallen > 0; int zahl[KOE_KOERPER] = {0};
		for (int c = 0; c < ST_ZELLEN; c++) { int w = koe_wem(c), s = st_zelle(c) != 0; if (s != (w == 1)) { fehler++; if (fehler < 5) printf("Lauf %d Zelle %d Statik %d Raster %d\n", r, c, s, w); } if (w > 1) zahl[w - 2]++; }
		for (int k = 0; k < KOE_KOERPER; k++) if (koe_koerper(k)->zustand > KOE_BAUT && koe_koerper(k)->n != zahl[k]) { fehler++; printf("Lauf %d Koerper %d: n %d Raster %d\n", r, k, koe_koerper(k)->n, zahl[k]); }
	}
	printf("%d zufaellige Spiele, %ld Ticks, in %d fiel etwas, Fehler %d, nach 6000 Ticks nicht in Ruhe %d, ab_liegt ungleich lv_liegt %d\n", runden, ticks, gefallen, fehler, unruhig, ungleich); return fehler || unruhig || ungleich;
}
#include "../stahl/mac_stahl.h"
static int vgl(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
/* mac.sh zerfall 60: so viele Ticks bleibt nach dem ersten schweren Aufschlag ein Stueck ueber 40 % des Hauses ganz (Mitte, 90 %, hoechstens). 30 Ticks = 1 s */
static int zerfall(int mal)
{
	static int z[1000]; if (mal > 1000) mal = 1000;
	for (int h = 0; h < LV_ANZAHL; h++) for (int i = 0; i < LV[h].weg_n; i++) {
		const LvWeg *w = &LV[h].weg[i]; int n = 0, ohne = 0, gut = 0, nb = 0; for (int k = 0; k < mal; k++) { zz = k * 7919 + 99; for (int j = 0; j < 4; j++) zu(); streu = k ? 30 : 0; Erg e = spielen(h, w); gut += e.sterne == 7; nb += e.nb > 0; if (e.ganzt < 0) ohne++; else z[n++] = e.ganzt; }
		qsort(z, n, sizeof *z, vgl); printf("%d %c drei Sterne %3d/%d Nachbar getroffen %3d | ganz nach Aufschlag:", h + 1, w->name, gut, mal, nb); if (n) printf(" %3d %3d %3d Ticks", z[n / 2], z[n * 9 / 10], z[n - 1]); printf("  (ohne schweren Aufschlag %d)\n", ohne);
	}
	return 0;
}
/* mac.sh eine 6 8: reicht in Level 6 eine einzige Ladung? Jede Zelle des Hauses mit freier Seite bis Hoehe 9, je 8 Zeitpunkte */
static int eine(int h, int mal)
{
	ab_laden(h, 0); static u16 z[4000]; int n = 0, gew = 0, drei = 0, lauf = 0, im = 0; for (int i = 0; i < ab_bau.nh; i++) { int c = ab_bau.hz[i], x = c % ST_NX, y = c / ST_LAGE, q = c / ST_NX % ST_NZ; if (y < 10 && (!x || !st_zelle(c - 1) || x == ST_NX - 1 || !st_zelle(c + 1) || !q || !st_zelle(c - ST_NX) || q == ST_NZ - 1 || !st_zelle(c + ST_NX))) z[n++] = c; }
	for (int i = 0; i < n; i++) {
		LvSchritt s[2] = {{LV_LADUNG, z[i] % ST_NX, z[i] / ST_LAGE, z[i] / ST_NX % ST_NZ, 3, 1}, {LV_ZUENDEN}}; LvWeg w = {'1', 2, s}; int g = 0, d = 0;
		for (int k = 0; k < mal; k++) { zz = k * 7919 + 99; for (int j = 0; j < 4; j++) zu(); streu = k ? 30 : 0; Erg e = spielen(h, &w); g += e.sterne & 1; d += e.sterne == 7; }
		gew += g; drei += d; lauf += mal; im += d == mal; if (d) printf("%d,%d,%d: gewonnen %d, drei Sterne %d von %d\n", s[0].x, s[0].y, s[0].z, g, d, mal);
	}
	printf("Level %d, eine Ladung: %d Zellen, %d Laeufe, gewonnen %d, drei Sterne %d; Zellen mit immer drei Sternen: %d\n", h + 1, n, lauf, gew, drei, im); return 0;
}
static int nach_groesse(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
static int hoehe(int mal)      /* wie hoch steht der Haufen am Ende? Zehn und fuenfzig Prozent der Hausmasse liegen hoeher als p90 und p50, verglichen mit dem heilen Haus. "100 % gefallen" ueber einem stehenden Kasten faellt hier auf */
{
	for (int h = 0; h < LV_ANZAHL; h++) for (int i = 0; i < LV[h].weg_n; i++) {
		const LvWeg *w = &LV[h].weg[i]; if (w->name > 'B') continue; int p9 = 0, p5 = 0, s9 = 0, s5 = 0, a9 = 0, a5 = 0, gut = 0;
		for (int k = 0; k < mal; k++) {
			zz = k * 7919 + 99; for (int j = 0; j < 4; j++) zu(); streu = k ? 30 : 0; Erg e = spielen(h, w); gut += e.sterne == 7; static int q[ST_ZELLEN], r[ST_ZELLEN];
			for (int n = 0; n < ab_bau.nh; n++) { int c = ab_bau.hz[n], v = koe_wem(c), y = c / ST_LAGE; r[n] = y * 16; if (v < 2) { q[n] = v ? y * 16 : 0; continue; } const KoeKoerper *b = koe_koerper(v - 2); int a[3] = {c % ST_NX, y, c / ST_NX % ST_NZ}; float t = b->pos[1] / 4096.f; for (int j = 0; j < 3; j++) t += b->R[1][j] / 16384.f * (a[j] * 16 + 8 - b->cm[j] / 64.f); q[n] = t < 0 ? 0 : t; }
			qsort(q, ab_bau.nh, sizeof *q, nach_groesse); qsort(r, ab_bau.nh, sizeof *r, nach_groesse); int n9 = ab_bau.nh * 9 / 10, n5 = ab_bau.nh / 2; s9 += q[n9]; s5 += q[n5]; if (q[n9] > p9) p9 = q[n9]; if (q[n5] > p5) p5 = q[n5]; a9 = r[n9]; a5 = r[n5];
		}
		printf("%d %c gut %d/%d, p90 heil %.1f, Haufen %.1f, hoechstens %.1f | p50 heil %.1f, Haufen %.1f, hoechstens %.1f\n", h + 1, w->name, gut, mal, a9 / 16., s9 / 16. / mal, p9 / 16., a5 / 16., s5 / 16. / mal, p5 / 16.);
	}
	return 0;
}
/* aus kern2/level/spieler.c: Bloecke ruhender Stuecke, unter denen nichts liegt */
static int belegt(double x, double y, double z, int ohne) {
  int a = (int)floor(x), b = (int)floor(y), c = (int)floor(z), i, j, q[3], r; double p[3] = {x, y, z}; if (y < koe_schutt((s16)a, (s16)c) / 16. + .1) return 1;
  if (a >= 0 && b >= 0 && c >= 0 && a < ST_NX && b < ST_NY && c < ST_NZ && koe_wem((u16)(a + ST_NX * (c + ST_NZ * b))) == 1) return 1;
  for (i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *o = koe_koerper((u8)i); if (i == ohne || o->zustand < KOE_WACHT) continue; for (j = 0; j < 3; j++) { double v = o->cm[j] / 1024.; for (r = 0; r < 3; r++) v += o->R[r][j] / 16384. * (p[r] - o->pos[r] / 65536.); q[j] = (int)floor(v); if (q[j] < o->lo[j] || q[j] > o->hi[j]) break; } if (j == 3 && koe_wem((u16)(q[0] + ST_NX * (q[2] + ST_NZ * q[1]))) == i + 2) return 1; }
  return 0;
}
static int schwebt(void) {
  int i, c, a, j, n = 0; for (i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *k = koe_koerper((u8)i); int da = 0; if (k->zustand != KOE_RUHT) continue;
    for (c = 0; c < ST_ZELLEN && !da; c++) if (koe_wem((u16)c) == i + 2) for (a = 0; a < 15 && !da; a++) { static const double E[15][3] = {{0, 0, 0}, {.45, .45, .45}, {-.45, .45, .45}, {.45, -.45, .45}, {-.45, -.45, .45}, {.45, .45, -.45}, {-.45, .45, -.45}, {.45, -.45, -.45}, {-.45, -.45, -.45}, {.45, 0, 0}, {-.45, 0, 0}, {0, .45, 0}, {0, -.45, 0}, {0, 0, .45}, {0, 0, -.45}};
        double b[3] = {c % ST_NX + .5 + E[a][0], c / (ST_NX * ST_NZ) + .5 + E[a][1], c / ST_NX % ST_NZ + .5 + E[a][2]}, w[3]; for (j = 0; j < 3; j++) w[j] = k->pos[j] / 65536. + (k->R[j][0] * (b[0] - k->cm[0] / 1024.) + k->R[j][1] * (b[1] - k->cm[1] / 1024.) + k->R[j][2] * (b[2] - k->cm[2] / 1024.)) / 16384.; da = belegt(w[0], w[1] - .3, w[2], i); }
    if (!da) n += k->n; }
  return n;
}
static int schweben(int mal)
{
	int schlecht = 0; for (int h = 0; h < LV_ANZAHL; h++) for (int i = 0; i < LV[h].weg_n; i++) {
		const LvWeg *w = &LV[h].weg[i]; int m = 0, n = 0; for (int k = 0; k < mal; k++) { zz = k * 7919 + 99; for (int j = 0; j < 4; j++) zu(); streu = k ? 30 : 0; spielen(h, w); for (int t = 0; t < 1500 && !ab_ruht(); t++) ab_tick(); int q = schwebt(); n += q > 0; if (q > m) m = q; }
		printf("%d %c schwebt in %d von %d, hoechstens %d Bloecke\n", h + 1, w->name, n, mal, m); if (w->name <= 'C') schlecht += n;
	}
	return schlecht > 0;
}
static int titel(void)      /* wie main.c: zwei Knalle an den vorderen Beinen des Hauses 1 */
{
	laut = 1; ab_laden(0, 1); while (!ab_einschwingen(100)) {} ab_neustart(); warten(30); ab_sprengen(ST_IDX(5, 1, 2), 5, 300); warten(5); ab_sprengen(ST_IDX(10, 1, 2), 5, 300); warten(300); return ab_liegt() < 70;
}
static int nach(const char *datei)      /* TAT-Zeilen aus dem Protokoll der ROM am selben Tick wiederholen und die Pruefsumme vergleichen */
{
	FILE *f = fopen(datei, "r"); char z[200]; int schlecht = 0, zahl = 0, da = 0; if (!f) return 2;
	while (fgets(z, sizeof z, f)) {
		unsigned long t; char a; int o = 0; if (sscanf(z, "TAT %lu %c%n", &t, &a, &o) != 2) continue; long p[6] = {0}; sscanf(z + o, "%ld %ld %ld %ld %ld %ld", p, p + 1, p + 2, p + 3, p + 4, p + 5);
		if (a == 'N') { ab_laden(p[0], p[1]); while (!ab_einschwingen(100)) {} ab_neustart(); da = 1; continue; } if (!da) continue;
		if (ab.tick > t) { printf("Tick %lu liegt zurueck\n", t); schlecht++; continue; } while (ab.tick < t) ab_tick();
		s32 q[6]; for (int i = 0; i < 6; i++) q[i] = p[i]; stahl_tat(a, p);
		switch (a) { case 'H': ab_hammer(p[0], p[1], p[2]); break; case 'K': ab_schuss(q, q + 3); break; case 'S': ab_hammer_koerper(p[0], q + 1, p[3]); break; case 'L': ab_ladung(p[0], p[1], p[2]); break; case 'Z': ab_zuenden(); break; case 'U': ab_zurueck(); break;
		case 'E': { int st = lv_sterne(ab_bau.l, ab_liegt(), ab.kosten, ab_nachbar_weg()); if (!ab_band_heil()) st &= ~4; int gut = ab_abdruck() == (u32)p[0] && ab_liegt() == p[1] && st == p[2]; zahl++; schlecht += !gut; printf("Haus %d, Tick %lu: Konsole %08lx, Mac %08x, liegt %ld/%d, Sterne %ld/%d: %s\n", ab.haus + 1, t, p[0] & 0xffffffff, ab_abdruck(), p[1], ab_liegt(), p[2], st, gut ? "gleich" : "UNGLEICH"); } }
	}
	fclose(f); if (!zahl) printf("%s: kein Ergebnis\n", datei); return schlecht || !zahl;
}
/* Was bleibt haengen? Zufaellige Ladungen in jedem Haus, dann 10 s Ruhe: kein Urteil, obwohl es gefallen ist */
static int rest(int mal)
{
	for (int h = 0; h < 17; h++) {
		int hg = 0, offen = 0, knapp = 0, geholt = 0, lehnt = 0, lehnt3 = 0; ab_laden(h, 0); while (!ab_einschwingen(100)) {}
		for (int r = 0; r < mal; r++) {
			zz = r * 7919 + 12345 + h; for (int i = 0; i < 5; i++) zu(); ab_neustart(); for (int i = 0; i < 20; i++) ab_tick();
			int nl = 1 + zu() % 3; for (int i = 0; i < nl; i++) { u16 c; int v = 300; do c = ab_bau.hz[zu() % ab_bau.nh]; while (c / ST_LAGE > 4 && --v); ab_ladung(c, 0, zu() % 3); }
			for (int i = zu() % 8; i--;) ab_hammer(ab_bau.hz[zu() % ab_bau.nh], zu() % 6, 1);
			ab_zuenden(); int t; for (t = 0; t < 4000 && ab.ruhig < 299; t++) ab_tick(); if (ab.gefallen < 2) continue; hg++;
			int a = ab_liegt(); u8 u = ab_urteil(); ab_tick(); ab_tick(); int b = ab_liegt(), l = ab_lehnt();
			if (u == AB_OFFEN && laut) { u32 st = 0, ki = 0; int ns = 0; for (int i = 0; i < ab_bau.nh; i++) { u16 c = ab_bau.hz[i]; if (koe_wem(c) == 1) { st += 1; ns++; } }
				printf("  Haus %d Lauf %d: %d %% (Ziel %d), danach %d %%, steht noch %d von %d Bloecken:", h + 1, r, a, ab_bau.l->ziel, b, ns, ab_bau.nh); for (int k = 0; k < KOE_KOERPER; k++) { const KoeKoerper *q = koe_koerper(k); if (q->zustand > KOE_BAUT && q->n >= 8) printf(" [%d Bl. %d Grad]", q->n, (int)(acosf(q->R[1][1] / 16384.f) * 57.3f)); } puts(""); }
			if (u == AB_OFFEN) { offen++; if (a >= ab_bau.l->ziel - 12) knapp++; if (ab_urteil() == AB_GEWONNEN) { geholt++; if (laut) printf("  Haus %d Lauf %d: %d -> %d %%\n", h + 1, r, a, b); } }
			if (l >= 3) { lehnt++; if (u == AB_GEWONNEN && !ab_nachbar_weg() && ab_band_heil()) { lehnt3++; if (laut) printf("  Haus %d Lauf %d lehnt mit %d Bloecken, Stern trotzdem\n", h + 1, r, l); } }
		}
		printf("Haus %2d: gefallen %3d, ohne Urteil %3d, davon hoechstens 12 %% unter dem Ziel %3d, durch die neue Regel gewonnen %3d; lehnt am Nachbarn %3d, davon mit drittem Stern %d\n", h + 1, hg, offen, knapp, geholt, lehnt, lehnt3);
	}
	return 0;
}
int main(int n, char **v)
{
	if (n > 2 && !strcmp(v[1], "rest")) { laut = n > 3; return rest(atoi(v[2])); }
	if (n > 2 && !strcmp(v[1], "nach")) { int r = 0; for (int i = 2; i < n; i++) r |= nach(v[i]); return r; }
	if (n > 2 && !strcmp(v[1], "abdruck")) { for (int h = 0; h < 8; h++) for (int i = 0; i < LV[h].weg_n; i++) for (int k = 0; k < atoi(v[2]); k++) { zz = k * 7919 + 99; for (int j = 0; j < 4; j++) zu(); streu = k ? 30 : 0; Erg e = spielen(h, &LV[h].weg[i]); printf("%d %c %d %08x t%d liegt %d Sterne %d\n", h + 1, LV[h].weg[i].name, k, e.abdruck, e.tick, e.liegt, e.sterne); } return 0; }
	if (n > 2 && !strcmp(v[1], "stahl")) return stahl_wege(atoi(v[2]), n > 3 ? atoi(v[3]) : 0);
	if (n > 2 && !strcmp(v[1], "stoer")) return stoer(atoi(v[2])); if (n > 1 && !strcmp(v[1], "titel")) return titel(); if (n > 2 && !strcmp(v[1], "zerfall")) return zerfall(atoi(v[2])); if (n > 2 && !strcmp(v[1], "hoehe")) return hoehe(atoi(v[2])); if (n > 2 && !strcmp(v[1], "schwebt")) return schweben(atoi(v[2])); if (n > 3 && !strcmp(v[1], "eine")) return eine(atoi(v[2]) - 1, atoi(v[3]));
	if (n > 2 && strcmp(v[1], "alle")) { laut = n > 3; int h = atoi(v[1]) - 1; for (int i = 0; i < LV[h].weg_n; i++) if (LV[h].weg[i].name == v[2][0]) { if (n > 4) { int k = atoi(v[4]); zz = k * 7919 + 99; for (int j = 0; j < 4; j++) zu(); streu = k ? 30 : 0; } Erg e = spielen(h, &LV[h].weg[i]); printf("nach Aufschlag %d Ticks ganz,  %d %% liegt %d Nachbar -%d Urteil %d Sterne %d Kosten %d ausserhalb %d %% t%d %08x\n", e.ganzt, e.ganz, e.liegt, e.nb, e.urteil, e.sterne, e.kosten, e.draussen, e.tick, e.abdruck); } return 0; }
	int mal = n > 2 ? atoi(v[2]) : 1, schlecht = 0;
	for (int h = 0; h < LV_ANZAHL; h++) for (int i = 0; i < LV[h].weg_n; i++) {
		const LvWeg *w = &LV[h].weg[i]; if (mal > 1 && w->name > 'C') continue; int gut = 0, u = 101, o = -1, nb = 0, tu = 1 << 30, to = 0, wz = 0, gr = 0, wa = 0, gz = 0, dr = 0; Erg e;
		for (int k = 0; k < mal; k++) { zz = k * 7919 + 99; for (int j = 0; j < 4; j++) zu(); streu = k ? 30 : 0; e = spielen(h, w); if (e.urteil == AB_GEWONNEN && e.frueh == AB_GEWONNEN && e.blieb && (e.sterne & 5) == 5) gut++; if (e.draussen > dr) dr = e.draussen; if (e.liegt < u) u = e.liegt; if (e.liegt > o) o = e.liegt; if (e.nb > nb) nb = e.nb; if (e.tick < tu) tu = e.tick; if (e.tick > to) to = e.tick; if (e.wertung - e.gross > wz) wz = e.wertung - e.gross; if (e.gross > gr) gr = e.gross; if (e.wach > wa) wa = e.wach; if (e.ganz > gz) gz = e.ganz; }
		if (w->name <= 'C' && gut < mal) schlecht++;
		printf("%d %c gut %3d/%d liegt %3d-%3d %% Ziel %d Nachbar -%d Kosten %d/%d Last heil %d %% gross t%d Ruhe t%d-%d Wertung spaetestens %d nach dem Einsturz, wach %d, groesster Rest %d %%, ausserhalb hoechstens %d %%%s\n", h + 1, w->name, gut, mal, u, o, LV[h].ziel, nb, e.kosten, LV[h].sparsam, e.last, gr, tu, to, wz, wa, gz, dr, w->name <= 'C' && gut < mal ? "  <- nicht sicher" : "");
	}
	printf("%d Loesungen nicht sicher, ab_liegt ungleich lv_liegt: %d\n", schlecht, ungleich); return schlecht || ungleich;
}
