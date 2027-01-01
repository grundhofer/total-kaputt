/* Gitterkoerper: feste Pakete, eigene Drehung, Verkettung je Bild neu. Aus dem Beweisprogramm, Besitzerwechsel neu.
   REGEL 1: Geschrieben wird nur in den Paketsatz, den die GPU gerade nicht liest. Aenderungen stehen in einer Liste je Puffer.
   REGEL 2: bes[c] sagt, mit wem der Block gerade gezeichnet wird, zu[c], wem er gehoert. Waehrend der Uebergabe sind beide
   verschieden und beide Koerper stehen deckungsgleich. Flaechen gibt es ueberall dort, wo sich zu[] unterscheidet. */
#include "welt.h"
#include "kleid.h"
#include "modi.h"

const s16 DO[6] = {-1, 1, -PX, PX, -PX * PZ, PX * PZ};
u8 stoff[PN], heil[PN], bes[PN], zu[PN], riss[PN], luft[PN], zl[PN]; u32 koord[PN], voll[NY + 2][NZ];
u16 fl_nr[PN][6], zliste[NC], nach_pi[NC], nach_c24[PN]; K koerper[MAXK]; Fl fl[MAXFL];
volatile u32 n_flaechen, n_sicht, n_frei, n_warten, n_aend, n_ecken_k, n_last[4];
u32 *frei; Mat Rm; s32 cam[3], T[3]; int ccx, ccy, ccz, sammeln, lastsicht;

const u32 *listenkopf[2];
extern u32 paket[2][MAXFL * STR];           /* bank.S: teilt sich den Platz mit der Klangbank */
static u32 ot[2][OTN], anker[2][MAXK][LKN];
u8 art_tab[PN][6]; static u8 offen[MAXFL];   /* offen: Bit 0/1 = Paketsatz 0/1 muss nachgezogen werden */
static u16 aend[2][MAXFL], frei_fl[MAXFL]; static int naend[2], nfrei;
static u16 wz[4096]; static u32 wz_an, wz_aus; static u8 wmaske[PN];
static u16 lq[4096]; static u32 lq_an, lq_aus;
static SVek ecke_h[ECKEN_H], ecke_k[ECKEN_K]; static u32 xy_h[ECKEN_H], xy_k[ECKEN_K];
static u32 kmap[2][EN], eck_ort[EN]; static u16 marke;      /* zwei Merkplaetze je Rasterecke, damit sich Nachbarkoerper nicht verdraengen */
static u16 kid[EN], luecke[ECKEN_H]; static u8 eref[ECKEN_H]; static int nluecke;
static u32 farbe[9][4][60];                  /* Sonne 0..8, Himmelslicht 0..3, Lampenlicht*20 + Eckschatten*5 + Sonnenanteil */
int lampen_haus = -1; extern const u8 LAMPE[3][4][3];      /* Begehen: Lampen im Haus (innen.c), sonst -1 */

static const s8 RV[6][3] = {{0,0,-1},{0,0,1},{1,0,0},{-1,0,0},{1,0,0},{1,0,0}}, DV[6][3] = {{0,-1,0},{0,-1,0},{0,-1,0},{0,-1,0},{0,0,1},{0,0,-1}};
static const u8 OV[6][3] = {{0,1,1},{1,1,0},{0,1,0},{1,1,1},{0,0,0},{0,1,1}};
static u8 KOR[6][12]; static s16 KO[6][4], RO[6], UO[6];           /* Ecken im Eckenraster; Nachbarn nach rechts und unten im Zellraster */

/* Lokaler Speicher: 0..127 Fachkoepfe Welt, dann Fachkoepfe Koerper, dann Abstandstabellen (mal 4) */
#define SK  ((u32 *)0x1f800000)
#define LK  ((u32 *)0x1f800200)
#define TX_ ((u8 *)0x1f8002d0)
#define TY_ ((u8 *)0x1f8002f0)
#define TZ_ ((u8 *)0x1f800300)

void farben_bauen(void) {
    const u8 *am = kl->am, *so = kl->so; static const u8 af[4] = {118, 178, 206, 236}, ao[4] = {92, 158, 212, 255};
    static const u8 warm[3] = {56, 42, 26};
    for (int n = 0; n < 9; n++) for (int h = 0; h < 4; h++) for (int a = 0; a < 4; a++) for (int s = 0; s < 5; s++) for (int l = 0; l < (lampen_haus < 0 ? 1 : 3); l++) {
        u32 w = 0;
        for (int c = 0; c < 3; c++) w |= (u32)klemme((am[c] * af[h] >> 8) * ao[a] / 256 * (l ? 10 : lampen_haus < 0 ? 16 : 13) / 16 + (so[c] * n >> 3) * s / 4 + warm[c] * l * ao[a] / 256, 0, 255) << (8 * c);
        farbe[n][h][l * 20 + a * 5 + s] = w;
    }
}

/* --- Flaechen anlegen, aendern, loeschen --- */
static inline void melden(Fl *f) {
    int i = f - fl; if (offen[i] == 3) return;
    if (!(offen[i] & 1)) aend[0][naend[0]++] = i;
    if (!(offen[i] & 2)) aend[1][naend[1]++] = i;
    offen[i] = 3;
}
/* gt: Bit 0 Farbverlauf, Bit 1 gedreht, ab Bit 3 Neigungsklasse (kleid_klasse). Schraege Flaechen haben eigene Listen ab 6 */
#define LI(f) ((f)->gt >> 3 ? 5 + ((f)->gt >> 3) : (f)->d)
static inline void aus_liste(Fl *f, K *k) { if (f->v) f->v->n = f->n; else k->l[LI(f)] = f->n; if (f->n) f->n->v = f->v; }
static inline void in_liste(Fl *f, K *k) { int l = LI(f); f->v = 0; f->n = k->l[l]; if (f->n) f->n->v = f; k->l[l] = f; }

static void drehen(Fl *f) { u16 a = f->e[0], b = f->e[1], c = f->e[2], d = f->e[3]; f->e[0] = b; f->e[1] = d; f->e[2] = a; f->e[3] = c; }
static void zurueck(Fl *f) { u16 a = f->e[0], b = f->e[1], c = f->e[2], d = f->e[3]; f->e[0] = c; f->e[1] = a; f->e[2] = d; f->e[3] = b; }

