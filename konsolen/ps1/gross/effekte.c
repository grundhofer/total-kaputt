/* Himmel, Boden, Staub, Truemmer, Schutthaufen, Splitter, Druckwelle. Aus dem Beweisprogramm.
   Neu: lose Bloecke der Koerperphysik als Truemmer (truemmer_abgleich), Schutt als Flaeche (haufen_malen). Schrift und Zeichen: anzeige.c. */
#include "welt.h"
#include "kleid.h"
#include "last_pal.h"
#include "ablauf.h"
#define WEG 0x80008000u
volatile u32 n_staub, n_staub_px, n_truemmer, n_haufen; int wackel, blitz, welle_an; extern u8 art_tab[PN][6];
#include "stoffe.h"

static void ecken_drehen_3(const SVek *e, u32 *xy) {
    for (int i = 0; i < 9; i += 3) { lwc2(0, &e[i].x); lwc2(1, &e[i].z); lwc2(2, &e[i + 1].x); lwc2(3, &e[i + 1].z); lwc2(4, &e[i + 2].x); lwc2(5, &e[i + 2].z); gte_rtpt(); swc2(12, &xy[i]); swc2(13, &xy[i + 1]); swc2(14, &xy[i + 2]); }
}
int punkt(s32 x, s32 y, s32 z, u32 *xy) { mtc2(0, XY(x, y)); mtc2(1, z); gte_rtps(); *xy = mfc2(14); return (int)mfc2(19); }

void sprite(u32 *o, int x, int y, int w, int h, u32 u, u32 v, int uw, int vh, int pal, u32 farbe, int misch, int seite) {
    u32 *p = frei; p[1] = (misch >= 0 ? 0x2e000000 : 0x2c000000) | farbe; int m = misch < 0 ? 0 : misch << 5;
    p[2] = XY(x, y); p[3] = UV(u, v, pal); p[4] = XY(x + w, y); p[5] = UV(u + uw - 1, v, seite | m); p[6] = XY(x, y + h); p[7] = UV(u, v + vh - 1, 0); p[8] = XY(x + w, y + h); p[9] = UV(u + uw - 1, v + vh - 1, 0);
    ein(o, p, 9); frei += 10;
}
void kasten(u32 *o, int x, int y, int w, int h, u32 farbe) { u32 *p = frei; p[1] = 0x60000000 | farbe; p[2] = XY(x, y); p[3] = XY(w, h); ein(o, p, 3); frei += 4; }
void linie(u32 *o, u32 a, u32 b, u32 farbe) { u32 *p = frei; p[1] = 0x40000000 | farbe; p[2] = a; p[3] = b; ein(o, p, 3); frei += 4; }

/* --- Boden: feste Pakete, nur Eckpunkte je Bild --- */
enum { BN = 16, BG = 176, BVX = 60 };
static u32 boden_p[2][BN * BN][10];
void boden_laden(void) {                     /* Kacheln nach kleid_tab.c, spaetere Zeilen ueberschreiben fruehere */
    static const u8 DR[4][4] = {{0, 1, 2, 3}, {2, 0, 3, 1}, {3, 2, 1, 0}, {1, 3, 0, 2}};
    for (int b = 0; b < 2; b++) for (int j = 0; j < BN; j++) for (int i = 0; i < BN; i++) {
        const KlBoden *q = 0; for (int n = 0; n < kl->bn; n++) { const KlBoden *w = &kl->b[n]; if (i >= w->i0 && i <= w->i1 && j >= w->j0 && j <= w->j1) q = w; } if (!q) q = kl->b; u32 u = (q->bild & 7) * 32, v = (q->bild >> 3) * 32, t[4] = {u | (v + 31) << 8, (u + 31) | (v + 31) << 8, u | v << 8, (u + 31) | v << 8}; const u8 *w = DR[q->dreh & 3];
        int r = (i - 8) * (i - 8) + (j - 8) * (j - 8), h = 156 - r / 2 + (i * 7 + j * 5) % 3 * 4; u32 *p = boden_p[b][j * BN + i]; p[1] = 0x2c000000 | (u32)h | (u32)h << 8 | (u32)h << 16; p[3] = t[w[0]] | (u32)PALU(q->bild) << 16; p[5] = t[w[1]] | (u32)VS_U2 << 16; p[7] = t[w[2]]; p[9] = t[w[3]]; }
}
void NI boden_malen(u32 *o, int b) {
    static struct { u32 *erst, *letzt; } ruhend[2]; if (kam_ruht && ruhend[b].erst) { ruhend[b].erst[0] = 9u << 24 | *o; *o = (u32)ruhend[b].letzt & 0xffffff; return; }     /* Kamera steht: Der Boden liegt in diesem Puffer schon richtig */
    ruhend[b].erst = ruhend[b].letzt = 0;
    static u32 xy[2][BN + 4]; static u16 tz[2][BN + 4]; u32 kopf = *o, *p = boden_p[b][0];
    for (int j = 0; j <= BN; j++) { u32 *a = xy[j & 1], *v = xy[(j & 1) ^ 1]; u16 *ta = tz[j & 1], *tv = tz[(j & 1) ^ 1]; s32 z = (j - BN / 2) * BG, x = -(BN / 2) * BG + BVX;
        for (int i = 0; i <= BN; i += 3, x += 3 * BG) { mtc2(0, (u16)x); mtc2(1, z); mtc2(2, (u16)(x + BG)); mtc2(3, z); mtc2(4, (u16)(x + 2 * BG)); mtc2(5, z); gte_rtpt(); a[i] = mfc2(12); a[i + 1] = mfc2(13); a[i + 2] = mfc2(14); ta[i] = (u16)mfc2(17); ta[i + 1] = (u16)mfc2(18); ta[i + 2] = (u16)mfc2(19); }
        if (!j) continue;
        for (int i = 0; i < BN; i++, p += 10) {
            if (ta[i] < 170 || ta[i + 1] < 170 || tv[i] < 170 || tv[i + 1] < 170) continue;
            u32 q = v[i], r = v[i + 1], s = a[i], t = a[i + 1]; s16 x0 = (s16)q, x1 = (s16)r, x2 = (s16)s, x3 = (s16)t;
            if ((x0 > 330 && x1 > 330 && x2 > 330 && x3 > 330) || (x0 < -10 && x1 < -10 && x2 < -10 && x3 < -10)) continue;
            if ((s32)q >> 16 > 246 && (s32)r >> 16 > 246 && (s32)s >> 16 > 246 && (s32)t >> 16 > 246) continue;
            if (!ruhend[b].erst) ruhend[b].erst = p; ruhend[b].letzt = p; p[0] = 9u << 24 | kopf; p[2] = q; p[4] = r; p[6] = s; p[8] = t; kopf = (u32)p & 0xffffff; } }
    *o = kopf;
}
/* --- Staub ---
   Jede Schwade ist ein gedrehtes Viereck. Die Grenze ist die Flaeche. Sie richtet sich nach der GPU-Zeit der letzten Bilder: Luft im Bild wird zu Staub.
   Haelt eine Wand die Sicht auf, faellt die Schwade weg; liegt sie frei, wird sie um ihren Halbmesser vorgezogen, damit keine Wand sie hart abschneidet. */
