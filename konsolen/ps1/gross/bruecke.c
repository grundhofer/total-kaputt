/* Statikkern <-> Koerperphysik <-> Anzeige. Einzige Stelle, die den Statikkern veraendert.
   Weg eines Bruchstuecks: st_stueck (in Portionen) -> koe_neu -> Auftrag UEBERGABE der Anzeige -> Koerper wird losgelassen.
   Weg einer Teilung: KOE_E_GETEILT -> alle Teile anhalten -> Auftrag TEILUNG -> loslassen. Aufschlaege: koe_last -> st_auflast, st_treffer.
   Alles haengt nur vom Zustand ab, nie von der gemessenen Zeit: gleiche Eingaben, gleicher Einsturz. */
#include "welt.h"
#include "spad.h"
#include "stoffe.h"
#include "klang.h"
#include "ablauf.h"
#include "ruhe_tab.h"
#include "kleid.h"
#include "level.h"
#include "schaden.h"
#include "modi.h"
void koe_ab(u16 c, const s32 *v); int koe_treffer(u16 c, u8 r, u16 energie); void koe_sprengung(const s32 *ort, int rh, int energie); u32 koe_wunden(void); void koe_abreissen(u16 c); int ue_zerdrueckt(int i); void koe_wunden_leeren(void); int st_schwer(void), st_lose_(void);
void ue_neu(void); void lv_ue_danach(void); void ue_anfang(void); void ue_block(const StBlock *b); int ue_n(void); int ue_hole(int i, u16 *c); int ue_rechnen(const StStueck *s, u8 nr); extern u16 lv_zerdrueckt; volatile u32 n_zerdrueckt; volatile u32 halb_weg[2];     /* gefallener Anteil der linken (x < 8) und rechten Haelfte */ volatile s32 schub_x, schub_z;     /* so weit liegen die Bloecke in Bruchstuecken im Mittel neben ihrem Platz, 1/256 Block */
volatile u32 gefallen, nachbar_weg, nachbar_n, n_koerper, zeitlupe, stueck_groesse, stueck_max, uebergabe, statik_takte, statik_max, koerper_takte, koerper_max, n_stuecke, n_eingriffe, n_ereignisse[8], n_lasten, n_treffer, statik_ticks, laden_nr, bau_masse, stehend_masse, heil_boden, stueck_kx, stueck_kz, stueck_kippt, erstes_stueck;
int stillstand, anzeige_sparen, bodenschlag, teilt, es_rutscht, haus_lose, arbeitet_nicht; static u32 letzter_eingriff; static int anzeige_voll, ausgesetzt, geplatzt, verschoben; extern u8 koe_voll; extern u16 koe_meide;
int feuer_an, n_laufen;     /* n_laufen: so viele Stuecke rechnet die Physik gerade wirklich, ohne die angehaltenen */
/* Absperrband (kern2/level/level.c, lv_baustelle und lv_sauber): Schutt und Bruchstuecke in 1/16 Block, innerhalb und ausserhalb. nb_ort: ein zerstoerter Block des Nachbarn */
volatile u32 schutt_menge, schutt_aussen, zaehlung; volatile s32 schutt_ox, schutt_oz, nb_ort; static u32 drin[KOE_SZ][2]; const LvLevel *haus_level(int nr);
static const u8 FUELLT[ST_STOFFE] = {0, 10, 5, 11, 2 ST_MIT_STAHL(3)};     /* so viel Schutt gibt ein Block (1/16), wie HOCH in koerper.c: Ein ganzer Block in einem liegenden Brocken zaehlt fuers Band soviel wie ein zerbroeselter */
static inline int drin_(int x, int z) { return drin[z][x >> 5] >> (x & 31) & 1; }
/* Takt der Rechnung: laeuft wie die Bildnummer, beginnt im Schadensmodus aber mit der Zuendung bei 0. So steht jeder Versuch an derselben Stelle seines Umlaufs */
u32 takt_ab;
#ifdef MAC
int takt_fest; /* mac level: den Kern so oft aussetzen lassen wie eine langsame ROM */
#define TAKT_FEST takt_fest
#else
#define TAKT_FEST 0
#endif
#define TAKT (bild_nr - takt_ab)
int bild_umbau(void); volatile u32 n_flieger, still_bilder, ohne_koerper, einsturz, lupe_rest;     /* einsturz: der grosse Moment dieses Versuchs hat begonnen (Zeitlupe, Regiekamera) */

/* --- Protokoll fuer den Nachrechner auf dem Mac (test/nachrechnen.py): jede Aenderung am Kern --- */
#ifdef PROTOKOLL
enum { PR_MAX = 4400, PR_AB = 64 }; volatile u32 protokoll[PR_MAX * 2], protokoll_n, protokoll_voll;     /* je Eintrag: Art 4 Bit, Zelle 12 Bit, Zusatz 16 Bit; dann Wert */
static void pr(u32 art, u32 zelle, u32 w1, u32 w2) {
    static u32 ab; if (protokoll_n >= PR_MAX - 1) { protokoll_voll = 1; return; } volatile u32 *q = &protokoll[protokoll_n * 2]; u32 a = art << 28 | zelle << 16 | (w1 & 0xffff);
    if (art == 9) ab = 0;
    if (art == 1 && protokoll_n && q[-2] == 4u << 28) { u32 z = 10u << 28 | (w1 & 0xffff); q -= 2; protokoll_n--; if (protokoll_n && q[-2] == z) q[-1]++; else { q[0] = z; q[1] = 1; protokoll_n++; } }
    else { q[0] = a; q[1] = w2; protokoll_n++; }
    if (art == 1 && ++ab % PR_AB == 0) { u32 g, h = 2166136261u; const u32 *z = st_zustand(&g); for (g >>= 2; g; g--) h = (h ^ *z++) * 16777619u; q = &protokoll[protokoll_n * 2]; q[0] = 11u << 28; q[1] = h; protokoll_n++; }
}
#else
#define pr(a, b, c, d) ((void)0)
#endif

/* --- Auftraege der Anzeige --- */
enum { AU_KEIN, AU_UEBERGABE, AU_TEILUNG }; typedef struct { u8 typ, k, phase, j, kinder, kind[KOE_KOERPER], bilder; u16 i; u32 stand; } Auftrag; enum { NAU = 24 };
static Auftrag au[NAU]; static int au_an, au_n;
static struct { int an, k, i; u16 rest; } hole; static s8 hole_k[3];
static struct { u8 art; s8 x, y, z, richtung; s16 kraft; u32 tick; } stoss[4]; static int stoss_an;
static struct { u16 zelle, energie; u8 richtung; } sammel[24]; static int sammel_n; static u8 fegen[MAXK];