/* Eckschatten und Sonne aus den neun Zellen vor der Flaeche. Liefert vier Tabellennummern in einem Wort. */
static inline u32 licht_an(int f, int d) {
    int r = RO[d], u = UO[d]; const u8 *q = zl + f; u32 m = q[0], l = q[-r], re = q[r], o = q[-u], un = q[u], w = 0;
    static const u8 tab[80] = {15,16,17,18,19,19,19,19, 0,0,0,0,0,0,0,0, 10,11,12,13,14,14,14,14, 0,0,0,0,0,0,0,0, 5,6,7,8,9,9,9,9, 0,0,0,0,0,0,0,0, 0,1,2,3,4,4,4,4};
#define ECKE_(a, b, di, sh) { u32 s = m + a + b; if (a & b & 16) s = (m & 15) + 48; else s += q[di]; w |= (u32)tab[s] << sh; }
    ECKE_(l, o, -r - u, 0) ECKE_(re, o, r - u, 8) ECKE_(l, un, -r + u, 16) ECKE_(re, un, r + u, 24)
    return w;
}
/* Lampen in begehbaren Haeusern: je Ecke die naechste Lampe, zwei Stufen. Nur Flaechen, die nach innen zeigen. Waende werfen hier keinen Schatten */
static u32 NI lampe_an(int q, int c, int d) {
    u32 w = 0; if (!innen[q]) return 0; int b = EI(KX(c), KY(c), KZ(c));
    for (int i = 0; i < 4; i++) { u32 o = eck_ort[b + KO[d][i]]; int x = (int)(o & 255), y = (int)(o >> 8 & 255), z = (int)(o >> 16), best = 999; for (int k = 0; k < 4; k++) { const u8 *l = LAMPE[lampen_haus][k]; if (!l[1]) continue; int dx = x - l[0], dy = y - l[1], dz = z - l[2], e = dx * dx + dy * dy / 2 + dz * dz; if (e < best) best = e; } w |= (u32)(best < 11 ? 40 : best < 30 ? 20 : 0) << 8 * i; }
    return w;
}
#define LICHT(q, c, d) (licht_an(q, d) + (lampen_haus < 0 ? 0 : lampe_an(q, c, d)))
static void licht_setzen(Fl *f, u32 w) {
    *(u32 *)f->a = w; int gt = w != ((w & 255) * 0x01010101u), dr = 0;
    if (gt) { int s = f->a[0] + f->a[3] - f->a[1] - f->a[2]; dr = s > 0; if (f->gt & 2) dr = s >= 0; }
    if (f->gt >> 3 && f->d == 5) { const u32 *q = form_v + EI(f->x, f->y, f->z); const u16 *o = (const u16 *)KO[5]; int s = (s8)(q[o[0]] >> 8) + (s8)(q[o[3]] >> 8) - (s8)(q[o[1]] >> 8) - (s8)(q[o[2]] >> 8); if (s > 1 || s < -1) dr = s > 0; }     /* Dach: Knick entlang des Grats */
    int alt = f->gt >> 1 & 1; if (dr && !alt) drehen(f); else if (!dr && alt) zurueck(f);
    f->gt = (u8)(gt | dr << 1 | (f->gt & 0xf8)); melden(f);
}

/* --- Ecken. Das Haus zaehlt je Ecke seine Flaechen, Bruchstuecke haben ein eigenes Stueck des gemeinsamen Vorrats. --- */
/* Zwei Dinge verschieben eine Rasterecke, beide nur fuer das Auge: hang = Durchhang aus st_verformung, kante = hier ist etwas abgebrochen, dann steht sie krumm.
   Haus und Bruchstueck lesen denselben Wert, deshalb passen beide Seiten einer Bruchlinie genau aufeinander, bis sie auseinandergehen. */
static s8 hang[EN], senk[NC]; static u8 kante[EN]; static u16 heiss[40]; static int n_heiss; volatile u32 hang_max;
static SVek ecke_ort(int e) { u32 o = eck_ort[e]; SVek v = {(s16)(((int)(o & 255) - MX) * B), (s16)(-(int)(o >> 8 & 255) * B + hang[e]), (s16)(((int)(o >> 16) - MZ) * B), (s16)e}; u32 w = form_v[e]; if (w) { v.x += (s16)((s8)w * 2); v.y -= (s16)((s8)(w >> 8) * 2); v.z += (s16)((s8)(w >> 16) * 2); }
    if (kante[e]) { u32 h = (u32)e * 0x9E3779B1u; h ^= h >> 13; v.x += (s16)((h & 31) - 16); v.z += (s16)((h >> 5 & 31) - 16); if (o >> 8 & 255) v.y += (s16)((h >> 10 & 31) - 16); } return v; }
void ecke_welt(int x, int y, int z, s32 *p) { SVek v = ecke_ort(EI(x, y, z)); p[0] = v.x; p[1] = v.y; p[2] = v.z; }
static void ecken_los(const Fl *f) { for (int i = 0; i < 4; i++) { int h = f->e[i] >> 2; if (eref[h] && --eref[h] == 0) { kid[ecke_h[h].frei] = 0xffff; if (nluecke < ECKEN_H) luecke[nluecke++] = h; } } }
volatile u32 n_eckennot;                      /* so oft war der Vorrat leer; die Tests verlangen 0 */
static int ecken_platz(int n) {                   /* n freie Ecken am Ende; schiebt sonst alles zusammen */
    int e = 0; for (int i = 1; i < MAXK; i++) if (koerper[i].platz && koerper[i].ecke - ecke_k + koerper[i].platz > e) e = koerper[i].ecke - ecke_k + koerper[i].platz;
    if (e + n <= ECKEN_K) return e;
    int z = 0; for (int r = 0; r < MAXK; r++) { K *m = 0; for (int i = 1; i < MAXK; i++) { K *q = &koerper[i]; if (q->platz && q->ecke - ecke_k >= z && (!m || q->ecke < m->ecke)) m = q; } if (!m) break;
        int d = m->ecke - ecke_k - z; if (d) for (int i = 0; i < m->nk; i++) ecke_k[z + i] = m->ecke[i];
        m->ecke -= d; m->xy -= d; if (m->platz > m->nk + 24) m->platz = m->nk + 24; z += m->platz; }     /* Der Platz darf hier nur schrumpfen: Waechst er, liegt das Ende hinter dem Anfang des naechsten Stuecks, und dessen Ecken werden ueberschrieben */
    return z + n <= ECKEN_K ? z : -1;
}
void ecken_start(K *k, int erwartet) {
    k->platz = 0; k->nk = 0; k->leck = 0; if (!++marke) marke = 1; k->marke = marke; int e = ecken_platz(erwartet); if (e < 0) { e = ecken_platz(4); erwartet = e < 0 ? 0 : ECKEN_K - e; if (e < 0) e = 0; }
    k->ecke = ecke_k + e; k->xy = xy_k + e; k->platz = erwartet; for (int i = 0; i < LISTEN; i++) k->l[i] = 0;
}
static void ecke_auffrischen(int kn, int e) { if (!kn) { if (kid[e] != 0xffff) ecke_h[kid[e]] = ecke_ort(e); return; } K *k = &koerper[kn]; u32 m = kmap[kn & 1][e]; if (m >> 16 == k->marke && (m & 0xffff) < k->nk) k->ecke[m & 0xffff] = ecke_ort(e); }
static void kante_setzen(int kn, int alt, int e) { if (kante[e]) return; kante[e] = 1; ecke_auffrischen(kn, e); if (alt != kn) ecke_auffrischen(alt, e); }
static int ecke_holen(K *k, int e) {         /* e = Nummer im Eckenraster */
    if (k == koerper) {
        if (kid[e] != 0xffff) { eref[kid[e]]++; return kid[e]; }
        while (nluecke) { int h = luecke[--nluecke]; if (h >= k->nk || eref[h]) continue; kid[e] = h; eref[h] = 1; k->ecke[h] = ecke_ort(e); return h; }
        if (k->nk >= ECKEN_H - 3) return 0;
        kid[e] = k->nk; eref[k->nk] = 1;
    } else {
        u32 *m = &kmap[(k - koerper) & 1][e]; if (*m >> 16 == k->marke) return *m & 0xffff;
        if (k->nk >= k->platz) {             /* Platz zu Ende: ans Ende des Vorrats umziehen. Flaechen zaehlen ab dem Anfang, bleiben also gueltig */
            int n = ecken_platz(k->nk + 120), a2 = k->ecke - ecke_k; if (n < 0) { n_eckennot++; return 0; } if (n == a2 + k->platz) k->platz += 120;     /* es liegt ohnehin am Ende: am Ort wachsen */
            else { for (int i = 0; i < k->nk; i++) ecke_k[n + i] = k->ecke[i]; k->ecke = ecke_k + n; k->xy = xy_k + n; k->platz = k->nk + 120; } }
        *m = (u32)k->marke << 16 | k->nk;
    }
    k->ecke[k->nk] = ecke_ort(e);
    return k->nk++;
}
/* Nach einer Teilung: Ecken ohne Flaeche entfernen, sonst dreht die GTE sie weiter mit */
void NI ecken_sparen(K *k) {
    static u16 neu_nr[ECKEN_K]; int n = 0; for (int i = 0; i < k->nk; i++) neu_nr[i] = 0;
    for (int d = 0; d < LISTEN; d++) for (Fl *f = k->l[d]; f; f = f->n) for (int i = 0; i < 4; i++) neu_nr[f->e[i] >> 2] = 1;
    for (int i = 0; i < k->nk; i++) if (neu_nr[i]) { k->ecke[n] = k->ecke[i]; k->xy[n] = k->xy[i]; neu_nr[i] = n++; }
    if (n < k->nk) for (int d = 0; d < LISTEN; d++) for (Fl *f = k->l[d]; f; f = f->n) for (int i = 0; i < 4; i++) f->e[i] = neu_nr[f->e[i] >> 2] * 4;
    k->nk = n; k->leck = 0; if (!++marke) marke = 1; k->marke = marke; for (int i = 0; i < n; i++) kmap[(k - koerper) & 1][(u16)k->ecke[i].frei] = (u32)marke << 16 | (u32)i;
}