typedef struct { s32 x, y, z; s16 vx, vy, vz, r, rmax; u8 alter, tempo, farbe, bild, lage; s8 dreh; u8 zu; } Staub;
enum { NST = 96 }; static Staub st[NST]; static int st_an; static s32 px_grenze = 90000; volatile u32 staub_grenze; extern volatile u32 mess_gpu, mess_cpu;
void staub_neu(s32 x, s32 y, s32 z, s32 vx, s32 vy, s32 vz, int r, int farbe) {
    Staub *s = &st[st_an]; st_an = (st_an + 1) % NST; int h = zufall(256); *s = (Staub){x << 4, y << 4, z << 4, (s16)vx, (s16)vy, (s16)vz, (s16)r, (s16)(r * 5 / 2 + 20), 0, (u8)(farbe == 2 ? 11 + zufall(5) : 3 + zufall(3)), (u8)farbe, (u8)(h & 3), (u8)h, (s8)(zufall(5) - 2), 0};
}
void NI staub_malen(void) {                  /* neueste zuerst; ist die Flaeche verbraucht, fallen die aeltesten weg */
    if (mess_gpu > 1000000) px_grenze -= 12000; else if (mess_gpu > 940000) px_grenze -= 3000; else if (mess_gpu < 880000) px_grenze += 2500; px_grenze = klemme(px_grenze, 36000, 130000); staub_grenze = (u32)px_grenze;
    u32 flaeche = 0, n = 0, grenze = (u32)(blitz ? px_grenze / 2 : px_grenze); static int eng, ist = 64; static s32 px_ist = 60000; { s32 z = (s32)grenze; px_ist = z > px_ist ? klemme(px_ist + 6000, 0, z) : px_ist - 14000 < z ? z : px_ist - 14000; grenze = (u32)px_ist; }
    { int soll = knapp ? 38 - 12 * knapp : (n_koerper > 4 ? 44 : 64) - 3 * eng; ist = soll > ist ? ist + 1 : ist - 3 < soll ? soll : ist - 3; }     /* beide Grenzen gleiten: Springen sie, verschwinden ganze Wolken fuer ein Bild und kommen wieder */
    if (mess_cpu > 960000) { if (eng < 14) eng += 2; } else if (eng) eng--; int zahl = 0;     /* eng: auch die CPU ist fast voll, dann weniger Schwaden */     /* der Blitz fuellt schon den ganzen Schirm */
    for (int i = 0, j = st_an; i < NST; i++) { j = j ? j - 1 : NST - 1; Staub *s = &st[j]; if (!s->r) continue; u32 a; s32 x = s->x >> 4, y = s->y >> 4, z = s->z >> 4; int t = punkt(x, y, z, &a); if (t < 300) continue;
        s32 q = 320 * 256 / t, r = s->r * q >> 8; if (r > 46) r = 46; if (r < 2) continue; s32 px = (s16)a, py = (s32)a >> 16; if (px < -r || px > 320 + r || py < -r || py > 240 + r) continue;
        if (!s->alter || !(((u32)j + bild_nr) & (knapp ? 3 : 1))) {     /* die Sichtprobe ist das Teure daran: wird es knapp, seltener */ s32 dx = (cam[0] - x) * q * 11 >> 14, dy = (cam[1] - y) * q * 11 >> 14, dz = (cam[2] - z) * q * 11 >> 14;     /* rund 0,8 Bloecke zum Auge hin */
        s->zu = 0; int zu1 = 0; s32 ho = s->r * 3 / 4; int oben = 0; for (int w = 1, X = x + dx, Y = y + dy, Z = z + dz; w < 5; w++, X += dx, Y += dy, Z += dz) { zu1 += belegt_bei(X, Y, Z); oben += belegt_bei(X, Y - ho, Z); } s->zu = (u8)(zu1 && oben ? 2 : zu1 > 0); } if (s->zu == 2) continue; if (++zahl > ist) break;
        if (flaeche + (u32)(4 * r * r) > grenze) break; flaeche += (u32)(4 * r * r); n++;
        int kl = r < 30, u0 = kl ? s->bild * 32 : (s->bild & 1) * 64, v0 = kl ? 128 : (s->bild >> 1) * 64, w = kl ? 31 : 63, fl = s->lage & 1 ? w : 0; s32 l = klemme(124 - (y >> 4), 112, 156), wi = (s->lage >> 1) * 12 - 768 + s->alter * s->dreh, c = kosinus(wi) * r >> 12, si = sinus(wi) * r >> 12; u32 *p = frei;
        p[1] = 0x2e000000 | (s->farbe == 2 ? (u32)l * 0x10101 : toenen((u32)l | (u32)(l * 31 >> 5) << 8 | (u32)(l * 30 >> 5) << 16, kl_ton)); p[2] = XY(px - c + si, py - si - c); p[3] = UV(u0 + fl, v0, PALS(s->farbe, s->alter >> 4)); p[4] = XY(px + c + si, py + si - c); p[5] = UV(u0 + w - fl, v0, VS_D); p[6] = XY(px - c - si, py - si + c); p[7] = UV(u0 + fl, v0 + w, 0); p[8] = XY(px + c - si, py + si + c); p[9] = UV(u0 + w - fl, v0 + w, 0);
        ein(fach(x, y, z, s->zu ? 0 : 2 + (s->r * 3 >> 7)), p, 9); frei += 10; }
    n_staub = n; n_staub_px = flaeche;
}
void umriss(const K *k, s32 *hx, s32 *hz) { s32 h[3]; for (int i = 0; i < 3; i += 2) { h[i] = 0; for (int j = 0; j < 3; j++) h[i] += (k->F[i][j] < 0 ? -k->F[i][j] : k->F[i][j]) * k->halb[j] >> 14; } *hx = h[0]; *hz = h[2]; }
static struct { s32 x, y, z; s16 hx, hz; u8 rest, staerke, farbe; } sw[4]; static int sw_an;
void sturzwelle(s32 x, s32 y, s32 z, int hx, int hz, int staerke, int farbe) {
    for (int i = 0; i < 4; i++) if (sw[i].rest > 6) { s32 a = sw[i].x - x, b = sw[i].z - z; if (a * a + b * b < 100 * 100) { if (staerke > sw[i].staerke) sw[i].staerke = (u8)staerke; return; } }     /* dieselbe Stelle walzt schon */
    sw[sw_an].x = x; sw[sw_an].y = y; sw[sw_an].z = z; sw[sw_an].hx = (s16)hx; sw[sw_an].hz = (s16)hz; sw[sw_an].rest = (u8)(staerke > 90 ? 22 : 13); sw[sw_an].staerke = (u8)staerke; sw[sw_an].farbe = (u8)farbe; sw_an = (sw_an + 1) & 3;
}
static void NI walzen(void) {                /* erst flach und schnell nach aussen, dann quillt es hoch */
    for (int i = 0; i < 4; i++) { if (!sw[i].rest) continue; int alt = (sw[i].staerke > 90 ? 22 : 13) - sw[i].rest--, n = alt < 7 ? 1 + sw[i].staerke / 32 : 1 + (sw[i].staerke > 90); if (alt < 0) alt = 0;
        for (; n > 0; n--) { s32 w = zufall(4096), c = kosinus(w), s = sinus(w), m = c < 0 ? -c : c, o = s < 0 ? -s : s; if (o > m) m = o; if (m < 1) m = 1; s32 v = (120 + sw[i].staerke * 2 + zufall(120)) * (26 - alt) / 26; int hoch = zufall(4) == 0;
            staub_neu(sw[i].x + c * sw[i].hx / m, sw[i].y - 14 - zufall(24), sw[i].z + s * sw[i].hz / m, hoch ? c * v >> 14 : c * v >> 12, hoch ? -60 - zufall(sw[i].staerke) : -zufall(14), hoch ? s * v >> 14 : s * v >> 12, 26 + sw[i].staerke / 7 + zufall(18), zufall(3) ? sw[i].farbe : sw[i].farbe ^ 1); st[st_an ? st_an - 1 : NST - 1].tempo = (u8)(2 + zufall(3)); } }
}

