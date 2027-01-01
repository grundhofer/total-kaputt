/* Der Rechenteil des PS1-Spiels auf dem Mac: dieselben Quellen, ohne Bild und Ton. Bauen und Aufrufe: mac/mac.sh
   Ein Bild laeuft wie in haupt.c: spiel_weiter (Knall, bruecke_vor, Anzeigelisten), dann bruecke_statik. */
#include "welt.h"
#include "schaden.h"
#include "klang.h"
#include "ablauf.h"
#include "kleid.h"
#include "modi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
const LvLevel *haus_level(int nr); void spiel_zuenden_mac(void);
u32 reg_[16], _spaet_anfang[1], _spaet_ende[1]; const u32 kleid_bin[1]; volatile u32 vblank_zahl, bild_nr, mess_cpu, mess_mal, mess_kern, laedt; u32 kern_spitze; int knapp, eilig, grossknall;
volatile u32 zustand, uhr, punkt_nr, level_wahl = 1, wahl_an[O_ANZAHL] = {0, 1, 1, 1, 1, 1, 1, 0}, sprache; volatile u32 ton_an, musik_an, n_klang, n_musik; const char *const TEXTE[2][T_ANZAHL];
void vram_laden(int x, int y, int w, int h, const void *d) { (void)x; (void)y; (void)w; (void)h; (void)d; } void gpu_warten(void) {} u32 takte(Zeit a, Zeit b) { (void)a; (void)b; return 0; } void gte_matrix(const Mat *m) { (void)m; } void gte_versatz(s32 x, s32 y, s32 z) { (void)x; (void)y; (void)z; }
s32 sinus(s32 w) { w &= 4095; s32 h = w & 2047, y = (h * (2048 - h)) >> 8; y = (y * (3174 + ((922 * y) >> 12))) >> 12; return w & 2048 ? -y : y; }
void klang_bild(void) {} void klang_kern(const StEreignis *e, int x) { (void)e; (void)x; } void klang_aufprall(int b, int t, int x) { (void)b; (void)t; (void)x; } void klang_wucht(int l, int x) { (void)l; (void)x; } void klang_fall(void) {} void klang_knall(int g, int x) { (void)g; (void)x; }
void klang(int n, int l, int x, int s) { (void)n; (void)l; (void)x; (void)s; } void klang_musik(int s) { (void)s; } void klang_musik_aus(int s) { (void)s; } void klang_feuer(int l) { (void)l; } void klang_still(void) {} void klang_start(void) {} void klang_takt(void) {}
void lager_lesen(u32 ab, u32 n, u8 *z) { static u8 *d; if (!d) { const char *p = getenv("RUHE"); FILE *f = fopen(p ? p : "build/ruhe.bin", "rb"); if (!f) { puts("build/ruhe.bin fehlt: aus konsolen/ps1/gross starten"); exit(3); } d = malloc(400000); (void)!fread(d, 1, 400000, f); fclose(f); } memcpy(z, d + ab, n); }
void spad_ruf(void (*f)(unsigned), unsigned w) { f(w); }
void band_legen(void) {} void sand_malen(u32 *o, u32 f) { (void)o; (void)f; } volatile u32 eingefroren, meld_rest, mess_gpu; u32 paket[2 * MAXFL * STR + 16];
volatile u32 modus, in_lunte; u32 bild_bisher; int innen_an, innen_drin, innen_schnitt; const u8 LAMPE[3][4][3]; void innen_grenzen(int *a, int *b) { *a = 0; *b = NY; } void innen_ladung(const s32 *p, int s) { (void)p; (void)s; } void innen_flaeche(u32 *o, const Fl *f, const SVek *const *ek, const u32 *q) { (void)o; (void)f; (void)ek; (void)q; } void meldung(int t) { (void)t; } void ablauf_schuss(void) {}
/* die Anzeige der Spielzustaende fehlt hier */
void ziffer_malen(u32 *o, int x, int y, int z) { (void)o; (void)x; (void)y; (void)z; }
static u32 saat = 1; static u32 wuerfel(u32 n) { saat = saat * 1664525u + 1013904223u; return (u32)(((unsigned long long)saat * n) >> 32); }
typedef struct { u16 z; u8 stufe; } La; typedef struct { int n; La l[3]; } Plan; typedef struct { u32 geld, takt, kette, summe; int marken; } Erg;
static u32 pruefsumme(void) { u32 g, h = 2166136261u; const u32 *z = st_zustand(&g); for (g >>= 2; g; g--) h = (h ^ *z++) * 16777619u; z = koe_zustand(&g); return h; }
static int seite_von(u16 c) { static const int d[4] = {-1, 1, -NX, NX}; for (int i = 0; i < 4; i++) if (!st_zelle((u16)(c + d[i]))) return i; return 2; }
static Erg spiele(int karte, const Plan *p, int warten, int laut) {
    sh_an = (u8)(karte + 1); spiel_start(SH_LV + karte); for (int i = 0; i < p->n; i++) lad_setzen(i, p->l[i].z, seite_von(p->l[i].z), p->l[i].stufe); for (int i = 0; i < warten; i++) { spiel_weiter(0); bild_nr++; }
    spiel_fest_zuenden(); bild_nr++; ShEreignis e; static const char *const A[6] = {"Geld", "TOTAL", "LUNTE", "KNALL", "LECK", "NASS"}; u32 h_an = 0;
    for (int b = 0; b < 9000 && !sh_ende; b++) { spiel_weiter(1); if (!stillstand) bruecke_statik(); bild_nr++; h_an = h_an * 31 + (u32)n_koerper; while (sh_ereignis(&e)) if (laut > 1 && e.art) printf("   Takt %5u %-6s Ding %u, %u00 Euro, Summe %u00\n", e.takt, A[e.art], e.ding, e.geld, sh_summe()); }
    Erg r = {sh_summe(), sh_uhr(), sh_kette, pruefsumme() ^ h_an, sh_marken(sh_summe())}; if (laut > 1) for (int i = 0; i < sh_karte->n; i++) printf("   Ding %2d Name %2d: %u von %u Bloecken weg, %6u00 von %6u00 Euro (Truemmer %u, Feuer %u, Knall %u, Wasser %u)\n", i, sh_karte->ding[i].name, sh_stand[i].weg, sh_stand[i].da, sh_stand[i].geld, sh_wert(i), sh_stand[i].teil[0], sh_stand[i].teil[1], sh_stand[i].teil[2], sh_stand[i].teil[3]);
    return r;
}
static void drucke(const Plan *p) { for (int i = 0; i < p->n; i++) { int c = p->l[i].z; printf("%s%d/%d/%d/%d", i ? " " : "", c % NX, c / (NX * NZ), c / NX % NZ, p->l[i].stufe); } }
static int zielzellen(int karte, u16 *z) { sh_an = (u8)(karte + 1); spiel_start(SH_LV + karte); int n = 0; for (int c = 0; c < NC; c++) if (sh_erlaubt((u16)c)) { int aussen = 0; static const int d[6] = {-1, 1, -NX, NX, -NX * NZ, NX * NZ}; for (int i = 0; i < 6; i++) { int q = c + d[i]; aussen |= q >= NC || (q >= 0 && !st_zelle((u16)q)); } if (aussen) z[n++] = (u16)c; } return n; }
static Plan zufallsplan(const u16 *z, int nz) { Plan p; p.n = 1 + (int)wuerfel(3); for (int i = 0; i < p.n; i++) { int da; do { p.l[i].z = z[wuerfel((u32)nz)]; da = 0; for (int j = 0; j < i; j++) da |= p.l[j].z == p.l[i].z; } while (da); p.l[i].stufe = (u8)(1 + wuerfel(4)); } return p; }
/* Ein Level des Hauptspiels mit Ladungen (ohne Hammer und Kanone): WARTEN Bilder rechnen lassen, legen, zuenden, bis Ruhe. Fuer verlaessliche Loesungen: viele verschiedene Wartezeiten */
static void level(int nr, const Plan *p, int warten, int *gef, int *nach, int *band) {
    sh_an = 0; feuer_an = 0; spiel_start(nr); int ruhe = 0; for (int i = 0; i < p->n; i++) lad_setzen(i, p->l[i].z, seite_von(p->l[i].z), p->l[i].stufe);
    for (int b = 0; b < 5400 && ruhe < 200; b++) { if (b == warten) { spiel_zuenden_mac(); } spiel_weiter(1); if (!stillstand) bruecke_statik(); bild_nr++; { static u32 alt; static int lang; const LvLevel *l = haus_level(nr); if (!b) lang = 0, *band = 0; if (alt != zaehlung) { alt = zaehlung; u32 g = schutt_menge, h = l->bloecke * 16u; if (g < h) g = h; lang = lv_sauber(g, schutt_aussen) ? 0 : lang + 1; if (lang > 3) *band = 1; } } if (b > warten + 90 && spiel_ruht() && ohne_koerper > 50) ruhe++; else ruhe = 0; }
    *gef = (int)gefallen; *nach = (int)nachbar_weg; *band |= !lv_sauber(schutt_menge, schutt_aussen);
}
int main(int c, char **v) {
    extern void kleid_mac(void); setvbuf(stdout, 0, _IOLBF, 0); if (c < 3) { puts("mac plan KARTE x/y/z[/stufe] ... | gleich KARTE ANZAHL SAAT | suche KARTE ANZAHL SAAT [ab] | einzeln KARTE"); return 2; }
    int karte = atoi(v[2]); static u16 z[NC];
    if (!strcmp(v[1], "plan")) { Plan p = {0}; for (int i = 3; i < c && p.n < 3; i++) { int x, y, q, s = 1; sscanf(v[i], "%d/%d/%d/%d", &x, &y, &q, &s); p.l[p.n++] = (La){(u16)(x + NX * (q + NZ * y)), (u8)s}; } Erg e = spiele(karte, &p, 0, 2); {
#ifdef SPUR
        extern volatile u32 spur[400], spur2[400]; for (int i = 0; i < 400; i++) fprintf(stderr, "%u %u\n", spur[i], spur2[i]);
#endif
#ifdef PROTOKOLL
        extern volatile u32 protokoll[], protokoll_n; for (u32 i = 0; i < protokoll_n; i++) fprintf(stderr, "%u %u\n", protokoll[2 * i], protokoll[2 * i + 1]);
#endif
        } drucke(&p); printf(": %u00 Euro, %d Marken, Kette %u, Ende bei Takt %u, Pruefsumme %08x\n", e.geld, e.marken, e.kette, e.takt, e.summe); return 0; }
    if (!strcmp(v[1], "level")) {            /* level NR LAEUFE x/y/z[/stufe] ... */
        extern int takt_fest; takt_fest = getenv("FEST") != 0; Plan p = {0}; int n = atoi(v[3]), ziel_ = haus_level(karte)->ziel, gut = 0, drei = 0; for (int i = 4; i < c && p.n < 3; i++) { int x, y, q, s = 1; sscanf(v[i], "%d/%d/%d/%d", &x, &y, &q, &s); p.l[p.n++] = (La){(u16)(x + NX * (q + NZ * y)), (u8)s}; }
        for (int i = 0; i < n; i++) { int g, a, b; level(karte, &p, 60 + i * 7, &g, &a, &b); printf("%d%s%s:%d ", g, a ? "n" : "", b ? "b" : "", (int)(schutt_menge ? schutt_aussen * 100 / schutt_menge : 0)); gut += g >= ziel_; drei += g >= ziel_ && !a && !b; } printf("\n%d von %d am Ziel (%d %%), %d ohne Nachbar und Band\n", gut, n, ziel_, drei); return 0; }
    if (!strcmp(v[1], "allein")) {           /* allein NR LAEUFE [VON TEIL]: jede Aussenzelle des Hauses mit einer Ladung */
        int n = atoi(v[3]), teil = c > 5 ? atoi(v[5]) : 0, von = c > 5 ? atoi(v[4]) : 1, ziel_ = haus_level(karte)->ziel; spiel_start(karte); static u8 da[NC]; for (int i = 0; i < NC; i++) da[i] = st_zelle((u16)i) && !nachbar[nach_pi[i]] && (i % NX == 0 || i % NX == NX - 1 || !st_zelle((u16)(i - 1)) || !st_zelle((u16)(i + 1)) || i / NX % NZ == 0 || !st_zelle((u16)(i - NX)) || i / NX % NZ == NZ - 1 || !st_zelle((u16)(i + NX)));
        for (int i = teil; i < NC; i += von) if (da[i]) { Plan p = {1, {{(u16)i, 1}}}; int gut = 0, drei = 0, min = 999; for (int k = 0; k < n; k++) { int g, a, b; level(karte, &p, 60 + k * 7, &g, &a, &b); gut += g >= ziel_; drei += g >= ziel_ && !a && !b; if (g < min) min = g; } if (gut) { printf("%d %d %d ", drei, gut, min); drucke(&p); puts(""); } } return 0; }
    int nz = zielzellen(karte, z);
    if (!strcmp(v[1], "einzeln")) { int teil = c > 3 ? atoi(v[3]) : 0, von = c > 4 ? atoi(v[4]) : 1; for (int i = teil; i < nz * 4; i += von) { Plan p = {1, {{z[i >> 2], (u8)(1 + (i & 3))}}}; Erg e = spiele(karte, &p, 0, 0); printf("%u %d ", e.geld, e.marken); drucke(&p); printf("\n"); } return 0; }
    int n = atoi(v[3]); saat = (u32)atoi(v[4]) * 7919u + 13; int schlecht = 0;
    for (int i = 0; i < n; i++) { Plan p = zufallsplan(z, nz); Erg e = spiele(karte, &p, 0, 0);
        if (!strcmp(v[1], "gleich")) { Plan q = zufallsplan(z, nz); spiele(karte, &q, (int)wuerfel(5), 0); for (int k = p.n - 1; k > 0; k--) { int m = (int)wuerfel((u32)k + 1); La t = p.l[k]; p.l[k] = p.l[m]; p.l[m] = t; } Erg f = spiele(karte, &p, (int)wuerfel(90), 0); if (memcmp(&e, &f, sizeof e)) { schlecht++; printf("VERSCHIEDEN %u %u, %u %u: ", e.geld, f.geld, e.takt, f.takt); drucke(&p); puts(""); } }
        else { printf("%u %d %u %u %08x ", e.geld, e.marken, e.kette, e.takt, e.summe); drucke(&p); puts(""); } }
    if (!strcmp(v[1], "gleich")) printf("%d Plaene doppelt gespielt, %d verschieden\n", n, schlecht); return schlecht != 0;
}