static void flaeche_weg(int c, int d) {
    int nr = fl_nr[c][d]; if (!nr) return;
    Fl *f = &fl[nr]; aus_liste(f, &koerper[f->k]);
    if (!f->k) ecken_los(f); else koerper[f->k].leck += 2;
    fl_nr[c][d] = 0; frei_fl[nfrei++] = nr; n_flaechen--;
}
static void flaeche_pruefen(int c, int d) {
    int f = c + DO[d], soll = 0, nr = fl_nr[c][d];
    if (stoff[c]) { if (stoff[f]) soll = zu[f] != zu[c]; else soll = luft[f] || (d == 4 && KY(c) == 0 && zu[c]); }
    if (!soll) { if (nr) flaeche_weg(c, d); return; }
    Fl *g; K *k = &koerper[bes[c]]; int st = riss[c];
    if (!nr) {
        if (!nfrei) return;
        int x = KX(c), y = KY(c), z = KZ(c), b = EI(x, y, z), kls = 0; { u32 w[4]; for (int i = 0; i < 4; i++) w[i] = form_v[b + KO[d][i]]; if (w[0] | w[1] | w[2] | w[3]) { kls = kleid_klasse(w, KOR[d], d); if (kls < 0) return; } }      /* zu einem Strich zusammengefallen: nichts zu malen */
        nr = frei_fl[--nfrei]; g = &fl[nr]; fl_nr[c][d] = nr; n_flaechen++;
        g->x = x; g->y = y; g->z = z; g->gt = (u8)(kls << 3); g->d = d; g->k = bes[c]; g->art = art_tab[c][d]; g->stufe = st;
        for (int i = 0; i < 4; i++) g->e[i] = ecke_holen(k, b + KO[d][i]) * 4;
        in_liste(g, k);
        u32 w = bes[c] || stoff[f] ? 0x0c0c0c0c - (stoff[f] ? 0x01010101 : 0) : LICHT(f, c, d); *(u32 *)g->a = 0; licht_setzen(g, w); melden(g); if (ART(g) == W_BBRUCH) eisen_neu(nr);
        return;
    }
    g = &fl[nr];
    if ((g->stufe & 7) != st) { g->stufe = (g->stufe & 0xf0) | st; melden(g); }
    if (!bes[c] && !stoff[f]) { u32 w = LICHT(f, c, d); if (w != *(u32 *)g->a) licht_setzen(g, w); }
}

void zelle_melden(int c, u32 maske) {
    if (!wmaske[c]) { if (((wz_an + 1) & 4095) == (wz_aus & 4095)) return; wz[wz_an++ & 4095] = c; }
    wmaske[c] |= maske;
}
/* Unter dem Haus ist Erde: Dort laeuft keine Luft hin. Ohne diese Grenze lief sie eine Lage tiefer aus dem Raster heraus und beschrieb fremden Speicher */
void luft_oeffnen(int c) { if (c >= PX * PZ && !luft[c]) { luft[c] = 1; lq[lq_an++ & 4095] = c; } }
void luft_scheibe(int z) { for (int x = 0; x < NX; x++) for (int y = 0; y < NY; y++) { int c = PI(x, y, z); if (!stoff[c]) luft_oeffnen(c); } }      /* Schnittansicht: auch geschlossene Raeume bekommen Innenflaechen */
u32 flaechen_stand(void) { return wz_an; }
int flaechen_fertig(u32 m) { return (s32)(wz_aus - m) >= 0; }

void NI flaechen_arbeit(int n) {
    for (int l = n; lq_aus != lq_an && l > 0; l--) {             /* Luft laeuft in geoeffnete Zimmer */
        int c = lq[lq_aus++ & 4095];
        for (int d = 0; d < 6; d++) { int m = c + DO[d];
            if (stoff[m]) { zelle_melden(m, 1u << (d ^ 1)); continue; }
            luft_oeffnen(m); }
    }
    while (wz_aus != wz_an && n > 0) {
        int c = wz[wz_aus++ & 4095]; u32 m = wmaske[c]; wmaske[c] = 0;
        for (int d = 0; m; d++, m >>= 1) if (m & 1) { flaeche_pruefen(c, d); n--; }
    }
    n_warten = (wz_an - wz_aus) + (lq_an - lq_aus); n_frei = nfrei;
}

static void umfeld(int c) { for (int y = -1; y < 2; y++) for (int z = -1; z < 2; z++) for (int x = -1; x < 2; x++) { int m = c + x + PX * (z + PZ * y); if (stoff[m] && !bes[m]) zelle_melden(m, 63); } }
void umfeld_kasten(int x0, int x1, int y0, int y1, int z0, int z1) { for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) { int c = PI(x0, y, z); for (int x = x0; x <= x1; x++, c++) if (stoff[c] && !bes[c]) zelle_melden(c, 63); } }
void zelle_weg(int c) {
    if (!stoff[c]) return; { int b = EI(KX(c), KY(c), KZ(c)); for (int i = 0; i < 8; i++) kante_setzen(bes[c], bes[c], b + (i & 1) + (i >> 1 & 1) * EX * EZ + (i >> 2) * EX); }
    for (int d = 0; d < 6; d++) flaeche_weg(c, d);
    stoff[c] = 0; riss[c] = 0;
    int off = 0; for (int d = 0; d < 6; d++) { int m = c + DO[d]; if (luft[m] && !stoff[m]) off = 1; if (stoff[m]) zelle_melden(m, 1u << (d ^ 1)); }
    if (!bes[c]) { zl[c] &= ~16; voll[KY(c)][KZ(c)] &= ~(1u << KX(c)); if (!sammeln) umfeld(c); } else off = 1;
    bes[c] = zu[c] = 0;
    if (off) { luft[c] = 0; luft_oeffnen(c); }
}
void riss_setzen(int c, int st) { if (!stoff[c] || riss[c] >= st) return; riss[c] = st; zelle_melden(c, 63); }