/* --- Truemmer: Lagen aus einer Tabelle, 8 Achsen x 32 Winkel, samt fertiger Beleuchtung --- */
typedef struct { s16 a[3][3]; u32 f[6]; } Lage; static Lage lage[8][32];
typedef struct { s32 x, y, z; s16 vx, vy, vz; u8 an, achse, winkel, dreh, form, st, klein, ruhe, br; s16 boden; } Truemmer;     /* br: loser Block der Physik + 1, dann rechnet sie die Bahn */
/* Der Ring vergibt immer den aeltesten Platz. Damit dort nie ein liegendes Stueck vor aller Augen verschwindet, sinken die naechsten NTR_VOR
   im Ring vorher in den Boden (an == 4): Ihre Ecken laufen auf die Oberkante des Schutts und zur Mitte zusammen */
enum { NTR = 200, NTR_VOR = 80 }; volatile u32 n_schutt_weg; static Truemmer tr[NTR]; static int tr_an; static SVek tecke[NTR][9]; static u8 tzahl[2][NTR];      /* 64 | sichtbare Seiten: Pakete gelten, solange die Kamera steht */
 static u8 tart[NTR], tart2[NTR], tsicht[NTR], tfertig[NTR]; static u32 trpaket[2][NTR][6][10]; static u8 br_tr[KOE_BROCKEN], br_an[KOE_BROCKEN]; static u16 br_zelle[KOE_BROCKEN];