static int listenplatz(int n) {              /* n freie Plaetze in zliste; schiebt sonst zusammen */
    int e = 0; for (int i = 1; i < MAXK; i++) if (koerper[i].da && koerper[i].z0 + koerper[i].nz > e) e = koerper[i].z0 + koerper[i].nz; if (e + n <= NC) return e;
    int z = 0; for (int r = 0; r < MAXK; r++) { K *m = 0; for (int i = 1; i < MAXK; i++) { K *q = &koerper[i]; if (q->da && q->nz && q->z0 >= z && (!m || q->z0 < m->z0)) m = q; } if (!m) break; for (int i = 0; i < m->nz; i++) zliste[z + i] = zliste[m->z0 + i]; m->z0 = z; z += m->nz; }
    return z;
}
/* Physik (y nach oben, 1/65536 Block) -> Anzeige (y nach unten, 1/256 Einheit) */
static void lage(int nr) {
    const KoeKoerper *p = koe_koerper(nr); K *k = &koerper[nr + 1]; static const s8 d[3] = {1, -1, 1};
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) k->F[i][j] = (s16)(p->R[i][j] * (d[i] * d[j]));
    k->s[0] = (s16)((p->cm[0] >> 4) - MX * B); k->s[1] = (s16)-(p->cm[1] >> 4); k->s[2] = (s16)((p->cm[2] >> 4) - MZ * B);
    k->pos[0] = (p->pos[0] >> 2) - MX * B * 256; k->pos[1] = -(p->pos[1] >> 2); k->pos[2] = (p->pos[2] >> 2) - MZ * B * 256;
}
static void masse_an(int nr) { const KoeKoerper *p = koe_koerper(nr); K *k = &koerper[nr + 1]; for (int a = 0; a < 3; a++) { k->lo[a] = p->lo[a]; k->hi[a] = p->hi[a]; k->halb[a] = (s16)((p->hi[a] - p->lo[a] + 1) * 32); } k->n_alt = p->n; }
static void platz_raeumen(int kn) {          /* Platz wird neu vergeben: Reste sofort abraeumen */
    K *k = &koerper[kn]; if (!k->da) return; for (int i = 0; i < k->nz; i++) { int c = zliste[k->z0 + i]; if (stoff[c] && (bes[c] == kn || zu[c] == kn)) zelle_weg(c); } koerper_leeren(k); fegen[kn] = 0;
}
static Auftrag *auftrag_neu(int typ, int k) { if (au_n >= NAU) return 0; Auftrag *a = &au[(au_an + au_n++) % NAU]; *a = (Auftrag){0}; a->typ = (u8)typ; a->k = (u8)k; return a; }
static void loslassen(int kn) { K *k = &koerper[kn]; if (k->offen) k->offen--; if (!k->offen) { koe_halten((u8)(kn - 1), 0); if (k->leck > 24 && k->leck * 3 > k->nk) ecken_sparen(k); koerper_licht(k); } }

static void aufsetzer(const Auftrag *a) {    /* Staub an der Bruchkante, sobald das Stueck sich loest */
    K *k = &koerper[a->k]; if (!k->nz) return; int n = 5 + k->nz / 60; for (int i = 0; i < n; i++) { s32 p[3]; int c = zliste[k->z0 + zufall(k->nz)]; mitte(c, p); if ((int)KY(c) > k->lo[1] + 1) p[1] = -(s32)k->lo[1] * B; staub_neu(p[0], p[1], p[2], zufall(81) - 40, -zufall(16), zufall(81) - 40, 40 + zufall(30), zufall(2)); }
}
/* Das Stueck ist schon ab, haengt aber noch, bis sein Bild umgebaut ist. Diese Pause gehoert zur Wucht: Es zittert, aechzt und rieselt aus der Fuge */
static void ankuendigen(K *k, int t) {
    k->beben = (u8)(k->nz > 40 ? 1 + t / 6 : 0); if (k->nz <= 40) return; if (t == 2) { int st = stoff[zliste[k->z0 + k->nz / 2]]; klang(st == ST_HOLZ ? TON_KNARREN_3 : TON_AECHZEN_3, 112, 160, -2); }
    if (wackel < 2) wackel = 2; if (t % 3) return; int c = zliste[k->z0 + zufall(k->nz)]; s32 p[3]; mitte(c, p); p[1] = -(s32)k->lo[1] * B; staub_neu(p[0], p[1], p[2], zufall(21) - 10, 30, zufall(21) - 10, 14, zufall(2)); splitter_neu(p[0], p[1], p[2], 0, 60, 0, 0x5070a0, 1);
}
static void bruchstaub(const K *k) {        /* Staub quillt nur dort heraus, wo es gerade gebrochen ist */
    int n = 1 + k->nz / 50; if (n > 4) n = 4; for (int v = 0; v < 24 && n; v++) { int c = zliste[k->z0 + zufall(k->nz)]; if (!bricht_bei(c)) continue; n--; s32 p[3], w[3]; mitte(c, p); welt_ort(k, p, w); int be = stoff[c] == ST_BETON; staub_neu(w[0], klemme(w[1], -2000, -20), w[2], zufall(81) - 40, -zufall(30), zufall(81) - 40, 24 + zufall(16), be); splitter_neu(w[0], w[1], w[2], 0, -30, 0, be ? 0x9098a0 : stoff[c] == ST_HOLZ ? 0x5890c0 : 0x4868b0, 2); }
}
static void NI auftrag_schritt(void) {       /* ein Haeppchen je Bild; setzt anzeige_sparen, wenn es teuer war */
    if (!au_n) return; Auftrag *a = &au[au_an]; K *k = &koerper[a->k]; a->bilder++;
    if (a->typ == AU_UEBERGABE) {
        if (a->phase == 0) { int n = 60 + k->nz * 3; ecken_start(k, n > 1800 ? 1800 : n); for (int d = 0; d < LISTEN; d++) k->fz[d] = koerper[0].fz[d]; a->phase = 1; }
        if (a->phase == 1) { a->i = (u16)umbuchen(k, a->i, n_laufen < 3 && n_koerper < 6 ? (n_koerper < 3 && (k->nz <= 300 || sh_an) ? 160 : 100) : 56);      /* ueber 300 Bloecke kleinere Haeppchen, sonst braucht ein Bild 102 % (Level 8 B) */ anzeige_sparen = 1; if (a->i >= k->nz) { a->stand = flaechen_stand(); a->phase = 2; } ankuendigen(k, a->bilder); return; }
        ankuendigen(k, a->bilder); if (!flaechen_fertig(a->stand)) return;
        k->beben = 0; lage(a->k - 1); aufsetzer(a); loslassen(a->k); licht_neu = 1;
    } else {
        if (a->phase == 0) {                 /* Zellen nach Besitzern ordnen, in einem Zug: rund 40 Takte je Zelle */
            static u16 tausch[NC]; static u8 von[NC]; u16 zahl[MAXK + 1], an[MAXK + 1]; for (int i = 0; i <= MAXK; i++) zahl[i] = 0;
            for (int i = 0; i < k->nz; i++) { int c = zliste[k->z0 + i], w = koe_wem(nach_c24[c]) - 1; if (w < 1) w = MAXK; else if (w != a->k) { int da = 0; for (int j = 0; j < a->kinder; j++) da |= a->kind[j] == w; if (!da) w = a->k; } von[i] = (u8)w; zahl[w]++; tausch[i] = (u16)c; }
            int p = k->z0; an[a->k] = (u16)p; p += zahl[a->k]; an[MAXK] = (u16)p; p += zahl[MAXK]; int altn = zahl[a->k] + zahl[MAXK];
            for (int j = 0; j < a->kinder; j++) { K *q = &koerper[a->kind[j]]; q->z0 = (u16)p; q->nz = zahl[a->kind[j]]; an[a->kind[j]] = (u16)p; p += q->nz; }
            for (int i = 0; i < k->nz; i++) { int w = von[i], c = tausch[i]; zliste[an[w]++] = (u16)c; if (w == MAXK) { zu[c] = FORT; fegen[a->k] = 1; } else zu[c] = (u8)w; }
            k->nz = (u16)altn; a->phase = 1; anzeige_sparen = 1; return; }
        if (a->phase == 1) {
            for (int m = koe_voll ? 34 : n_laufen < 3 ? (n_koerper < 3 ? 110 : 64) : n_laufen < 6 ? 56 : 34; m > 0 && a->j < a->kinder;) { K *q = &koerper[a->kind[a->j]]; if (!a->i) { ecken_start(q, 40 + q->nz * 3); for (int d = 0; d < LISTEN; d++) q->fz[d] = k->fz[d]; } int e = umbuchen(q, a->i, m); m -= e - a->i + 6; a->i = (u16)e; if (e >= q->nz) { a->i = 0; a->j++; } }
            anzeige_sparen = 1; if (a->j >= a->kinder) { a->stand = flaechen_stand(); a->phase = 2; } return; }
        if (!flaechen_fertig(a->stand)) return;
        for (int j = 0; j < a->kinder; j++) { lage(a->kind[j] - 1); if (koerper[a->kind[j]].nz > 6) bruchstaub(&koerper[a->kind[j]]); loslassen(a->kind[j]); } masse_an(a->k - 1); loslassen(a->k); licht_neu = 1;
    }
    au_an = (au_an + 1) % NAU; au_n--;
}
int bild_umbau(void) { return au_n; }          /* wartet ein Stueck darauf, dass sein Bild fertig wird? */
static void auftraege_sofort(int kn) { int g = 4000; while (koerper[kn].offen && au_n && g--) { auftrag_schritt(); flaechen_arbeit(200); } }     /* Notweg, sollte nie laufen */