/* Reihum: Sonne hat sich geaendert? Dann Eckfarben neu. Kostet wenig und verteilt sich selbst. */
void NI licht_runde(int n) {
    static int i = 1;
    for (; n; n--) { if (++i >= MAXFL) i = 1; Fl *f = &fl[i]; if (f->k || !f->p) continue;
        int c = PI(f->x, f->y, f->z); if (fl_nr[c][f->d] != i) continue; int q = c + DO[f->d]; if (stoff[q]) continue;
        u32 w = LICHT(q, c, f->d); if (w != *(u32 *)f->a) licht_setzen(f, w); }
}
/* Lastansicht: Farbe aus st_last, 128 = Bruchgrenze. Stufen: gruen unter 60 %, gelb bis 90 %, darueber rot (Spielentwurf, Abschnitt 5) */
int ue_fusslast(int saeule);
static const u8 LAST_AB[7] = {20, 45, 77, 97, 116, 135, 180};
void NI last_runde(int n) {
    static int i = 1; static u32 z[4]; for (; n; n--) { if (++i >= MAXFL) { i = 1; for (int q = 0; q < 4; q++) { n_last[q] = z[q]; z[q] = 0; } } Fl *f = &fl[i]; int c = PI(f->x, f->y, f->z), kl = 0;     /* n_last: Flaechen gruen, gelb, rot, ohne */ if (!f->p || fl_nr[c][f->d] != i) continue;
        if (lastsicht && !f->k) { u8 l = st_last(nach_c24[c]); while (kl < 7 && l >= LAST_AB[kl]) kl++; kl++; }
        else if (lastsicht && koerper[f->k].ruht && koerper[f->k].nz > 60) { const K *k = &koerper[f->k]; int h = k->hi[1] - k->lo[1] + 1, l = ue_fusslast(f->x + NX * f->z) * (k->hi[1] - f->y + 1) / h; while (kl < 7 && l >= LAST_AB[kl]) kl++; kl++; }     /* geloest: unten der Druck aus der Fussrechnung (uebergabe_ps1.c), nach oben gleichmaessig weniger */
        z[!kl ? 3 : kl <= 3 ? 0 : kl <= 6 ? 1 : 2]++; if (f->stufe >> 4 != kl) { f->stufe = (f->stufe & 15) | kl << 4; melden(f); } }
}

/* Nahsicht: Unter 1350 Abstand ist ein Block ueber 20 Punkte breit, dann kommt der feine Kachelbogen (32 statt 16 Texel). Umgestellt wird
   reihum, der Wechsel faellt nicht auf. Weiter weg wuerde er nur flimmern. */
static int nah, nah_rest;
void nah_runde(int n) { static int i; int w = nah ? abstand < 1430 : abstand < 1350; if (w != nah) { nah = w; nah_rest = MAXFL; } if (nah_rest <= 0) return; nah_rest -= n; for (; n; n--) { if (++i >= MAXFL) i = 1; if (fl[i].p) melden(&fl[i]); } }
void NI pakete_nachziehen(int b) {
    static const u8 zu_[2][4] = {{0, 1, 2, 3}, {1, 3, 0, 2}}; int n = naend[b]; const u16 *l = aend[b]; n_aend = n; naend[b] = 0;
    static const u32 LF[6] = {0x949494, 0x686868, 0x808080, 0x606060, 0x505050, 0xa0a0a0};
    for (; n; n--) {
        int i = *l++; Fl *f = &fl[i]; offen[i] &= ~(1 << b);
        const u32 *c = koerper[f->k].fz[LI(f)]; u32 *q = (u32 *)((u8 *)f->p + (b ? PAKETVERSATZ : 0)); int d = f->d, st = f->stufe & 7;
        if (!c) continue;
        u32 art = ART(f), bild = art_bild[art], pal = (f->stufe >> 4 ? PALL((f->stufe >> 4) - 1, st) : PALW(art, st)) << 16, sp, ze; int kls = f->gt >> 3, dreh_ = 0;     /* sp, ze: welche der 2x2 Kacheln */
        { u32 a = (u32)(d < 2 ? f->z : f->x) ^ (u32)(d == 0 || d == 3), v = d == 5 ? ~(u32)f->z : d == 4 ? (u32)f->z : ~(u32)f->y; if (d == 5 && kls > 8) { dreh_ = ((kls - 8) >> 1) & 3; if (!(dreh_ & 1)) { v = dreh_ ? (u32)f->x : (u32)f->x + 1; a = f->z; } } sp = (a ^ f->art >> 6) & 1; ze = (v ^ f->art >> 7) & 1; }
        u32 u, v, k, seite; if (nah) { u = (bild & 3) * 64 + sp * 32; v = ((bild >> 2 & 3) * 64 + ze * 32) << 8; k = 31; seite = (u32)(VS_NAH1 + (bild >> 4)) << 16; } else { u = (bild & 7) * 32 + sp * 16; v = ((bild >> 3) * 32 + ze * 16) << 8; k = 15; seite = (u32)VS_FERN << 16; }
        u32 uv[4] = {u | v, (u + k) | v, u | (v + (k << 8)), (u + k) | (v + (k << 8))};
        if (d == 5 && kls > 8) { static const u8 R[4][4] = {{1, 3, 0, 2}, {3, 2, 1, 0}, {2, 0, 3, 1}, {0, 1, 2, 3}}; u32 t[4] = {uv[0], uv[1], uv[2], uv[3]}; const u8 *q_ = R[dreh_]; for (int i = 0; i < 4; i++) uv[i] = t[q_[i]]; }      /* Reihen laufen den Hang hinunter */
        const u8 *o = zu_[f->gt >> 1 & 1];
        if (f->stufe >> 4) { u32 h = LF[d]; if (f->gt & 1) { q[1] = 0x3c000000 | h; q[3] = uv[o[0]] | pal; q[4] = h; q[6] = uv[o[1]] | seite; q[7] = h; q[9] = uv[o[2]]; q[10] = h; q[12] = uv[o[3]]; }
            else { q[1] = 0x2c000000 | h; q[3] = uv[o[0]] | pal; q[5] = uv[o[1]] | seite; q[7] = uv[o[2]]; q[9] = uv[o[3]]; } }
        else if (art >= W_LEUCHT) { u32 h = 0x808080; if (f->gt & 1) { q[1] = 0x3c000000 | h; q[3] = uv[o[0]] | pal; q[4] = h; q[6] = uv[o[1]] | seite; q[7] = h; q[9] = uv[o[2]]; q[10] = h; q[12] = uv[o[3]]; } else { q[1] = 0x2c000000 | h; q[3] = uv[o[0]] | pal; q[5] = uv[o[1]] | seite; q[7] = uv[o[2]]; q[9] = uv[o[3]]; } }     /* leuchtet: Helligkeit steht in der Palette (kleid.c) */
        else if (f->gt & 1) { q[1] = 0x3c000000 | c[f->a[o[0]]]; q[3] = uv[o[0]] | pal; q[4] = c[f->a[o[1]]]; q[6] = uv[o[1]] | seite; q[7] = c[f->a[o[2]]]; q[9] = uv[o[2]]; q[10] = c[f->a[o[3]]]; q[12] = uv[o[3]]; }
        else { q[1] = 0x2c000000 | c[f->a[0]]; q[3] = uv[o[0]] | pal; q[5] = uv[o[1]] | seite; q[7] = uv[o[2]]; q[9] = uv[o[3]]; }
    }
}