void lagen_bauen(void) {
    static const s16 ax[8][3] = {{4096, 0, 0}, {0, 0, 4096}, {2896, 0, 2896}, {2365, 2365, 2365}, {-2365, 2365, 2365}, {2896, -2896, 0}, {0, 2896, 2896}, {0, 4096, 0}}; static const s16 li[3] = {2744, 2744, 1351};
    for (int i = 0; i < 8; i++) for (int w = 0; w < 32; w++) { s32 s = sinus(w * 128), c = kosinus(w * 128); const s16 *a = ax[i]; Lage *l = &lage[i][w];
        s32 k[3][3] = {{0, -a[2], a[1]}, {a[2], 0, -a[0]}, {-a[1], a[0], 0}};
        for (int q = 0; q < 3; q++) for (int r = 0; r < 3; r++) l->a[r][q] = (s16)((q == r ? c : 0) + (((a[q] * a[r]) >> 12) * (4096 - c) >> 12) + (k[q][r] * s >> 12));
        for (int f = 0; f < 6; f++) { s32 v = 0; for (int q = 0; q < 3; q++) v -= li[q] * l->a[f >> 1][q] >> 12; if (f & 1) v = -v; s32 h = f & 1 ? l->a[f >> 1][1] : -l->a[f >> 1][1]; if (v < 0) v = 0;     /* f gerade: +Achse */
            s32 am = 78 + (h >> 7); l->f[f] = 0; for (int q = 0; q < 3; q++) l->f[f] |= (u32)klemme((am * kl->am[q] >> 7) + (kl->so[q] * v * 5 >> 15), 0, 255) << 8 * q; } }
}
static const u8 form[8][3] = {{26, 22, 26}, {20, 16, 24}, {30, 12, 20}, {14, 14, 16}, {74, 9, 12}, {52, 7, 16}, {30, 5, 28}, {12, 10, 12}};
void truemmer_neu(s32 x, s32 y, s32 z, s32 vx, s32 vy, s32 vz, int s, int klein) {
    Truemmer *t = &tr[tr_an]; int r = zufall(8); for (int g = 0; g < NTR && t->br && t->an; g++) { tr_an = (tr_an + 1) % NTR; t = &tr[tr_an]; } if (t->br && br_an[t->br - 1] && &tr[br_tr[t->br - 1]] == t) br_an[t->br - 1] = 2; n_schutt_weg += t->an == 2 || t->an == 3; { int g_ = s < 5 ? s : ST_ZIEGEL; if (!g_) g_ = ST_ZIEGEL; tart[tr_an] = kl->stoff[g_][2]; tart2[tr_an] = r < 5 ? kl->stoff[g_][0] : kl->stoff[g_][2]; } tfertig[tr_an] = tsicht[tr_an] = tzahl[0][tr_an] = tzahl[1][tr_an] = 0; tr_an = (tr_an + 1) % NTR;
    *t = (Truemmer){x << 4, y << 4, z << 4, (s16)vx, (s16)vy, (s16)vz, 1, (u8)zufall(7), (u8)zufall(256), (u8)(zufall(17) - 8), (u8)(s == 2 ? 4 + zufall(2) : s == 4 ? 6 : klein ? 3 + 4 * zufall(2) : zufall(3)), (u8)s, (u8)klein, 0, 0, 0};
}
int hoehe_bei(s32 x, s32 y, s32 z) {  /* Oberkante unter dem Punkt in Einheiten (0 = Boden) */
    int gx = (x >> 6) + MX, gz = (z >> 6) + MZ, gy = (-y + 24) >> 6; if (gy > NY - 1) gy = NY - 1;
    if ((u32)gx < NX && (u32)gz < NZ) for (; gy >= 0; gy--) if (voll[gy][gz] >> gx & 1) return (gy + 1) * B;
    return koe_schutt((s16)gx, (s16)gz) * 4;
}
/* Das Bruchstueck behaelt aussen die Textur seines Blocks, innen den Bruch */
static void truemmer_kleid(int n, u16 zelle) { if (zelle >= NC) return; int c = nach_pi[zelle]; static const u8 R_[5] = {2, 0, 1, 3, 5}; if (!heil[c]) return; for (int i = 0; i < 5; i++) { int d = R_[i], q = c + DO[d]; if (heil[q]) tart[n] = art_tab[c][d] & 63; else if (!innen[q]) { tart2[n] = art_tab[c][d]; return; } } }
/* Lose Bloecke der Physik bekommen je ein sichtbares Truemmerstueck. Wird der Block Schutt, bleibt es dort liegen. */
void NI truemmer_abgleich(void) {
    int neue = 0; n_flieger = 0; int halb = zeitlupe && bild_nr & 1; for (int i = 0; i < KOE_BROCKEN; i++) { const KoeBrocken *b = koe_brocken((u16)i);
        if (!b->art) { if (br_an[i]) { if (br_an[i] == 1) { Truemmer *t = &tr[br_tr[i]]; s32 x = t->x >> 4, z = t->z >> 4; t->br = 0; t->an = 2; t->achse = zufall(3) ? 7 : 3 + zufall(2); if (t->achse != 7) t->winkel = (u8)(zufall(48) - 24); t->y = -(koe_schutt((s16)((x >> 6) + MX), (s16)((z >> 6) + MZ)) * 4 + form[t->form][1]) * 16; tfertig[br_tr[i]] &= 12; } br_an[i] = 0; } continue; }
        s32 x = (b->pos[0] >> 6) - MX * B * 16, y = -(b->pos[1] >> 6), z = (b->pos[2] >> 6) - MZ * B * 16;
        if (!br_an[i] || br_zelle[i] != b->zelle) { if (++neue > 22) { br_an[i] = 0; n_flieger += b->art == 1; continue; }     /* zerbroeselt ein grosses Stueck auf einen Schlag (64 Bloecke), kommen die Bilder in drei Schueben */ truemmer_neu(x >> 4, y >> 4, z >> 4, 0, 0, 0, b->stoff, 0); int n = tr_an ? tr_an - 1 : NTR - 1; br_tr[i] = (u8)n; br_an[i] = 1; br_zelle[i] = b->zelle; truemmer_kleid(n, b->zelle); tr[n].br = (u8)(i + 1); tr[n].dreh = (u8)((s8)(b->dreh & 15) - 7); }
        if (br_an[i] == 2) { n_flieger += b->art == 1; continue; }         /* sein Bild musste einem anderen weichen */
        n_flieger += b->art == 1; Truemmer *t = &tr[br_tr[i]]; if (halb && b->art == 1 && t->an == 1) { x = (x + t->x) / 2; y = (y + t->y) / 2; z = (z + t->z) / 2; } if (b->art == 2) { if (t->an != 3) { t->an = 2; t->x = x; t->y = y; t->z = z; } } else { if (t->an == 3) tfertig[br_tr[i]] &= 12; t->an = 1; t->x = x; t->y = y; t->z = z; t->winkel += (u8)((s8)t->dreh * 2); } }
}