void ue_entfernen(u16 c) { st_entfernen(c); pr(12, c, 0, 0); }
/* --- Bruchstuecke aus dem Kern holen, hoechstens 64 Bloecke je Bild: 1 sammeln, 3 welche Fuesse halten nicht (uebergabe_ps1.c), 4 Koerper bauen; 2 = Kleinteil --- */
static void zerdrueckt(u16 c, s32 *v);
/* Ein geloestes Haus, das noch auf seinen Fuessen steht, hat gerade Bloecke verloren: dieselbe Fussrechnung wie bei der Uebergabe noch einmal, mit dem, was
   uebrig ist (hole.an 5). Gilt nur, solange es an seinem Platz steht; danach rechnet allein die Koerperphysik */
static u16 nachsehen_; static int geholt, wartet;
static int am_platz(const KoeKoerper *p) { if (p->n < 25 || (p->zustand != KOE_WACHT && p->zustand != KOE_RUHT) || p->R[0][0] < 16300 || p->R[1][1] < 16300) return 0; for (int i = 0; i < 3; i++) { s32 d = p->pos[i] - p->cm[i] * 64; if (d > 12000 || d < -12000) return 0; } return 1; }
static StStueck fs; static void fuss_probe(void) {
    if (hole.an == 5) { if (!ue_rechnen(&fs, 255)) return; for (int i = 0, c; (c = ue_zerdrueckt(i)) >= 0; i++) koe_abreissen((u16)c); n_zerdrueckt = lv_zerdrueckt; hole.an = 0; return; }
    if (!nachsehen_ || hole.an || wartet) return; int k = 0; while (!(nachsehen_ >> k & 1)) k++; const KoeKoerper *p = koe_koerper((u8)k); if (koerper[k + 1].offen || p->halten) return; nachsehen_ &= (u16)~(1u << k); if (!am_platz(p)) return;
    ue_anfang(); for (int y = p->lo[1]; y <= p->hi[1]; y++) for (int z = p->lo[2]; z <= p->hi[2]; z++) for (int x = p->lo[0], c = KOE_IDX(x, y, z); x <= p->hi[0]; x++, c++) if (koe_wem((u16)c) == k + 2) { StBlock b = {0}; b.zelle = (u16)c; b.stoff = koe_stoff((u16)c); ue_block(&b); }
    fs = (StStueck){0}; fs.bloecke = (u16)ue_n(); fs.masse = (u32)p->masse; fs.sx = fs.dx = (s16)(p->cm[0] >> 2); fs.sy = fs.dy = (s16)(p->cm[1] >> 2); fs.sz = fs.dz = (s16)(p->cm[2] >> 2); hole.an = 5; anzeige_sparen = 1;
}
static StStueck s; static void NI stuecke_holen(void) {
    int m = n_laufen >= 3 ? 64 : n_koerper > 6 ? 128 : n_laufen || hole.an == 4 || n_koerper > 3 ? 192 : 256; geholt = 0;     /* faellt noch wenig, ist Zeit genug: Je groesser die Portion, desto kuerzer haengt das Haus in der Luft */
    while (m > 0) {
        if (hole.an == 3) { geholt = 64; if (!ue_rechnen(&s, (u8)hole.k)) return; n_zerdrueckt = lv_zerdrueckt; hole.an = 4; hole.i = 0; geholt = 64; return; }     /* hat sein Bild fuer sich */
        if (hole.an == 4) { K *k = &koerper[hole.k + 1]; int e = ue_n();
            while (m > 0 && hole.i < e) { u16 q; int bleibt = ue_hole(hole.i++, &q), c = nach_pi[q]; m--; geholt++; if (bleibt) { koe_neu_block(q); zliste[k->z0 + k->nz++] = (u16)c; } else { s32 v[3], w[3]; zerdrueckt(q, v); mitte(c, w); koe_ab(q, v); zelle_weg(c); staub_neu(w[0], w[1], w[2], zufall(65) - 32, -zufall(20), zufall(65) - 32, 40, 1); licht_neu = 1; } }
            if (hole.i < e) return;
            koe_neu_fertig(hole_k[0], hole_k[1], (u8)hole_k[2]); if (!k->nz) koerper_leeren(k); else { koe_halten((u8)hole.k, 1); masse_an(hole.k); lage(hole.k); auftrag_neu(AU_UEBERGABE, hole.k + 1); }
            hole.an = 0; uebergabe = 0; continue; }
        if (!hole.an) {
            if (!wartet) { int lose = st_lose_(); if (!st_stueck(&s)) { if (lose != st_lose_()) pr(15, 0, 0, 0); return; } /* auch das vergebliche Holen aendert den Kern */ pr(5, 0, 0, 0); wartet = 1; }
            if (s.bloecke <= 4) { hole.an = 2; hole.rest = s.bloecke; wartet = 0; }
            else { if (au_n >= NAU - 2) return; int nr = koe_neu(); if (nr == 255) return; wartet = 0; if (koerper[nr + 1].offen) auftraege_sofort(nr + 1); platz_raeumen(nr + 1);
                K *k = &koerper[nr + 1]; int z0 = listenplatz(s.bloecke); *k = (K){0}; k->da = 1; k->z0 = (u16)z0; k->offen = 1; hole.an = 1; hole.k = nr; hole.rest = s.bloecke; koe_halten((u8)nr, 1); ue_anfang();
                stueck_groesse = s.bloecke; if (s.bloecke > stueck_max) { stueck_max = s.bloecke; stueck_kx = (u32)(s32)s.kx; stueck_kz = (u32)(s32)s.kz; stueck_kippt = s.kippt; } if (!erstes_stueck) erstes_stueck = bild_nr; }
            n_stuecke++; uebergabe = s.bloecke; hole_k[0] = s.kx; hole_k[1] = s.kz; hole_k[2] = (s8)s.kippt; }
        StBlock b; int n = 0, da = 0;
        while (m > 0 && (da = st_stueck_block(&b))) { m--; n++; int c = nach_pi[b.zelle];
            if (hole.an == 2) { s32 v[3]; zerdrueckt(b.zelle, v); koe_ab(b.zelle, v); zelle_weg(c); licht_neu = 1; }
            else { ue_block(&b); zu[c] = (u8)(hole.k + 1); } }
        geholt += n; if (n) pr(6, 0, 0, (u32)n);
        if (da) return;                      /* Portion voll, naechstes Bild weiter */
        pr(7, 0, 0, 0); if (hole.an == 1) { hole.an = 3; if (geholt) return; } else { hole.an = 0; uebergabe = 0; }
    }
}