/* --- Besitzerwechsel. Alt und neu stehen dabei deckungsgleich, deshalb darf er sich ueber mehrere Bilder ziehen. ---
   zu[] ist vorher fuer das ganze Stueck gesetzt. An der Grenze werden auf beiden Seiten Flaechen bestellt. */
int NI umbuchen(K *k, int von, int wieviele) {
    int kn = k - koerper, ende = von + wieviele; if (ende > k->nz) ende = k->nz;
    for (int i = von; i < ende; i++) {
        int c = zliste[k->z0 + i], b; if (!stoff[c] || zu[c] != kn || bes[c] == kn) continue; b = EI(KX(c), KY(c), KZ(c)); int alt = bes[c]; u32 m = 0;
        for (int d = 0; d < 6; d++) { int q = c + DO[d], nr = fl_nr[c][d];
            if (stoff[q] && zu[q] != kn) { m |= 1u << d; zelle_melden(q, 1u << (d ^ 1)); for (int j = 0; j < 4; j++) kante_setzen(kn, alt, b + KO[d][j]); }
            if (!nr) continue; Fl *f = &fl[nr];
            aus_liste(f, &koerper[f->k]); if (!f->k) ecken_los(f); else koerper[f->k].leck += 2;
            for (int j = 0; j < 4; j++) f->e[j] = ecke_holen(k, b + KO[d][j]) * 4;
            if (f->gt & 2) drehen(f);
            f->k = kn; f->stufe &= 15; in_liste(f, k); melden(f); }
        if (!alt) { zl[c] &= ~16; voll[KY(c)][KZ(c)] &= ~(1u << KX(c)); luft[c] = 1; if (KY(c) == 0) m |= 16; }
        bes[c] = kn; if (m) { zelle_melden(c, m); for (int d = 0; d < 6; d++) if (!stoff[c + DO[d]]) luft_oeffnen(c + DO[d]); }
    }
    return ende;
}
/* Ecken des Hauses zaehlen ihre Flaechen. Luecken werden aus dem Ende des Feldes gefuellt, wenige je Bild. */
void NI haus_ecken_ruecken(int n) {
    K *k = koerper;
    while (n-- && nluecke > 60) {
        int h = luecke[--nluecke], oben = k->nk - 1; if (h >= k->nk || eref[h]) continue;
        while (oben > h && !eref[oben]) oben--;
        if (oben <= h) { k->nk = h; continue; }
        int e = k->ecke[oben].frei, y = e / (EX * EZ), z = e / EX % EZ, x = e % EX; k->ecke[h] = k->ecke[oben]; eref[h] = eref[oben]; eref[oben] = 0; kid[e] = h; k->nk = oben;
        for (int i = 0; i < 8; i++) { const u16 *q = fl_nr[PI(x - (i & 1), y - (i >> 1 & 1), z - (i >> 2))]; for (int d = 0; d < 6; d++) if (q[d]) { Fl *f = &fl[q[d]]; if (!f->k) for (int j = 0; j < 4; j++) if (f->e[j] == oben * 4) f->e[j] = h * 4; } }
    }
}
/* Durchhang und Zittern des Hauses. Kosten nur, solange der Kern arbeitet: reihum 320 Zellen und 96 Ecken je Bild.
   Der Kern liefert Last mal Umweg zum Boden in 1/64 Block, mal 3 wird es sichtbar. Was einmal haengt, geht nur zur Haelfte zurueck. */
void NI hang_runde(int voll_) {
    static int q, ec; K *k = koerper; for (int i = 0; i < n_heiss; i++) { int e = heiss[i]; if (kid[e] == 0xffff) continue; SVek v = ecke_ort(e); v.x += (s16)(zufall(11) - 5); v.y += (s16)(zufall(7) - 3); v.z += (s16)(zufall(11) - 5); ecke_h[kid[e]] = v; }
    if (!voll_) return; for (int n = 0; n < 320; n++) { if (++q >= NC) q = 0; int c = nach_pi[q]; if (!stoff[c] || zu[c]) { senk[q] = 0; continue; } s8 d[3]; st_verformung((u16)q, d); int v = -d[1] * 3; senk[q] = (s8)(v > 44 ? 44 : v); }
    for (int n = 0; n < 96; n++) { if (++ec >= k->nk) { ec = 0; n_heiss = 0; { u32 m = 0; for (int i = 0; i < EN; i += 7) if (hang[i] > (s32)m) m = (u32)hang[i]; hang_max = m; } }
        if (!eref[ec]) continue; int e = (u16)k->ecke[ec].frei; u32 o = eck_ort[e]; int x = o & 255, y = o >> 8 & 255, z = o >> 16; if (!y) continue; int s = 0, a = 0, l = 0;
        for (int i = 0; i < 8; i++) { int gx = x - (i & 1), gz = z - (i >> 1 & 1), gy = y - (i >> 2); if ((u32)gx >= NX || (u32)gz >= NZ || (u32)gy >= NY) continue; int g = KOE_IDX(gx, gy, gz), c = nach_pi[g]; if (!stoff[c] || zu[c]) continue; a++; s += senk[g]; if (senk[g] > 3) { int w = st_last((u16)g); if (w > l) l = w; } }
        if (!a) continue; s /= a; int h = hang[e]; if (s < h) s = s < h / 2 ? h / 2 : s; if (s != h) { hang[e] = (s8)(h + klemme(s - h, -1, 3)); } if (l >= 104 && n_heiss < 40) heiss[n_heiss++] = (u16)e; else k->ecke[ec] = ecke_ort(e); }
}
int bricht_bei(int c) { int b = EI(KX(c), KY(c), KZ(c)), n = 0; for (int i = 0; i < 8; i++) n += kante[b + (i & 1) + (i >> 1 & 1) * EX * EZ + (i >> 2) * EX]; return n > 1; }
void hang_still(void) { for (int i = 0; i < n_heiss; i++) ecke_auffrischen(0, heiss[i]); n_heiss = 0; }
void koerper_leeren(K *k) { k->da = 0; k->nk = k->platz = 0; k->nz = 0; k->offen = 0; for (int d = 0; d < LISTEN; d++) k->l[d] = 0; }

static const s16 SO[3] = {2744, 2744, 1351};    /* Laufrichtung des Lichts, y nach unten */
void NI koerper_licht(K *k) {
    static const s8 no[6] = {-1, 1, -1, 1, 1, -1};               /* Achse d/2: x, z, y */
    for (int d = 0; d < 6; d++) { int a = d < 2 ? 0 : d < 4 ? 2 : 1; s32 s = 0;
        for (int i = 0; i < 3; i++) s -= (SO[i] * k->F[i][a]) >> 14; s = s * no[d]; s = s < 0 ? 0 : (s * 9 + 600) >> 12; s32 h = -k->F[1][a] * no[d];
        const u32 *z = farbe[klemme(s, 0, 8)][h > 8000 ? 3 : h > 1500 ? 2 : h > -6000 ? 1 : 0];
        if (k->fz[d] != z) { k->fz[d] = z; for (Fl *f = k->l[d]; f; f = f->n) melden(f); } }
    for (int d = 6; d < LISTEN; d++) { if (!k->l[d] && k != koerper) { k->fz[d] = farbe[0][1]; continue; } const s16 *n = KLN[d - 6]; s32 s = 0, h = 0; for (int i = 0; i < 3; i++) { s32 w = (k->F[i][0] * n[0] + k->F[i][1] * n[1] + k->F[i][2] * n[2]) >> 14; s -= (SO[i] * w) >> 14; if (i == 1) h = -w; } s = s < 0 ? 0 : (s * 9 + 600) >> 12;
        const u32 *z = farbe[klemme(s, 0, 8)][h > 8000 ? 3 : h > 1500 ? 2 : h > -6000 ? 1 : 0]; if (k->fz[d] != z) { k->fz[d] = z; for (Fl *f = k->l[d]; f; f = f->n) melden(f); } }
}