/* --- Schutthaufen: Hoehenfeld der Physik als Flaeche. Pakete liegen fest, je Bild nur Ecken drehen --- */
enum { HX = KOE_NX + 2 * KOE_RAND, HZ = KOE_NZ + 2 * KOE_RAND, NHA = 300, NHE = 400 };
typedef struct { u16 e[4]; u8 x, z, neu, da; } Haufen; static Haufen ha[NHA]; static u16 ha_nr[HX][HZ], he_nr[HX + 1][HZ + 1]; static u8 ha_h[HX][HZ]; static u32 ha_p[2][NHA][13], he_xy[NHE + 2]; static SVek he[NHE + 2]; static int ha_n, he_n, ha_i;
static void haufen_leeren(void) { ha_n = he_n = 1; ha_i = 0; for (int i = 0; i <= HX; i++) for (int j = 0; j <= HZ; j++) { he_nr[i][j] = 0; if (i < HX && j < HZ) { ha_nr[i][j] = 0; ha_h[i][j] = 0; } } }
static s32 ha_ecke(int x, int z) {           /* Mittel der vier Zellen um die Ecke; am Rand laeuft der Haufen aus */
    s32 s = 0; int n = 0; for (int i = 0; i < 4; i++) { int a = x - (i & 1), b = z - (i >> 1); if ((u32)a >= HX || (u32)b >= HZ) { n++; continue; } int gx = a - KOE_RAND, gz = b - KOE_RAND; if ((u32)gx < NX && (u32)gz < NZ && voll[0][gz] >> gx & 1) continue; s += ha_h[a][b]; n++; }
    if (!n || !s) return 0; u32 h = (u32)(x * 7349 + z * 9151); s = s * 4 / n + (s32)((h ^ h >> 5) % 13) - 6; return s > 2 ? s : 2;
}
void NI haufen_runde(void) {                 /* reihum 60 Zellen je Bild; geaendert heisst: Zelle und Nachbarn neu */
    for (int n = 0; n < 60; n++) { if (++ha_i >= HX * HZ) ha_i = 0; int x = ha_i / HZ, z = ha_i % HZ; u8 h = koe_schutt((s16)(x - KOE_RAND), (s16)(z - KOE_RAND)); if (h == ha_h[x][z]) continue; ha_h[x][z] = h;
        for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++) { int a = x + i, b = z + j; if ((u32)a >= HX || (u32)b >= HZ) continue;
            if (!ha_nr[a][b]) { if (ha_n >= NHA || he_n > NHE - 4) continue; Haufen *q = &ha[ha_n]; q->x = (u8)a; q->z = (u8)b; q->da = 0; for (int e = 0; e < 4; e++) { u16 *w = &he_nr[a + (e & 1)][b + (e >> 1)]; if (!*w) { *w = (u16)he_n; he[he_n++] = (SVek){(s16)((a + (e & 1) - KOE_RAND - MX) * B), 0, (s16)((b + (e >> 1) - KOE_RAND - MZ) * B), 0}; } q->e[e] = *w; } ha_p[0][ha_n][2] = ha_p[1][ha_n][2] = 0; ha_nr[a][b] = (u16)ha_n++; }
            ha[ha_nr[a][b]].neu = 7; } n += 4; }
}
int haufen_art; u32 haufen_ton = 0x808080;      /* haufen_art: statt der Truemmer etwas anderes, z. B. Korn */
void NI haufen_malen(int b) {
    int nah = abstand < 1600; static u8 ha_alt[2]; int spaeter = kam_ruht && knapp && bild_nr & 2, neu = !kam_ruht || (ha_alt[b] && !spaeter); static u8 matt[2]; if (matt[b]) { matt[b] = 0; neu = 1; spaeter = 0; } else if (eilig) { matt[b] = 1; neu = 0; spaeter = 1; } if (!spaeter) ha_alt[b] = 0;      /* knapp: die Haufen warten zwei Bilder */ if (neu) for (int i = 1; i < he_n; i += 3) { lwc2(0, &he[i].x); lwc2(1, &he[i].z); lwc2(2, &he[i + 1].x); lwc2(3, &he[i + 1].z); lwc2(4, &he[i + 2].x); lwc2(5, &he[i + 2].z); __asm__ volatile("nop\n\tnop\n\tcop2 0x0280030"); swc2(12, &he_xy[i]); swc2(13, &he_xy[i + 1]); swc2(14, &he_xy[i + 2]);
        if (nah) { if (mfc2(17) < 180) he_xy[i] = WEG; if (mfc2(18) < 180) he_xy[i + 1] = WEG; if (mfc2(19) < 180) he_xy[i + 2] = WEG; } }
    u8 *tx = (u8 *)SPAD_FREI, *tz = tx + HX; for (int i = 0; i < HX; i++) { int a = i - KOE_RAND - ccx; tx[i] = (u8)((a < 0 ? -a : a) * 4 > 255 ? 255 : (a < 0 ? -a : a) * 4); } for (int i = 0; i < HZ; i++) { int a = i - KOE_RAND - ccz; tz[i] = (u8)((a < 0 ? -a : a) * 4 > 255 ? 255 : (a < 0 ? -a : a) * 4); }
    u32 kopf = (u32)(SPAD_KOEPFE + 3 + (ccy < 0 ? -ccy : ccy)); int m = 0; u32 *p = ha_p[b][1];
    for (Haufen *q = &ha[1], *ende = &ha[ha_n]; q < ende; q++, p += 13) {
        if (q->neu && !spaeter) { ha_alt[0] = ha_alt[1] = 1; if (q->neu & 4) { q->da = 0; for (int e = 0; e < 4; e++) { s16 h = (s16)-ha_ecke(q->x + (e & 1), q->z + (e >> 1)); he[q->e[e]].y = h; q->da |= h != 0; } q->neu = 3; }
            if (q->neu & (1 << b)) { q->neu &= (u8)~(1 << b); int h_ = q->x * 5 + q->z * 3; u32 art = haufen_art ? haufen_art : kl->haufen[h_ & 3], bild = art_bild[art], u = (bild & 7) * 32 + (h_ >> 1 & 16), v = (bild >> 3) * 32 + (h_ & 16), s = h_ & 4 ? 15 : 0; p[3] = UV(u + s, v + 15, PALW(art, 0)); p[6] = UV(u + 15 - s, v + 15, VS_FERN); p[9] = UV(u + s, v, 0); p[12] = UV(u + 15 - s, v, 0);
                s32 y0 = he[q->e[0]].y, sx = he[q->e[1]].y - y0, sz = he[q->e[2]].y - y0; for (int e = 0; e < 4; e++) { s32 l = klemme(118 - (sx * 5 >> 2) - (sz >> 1) + (-he[q->e[e ^ 2]].y >> 1), 52, 230); p[1 + 3 * e] = toenen((u32)l | (u32)(l * 15 >> 4) << 8 | (u32)(l * 7 >> 3) << 16, haufen_ton); } p[1] |= 0x3c000000; } }
        if (!q->da) continue; if (!neu) { if (!p[2]) continue; u32 *o = (u32 *)(kopf + tx[q->x] + tz[q->z]); if (o > SPAD_KOEPFE + OTN - 4) o = SPAD_KOEPFE + OTN - 4; p[0] = 12u << 24 | *o; *o = (u32)p & 0xffffff; m++; continue; } u32 a0 = he_xy[q->e[0]], a1 = he_xy[q->e[1]], a2 = he_xy[q->e[2]], a3 = he_xy[q->e[3]]; if (nah && (a0 == WEG || a1 == WEG || a2 == WEG || a3 == WEG)) { p[2] = 0; continue; }
        u32 *o = (u32 *)(kopf + tx[q->x] + tz[q->z]); if (o > SPAD_KOEPFE + OTN - 4) o = SPAD_KOEPFE + OTN - 4; p[0] = 12u << 24 | *o; p[2] = a2; p[5] = a3; p[8] = a0; p[11] = a1; *o = (u32)p & 0xffffff; m++; }
    n_haufen = (u32)m;
}
void NI effekte_bewegen(int dt) {            /* dt 8 = ein ganzes Bild */
    for (int n = 0; n < 4; n++) { static int i; i = (i + 1) % NTR; Truemmer *t = &tr[i]; if (t->an != 3) continue;     /* Ist die Auflage weg, faellt auch ruhender Schutt weiter */
        s32 x = t->x >> 4, y = t->y >> 4, z = t->z >> 4; if (-y - hoehe_bei(x, y, z) > 60) { t->an = 1; t->vx = t->vy = t->vz = 0; t->dreh = (u8)(zufall(9) - 4); t->ruhe = 1; tfertig[i] &= 12; } }
    for (int g = 0, neu = 5; g < NTR_VOR; g++) { int i = tr_an + g; if (i >= NTR) i -= NTR; Truemmer *t = &tr[i]; if (t->an < 3) continue; SVek *e = tecke[i];
        if (t->an == 3) { if (!neu) continue; neu--; t->an = 4; t->ruhe = 0; t->boden = (s16)-koe_schutt((s16)((t->x >> 10) + MX), (s16)((t->z >> 10) + MZ)); t->boden *= 4; if (t->y >> 4 < t->boden - 60) t->boden = (s16)(t->y >> 4); }     /* liegt es auf einer Mauer, schrumpft es dort */
        if (dt != 8 && bild_nr & 1) continue; if (++t->ruhe > 14) { t->an = 0; continue; } s32 mx = t->x >> 4, mz = t->z >> 4;
        for (int c = 0; c < 9; c++) { if (e[c].y < t->boden) { e[c].y += 4; if (e[c].y > t->boden) e[c].y = t->boden; } if (t->ruhe > 5) { e[c].x += (s16)((mx - e[c].x) / 4); e[c].z += (s16)((mz - e[c].z) / 4); } } }
    for (int i = 0; i < NTR; i++) { Truemmer *t = &tr[i]; if (t->an != 1 || t->br) continue;
        t->vy += (22 * dt) >> 3; t->x += (t->vx * dt) >> 3; t->y += (t->vy * dt) >> 3; t->z += (t->vz * dt) >> 3; t->winkel += (u8)(((s8)t->dreh * dt) >> 2);
        s32 x = t->x >> 4, y = t->y >> 4, z = t->z >> 4, h = hoehe_bei(x, y, z), g = form[t->form][1] + 2;
        if (y > -h - g) {
            if (-y + 40 < h) { t->vx = -t->vx / 2; t->vz = -t->vz / 2; t->x += t->vx * 2; t->z += t->vz * 2; if (++t->ruhe > 12) t->an = 0; continue; }     /* gegen eine Wand */
            t->y = (-h - g) * 16; t->vx = t->vx * 5 / 8; t->vz = t->vz * 5 / 8;
            if (t->vy > 90) { t->vy = -t->vy / 3; t->dreh = (u8)((s8)t->dreh / 2 + zufall(5) - 2); if (t->ruhe < 2 && !t->klein && zufall(3) == 0) staub_neu(x, y, z, 0, -8, 0, 36, 0); t->ruhe++; }
            else { t->an = 2; t->achse = zufall(3) ? 7 : 3 + zufall(2); if (t->achse != 7) t->winkel = (u8)(zufall(48) - 24);     /* liegt flach, manche verkantet */
                } }
    }
    if (dt == 8 || bild_nr & 1) walzen();
    for (int i = 0; i < NST; i++) { Staub *s = &st[i]; if (!s->r) continue; s->x += (s->vx * dt) >> 3; s->y += (s->vy * dt) >> 3; s->z += (s->vz * dt) >> 3;
        if (dt != 8 && !(bild_nr & 1)) continue; int sch = (s->vx < 0 ? -s->vx : s->vx) + (s->vz < 0 ? -s->vz : s->vz);
        if (sch > 60 && belegt_bei((s->x + s->vx * 3) >> 4, s->y >> 4, (s->z + s->vz * 3) >> 4)) { s->vy -= (s16)(sch / 3); s->vx /= 4; s->vz /= 4; }     /* an einer Wand steigt die Walze hoch */
        s->vx -= s->vx >> 4; s->vz -= s->vz >> 4; s->vy -= s->vy >> 4; if (s->farbe >= 2 || s->alter > 70) s->vy -= bild_nr % 3 == 0; s->r += (s16)((s->rmax - s->r + 15) >> 4); int a = s->alter + s->tempo; if (a > 255) s->r = 0; else s->alter = (u8)a; if (s->y > -16 * 20) s->y = -16 * 20; }
}
void NI truemmer_malen(int b) {              /* ist das Bild knapp, bleibt jedes zweite ruhende Stueck (sehr knapp: auch jedes zweite fliegende) dieses eine Bild lang, wo es im vorigen Bild dieses Puffers war (Bit 4 und 5 in tfertig merken das) */
    int n = 0, wechsel = (int)(bild_nr >> 1) & 1;     /* teilt sich gerade ein Stueck, bleiben alle: Das ist das teuerste Bild ueberhaupt */ static const u8 se[6][4] = {{1, 5, 3, 7}, {4, 0, 6, 2}, {2, 3, 6, 7}, {4, 5, 0, 1}, {5, 4, 7, 6}, {0, 1, 2, 3}};
    for (int i = 0; i < NTR; i++) { Truemmer *t = &tr[i]; if (!t->an) continue;
        int alt = tfertig[i] & (16 << b), fest = t->an >= 3 && tfertig[i] & (1 << b), gilt = kam_ruht && t->an == 3 && fest && !alt;
        if (tzahl[b][i] && (gilt || (fest && teilt) || (!alt && (i & 1) == wechsel && (fest ? eilig : knapp > 1)))) {      /* liegt und Kamera steht: Pakete dieses Puffers stimmen noch, nur neu einhaengen */
            if (!gilt) tfertig[i] |= (u8)(16 << b);
            int w = tzahl[b][i] & 63; if (!w) continue; u32 *o = fach(t->x >> 4, t->y >> 4, t->z >> 4, 1), kopf = *o, *p = trpaket[b][i][0]; for (; w; w >>= 1, p += 10) if (w & 1) { p[0] = 9u << 24 | kopf; kopf = (u32)p & 0xffffff; } *o = kopf; n++; continue; }
        tfertig[i] &= (u8)~(16 << b); Lage *l = &lage[t->achse][t->winkel >> 3]; const u8 *g = form[t->form]; SVek *q8 = tecke[i]; s32 m[3] = {t->x >> 4, t->y >> 4, t->z >> 4};
        if (t->an < 3) {                     /* ruhende Truemmer behalten ihre Ecken */
            s32 v[3][3]; for (int a = 0; a < 3; a++) for (int q = 0; q < 3; q++) v[a][q] = l->a[a][q] * g[a] >> 12;
            for (int c = 0; c < 4; c++) { s32 p[3]; for (int q = 0; q < 3; q++) p[q] = (c & 1 ? v[0][q] : -v[0][q]) + (c & 2 ? v[1][q] : -v[1][q]);
                q8[c] = (SVek){(s16)(m[0] + p[0] - v[2][0]), (s16)(m[1] + p[1] - v[2][1]), (s16)(m[2] + p[2] - v[2][2]), 0}; q8[c + 4] = (SVek){(s16)(m[0] + p[0] + v[2][0]), (s16)(m[1] + p[1] + v[2][1]), (s16)(m[2] + p[2] + v[2][2]), 0}; }
            q8[8] = q8[7]; if (t->an == 2) t->an = 3; }
        u32 *xy = SPAD_FREI; ecken_drehen_3(q8, xy); s32 sx = (s16)xy[0]; tzahl[b][i] = 64; if (mfc2(19) < 230 || sx > 360 || sx < -40) continue;
        if (t->an < 3 || (kam_ruht && t->an == 3) || ((i + bild_nr) & 3) == 0 || !tsicht[i]) {     /* drei sichtbare Seiten; bei ruhenden nur jedes vierte Bild neu */
            s32 k[3] = {cam[0] - m[0], cam[1] - m[1], cam[2] - m[2]}; int w = 64;
            for (int a = 0; a < 3; a++) { s32 s = (l->a[a][0] * k[0] + l->a[a][1] * k[1] + l->a[a][2] * k[2]) >> 12; if (s > g[a]) w |= 1 << 2 * a; else if (s < -g[a]) w |= 2 << 2 * a; } tsicht[i] = w; }
        u32 *o = fach(m[0], m[1], m[2], 1), kopf = *o, *p = trpaket[b][i][0]; int w = tsicht[i], voll_ = t->an < 3 || !(tfertig[i] & (1 << b)); n++; if (tzahl[b][i]) tzahl[b][i] = (u8)w;
        if (voll_) { u32 *q = p;
            if (!(tfertig[i] & (4 << b))) for (int f = 0; f < 6; f++) { u32 *r = q + f * 10, art = f < 2 ? tart2[i] : tart[i], bild = art_bild[art & 63], uv = ((bild & 7) * 32 + (i & 16)) | ((bild >> 3) * 32 + (i << 1 & 16)) << 8, pal = PALW(art, 0) << 16; r[3] = uv | pal; r[5] = (uv + 15) | VS_FERN << 16; r[7] = uv + 0xf00; r[9] = uv + 0xf0f; }
            for (int f = 0; f < 6; f++, q += 10) q[1] = 0x2c000000 | l->f[f]; tfertig[i] = (u8)((tfertig[i] & 60) | 4 << b | (t->an >= 3 ? (tfertig[i] & 3) | 1 << b : 0)); }
        for (const u8 *q = se[0]; w > 1 && q < se[6]; q += 4, w >>= 1, p += 10) if (w & 1) { p[0] = 9u << 24 | kopf; p[2] = xy[q[0]]; p[4] = xy[q[1]]; p[6] = xy[q[2]]; p[8] = xy[q[3]]; kopf = (u32)p & 0xffffff; }
        *o = kopf; }
    n_truemmer = n;
}
/* --- Splitter: einfarbige Dreiecke --- */
typedef struct { s32 x, y, z; s16 vx, vy, vz; u8 an, form; u32 farbe; } Splitter; enum { NSP = 64 }; static Splitter sp[NSP]; static int sp_an;
void splitter_neu(s32 x, s32 y, s32 z, s32 vx, s32 vy, s32 vz, u32 farbe, int n) { for (; n; n--) { sp[sp_an] = (Splitter){x << 4, y << 4, z << 4, (s16)(vx + zufall(161) - 80), (s16)(vy - zufall(170)), (s16)(vz + zufall(161) - 80), (u8)(26 + zufall(20)), (u8)zufall(256), farbe}; sp_an = (sp_an + 1) % NSP; } }
void NI splitter_malen(void) {
    for (int i = 0; i < NSP; i++) { Splitter *s = &sp[i]; if (!s->an) continue; s->an--; s->vy += 20; s->x += s->vx; s->y += s->vy; s->z += s->vz; if (s->y > 0) { s->y = 0; s->vy = -s->vy / 3; s->vx /= 2; s->vz /= 2; }
        u32 a; s32 x = s->x >> 4, y = s->y >> 4, z = s->z >> 4; int t = punkt(x, y, z, &a); if (t < 260) continue; s32 g = 9 * 320 / t + 1, w = s->form * 16 + s->an * 300, c = sinus(w) * g >> 12, d = kosinus(w) * g >> 12, px = (s16)a, py = (s32)a >> 16; u32 *p = frei;
        p[1] = 0x20000000 | (s->farbe != 0xfff0e8 ? s->farbe : (s->an + i) % 5 < 2 ? 0xffffff : 0xb09070); p[2] = XY(px + c, py + d); p[3] = XY(px - d, py + c); p[4] = XY(px - c / 2, py - d); ein(fach(x, y, z, 2), p, 4); frei += 5; }
}

