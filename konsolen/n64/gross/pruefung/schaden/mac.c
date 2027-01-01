/* Schadensmodus auf dem Mac, mit demselben Rechenteil wie die Konsole.
 *   mac.sh                 alle Plaene beider Karten: Geld, Dauer, Kette, was es getroffen hat
 *   mac.sh 1 A             ein Plan mit Verlauf
 *   mac.sh gleich 200      gleiche Ladungen = gleiches Geld: andere Reihenfolge, Wartezeit, Vorgeschichte; Ende 1 bei Abweichung
 *   mac.sh einzel 1        jede Zelle mit jeder Stufe allein; Rueckgabe 1, wenn eine davon alle Marken bringt
 *   mac.sh suche 1 600     zufaellige Plaene mit 1 bis 3 Ladungen: Verteilung des Geldes und die besten. SICHTBAR=1 (auch fuer einzel): nur Zellen, die man ins Fadenkreuz bekommt
 *   mac.sh nach protokoll.txt ...    Laeufe der ROM wiederholen und Geld und Pruefsumme vergleichen */
#include "abriss.h"
#include "schaden.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int laut; static const char *N[] = {"Turm", "Kaufhaus", "Schaufenster", "Gastank", "Wassertank", "Wasserturm", "Tankwagen", "Sportwagen", "Fenster", "Wohnhaus", "Tank", "Rohrleitung", "Stapler", "Lagerhaus", "Kran", "Ausleger", "Leuchtturm"};
void m_alles_neu(void) {} void m_zerstoert(u16 z, u8 s) {} void m_riss(u16 z, u8 s) {} void m_ereignis(const StEreignis *e) {} void m_knall(u16 z, u8 s) {} void m_kugel(const s32 o[3], u8 s) {} void m_kruemel(const u16 *z, u16 n) {} void m_vor_tick(void) {} void m_stoss(const KoeEreignis *e) {} void m_stueck(u8 k, const u16 *z, u16 n) {}
static u32 zz = 1; static u32 zu(void) { zz ^= zz << 13; zz ^= zz >> 17; zz ^= zz << 5; return zz; }
typedef struct { u32 geld, uhr, ab, tick; int marken, kette; } Erg;
static Erg lauf(void)      /* ab der Zuendung */
{
	ShEreignis e; while (!sh_ende) { ab_tick(); while (sh_ereignis(&e)) if (laut && e.art) { static const char *A[] = {"", "Totalschaden", "Lunte", "KNALL", "LECK", "nass"}; printf("  t%4u %-12s %-13s %6u00 Euro, Summe %u00\n", e.tick, N[sh_karte->ding[e.ding].name], A[e.art], e.geld, sh_summe()); } }
	return (Erg){sh_summe(), sh_uhr(), ab_abdruck(), ab.tick, sh_marken(sh_summe()), sh_kette};
}
static void laden(int k) { ab_laden(SH_HAUS + k, 0); while (!ab_einschwingen(100)) {} ab_neustart(); }
static void rechnung(void) { for (int i = 0; i < sh_karte->n; i++) { ShStand *s = &sh_stand[i]; if (s->geld) printf("    %-13s %4d/%4d Bloecke%s%s Ursache %2d  ab t%-4u %6u00 Euro\n", N[sh_karte->ding[i].name], s->weg, s->da, s->ganz ? " TOTAL" : "", s->nass ? " NASS" : "", s->grund, s->erst, s->geld); } }
static Erg plan(int k, const LvWeg *w) { laden(k); for (int i = 0; i < w->anzahl - 1; i++) { const LvSchritt *q = &w->schritt[i]; if (!ab_ladung(ST_IDX(q->x, q->y, q->z), 0, q->wert)) printf("Ladung %d/%d/%d nicht moeglich\n", q->x, q->y, q->z); } ab_zuenden(); return lauf(); }
/* Kann man die Zelle im heilen Zustand ins Fadenkreuz bekommen? Strahl von der Kamera zur Zellmitte, rundum und in sieben Hoehen wie im Spiel */
static int sichtbar(int x, int y, int z)
{
	const LvLevel *l = ab_bau.l; for (int w = 0; w < 72; w++) for (int n = 0; n < 7; n++) {
		static const float N[7] = {.05f, .2f, .4f, .6f, .8f, 1.f, 1.25f}; float a[3] = {l->blick_x * .5f + sinf(w * .08727f) * cosf(N[n]) * l->abstand, l->blick_y * .5f + sinf(N[n]) * l->abstand, l->blick_z * .5f - cosf(w * .08727f) * cosf(N[n]) * l->abstand}, d[3] = {x + .5f - a[0], y + .5f - a[1], z + .5f - a[2]}, g = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
		for (float t = 0; t <= g; t += .1f) { int c[3]; for (int j = 0; j < 3; j++) c[j] = (int)floorf(a[j] + d[j] / g * t); if (c[1] < 0) break; if ((unsigned)c[0] >= ST_NX || (unsigned)c[1] >= ST_NY || (unsigned)c[2] >= ST_NZ || !st_zelle(ST_IDX(c[0], c[1], c[2]))) continue; if (c[0] == x && c[1] == y && c[2] == z) return 1; break; }
	}
	return 0;
}
static u16 wand[2000]; static int waende(void) { int n = 0; for (int c = 0; c < ST_ZELLEN; c++) if (sh_erlaubt(c) && c / ST_LAGE < 11) { int x = c % ST_NX, z = c / ST_NX % ST_NZ, y = c / ST_LAGE; if (getenv("SICHTBAR") && !sichtbar(x, y, z)) continue; if (!st_zelle(c - 1) || !st_zelle(c + 1) || !st_zelle(c - ST_NX) || !st_zelle(c + ST_NX)) wand[n++] = c; } return n; }
static int gleich(int mal)
{
	int schlecht = 0; for (int k = 0; k < SH_KARTEN; k++) { laden(k); int n = waende(), versch = 0; u32 vor = 0; for (int r = 0; r < mal; r++) {
		zz = r * 7919 + 17 + k; for (int i = 0; i < 5; i++) zu(); u16 c[3]; u8 s[3]; int m = 1 + zu() % 3; for (int i = 0; i < m; i++) { nochmal: c[i] = wand[zu() % n]; s[i] = 1 + zu() % 4; for (int j = 0; j < i; j++) if (c[j] == c[i]) goto nochmal; }
		if (zu() & 1) laden(k); else ab_neustart(); for (int i = 0; i < m; i++) ab_ladung(c[i], 0, s[i]); ab_zuenden(); Erg a = lauf();
		if (zu() & 1) { if (zu() & 1) { ab_laden(zu() % 8, 1); while (!ab_einschwingen(100)) {} ab_sprengen(ST_IDX(5, 1, 2), 5, 300); for (int t = zu() % 200; t--;) ab_tick(); } laden(k); } else ab_neustart();      /* zweites Mal: andere Vorgeschichte, andere Reihenfolge, Umwege, Wartezeit */
		ab_tick(); for (int t = zu() % 100; t--;) ab_tick(); if (zu() & 1) { ab_ladung(wand[zu() % n], 0, 1); ab_zurueck(); } for (int i = m; i--;) { ab_ladung(c[i], zu() % 6, s[i]); for (int t = zu() % 40; t--;) ab_tick(); } ab_zuenden(); Erg b = lauf();
		if (a.geld != b.geld || a.ab != b.ab || a.uhr != b.uhr) { schlecht++; printf("Karte %d Lauf %d: %u/%u Euro x100, Abdruck %08x/%08x\n", k + 1, r, a.geld, b.geld, a.ab, b.ab); } versch += a.geld != vor; vor = a.geld;
	} printf("Karte %d: %d zufaellige Plaene doppelt gespielt, ungleich bis hier %d, verschiedene Ergebnisse hintereinander %d\n", k + 1, mal, schlecht, versch); } return schlecht > 0;
}
typedef struct { u16 c[3]; u8 s[3], m; Erg e; } Fund; static int hoch(const void *a, const void *b) { return (int)((Fund *)b)->e.geld - (int)((Fund *)a)->e.geld; }
static int suche(int k, int mal)
{
	static Fund f[20000]; laden(k); int n = waende(), mk[4] = {0}; u32 lang = 0; for (int r = 0; r < mal; r++) { zz = r * 104729 + 3; for (int i = 0; i < 5; i++) zu(); Fund *q = &f[r]; q->m = 1 + zu() % 3; for (int i = 0; i < q->m; i++) { nochmal: q->c[i] = wand[zu() % n]; q->s[i] = 1 + (zu() % 3 ? 0 : zu() % 4); for (int j = 0; j < i; j++) if (q->c[j] == q->c[i]) goto nochmal; } ab_neustart(); for (int i = 0; i < q->m; i++) ab_ladung(q->c[i], 0, q->s[i]); ab_zuenden(); q->e = lauf(); mk[q->e.marken]++; if (q->e.uhr > lang) lang = q->e.uhr; }
	qsort(f, mal, sizeof *f, hoch); printf("Karte %d, %d Plaene: 0/1/2/3 Marken %d/%d/%d/%d, laengster %u Ticks; Geld 100/99/95/90/75/50/25 %%: ", k + 1, mal, mk[0], mk[1], mk[2], mk[3], lang); for (int i = 0; i < 7; i++) printf("%u ", f[(int[]){0, mal / 100, mal / 20, mal / 10, mal / 4, mal / 2, mal * 3 / 4}[i]].e.geld); puts("(x100 Euro)");
	for (int i = 0; i < 12 && i < mal; i++) { printf("  %6u00 Kette %d %4u Ticks:", f[i].e.geld, f[i].e.kette, f[i].e.uhr); for (int j = 0; j < f[i].m; j++) printf(" %d/%d/%d s%d", f[i].c[j] % ST_NX, f[i].c[j] / ST_LAGE, f[i].c[j] / ST_NX % ST_NZ, f[i].s[j]); puts(""); } return 0;
}
/* Jede Zelle mit jeder Stufe allein: eine einzelne Ladung darf nie alle Marken bringen */
static int einzel(int k)
{
	laden(k); int n = waende(), mk[4] = {0}; Fund b[4] = {0}; for (int i = 0; i < n; i++) for (int s = 1; s <= 4; s++) { ab_neustart(); ab_ladung(wand[i], 0, s); ab_zuenden(); Erg e = lauf(); mk[e.marken]++; if (e.geld > b[e.marken].e.geld) b[e.marken] = (Fund){.c = {wand[i]}, .s = {s}, .m = 1, .e = e}; }
	printf("Karte %d, alle %d einzelnen Ladungen: 0/1/2/3 Marken %d/%d/%d/%d\n", k + 1, n * 4, mk[0], mk[1], mk[2], mk[3]); for (int m = 0; m < 4; m++) if (b[m].m) printf("  beste mit %d Marken: %d/%d/%d s%d, %u00 Euro, Kette %d\n", m, b[m].c[0] % ST_NX, b[m].c[0] / ST_LAGE, b[m].c[0] / ST_NX % ST_NZ, b[m].s[0], b[m].e.geld, b[m].e.kette); return mk[3] > 0;
}
static int nach(const char *datei)
{
	FILE *f = fopen(datei, "r"); char z[200]; int schlecht = 0, zahl = 0; if (!f) return 2;
	while (fgets(z, sizeof z, f)) { unsigned long t; char a; int o = 0; if (sscanf(z, "TAT %lu %c%n", &t, &a, &o) != 2) continue; long p[6] = {0}; sscanf(z + o, "%ld %ld %ld %ld %ld %ld", p, p + 1, p + 2, p + 3, p + 4, p + 5);
		if (a == 'N') { if (p[0] >= SH_HAUS) laden(p[0] - SH_HAUS); else sh_an = 0; continue; } if (!sh_an) continue;
		if (a == 'L') ab_ladung(p[0], p[1], p[2]); if (a == 'U') ab_zurueck(); if (a == 'Z') { ab_zuenden(); } if (a == 'R') ab_neustart();
		if (a == 'G') { while (!sh_ende && ab.tick < t) ab_tick(); int gut = sh_ende && ab.tick == t && sh_summe() == (u32)p[0] && ab_abdruck() == (u32)p[1] && sh_kette == p[2]; zahl++; schlecht += !gut; printf("Karte %d, Ende Tick %lu/%u: Konsole %ld00 Euro %08lx Kette %ld, Mac %u00 Euro %08x Kette %d: %s\n", sh_an, t, ab.tick, p[0], p[1] & 0xffffffff, p[2], sh_summe(), ab_abdruck(), sh_kette, gut ? "gleich" : "UNGLEICH"); } }
	fclose(f); if (!zahl) printf("%s: kein Ergebnis\n", datei); return schlecht || !zahl;
}
int main(int n, char **v)
{
	if (n > 2 && !strcmp(v[1], "nach")) { int r = 0; for (int i = 2; i < n; i++) r |= nach(v[i]); return r; }
	if (n > 2 && !strcmp(v[1], "einzel")) return einzel(atoi(v[2]) - 1);
	if (n > 1 && !strcmp(v[1], "gleich")) return gleich(n > 2 ? atoi(v[2]) : 50); if (n > 3 && !strcmp(v[1], "suche")) return suche(atoi(v[2]) - 1, atoi(v[3]));
	for (int k = 0; k < SH_KARTEN; k++) { if (n > 1 && atoi(v[1]) != k + 1) continue; for (int i = 0; i < SH_LV[k].weg_n; i++) { const LvWeg *w = &SH_LV[k].weg[i]; if (n > 2 && v[2][0] != w->name) continue; laut = n > 2; Erg e = plan(k, w); printf("%d %c %6u00 Euro, %d Marken, Kette %d, Ende t%u, Knalle %d\n", k + 1, w->name, e.geld, e.marken, e.kette, e.uhr, sh_knalle); rechnung(); } }
	return 0;
}