/* --- Zeichnen --- */
static inline s32 zellfach(s32 v) { return v < 0 ? -v : v; }
void koepfe_start(int b) { u32 *o = ot[b]; for (int i = 0; i < OTN; i++) SK[i] = (u32)&o[i] & 0xffffff; }
void koepfe_ende(int b) { u32 *o = ot[b]; o[0] = OT_ENDE; for (int i = 1; i < OTN; i++) o[i] = SK[i - 1]; listenkopf[b] = (const u32 *)(0x80000000 | SK[OTN - 1]); }

static void ecken_drehen(const SVek *e, u32 *o, int n) {
    for (; n > 0; n -= 3, e += 3, o += 3) {
        lwc2(0, &e[0].x); lwc2(1, &e[0].z); lwc2(2, &e[1].x); lwc2(3, &e[1].z); lwc2(4, &e[2].x); lwc2(5, &e[2].z);
        __asm__ volatile("nop\n\tnop\n\tcop2 0x0280030"); swc2(12, &o[0]);
        if (n > 1) swc2(13, &o[1]);          /* nicht in den Bereich des naechsten Koerpers schreiben */
        if (n > 2) swc2(14, &o[2]);
    }
}
#define WEG 0x80008000u
static void NI ecken_drehen_nah(const SVek *e, u32 *o, int n) { for (; n > 0; n--, e++, o++) { lwc2(0, &e->x); lwc2(1, &e->z); gte_rtps(); u32 z = mfc2(19); *o = z < 176 ? WEG : mfc2(14); } }