/* --- Zerstoerte Bloecke und Risse --- */
static u32 streu(u32 v) { v = (v ^ 0x5bd1u) * 0x9E3779B1u; return v ^ v >> 15; }
static void zerdrueckt(u16 c, s32 *v) {      /* Schwung eines zerstoerten Blocks: aus dem letzten Treffer in der Naehe, sonst nur Streuung. 1/65536 Block je Tick */
    int p = nach_pi[c], x = KX(p), y = KY(p), z = KZ(p); u32 h = streu(c); v[0] = (s32)(h & 0x1fff) - 0x1000; v[1] = 0; v[2] = (s32)(h >> 13 & 0x1fff) - 0x1000;
    for (int i = 0; i < 4; i++) { if (!stoss[i].art || statik_ticks - stoss[i].tick > 3) continue; int dx = x - stoss[i].x, dy = y - stoss[i].y, dz = z - stoss[i].z, q = dx * dx + dy * dy + dz * dz; if (q > 16) continue;
        if (stoss[i].art == 2) { s32 k = (s32)stoss[i].kraft * 256 / (2 + q); v[0] += dx * k; v[1] += dy > 0 ? dy * k : k / 3; v[2] += dz * k; }
        else { s32 k = (s32)stoss[i].kraft * 256 / (1 + q); static const s8 r[6][3] = {{-1, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 0, 1}, {0, -1, 0}, {0, 1, 0}}; const s8 *e = r[(int)stoss[i].richtung]; v[0] += e[0] * k; v[1] += e[1] * k + k / 6; v[2] += e[2] * k; } }
    for (int i = 0; i < 3; i++) v[i] = klemme(v[i], -52000, 52000);
}
static u32 aend_teil;
static void NI haus_aenderungen(void) {
    int n = 0; u32 gelesen = 0; u16 a; aend_teil = 0;     /* hoechstens 20 platzende Bloecke je Bild, der Rest wartet im Kern */
    for (;;) { if (n >= 20) { aend_teil = gelesen; break; } if ((a = st_aenderung()) == ST_KEINE) break; gelesen++; int c = nach_pi[a]; if (sh_laeuft && !st_zelle(a)) sh_weg(a); if (!stoff[c] || zu[c]) continue;
        if (!st_zelle(a)) { s32 v[3], p[3]; int st = stoff[c]; zerdrueckt(a, v); mitte(c, p); s32 ax = v[0] >> 8, ay = -(v[1] >> 8), az = v[2] >> 8;
            static const u32 fa[6] = {0, 0x4060a8, 0x4c80b0, 0x949ca0, 0xfff0e8, 0x78a8c8}; splitter_neu(p[0], p[1], p[2], ax / 2, ay / 2, az / 2, fa[st], st == ST_GLAS ? 12 : 3); if (st == ST_BETON && zufall(3) == 0) funken_neu(p[0], p[1], p[2], ax / 2, 0, az / 2, 80, 3);
            if (n < 16 && st != ST_GLAS) truemmer_neu(p[0] + zufall(40) - 20, p[1], p[2], ax + zufall(129) - 64, ay - zufall(90), az + zufall(129) - 64, st, 1);
            if (n < 10) staub_neu(p[0], p[1], p[2], ax / 4 + zufall(33) - 16, -zufall(30), az / 4 + zufall(33) - 16, 38 + zufall(26), st != ST_ZIEGEL && st != ST_HOLZ);
            koe_ab(a, v); sammeln = 1; zelle_weg(c); sammeln = 0; umfeld_kasten(klemme(KX(c) - 1, 0, NX - 1), klemme(KX(c) + 1, 0, NX - 1), klemme(KY(c) - 1, 0, NY - 1), klemme(KY(c) + 1, 0, NY - 1), klemme(KZ(c) - 1, 0, NZ - 1), klemme(KZ(c) + 1, 0, NZ - 1)); licht_neu = 1; n++; }
        else riss_setzen(c, st_riss(a)); }
    geplatzt = n; if (n) anzeige_sparen = 1;
}
static void NI kern_ereignisse(void) {
    StEreignis e; int riesel = 0; while (st_ereignis(&e)) { n_ereignisse[e.art & 7]++; still_bilder = 0; if (e.zelle >= NC) continue; s32 p[3]; mitte(nach_pi[e.zelle], p); u32 xy; klang_kern(&e, punkt(p[0], p[1], p[2], &xy) < 170 ? 160 : (s16)xy);
        if (e.art == ST_E_KNARREN && riesel++ < 2) staub_neu(p[0] + zufall(41) - 20, p[1] + 30, p[2] + zufall(41) - 20, zufall(9) - 4, 10, zufall(9) - 4, 16, 1);
        else if (e.art == ST_E_RISS && riesel++ < 3) { staub_neu(p[0] + zufall(41) - 20, p[1] + 24, p[2] + zufall(41) - 20, zufall(17) - 8, 12, zufall(17) - 8, 20, zufall(2)); splitter_neu(p[0], p[1], p[2], 0, 30, 0, 0x5070a0, 1); }
        else if (e.art == ST_E_BRUCH && riesel++ < 4) { splitter_neu(p[0], p[1], p[2], 0, 0, 0, 0x5070a0, 2); if (zufall(3) == 0) staub_neu(p[0], p[1], p[2], zufall(41) - 20, 6, zufall(41) - 20, 26, zufall(2)); if (wackel < 2) wackel = 2; } }
    pr(4, 0, aend_teil, 0);
}

/* --- Physik --- */
static int schirm_x(s32 x, s32 y, s32 z) { u32 a; return punkt(x, y, z, &a) < 170 ? 160 : (s16)a; }
static int wucht;                            /* der erste schwere Aufschlag nach dem Fall steht noch aus: Er beendet die Zeitlupe und schickt eine Welle los */
static int wucht_da(void) { if (!wucht || (zeitlupe && lupe_rest > 44)) return 0; wucht = 0; if (lupe_rest > 8) lupe_rest = 8; return 1; }
static u16 spitze[KOE_KOERPER];              /* hoechstes Tempo seit Beginn des Falls */
static void gebremst(int i, K *k, const KoeKoerper *p) {      /* Gleitet das Haus ueber zerdrueckte Beine zu Boden, meldet die Physik keinen Stoss. Verliert es ploetzlich sein halbes Tempo, ist das der Aufschlag */
    if (p->tempo > spitze[i]) spitze[i] = p->tempo; if (spitze[i] < 9000 || p->tempo > spitze[i] / 2 || !wucht_da()) return;
    s32 hx, hz, x = k->pos[0] >> 8, z = k->pos[2] >> 8, y = klemme(-(p->unten[1] >> 10), -2000, 0); umriss(k, &hx, &hz); if (wackel < 14) wackel = 14; ausklang = 150; bodenschlag = 1; klang_wucht(klemme(70 + spitze[i] / 400, 80, 120), schirm_x(x, y, z)); sturzwelle(x, 0, z, (int)hx, (int)hz, 130, 0);      /* am Boden, auch wenn das Haus noch auf den Beinen sitzt */
}
static void aufprall(const KoeEreignis *e) { /* staerke logarithmisch: 16 = doppelt */
    s32 w[3] = {(e->ort[0] >> 2) - MX * B, -(e->ort[1] >> 2), (e->ort[2] >> 2) - MZ * B}; K *k = &koerper[e->koerper + 1]; int gross = e->wert, st = e->staerke;
    klang_aufprall(gross, klemme((st - 50) * 2, 16, 255), schirm_x(w[0], w[1], w[2])); if (gross > 60 && st > 62 && wucht_da()) { wackel = 16; klang_wucht(klemme(st, 90, 127), schirm_x(w[0], w[1], w[2])); if (st > 90) welle_start(w[0], klemme(w[1], -2000, -20), w[2]); } else if (gross > 120 && st > 120) { if (wackel < 16) wackel = 16; } else if (gross > 20 && st > 90 && wackel < 7) wackel = 7;
    if (st < 60) return; bodenschlag = 1; if (gross > 40) ausklang = 150; int farbe = zufall(3) == 0; s32 hx, hz; umriss(k, &hx, &hz);
    if (gross > 12) sturzwelle(k->pos[0] >> 8, klemme(w[1], -2000, 0), k->pos[2] >> 8, (int)hx, (int)hz, klemme(st - 60 + gross / 3, 20, 220), farbe);
    else for (int i = 0; i < 2 + gross / 5; i++) staub_neu(w[0] + zufall(65) - 32, klemme(w[1], -2000, -16), w[2] + zufall(65) - 32, zufall(161) - 80, -zufall(36), zufall(161) - 80, 26 + zufall(16), farbe);
    splitter_neu(w[0], w[1] - 10, w[2], 0, -60, 0, 0x5070a0, 4);
}
static void geteilt(int neu, int alt) {
    teilt = 1;
    Auftrag *a = 0; int nk = neu + 1, ak = alt + 1; for (int i = 0; i < au_n; i++) { Auftrag *q = &au[(au_an + i) % NAU]; if (q->typ == AU_TEILUNG && q->k == ak && !q->phase && !q->bilder) a = q; }
    if (koerper[nk].offen) auftraege_sofort(nk); platz_raeumen(nk);
    if (!a) { a = auftrag_neu(AU_TEILUNG, ak); if (!a) return; koerper[ak].offen++; koe_halten((u8)alt, 1); }
    K *q = &koerper[nk]; *q = (K){0}; q->da = 1; q->offen = 1; q->z0 = 0; q->nz = 0; koe_halten((u8)neu, 1); masse_an(neu); lage(neu); a->kind[a->kinder++] = (u8)nk;
}
static void NI fegen_schritt(void) {         /* Bloecke, die ein Koerper verloren hat, verschwinden aus seinem Bild: der lose Block fliegt schon */
    int m = koe_meide ? 18 : koe_voll ? 5 : n_koerper > 6 ? 12 : 24; for (int kn = 1; kn < MAXK; kn++) { K *k = &koerper[kn]; if (!k->da || k->offen) continue; const KoeKoerper *p = koe_koerper((u8)(kn - 1)); int tot = p->zustand == KOE_FREI;
        if (!fegen[kn] && !tot && p->n == k->n_alt) continue; if (m <= 0) { fegen[kn] = 1; continue; }
        int rest = 0, z = k->z0; for (int i = 0; i < k->nz; i++) { int c = zliste[k->z0 + i]; if (!stoff[c]) continue; if (koe_wem(nach_c24[c]) == kn + 1 && !tot) { zliste[z++] = (u16)c; continue; } if (m-- > 0) zelle_weg(c); else { zliste[z++] = (u16)c; rest = 1; } }
        k->nz = (u16)(z - k->z0); fegen[kn] = (u8)rest; k->n_alt = p->n; if (tot && !rest) koerper_leeren(k); anzeige_sparen = 1; }
}
/* Zeitlupe: Die Physik rechnet jedes zweite Bild einen ganzen Schritt, dazwischen zeigt die Anzeige die Mitte zweier Lagen. Halbe Schritte (koe_tick(1))
   liessen Stuecke zu frueh einschlafen; so bleibt der Einsturz derselbe wie ohne Zeitlupe */