/* --- Druckwelle: Ring, dessen Textur das vorige Bild ist --- */
static s16 wx_, wy_; static int wr;
void welle_start(s32 x, s32 y, s32 z) { u32 a; if (punkt(x, y, z, &a) < 260) return; wx_ = (s16)a; wy_ = (s16)(a >> 16); wr = 26; welle_an = 7; }
void NI welle_malen(u32 *o, int b) {
    if (!welle_an) return; welle_an--; if (zustand != Z_SPIEL && zustand != Z_KNALL) return;     /* ueber Menue und Ergebnis zoege sie die Schrift mit */ if (zustand == Z_KNALL && welle_an > 4) return;     /* die vorigen zwei Bilder waren noch der Titel, mit Schrift und vielleicht gruener Lastansicht */ u32 oy = b ? 0 : 256; int st_ = 3 + welle_an / 2;     /* mehr als der halbe Ring zoege die Stadt am Horizont zu Zacken */
    for (int i = 0; i < 40; i++) { s32 w0 = i * 4096 / 40, w1 = (i + 1) * 4096 / 40, c0 = kosinus(w0), s0 = sinus(w0), c1 = kosinus(w1), s1 = sinus(w1);
        for (int h = 0; h < 2; h++) { int ra = wr + h * 13, rb = ra + 13, va = h ? st_ : 0, vb = h ? 0 : st_, um = 999, ok = 1, X[4], Y[4], U[4], V[4]; const int c[4] = {c0, c1, c0, c1}, s[4] = {s0, s1, s0, s1};
            for (int k = 0; k < 4; k++) { int r = k < 2 ? ra : rb, q = r - (k < 2 ? va : vb); X[k] = wx_ + (c[k] * r >> 12); Y[k] = wy_ + (s[k] * r >> 12); U[k] = wx_ + (c[k] * q >> 12); V[k] = wy_ + (s[k] * q >> 12); if (U[k] < um) um = U[k]; if (V[k] < (zustand == Z_SPIEL ? 34 : 0) || V[k] > (zustand == Z_SPIEL ? 186 : 239) || U[k] < 0 || U[k] > 319 || (meld_rest && V[k] > 54 && V[k] < 78 && U[k] > 30 && U[k] < 290)) ok = 0; }     /* Anzeigen des vorigen Bildes nicht mitziehen */
            if (!ok) continue; int se = um / 64 * 64; u32 *p = frei; p[1] = 0x2c808080; for (int k = 0; k < 4; k++) { p[2 + 2 * k] = XY(X[k], Y[k]); p[3 + 2 * k] = UV(U[k] - se, V[k], k == 1 ? SEITE(se, oy, 2, 0) : 0); } ein(o, p, 9); frei += 10; } }
    u32 *p = frei; p[1] = 0x01000000; ein(o, p, 1); frei += 2; wr += 27;      /* Textur-Zwischenspeicher leeren, bevor das vorige Bild gelesen wird */
}
void blitz_malen(u32 *o) {
    if (!blitz) return; u32 h = (u32)blitz * 26; blitz--; if (h > 255) h = 255; u32 *p = frei; p[1] = 0x2a000000 | h | (h * 7 / 8) << 8 | (h * 5 / 8) << 16; p[2] = XY(-8, -8); p[3] = XY(328, -8); p[4] = XY(-8, 248); p[5] = XY(328, 248); ein(o, p, 5); p += 6; p[1] = 0xe1000220; ein(o, p, 1); frei += 8;
}
void last_blinken(void) {                    /* rote Stufen pulsieren; nur bei stehender GPU aufrufen */
    if (bild_nr % 5) return; static u16 p[128] __attribute__((aligned(4))); int h = (int)(bild_nr / 5 % 6), f = h < 4 ? 16 + h * 5 : 16 + (6 - h) * 5;
    for (int i = 0; i < 128; i++) { u32 v = p_last[3 * 256 / 2 + i], w = 0; if (v) { for (int q = 0; q < 15; q += 5) { u32 c = (v >> q & 31) * (u32)f / 24; w |= (c > 31 ? 31 : c) << q; } if (!w) w = 1; } p[i] = (u16)w; } vram_laden(768, 82, 128, 1, p);
}
void effekte_leeren(void) { for (int i = 0; i < NST; i++) st[i].r = 0; for (int i = 0; i < NTR; i++) tr[i].an = 0; for (int i = 0; i < NSP; i++) sp[i].an = 0; for (int i = 0; i < KOE_BROCKEN; i++) br_an[i] = 0; haufen_leeren(); welle_an = blitz = wackel = 0; for (int i = 0; i < 4; i++) sw[i].rest = 0; wucht_leeren(); }