static void tabellen(int cx, int cy, int cz) {
    for (int i = 0; i < NX; i++) TX_[i] = (i > cx ? i - cx : cx - i) * 4;
    for (int i = 0; i < NY; i++) TY_[i] = (i > cy ? i - cy : cy - i) * 4;
    for (int i = 0; i < NZ; i++) TZ_[i] = (i > cz ? i - cz : cz - i) * 4;
}
/* Schraege Flaechen (Dach, runde Mauer): Hier sagt die Zelle nicht, ob man die Vorderseite sieht, also entscheidet der Umlaufsinn auf dem Schirm */
#define L4(a) (*(const u32 *)(xy + (a)))
static u32 NI schraege_malen(Fl *const *l, const u8 *xy, u32 versatz, u32 kopf) {
    u32 n = 0; const u8 *tx = TX_; for (int d = 6; d < LISTEN; d++) for (const Fl *f = l[d]; f; f = f->n) {
        u32 a = *(const u32 *)&f->e[0], e = *(const u32 *)&f->e[2], w0 = L4(a & 0xffff), w1 = L4(a >> 16), w2 = L4(e & 0xffff), w3 = L4(e >> 16);
        if (((s16)w3 - (s16)w0) * (((s32)w1 >> 16) - ((s32)w2 >> 16)) - (((s32)w3 >> 16) - ((s32)w0 >> 16)) * ((s16)w1 - (s16)w2) >= 0) continue; if ((w0 & ~1u) == 0x80008000u || (w1 & ~1u) == 0x80008000u || (w2 & ~1u) == 0x80008000u || (w3 & ~1u) == 0x80008000u) continue;
        u32 g = f->ort, *o = (u32 *)(kopf + tx[g & 255] + tx[0x20 + (g >> 8 & 255)] + tx[0x30 + (g >> 16 & 255)]), *p = (u32 *)((u32)f->p + versatz); n++; p[2] = w0;
        if (g & 0x1000000) { p[0] = 12u << 24 | *o; p[5] = w1; p[8] = w2; p[11] = w3; } else { p[0] = 9u << 24 | *o; p[4] = w1; p[6] = w2; p[8] = w3; } *o = (u32)p & 0xffffff; }
    return n;
}
/* Ein Durchgang: sichtbar? dann Eckpunkte schreiben und einhaengen. Kein Rueckseitentest, keine Tiefe, keine Farbe. */
static u32 NI flaechen_malen(const K *kk, Fl *const *l, const u8 *xy, u32 versatz, u32 kopf, int cx, int cy, int cz) {
    const u32 m24 = 0xffffff; u32 n = 0; const u8 *tx = TX_;
#define LAUF(liste, KO_, BED) for (const Fl *f = liste; f; f = f->n) { u32 g = f->ort; int c = KO_; if (!(BED)) continue; \
        u32 *o = (u32 *)(kopf + tx[g & 255] + tx[0x20 + (g >> 8 & 255)] + tx[0x30 + (g >> 16 & 255)]); u32 a = *(const u32 *)&f->e[0], e = *(const u32 *)&f->e[2]; \
        u32 *p = (u32 *)((u32)f->p + versatz); u32 w0 = L4(a & 0xffff), w1 = L4(a >> 16), w2 = L4(e & 0xffff), w3 = L4(e >> 16); n++; \
        p[2] = w0; if (g & 0x1000000) { p[0] = 12u << 24 | *o; p[5] = w1; p[8] = w2; p[11] = w3; } else { p[0] = 9u << 24 | *o; p[4] = w1; p[6] = w2; p[8] = w3; } *o = (u32)p & m24; }
    /* Steht die Kamera auf der falschen Seite des ganzen Koerpers, faellt die Richtung auf einen Schlag weg */
    if (cx < kk->hi[0]) LAUF(l[0], (int)(g & 255), c > cx)
    if (cx > kk->lo[0]) LAUF(l[1], (int)(g & 255), c < cx)
    if (cz < kk->hi[2]) LAUF(l[2], (int)(g >> 16 & 255), c > cz)
    if (cz > kk->lo[2]) LAUF(l[3], (int)(g >> 16 & 255), c < cz)
    if (cy < kk->hi[1]) LAUF(l[4], (int)(g >> 8 & 255), c > cy)
    if (cy > kk->lo[1]) LAUF(l[5], (int)(g >> 8 & 255), c < cy)
    n += schraege_malen(l, xy, versatz, kopf);
    return n;
}
static u32 NI flaechen_malen_nah(Fl *const *l, const u8 *xy, u32 versatz, u32 kopf, int cx, int cy, int cz) {
    u32 n = 0; const u8 *tx = TX_;
    for (int d = 0; d < 6; d++) for (const Fl *f = l[d]; f; f = f->n) {
        int s = d == 0 ? f->x > cx : d == 1 ? f->x < cx : d == 2 ? f->z > cz : d == 3 ? f->z < cz : d == 4 ? f->y > cy : f->y < cy; if (!s) continue;
        u32 w0 = L4(f->e[0]), w1 = L4(f->e[1]), w2 = L4(f->e[2]), w3 = L4(f->e[3]); if (w0 == WEG || w1 == WEG || w2 == WEG || w3 == WEG) continue;
        u32 *o = (u32 *)(kopf + tx[f->x] + tx[0x20 + f->y] + tx[0x30 + f->z]), *p = (u32 *)((u32)f->p + versatz); n++; p[2] = w0;
        if (f->gt & 1) { p[0] = 12u << 24 | *o; p[5] = w1; p[8] = w2; p[11] = w3; } else { p[0] = 9u << 24 | *o; p[4] = w1; p[6] = w2; p[8] = w3; } *o = (u32)p & 0xffffff; }
    return n + schraege_malen(l, xy, versatz, kopf);
}
/* Begehen (innen.c): Ecken naeher als NAH_Z gelten als weg; Flaechen mit solchen Ecken malt innen_flaeche geteilt und am Auge beschnitten */
enum { NAH_Z = 300 };
#define HINTEN (WEG | 1)                      /* hinter dem Auge */
static void NI haus_von_innen(K *k, u32 versatz, u32 kopf) {
    const SVek *e = k->ecke; u32 *w = k->xy; if (!innen_an) ecken_drehen(k->ecke, k->xy, k->nk); else for (int n = k->nk; n > 0; n -= 3, e += 3, w += 3) {
        lwc2(0, &e[0].x); lwc2(1, &e[0].z); lwc2(2, &e[1].x); lwc2(3, &e[1].z); lwc2(4, &e[2].x); lwc2(5, &e[2].z); __asm__ volatile("nop\n\tnop\n\tcop2 0x0280030");
        u32 z = mfc2(17); w[0] = z < NAH_Z ? z < 18 ? HINTEN : WEG : mfc2(12); if (n > 1) { z = mfc2(18); w[1] = z < NAH_Z ? z < 18 ? HINTEN : WEG : mfc2(13); } if (n > 2) { z = mfc2(19); w[2] = z < NAH_Z ? z < 18 ? HINTEN : WEG : mfc2(14); } }
    const u8 *xy = (const u8 *)k->xy, *tx = TX_; n_sicht = 0; int yu, yo; innen_grenzen(&yu, &yo); const Kasten *hk = kasten_; int sch = innen_schnitt ? (ccx < hk->x0 ? 1 : ccx > hk->x1 ? 2 : 0) | (ccz < hk->z0 ? 4 : ccz > hk->z1 ? 8 : 0) : 0;      /* Schnittansicht: Waende zwischen Kamera und Raum fehlen im Bild, nur der Sockel bleibt */
    for (int d = 0; d < 6; d++) for (const Fl *f = k->l[d]; f; f = f->n) { if (f->y > yo || f->y < yu || (sch && f->y > 0 && ((sch & 1 && f->x == hk->x0) || (sch & 2 && f->x == hk->x1) || (sch & 4 && f->z == hk->z0) || (sch & 8 && f->z == hk->z1)))) continue;
        int s = d == 0 ? f->x > ccx : d == 1 ? f->x < ccx : d == 2 ? f->z > ccz : d == 3 ? f->z < ccz : d == 4 ? f->y > ccy : f->y < ccy; if (!s) continue;
        u32 w0 = L4(f->e[0]), w1 = L4(f->e[1]), w2 = L4(f->e[2]), w3 = L4(f->e[3]), fe = (u32)tx[f->x] + tx[0x20 + f->y] + tx[0x30 + f->z], *o = (u32 *)(kopf + fe), *p = (u32 *)((u32)f->p + versatz);
        if (w0 == HINTEN && w1 == HINTEN && w2 == HINTEN && w3 == HINTEN) continue;
        if ((w0 & ~1u) == WEG || (w1 & ~1u) == WEG || (w2 & ~1u) == WEG || (w3 & ~1u) == WEG) { if (fe > 40) continue; const SVek *ek[4]; for (int i = 0; i < 4; i++) ek[i] = &k->ecke[f->e[i] >> 2]; innen_flaeche(o, f, ek, p); continue; }
        if (((w0 & w1 & w2 & w3) & 0x8000) || ((s16)w0 > 319 && (s16)w1 > 319 && (s16)w2 > 319 && (s16)w3 > 319)) continue; n_sicht++; p[2] = w0;
        if (f->gt & 1) { p[0] = 12u << 24 | *o; p[5] = w1; p[8] = w2; p[11] = w3; } else { p[0] = 9u << 24 | *o; p[4] = w1; p[6] = w2; p[8] = w3; } *o = (u32)p & 0xffffff; }
    n_sicht += schraege_malen(k->l, xy, versatz, kopf);
}
void NI haus_malen(int b) {
    if (innen_an || innen_schnitt) { tabellen(klemme(ccx, -40, 62), klemme(ccy, -10, 60), klemme(ccz, -40, 60)); haus_von_innen(koerper, b ? PAKETVERSATZ : 0, (u32)(SK + 3)); eisen_malen(0, SK + 3, TX_); return; }
    K *k = koerper; ecken_drehen(k->ecke, k->xy, k->nk); tabellen(klemme(ccx, -40, 62), klemme(ccy, -10, 60), klemme(ccz, -40, 60));
    n_sicht = flaechen_malen(k, k->l, (u8 *)k->xy, b ? PAKETVERSATZ : 0, (u32)(SK + 3), ccx, ccy, ccz); eisen_malen(0, SK + 3, TX_);
}
void NI koerper_malen(K *k, int b) {
    Mat M; s32 q[3], l[3], t[3];             /* Welt = q + F * lokal */
    for (int i = 0; i < 3; i++) q[i] = (k->pos[i] >> 8) - ((k->F[i][0] * k->s[0] + k->F[i][1] * k->s[1] + k->F[i][2] * k->s[2]) >> 14);
    for (int i = 0; i < 3; i++) { t[i] = T[i] + ((Rm.m[i][0] * q[0] + Rm.m[i][1] * q[1] + Rm.m[i][2] * q[2]) >> 12);
        for (int j = 0; j < 3; j++) M.m[i][j] = (s16)((Rm.m[i][0] * k->F[0][j] + Rm.m[i][1] * k->F[1][j] + Rm.m[i][2] * k->F[2][j]) >> 14); }
    for (int i = 0; i < 3; i++) { l[i] = 0; for (int j = 0; j < 3; j++) l[i] += (k->F[j][i] * (cam[j] - q[j])) >> 14; }
    int cx = klemme((l[0] >> 6) + MX, k->lo[0] - 1, k->hi[0] + 1), cy = klemme(-l[1] >> 6, k->lo[1] - 1, k->hi[1] + 1), cz = klemme((l[2] >> 6) + MZ, k->lo[2] - 1, k->hi[2] + 1);
    int mx = (k->lo[0] + k->hi[0]) >> 1, my = (k->lo[1] + k->hi[1]) >> 1, mz = (k->lo[2] + k->hi[2]) >> 1;
    if (k->beben) for (int i = 0; i < 3; i++) t[i] += ((s32)(bild_nr * (u32)(37 + i * 26) >> 2) % (2 * k->beben + 1)) - k->beben;
    /* Tiefe des Mittelpunkts gegen den Umkreis */
    s32 mt = ((Rm.m[2][0] * (k->pos[0] >> 8) + Rm.m[2][1] * (k->pos[1] >> 8) + Rm.m[2][2] * (k->pos[2] >> 8)) >> 12) + T[2], ra = k->halb[0] + k->halb[1] + k->halb[2];
    if (mt + ra < 200) return;
    gte_matrix(&M); gte_versatz(t[0], t[1], t[2]);
    u32 *an = anker[b][k - koerper]; for (int i = 0; i < LKN; i++) LK[i] = (u32)&an[i] & 0xffffff;
    tabellen(cx, cy, cz); u32 v = b ? PAKETVERSATZ : 0;
    if (mt - ra > 180) { ecken_drehen(k->ecke, k->xy, k->nk); n_sicht += flaechen_malen(k, k->l, (u8 *)k->xy, v, (u32)LK, cx, cy, cz); }
    else { ecken_drehen_nah(k->ecke, k->xy, k->nk); n_sicht += flaechen_malen_nah(k->l, (u8 *)k->xy, v, (u32)LK, cx, cy, cz); }
    eisen_malen((int)(k - koerper), LK, TX_); gte_matrix(&Rm); gte_versatz(T[0], T[1], T[2]);
    /* Scheiben des Koerpers in die Weltfaecher: Strecke Kamera - Mitte, zwei Stuetzpunkte, dazwischen gerade */
    int nah = 0; { int a[3] = {cx, cy, cz}; for (int i = 0; i < 3; i++) nah += a[i] < k->lo[i] ? k->lo[i] - a[i] : a[i] > k->hi[i] ? a[i] - k->hi[i] : 0; }
    int fern = 0; { int a[3] = {cx, cy, cz}; for (int i = 0; i < 3; i++) { int p = a[i] - k->lo[i], r = k->hi[i] - a[i]; p = p < 0 ? -p : p; r = r < 0 ? -r : r; fern += p > r ? p : r; } }
    s32 g[2]; int mi = zellfach(mx - cx) + zellfach(my - cy) + zellfach(mz - cz); if (mi < 1) mi = 1;
    s32 wm[3], wk[3]; { s32 p[3] = {(mx - MX) * B + 32, -my * B - 32, (mz - MZ) * B + 32}, c[3] = {(cx - MX) * B + 32, -cy * B - 32, (cz - MZ) * B + 32};
        for (int i = 0; i < 3; i++) { wm[i] = q[i] + ((k->F[i][0] * p[0] + k->F[i][1] * p[1] + k->F[i][2] * p[2]) >> 14); wk[i] = q[i] + ((k->F[i][0] * c[0] + k->F[i][1] * c[1] + k->F[i][2] * c[2]) >> 14); } }
    g[0] = fach(wk[0], wk[1], wk[2], 0) - SK; g[1] = fach(wm[0], wm[1], wm[2], 0) - SK; if (g[1] < g[0]) g[1] = g[0];
    s32 st = ((g[1] - g[0]) << 8) / mi, w = g[0] * 256 + nah * st + 128; if (fern > LKN - 1) fern = LKN - 1;
    for (int j = nah; j <= fern; j++, w += st) if (LK[j] != ((u32)&an[j] & 0xffffff)) { u32 *o = SK + klemme(w >> 8, 2, OTN - 4); an[j] = *o; *o = LK[j]; }
}