static void zwischenlage(int i, int neu) {
    K *k = &koerper[i + 1]; if (!neu) { lage(i); return; } s16 F[3][3], s[3]; s32 q[3]; for (int a = 0; a < 3; a++) { q[a] = k->pos[a]; s[a] = k->s[a]; for (int b = 0; b < 3; b++) F[a][b] = k->F[a][b]; }
    lage(i); if (k->alter < 2 || s[0] != k->s[0] || s[1] != k->s[1] || s[2] != k->s[2]) return;
    for (int a = 0; a < 3; a++) { k->pos[a] = q[a] + (k->pos[a] - q[a]) / 2; for (int b = 0; b < 3; b++) k->F[a][b] = (s16)((F[a][b] + k->F[a][b]) >> 1); }
}
static int lupe_wartet;
static void fahne(const K *k) {              /* ein grosses Stueck faellt: Staub reisst von seiner Unterkante ab */
    s32 hx, hz; umriss(k, &hx, &hz); s32 hy = 0; for (int j = 0; j < 3; j++) hy += (k->F[1][j] < 0 ? -k->F[1][j] : k->F[1][j]) * k->halb[j] >> 14; s32 a = zufall(4), t = zufall(257) - 128, x = a < 2 ? (a ? hx : -hx) : hx * t >> 7, z = a < 2 ? hz * t >> 7 : a & 1 ? hz : -hz;
    staub_neu((k->pos[0] >> 8) + x, klemme((k->pos[1] >> 8) + hy, -2000, -20), (k->pos[2] >> 8) + z, a < 2 ? (a ? 60 : -60) : 0, 10, a < 2 ? 0 : a & 1 ? 60 : -60, 24 + zufall(20), zufall(3) == 0);
}
static void NI physik(void) {
    int rechnet = !zeitlupe || TAKT & 1; if (!rechnet) { for (int i = 0; i < KOE_KOERPER; i++) if (koerper[i + 1].da && !koerper[i + 1].ruht && koe_koerper((u8)i)->zustand != KOE_BAUT && koe_koerper((u8)i)->zustand != KOE_FREI) lage(i); if (lupe_rest) lupe_rest--; if (!lupe_rest) zeitlupe = 0; return; }
    Zeit t = zeit(); nachsehen_ |= (u16)koe_wunden(); koe_tick(0); lv_ue_danach(); u32 d = takte(t, zeit()); koerper_takte = d; if (d > koerper_max) koerper_max = d;
    gte_matrix(&Rm); gte_versatz(T[0], T[1], T[2]);
    KoeEreignis e; while (koe_ereignis(&e)) { if (e.art == KOE_E_AUFPRALL) aufprall(&e); else if (e.art == KOE_E_GETEILT) geteilt(e.koerper, e.wert); else if (e.art == KOE_E_RUHT) licht_neu = 1; else if (e.art == KOE_E_BROCKEN) { s32 x = (e.ort[0] >> 2) - MX * B, y = -(e.ort[1] >> 2), z = (e.ort[2] >> 2) - MZ * B; klang_aufprall(1, 60, schirm_x(x, y, z)); if (zufall(2)) staub_neu(x, klemme(y, -2000, -16), z, zufall(61) - 30, -12, zufall(61) - 30, 20, zufall(2)); } }
    n_koerper = n_laufen = 0; es_rutscht = haus_lose = 0; int gross = 0, faellt = 0; for (int i = 0; i < KOE_KOERPER; i++) { K *k = &koerper[i + 1]; const KoeKoerper *p = koe_koerper((u8)i); if (!k->da) continue; if (p->zustand == KOE_FREI) continue;
        int r = p->zustand == KOE_RUHT; if (r && (u32)p->masse * 2 > heil_masse && am_platz(p)) haus_lose = 1; if (k->ruht && r) continue; if (!r && p->tempo > 1500 && p->n >= 24) es_rutscht = 1; if (p->zustand != KOE_BAUT) zwischenlage(i, (int)zeitlupe); k->ruht = (u8)r; k->alter++; if (!r) { n_koerper++; n_laufen += !p->halten; if (!p->halten && p->tempo > 2200 && p->masse * 16u > heil_masse && (bild_nr + (u32)i) % 3 == 0) fahne(k); if (!p->halten && p->tempo > 1500 && (u32)p->masse * 5 >= heil_masse) { gross = 1; if (p->tempo > 7000) faellt = 1; }
            if (wucht && (u32)p->masse * 5 >= heil_masse) gebremst(i, k, p); } if (!k->offen && (r || ((k->alter + i) % 5 == 0 && !(koe_voll && n_koerper > 4)))) koerper_licht(k); }
    /* Einsturz: ein Stueck mit einem Fuenftel der Hausmasse faellt, oder 25 % fallen binnen 1 s. Einmal je Versuch, 2 s halbes Tempo (ENTWURF 6) */
    { static u8 alt[4]; static u32 von; if (von != laden_nr) { von = laden_nr; for (int i = 0; i < 4; i++) alt[i] = 0; } if (TAKT % 8 == 0) { if (gefallen >= alt[TAKT / 8 % 4] + 25u) gross = 1; alt[TAKT / 8 % 4] = (u8)gefallen; } }
    if (gross && !einsturz) { einsturz = 1;
#ifndef OHNE_LUPE
        lupe_wartet = 90;
#endif
    }
    if (lupe_wartet) { lupe_wartet--; if (faellt) { lupe_wartet = 0; lupe_rest = 60; zeitlupe = 1; wucht = 1; klang_fall(); for (int i = 0; i < KOE_KOERPER; i++) spitze[i] = 0; } }     /* erst wenn es wirklich faellt (etwa 5 Ticks freier Fall): Die Kamera ist dann schon unterwegs */
 if (lupe_rest && !--lupe_rest) zeitlupe = 0;
    /* Lasten zurueck in den Kern. Treffer unterbrechen seinen Umlauf, deshalb gesammelt alle 6 Ticks */
    KoeLast l; while (koe_last(&l)) { n_lasten++; if (l.zelle >= NC || !st_zelle(l.zelle) || zu[nach_pi[l.zelle]]) continue; if (sh_laeuft && l.dauer) sh_last(l.zelle, l.gewicht, l.energie); st_auflast(l.zelle, l.gewicht, l.dauer); pr(3, l.zelle, l.dauer, l.gewicht); if (!l.energie) continue;
        int i = 0; while (i < sammel_n && sammel[i].zelle != l.zelle) i++; if (i == 24) continue; if (i == sammel_n) { sammel_n++; sammel[i].zelle = l.zelle; sammel[i].energie = 0; } sammel[i].richtung = l.richtung; u32 s = sammel[i].energie + l.energie; sammel[i].energie = (u16)(s > 65535 ? 65535 : s); }
}
static void NI sammel_leeren(void) {
    if (!sammel_n || (TAKT % 6 && sammel_n < 20)) return;
    for (int i = 0; i < sammel_n; i++) { u16 c = sammel[i].zelle; if (!st_zelle(c) || zu[nach_pi[c]]) continue; st_treffer(c, sammel[i].richtung, sammel[i].energie); n_treffer++; pr(2, c, sammel[i].richtung, sammel[i].energie); } sammel_n = 0;
}