/* --- Laden: stoff[], heil[], art_tab[] stehen schon (haus.c) --- */
void gitter_leeren(void) {
    static int einmal; if (!einmal) { einmal = 1;
        for (int d = 0; d < 6; d++) { RO[d] = RV[d][0] + RV[d][1] * PX * PZ + RV[d][2] * PX; UO[d] = DV[d][0] + DV[d][1] * PX * PZ + DV[d][2] * PX;
            for (int i = 0; i < 4; i++) { for (int q = 0; q < 3; q++) KOR[d][i * 3 + q] = (u8)(OV[d][q] + (i & 1 ? RV[d][q] : 0) + (i & 2 ? DV[d][q] : 0)); KO[d][i] = EI(OV[d][0] + (i & 1 ? RV[d][0] : 0) + (i & 2 ? DV[d][0] : 0), OV[d][1] + (i & 1 ? RV[d][1] : 0) + (i & 2 ? DV[d][1] : 0), OV[d][2] + (i & 1 ? RV[d][2] : 0) + (i & 2 ? DV[d][2] : 0)); } }
        for (int y = 0; y < NY; y++) for (int z = 0; z < NZ; z++) for (int x = 0; x < NX; x++) { int c = PI(x, y, z), n = KOE_IDX(x, y, z); koord[c] = x | y << 8 | z << 16; nach_pi[n] = c; nach_c24[c] = n; }
        for (int i = 0; i < EN; i++) eck_ort[i] = i % EX | (i / (EX * EZ)) << 8 | (i / EX % EZ) << 16; }
    for (int i = 0; i < PN; i++) { stoff[i] = heil[i] = bes[i] = zu[i] = riss[i] = wmaske[i] = 0; zl[i] = 1; for (int d = 0; d < 6; d++) fl_nr[i][d] = 0;
        int x = i % PX, z = i / PX % PZ, y = i / (PX * PZ); luft[i] = (!x || x == PX - 1 || !z || z == PZ - 1 || y == PY - 1) && y > 0; }
    for (int i = 0; i < PX * PZ; i++) zl[i] = 16;                 /* Boden dunkelt die Mauerfuesse ab */
    for (int i = 0; i < EN; i++) { kid[i] = 0xffff; kmap[0][i] = kmap[1][i] = 0; } nluecke = 0; for (int i = 0; i < ECKEN_H; i++) eref[i] = 0;
    for (int i = 0; i < MAXK; i++) koerper[i] = (K){0};
    nfrei = 0; for (int i = MAXFL - 1; i > 0; i--) { frei_fl[nfrei++] = i; fl[i] = (Fl){0}; fl[i].p = paket[0] + i * STR; offen[i] = 0; }
    for (int i = 0; i < EN; i++) { hang[i] = 0; kante[i] = 0; } n_heiss = 0;
    naend[0] = naend[1] = 0; wz_an = wz_aus = lq_an = lq_aus = 0; n_flaechen = 0; marke = 0;
    K *k = koerper; k->da = 1; k->ecke = ecke_h; k->xy = xy_h; k->F[0][0] = k->F[1][1] = k->F[2][2] = 16384; k->hi[0] = NX - 1; k->hi[1] = NY - 1; k->hi[2] = NZ - 1;
    k->fz[0] = farbe[6][1]; k->fz[1] = farbe[0][1]; k->fz[2] = farbe[3][2]; k->fz[3] = farbe[0][1]; k->fz[4] = farbe[0][0]; k->fz[5] = farbe[6][3]; for (int d = 6; d < LISTEN; d++) k->fz[d] = 0; { const u32 *w[6]; for (int d = 0; d < 6; d++) w[d] = k->fz[d]; koerper_licht(k); for (int d = 0; d < 6; d++) k->fz[d] = w[d]; }
}
void gitter_flaechen(void) {                 /* nach dem ersten Sonnenlauf */
    for (int z = 0; z < NZ; z++) for (int x = 0; x < NX; x++) for (int y = 0; y < NY; y++) { int c = PI(x, y, z); if (stoff[c]) continue; for (int d = 0; d < 6; d++) if (luft[c + DO[d]] && !stoff[c + DO[d]]) { luft_oeffnen(c); break; } }
    for (int i = 0; i < PN; i++) if (stoff[i]) for (int d = 0; d < 6; d++) if (luft[i + DO[d]]) zelle_melden(i, 1u << d);
    while (wz_an != wz_aus || lq_an != lq_aus) flaechen_arbeit(4000);
}