/* --- Eingriffe von aussen --- */
static void merken(int art, int c, int r, int kraft) { stoss[stoss_an].art = (u8)art; stoss[stoss_an].x = (s8)KX(c); stoss[stoss_an].y = (s8)KY(c); stoss[stoss_an].z = (s8)KZ(c); stoss[stoss_an].richtung = (s8)r; stoss[stoss_an].kraft = (s16)kraft; stoss[stoss_an].tick = statik_ticks; stoss_an = (stoss_an + 1) & 3; letzter_eingriff = bild_nr; n_eingriffe++; }
int greifbar(int c) { return stoff[c] && zu[c] != FORT && !koerper[zu[c]].offen; }     /* steht oder gehoert zu einem Bruchstueck, dessen Bild fertig umgebaut ist */
void block_ort(int c, const s32 *l, s32 *w) {       /* Punkt l (Anzeige, Haus am alten Platz) dorthin, wo sein Block jetzt wirklich ist */
    s32 q[3] = {l[0], l[1], l[2]}; if (zu[c] && zu[c] != FORT && koerper[zu[c]].da && !koerper[zu[c]].offen) welt_ort(&koerper[zu[c]], q, w); else for (int i = 0; i < 3; i++) w[i] = q[i]; }
int schlagen(int c, int richtung, int energie) { u16 q = nach_c24[c]; if (!greifbar(c)) return 0; merken(1, c, richtung, energie);
    if (zu[c]) { int weg = koe_treffer(q, (u8)richtung, (u16)energie); if (!weg) riss_setzen(c, 2); return weg; }     /* geloestes Stueck: der Schaden geht an die Koerperphysik */
    st_treffer(q, (u8)richtung, (u16)energie); pr(2, q, (u32)richtung, (u32)energie); if (st_zelle(q)) { riss_setzen(c, 1); return 0; } return 1; }     /* 1 = Block ist weg */
void feuer_treffer(u16 q, u8 richtung, u16 energie) { st_treffer(q, richtung, energie); pr(2, q, richtung, energie); if (st_zelle(q)) riss_setzen(nach_pi[q], 2); else { s32 p[3]; mitte(nach_pi[q], p); staub_neu(p[0], p[1], p[2], 0, -20, 0, 40, 1); } }
int sprengen(int c, int radius, int energie) {
    s32 l[3], w[3]; mitte(c, l); block_ort(c, l, w); int x = (w[0] >> 6) + MX, y = -w[1] >> 6, z = (w[2] >> 6) + MZ, innen = (u32)x < NX && (u32)y < NY && (u32)z < NZ; merken(2, innen ? PI(x, y, z) : c, 0, 190);     /* haengt die Ladung an einem Bruchstueck, knallt sie dort, wo es jetzt ist */
    if (innen) { u16 q = nach_c24[PI(x, y, z)]; st_sprengung(q, (u8)radius, (u16)energie); pr(8, q, (u32)radius, (u32)energie); if (feuer_an) lv_feuer_an(q); }
    s32 o[3] = {(w[0] + MX * B) * 1024, -w[1] * 1024, (w[2] + MZ * B) * 1024}; koe_sprengung(o, radius, energie); koe_druck(o, 6, 26000); return 1;
}
int bruecke_ruht(void) { return still_bilder > 6 && (st_ruht() || still_bilder > 150); }     /* 5 s ohne ein einziges Ereignis gelten auch als Ruhe */

/* --- Ablauf je Bild --- */
/* Schadensmodus: Folgeschaeden je Takt, dann die Frage, ob abgerechnet wird */
static void sh_knallen(u16 c, u8 radius, u16 energie) { knall_bild(nach_pi[c], 1); sprengen(nach_pi[c], radius, energie); }
#ifdef SPUR
volatile u32 spur[400], spur2[400];
#endif
static void NI sh_schritt(void) {
    sh_takt(sh_knallen); int gross = 0; for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *q = koe_koerper((u8)i); gross |= q->zustand == KOE_WACHT && q->n >= 12 && q->tempo > 2500; if (koerper[i + 1].offen) gross = 1; }
#ifdef SPUR                                  /* Pruefbau: Summe ueber alle Koerper je vier Takte, zum Vergleich mit dem Mac. SPUR > 1: ab diesem Takt jeder Koerper einzeln */
    extern volatile u32 spur[400], spur2[400]; u32 t = sh_uhr(); int w_ = SPUR > 1 ? (int)(t - SPUR) * KOE_KOERPER : 0; if (SPUR > 1 && w_ >= 0 && w_ + KOE_KOERPER <= 400) for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *q = koe_koerper((u8)i); u32 h = 0; for (int j = 0; j < 3; j++) h = h * 31 + (u32)q->pos[j]; spur[w_ + i] = h; spur2[w_ + i] = (u32)q->zustand << 24 | q->n; }
    if (SPUR < 2 && t % 4 == 0 && t < 1600) { u32 h = gefallen, g; for (int i = 0; i < KOE_KOERPER; i++) { const KoeKoerper *q = koe_koerper((u8)i); h = h * 31 + q->zustand; if (q->zustand) for (int j = 0; j < 3; j++) h = h * 31 + (u32)q->pos[j]; } spur[t / 4] = h; const u32 *z = st_zustand(&g); h = 0; for (g /= 4; g > 16; g -= 16, z += 16) h = h * 31 + z[0] + z[5] * 7 + z[11] * 13; spur2[t / 4] = h; }
#endif
    sh_fertig((u8)(zuend < 0 && bruecke_ruht() && !hole.an && !wartet), (u8)(gross || hole.an || wartet || zuend >= 0));
}
void NI bruecke_vor(void) {
#ifdef GANZ                                  /* Nur Belastungsprobe: unterste Lage des Hauses auf einen Schlag weg, das ganze Haus geht als ein Stueck ab */
    if (statik_ticks == 60) for (int c = 0; c < NX * NZ; c++) if (stoff[nach_pi[c]] && !nachbar[nach_pi[c]]) st_entfernen((u16)c);
#endif
    if (sh_laeuft && !(zeitlupe && TAKT & 1)) sh_schritt();
    bodenschlag = teilt = 0; koe_meide = 0; for (int i = 0; i < KOE_KOERPER; i++) { const K *k = &koerper[i + 1]; if (k->da && (k->offen || k->nz > 24) && koe_koerper((u8)i)->zustand == KOE_FREI) koe_meide |= (u16)(1u << i); } int schwer = n_koerper && st_schwer(); anzeige_sparen = 0; fuss_probe(); if (hole.an != 5) stuecke_holen(); haus_aenderungen(); kern_ereignisse(); physik(); if (teilt) anzeige_sparen = 1; /* Teilen ist das Teuerste, was die Physik tut: alles Aufschiebbare wartet ein Bild */ else fegen_schritt(); if (geholt >= 24 || teilt) anzeige_sparen = 1; else if (n_laufen <= 3 || (n_koerper > 6 && koe_voll && !verschoben ? (verschoben = 1, 0) : TAKT & 1)) { verschoben = 0; auftrag_schritt(); }     /* im Gedraenge abwechselnd: ein Bild Umbau, ein Bild Kern */
    sammel_leeren(); truemmer_abgleich(); if (n_koerper || n_flieger || hole.an || au_n || lv_feuer.n || geholt || geplatzt) still_bilder = ohne_koerper = 0; else { ohne_koerper++; if (still_bilder < 9999) still_bilder++; } anzeige_voll = anzeige_sparen; anzeige_sparen |= schwer;
    /* Brennt es, faellt etwas Grosses, bricht oder knarrt der Kern? Dann ist der Versuch noch offen. Ein zitternder Brocken allein zaehlt nicht */
    { static u32 alt; u32 e = 0; for (int i = 0; i < 8; i++) e += n_ereignisse[i]; if (e != alt || lv_feuer.n || es_rutscht || hole.an || wartet || au_n || geplatzt || lupe_wartet || zeitlupe) arbeitet_nicht = 0; else if (arbeitet_nicht < 9999) arbeitet_nicht++; alt = e; }
    /* Stand zaehlen, reihum ein Achtel der Zellen je Bild. Es zaehlt, was man sieht (ENTWURF 4): Gefallen ist, was zertruemmert ist oder
       1 Block tiefer (7/8, wie lv_liegt) oder 2 Bloecke seitlich von seinem Platz liegt. Geloest, aber noch am Platz, zaehlt als stehend */
    if (!teilt && (n_koerper < 6 || TAKT & 1)) { static u32 m, n, g, hs[2], hh[2]; static s32 wx, wz, mx, mz; static u32 sg, sa; static int q; static u32 von; if (von != laden_nr) { von = laden_nr; m = n = g = 0; sg = sa = 0; mx = mz = 0; wx = wz = 0; q = 0; for (int j = 0; j < 2; j++) hh[j] = hs[j] = 0; }     /* neu geladen: die halbe Zaehlung vom alten Haus gilt nicht */
        for (int i = q / (NC / 8) * (KOE_SX * KOE_SZ / 8), e = i + KOE_SX * KOE_SZ / 8; i < e; i++) { int x = i % KOE_SX, z = i / KOE_SX, h = koe_schutt((s16)(x - KOE_RAND), (s16)(z - KOE_RAND)); if (h < 4) continue; sg += (u32)h; if (!drin_(x, z)) { sa += (u32)h; mx += h * (x - KOE_RAND); mz += h * (z - KOE_RAND); } }     /* unter 1/4 Block zaehlt nicht */
        for (int i = 0; i < NC / 8; i++, q++) { int c = nach_pi[q], s = heil[c], w, re = q % NX >= NX / 3; if (!s) continue; if (!nachbar[c]) hh[re] += ST_STOFF[s].gewicht; w = koe_wem((u16)q); if (nachbar[c]) { if (w == 1) n++; else nb_ort = q; continue; } if (!w) continue;
        if (w > 1) { const KoeKoerper *p = koe_koerper((u8)(w - 2)); s32 l[3] = {q % NX, q / (NX * NZ), q / NX % NZ}, d[3], a[3]; for (int j = 0; j < 3; j++) a[j] = (l[j] * 1024 + 512 - p->cm[j]) >> 2;
            for (int j = 0; j < 3; j++) d[j] = klemme((p->pos[j] >> 8) - (l[j] * 256 + 128) + ((p->R[j][0] * a[0] + p->R[j][1] * a[1] + p->R[j][2] * a[2]) >> 14), -20000, 20000); g++; wx += d[0]; wz += d[2];
            { int x = (l[0] * 256 + 128 + d[0]) >> 8, z = (l[2] * 256 + 128 + d[2]) >> 8; if ((u32)(x + KOE_RAND) < KOE_SX && (u32)(z + KOE_RAND) < KOE_SZ) { int f = FUELLT[s]; sg += (u32)f; if (!drin_(x + KOE_RAND, z + KOE_RAND)) { sa += (u32)f; mx += f * x; mz += f * z; } } }
            if ((p->zustand == KOE_RUHT || (p->tempo < 1500 && !p->halten)) && (d[1] <= -224 || d[0] * d[0] + d[2] * d[2] >= 512 * 512)) continue; }     /* erst, wenn es liegt */
        m += ST_STOFF[s].gewicht; hs[re] += ST_STOFF[s].gewicht; } if (q >= NC) { stehend_masse = m; { u32 g_ = (heil_masse - m) * 100 / heil_masse; if (g_ > gefallen) gefallen = g_; }     /* nie rueckwaerts: Was einmal unten lag, ist gefallen */ nachbar_weg = nachbar_n - n; schutt_menge = sg; schutt_aussen = sa; if (sa) { schutt_ox = mx * 16 / (s32)sa + 8; schutt_oz = mz * 16 / (s32)sa + 8; } zaehlung++; sg = sa = 0; mx = mz = 0; schub_x = g ? wx / (s32)g : 0; schub_z = g ? wz / (s32)g : 0; for (int j = 0; j < 2; j++) { halb_weg[j] = hh[j] ? (hh[j] - hs[j]) * 100 / hh[j] : 0; hh[j] = hs[j] = 0; } m = n = g = 0; wx = wz = 0; q = 0; } }
}
static void st_lauf(unsigned ae) { st_tick((u16)ae); }
void NI bruecke_statik(void) {               /* in der Zeitlupe laeuft auch der Kern halb so schnell; im Gedraenge kleinere Portionen */
    /* Ein geloestes Stueck haengt fest, bis sein Bild umgebaut ist (bis zu 1 s). So lange wartet auch der Kern: Sonst brennt und bricht es unter dem haengenden
       Stueck weiter, und derselbe Eingriff endet mal so, mal so. Gemessen in Level 7, Weg A, 10 Laeufe: ohne Warten 41-96 % gefallen, mit Warten 87-89 % */
    { int u = hole.an; for (int i = 0; i < au_n; i++) u |= au[(au_an + i) % NAU].typ == AU_UEBERGABE; if (u) return; }
    if (zeitlupe && TAKT & 1) return;
    if (koe_voll && n_koerper > 4 && ausgesetzt < 2) { ausgesetzt++; return; }     /* teurer Tick im Gedraenge: der Kern wartet, hoechstens zwei Bilder am Stueck. Nach Anzahl der Kontakte, nicht nach Zeit */
    if (((anzeige_voll && n_koerper > 3) || geplatzt > 5 || (n_koerper && (sh_an || TAKT_FEST ? n_laufen > 2 : koerper_takte > 180000))) && !ausgesetzt) { ausgesetzt = 1; return; } ausgesetzt = 0;     /* Umbau oder viele platzende Bloecke, wache Koerper und Kern im selben Bild sind zu viel: der Kern setzt aus, nie zweimal hintereinander */
    /* Begehen: Stehen gerade teure Waende vor dem Auge, wartet die Portion auf das naechste Bild, hoechstens fuenfmal, und zwoelfmal, wenn das Bild sonst sicher zu spaet kaeme. Sie wird nur verschoben, nicht geaendert: Der Kern rechnet dasselbe ein paar Bilder spaeter */
    { static int gewartet; if ((innen_an || innen_schnitt) && bild_bisher > 745000 && gewartet < (bild_bisher > 800000 ? 12 : 5)) { gewartet++; return; } gewartet = 0; }
    int ae = n_koerper > 6 ? ST_AE / 4 : n_koerper > 1 || (anzeige_sparen & 1 && n_koerper) ? ST_AE / 3 : n_koerper || anzeige_sparen & 1 ? ST_AE / 2 : ST_AE; if ((innen_an || innen_schnitt) && ae > ST_AE / 2) ae = ST_AE / 2;      /* Begehen: nahe Waende sind teuer, der Kern rechnet in halben Portionen. Es knarrt dann laenger, bis etwas faellt */ Zeit t = zeit(); if (lv_feuer.n) lv_feuer_tick(); spad_ruf(st_lauf, (u32)ae); u32 d = takte(t, zeit()); statik_takte = d; if (d > statik_max) statik_max = d; statik_ticks++; pr(1, 0, (u32)ae, 1);
}
const RuheTab *ruhe_tab(int plan); static u8 *ruhe_platz(void);     /* gepackt im VRAM-Lager (kleid.c) */
static int ruhe_holen(int plan) {            /* fertig eingeschwungenen Zustand auspacken (einschwingen.c) */
    for (const RuheTab *r = ruhe_tab(plan); r; r = 0) { u32 g; u8 *z = st_zustand(&g), *e = z + g; const u8 *p = ruhe_platz(); if (r->bytes != g) break; lager_lesen(r->ab, r->laenge, (u8 *)p);
        while (z < e) { u32 m = *p++; for (int b = 0; b < 8 && z < e; b++, m >>= 1) if (m & 1) { u32 o = p[0] | (p[1] & 15u) << 8, l = (p[1] >> 4) + 3u; const u8 *q = z - o; p += 2; while (l--) *z++ = *q++; } else *z++ = *p++; }
        laden_ticks = r->ticks; return 1; }
    return 0;
}
/* --- Zug zurueck: ganzer Zustand von Kern und Physik vor dem letzten Eingriff. Nur solange kein Stueck gefallen ist, dann haengt auch keines in der Anzeige --- */
enum { SICH_ST = 56000, SICH_KOE = 40000 }; static struct { u32 da, laden, gef, nweg, eingriffe; LvFeuer feuer; u32 st[SICH_ST / 4], koe[SICH_KOE / 4]; } sich; static void wort_kopie(u32 *z, const u32 *q, u32 n) { for (n = (n + 3) / 4; n >= 4; n -= 4, z += 4, q += 4) { u32 a = q[0], b = q[1], c = q[2], d = q[3]; z[0] = a; z[1] = b; z[2] = c; z[3] = d; } while (n--) *z++ = *q++; }
static u8 *ruhe_platz(void) { sich.da = 0; return (u8 *)sich.st; }     /* beim Laden gilt kein Zug zurueck mehr, der Platz ist frei */
void bruecke_sichern(void) {
    sich.da = 0; if (erstes_stueck || n_koerper || hole.an || wartet || au_n || aend_teil) return; u32 g, h; void *a = st_zustand(&g), *b = koe_zustand(&h); if (g > SICH_ST || h > SICH_KOE) return;
    wort_kopie(sich.st, a, g); wort_kopie(sich.koe, b, h); sich.feuer = lv_feuer; sich.gef = gefallen; sich.nweg = nachbar_weg; sich.eingriffe = n_eingriffe; sich.laden = laden_nr; sich.da = 1; pr(13, 0, 0, 0);
}
int bruecke_kann_zurueck(void) { return sich.da && sich.laden == laden_nr && !erstes_stueck && !n_koerper && !hole.an; }
void bruecke_start(int plan, const u8 *bau, int stand) {
    StHaus h = {NX, NY, NZ, 0, 0, bau}; if (stand) { u32 g; void *a = st_zustand(&g); wort_kopie(a, sich.st, g); a = koe_zustand(&g); wort_kopie(a, sich.koe, g); lv_feuer = sich.feuer; laden_ticks = 1; pr(14, 0, 0, 0); } else { lv_feuer.n = 0; koe_start(); for (int i = 0; i < NC; i++) koe_steht((u16)i, bau[i]);
    st_laden(&h); laden_ticks = 0; if (!ruhe_holen(plan)) while (!st_ruht() && laden_ticks < 3000) { st_tick(65535); laden_ticks++; } while (st_aenderung() != ST_KEINE) {} StEreignis e; while (st_ereignis(&e)) {} }
    { const LvLevel *l = haus_level(plan); for (int z = 0; z < KOE_SZ; z++) { drin[z][0] = drin[z][1] = 0; for (int x = 0; x < KOE_SX; x++) if (l && lv_baustelle(l, (s16)(x - KOE_RAND), (s16)(z - KOE_RAND))) drin[z][x >> 5] |= 1u << (x & 31); } schutt_menge = schutt_aussen = 0; nb_ort = 0; }
    koe_wunden_leeren(); nachsehen_ = 0; au_n = au_an = 0; hole.an = 0; hole.k = 0; wartet = 0; anzeige_voll = ausgesetzt = geplatzt = verschoben = 0; ue_neu(); n_zerdrueckt = 0; sammel_n = 0; stoss_an = 0; for (int i = 0; i < 4; i++) stoss[i].art = 0; for (int i = 0; i < MAXK; i++) fegen[i] = 0;
    for (int i = 0; i < 8; i++) n_ereignisse[i] = 0; gefallen = nachbar_weg = n_koerper = zeitlupe = stueck_groesse = stueck_max = n_stuecke = n_eingriffe = n_lasten = n_treffer = statik_ticks = statik_max = koerper_max = erstes_stueck = 0; nachbar_n = 0; for (int i = 0; i < NC; i++) nachbar_n += nachbar[nach_pi[i]] && bau[i]; sich.da = 0; still_bilder = n_flieger = einsturz = lupe_rest = 0; lupe_wartet = wucht = 0; laden_nr++; if (stand) { gefallen = sich.gef; nachbar_weg = sich.nweg; n_eingriffe = sich.eingriffe; } stehend_masse = heil_masse; heil_boden = st_bodenlast(); bau_masse = 0; for (int i = 0; i < NC; i++) bau_masse += ST_STOFF[bau[i]].gewicht;
#ifdef PROTOKOLL
    if (!stand) { protokoll_n = 0; pr(9, 0, 0, laden_ticks); }
#endif
}
#ifdef PRUEFEN
/* Nur im Test: Jeder Block ist genau einmal irgendwo, und Kern, Physik und Anzeige sind sich einig, wem er gehoert */
volatile u32 welt_fehler, welt_fehler_art, welt_bloecke, welt_soll, welt_geprueft;
void welt_pruefen(void) {
    u32 n = 0; if (hole.an || aend_teil) return; static u32 geladen; if (geladen != laden_nr) { geladen = laden_nr; welt_soll = 0; for (int i = 0; i < NC; i++) welt_soll += heil[nach_pi[i]] != 0; }
    welt_geprueft++; for (int i = 0; i < NC; i++) { int c = nach_pi[i], w = koe_wem((u16)i), s = st_zelle((u16)i); if (w) n++; int art = 0;
        if ((w == 1) != (s != 0)) art = 1; else if (w == 1 && (!stoff[c] || zu[c] || bes[c])) art = 2; else if (w > 1 && !koerper[w - 1].da) art = 3; else if (w > 1 && !koerper[w - 1].offen && (zu[c] != w - 1 || bes[c] != w - 1 || !stoff[c])) art = 4; else if (!w && stoff[c] && !zu[c]) art = 5;
        if (art) { welt_fehler++; if (!welt_fehler_art) welt_fehler_art = (u32)art | (u32)i << 4 | bild_nr << 16; } }
    const KoeZaehler *z = koe_zaehler(); extern int koe_wartend(void); welt_bloecke = n + (u32)koe_wartend() + z->brocken + z->schutt + z->draussen + z->staub; if (welt_bloecke != welt_soll) { welt_fehler++; if (!welt_fehler_art) welt_fehler_art = 9 | bild_nr << 16; }
}
#endif
