/* Kamera, Fadenkreuz, Werkzeuge.
   Alle Schaeden gehen als Energie an den Statikkern (bruecke.c); hier wird nie ein Block entfernt. */
#include "welt.h"
#include "level.h"
#include "klang.h"
#include "ablauf.h"
#include "kleid.h"
#include "schaden.h"
#include "modi.h"
const LvLevel *haus_level(int nr); int bild_umbau(void); extern int n_laufen;
volatile s32 winkel, abstand, hoehe, neig, fokus_x, fokus_z, zx, zy, vorrat[3], hilfe_getan; volatile u32 plan_nr, kosten, zuendungen, frei_spiel, werkzeug, zuendstufe, zuend_halten, ziel_zelle, neustart, auf_ladung;
static u32 zz = 4711; s32 zufall(s32 n) { zz = zz * 1664525u + 1013904223u; return (s32)(((zz >> 16) * (u32)n) >> 16); }
int ziel, lad_n, zuend = -1, halte; static int last_rest, zielseite, pause, knalle, tx, ty, letzter; typedef struct { u16 c; u8 seite, stufe, scharf; } Lad; static Lad lad[MAXLAD];
static struct { int an, n, zelle, seite; s32 x, y, z, dx, dy, dz; } kugel;
static Lad genommen; static struct { s32 vorrat[3]; u32 kosten, zuendungen; int lad_n; Lad lad[MAXLAD]; } alt_;     /* gehoert zu bruecke_sichern */
static const s8 RE_[6][3] = {{-1, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 0, 1}, {0, 1, 0}, {0, -1, 0}};      /* aus der Zelle heraus, Anzeige: y nach unten */

void welt_ort(const K *k, const s32 *l, s32 *w) { for (int i = 0; i < 3; i++) w[i] = (k->pos[i] >> 8) + ((k->F[i][0] * (l[0] - k->s[0]) + k->F[i][1] * (l[1] - k->s[1]) + k->F[i][2] * (l[2] - k->s[2])) >> 14); }

/* Strahl vom Auge durch das Fadenkreuz, Zelle fuer Zelle durchs Raster: erst das stehende Haus (kn 0), dann jedes Bruchstueck in seinem eigenen,
   mitgedrehten Raster. Die Strecke t gilt in allen Rastern gleich, der naechste Treffer gewinnt. o, d: Anzeige-Achsen */
static s32 NI strahl(int kn, const s32 *o, const s32 *r, s32 weit) {
    s32 d[3] = {r[0], -r[1], r[2]}; int g[3], s[3]; s32 p[3] = {o[0] + MX * B, -o[1], o[2] + MZ * B}; s32 t[3], dt[3]; static const int n[3] = {NX, NY, NZ};
    for (int i = 0; i < 3; i++) { g[i] = p[i] >> 6; if (!d[i]) d[i] = 1; s[i] = d[i] > 0 ? 1 : -1; s32 a = d[i] < 0 ? -d[i] : d[i]; dt[i] = (B << 14) / a; s32 f = d[i] > 0 ? 64 - (p[i] & 63) : p[i] & 63; t[i] = (f << 14) / a; }
    if (kn) { const K *k = &koerper[kn]; s32 ein_ = 0, aus = weit; for (int i = 0; i < 3; i++) { s32 a = d[i] < 0 ? -d[i] : d[i], u = (d[i] > 0 ? k->lo[i] : k->hi[i] + 1) * B, v = (d[i] > 0 ? k->hi[i] + 1 : k->lo[i]) * B; u = (d[i] > 0 ? u - p[i] : p[i] - u); v = (d[i] > 0 ? v - p[i] : p[i] - v); if (v < 0) return weit; if (u > 0 && (u << 12) / a > ein_ >> 2) ein_ = (u << 12) / a << 2; if ((v << 12) / a < aus >> 2) aus = (v << 12) / a << 2; } if (ein_ > aus) return weit; }     /* am Kasten vorbei */
    for (int k = 0; k < 110; k++) { int a = t[0] < t[1] ? (t[0] < t[2] ? 0 : 2) : (t[1] < t[2] ? 1 : 2); s32 hier = t[a]; if (hier >= weit) return weit; g[a] += s[a]; t[a] += dt[a]; if ((u32)g[0] < (u32)n[0] && (u32)g[1] < (u32)n[1] && (u32)g[2] < (u32)n[2]) { int c = PI(g[0], g[1], g[2]); if (stoff[c] && zu[c] == kn) { ziel = c; zielseite = a == 0 ? (s[0] > 0 ? 0 : 1) : a == 2 ? (s[2] > 0 ? 2 : 3) : (s[1] > 0 ? 4 : 5); return hier; } } else if (g[1] < 0 && s[1] < 0) break; }
    return weit;
}
static void NI zielen(void) {
    s32 r[3] = {zx - 160, zy - 120, 320}, d[3], o[3]; for (int i = 0; i < 3; i++) d[i] = (Rm.m[0][i] * r[0] + Rm.m[1][i] * r[1] + Rm.m[2][i] * r[2]) >> 8; ziel = 0; s32 weit = strahl(0, cam, d, 0x7fffffff);
    for (int kn = 1; kn < MAXK; kn++) { const K *k = &koerper[kn]; if (!k->da || k->offen || !k->nz) continue; s32 l[3]; for (int i = 0; i < 3; i++) { s32 a = 0, b = 0; for (int j = 0; j < 3; j++) { a += k->F[j][i] * (cam[j] - (k->pos[j] >> 8)) >> 14; b += k->F[j][i] * d[j] >> 14; } o[i] = a + k->s[i]; l[i] = b; } weit = strahl(kn, o, l, weit); }
    ziel_zelle = ziel ? nach_c24[ziel] : 0xffff;
}
void kamera(void) {
    s32 s = sinus(winkel), c = kosinus(winkel), ns = -sinus(neig), nc = kosinus(neig);
    Rm = (Mat){{{c, 0, s}, {-(ns * s) >> 12, nc, (ns * c) >> 12}, {-(nc * s) >> 12, -ns, (nc * c) >> 12}}};
    for (int i = 0; i < 3; i++) T[i] = ((-Rm.m[i][0] * fokus_x + Rm.m[i][1] * hoehe - Rm.m[i][2] * fokus_z) >> 12) + (i == 2 ? abstand : 0);
    for (int i = 0; i < 3; i++) cam[i] = -((Rm.m[0][i] * T[0] + Rm.m[1][i] * T[1] + Rm.m[2][i] * T[2]) >> 12);
    ccx = (cam[0] >> 6) + MX; ccy = -cam[1] >> 6; ccz = (cam[2] >> 6) + MZ; gte_matrix(&Rm); gte_versatz(T[0], T[1], T[2]);
}
int kam_ruht; void kamera_merken_(int b) { static Mat R[2]; static s32 t[2][3]; kam_ruht = 1; for (int i = 0; i < 9; i++) if (R[b].m[i / 3][i % 3] != Rm.m[i / 3][i % 3]) kam_ruht = 0; for (int i = 0; i < 3; i++) if (t[b][i] != T[i]) kam_ruht = 0; if (!kam_ruht) { R[b] = Rm; for (int i = 0; i < 3; i++) t[b][i] = T[i]; } }
static void ablaufen(int rechnen);
/* --- Kamerafahrten: Regiekamera beim Einsturz, Anfahrt im Auftakt. Am Ende steht sie wieder genau, wo der Spieler sie gelassen hat --- */
static volatile s32 *const KAM[6] = {&winkel, &abstand, &hoehe, &neig, &fokus_x, &fokus_z};
static struct { int phase, t, n, halt; s32 von[6], ziel[6], heim[6]; } reg; enum { R_AUS, R_HIN, R_HEIM };
int regie_an(void) { return reg.phase; }
static void fahrt(int phase, int n) { reg.phase = phase; reg.t = 0; reg.n = n; for (int i = 0; i < 6; i++) { reg.von[i] = *KAM[i]; if (phase == R_HEIM) reg.ziel[i] = reg.heim[i]; } }
void regie_aus(int n) { if (!reg.phase) return; if (n <= 0) { for (int i = 0; i < 6; i++) *KAM[i] = reg.heim[i]; reg.phase = 0; } else fahrt(R_HEIM, n); }
void anfahrt(int n) { for (int i = 0; i < 6; i++) reg.heim[i] = *KAM[i]; winkel -= 300; abstand = klemme(abstand + 260, 1088, 2300); neig += 60; fahrt(R_HEIM, n); }
static void fahrt_schritt(void) {
    if (!reg.phase) return; if (reg.t < reg.n) reg.t++; s32 q = reg.t * 256 / reg.n, f = q * q * (768 - 2 * q) >> 16; for (int i = 0; i < 6; i++) *KAM[i] = reg.von[i] + ((reg.ziel[i] - reg.von[i]) * f >> 8);
    if (reg.t < reg.n) return; if (reg.phase == R_HEIM) { for (int i = 0; i < 6; i++) *KAM[i] = reg.heim[i]; reg.phase = 0; } else if (++reg.halt > 170) fahrt(R_HEIM, 26);
}
/* Sieht das Auge aus dieser Richtung das Haus frei? Zaehlt Zellen von Nachbarn auf dem Weg */
static int verdeckt(s32 w, s32 ne, s32 ab) {
    s32 s = sinus(w), c = kosinus(w), ns = sinus(ne), nc = kosinus(ne); int n = 0; for (int i = 1; i <= 34; i++) { s32 d = ab * i / 34; s32 x = fokus_x + ((nc * s >> 12) * d >> 12), y = hoehe + (ns * d >> 12), z = fokus_z - ((nc * c >> 12) * d >> 12); int gx = (x >> 6) + MX, gy = y >> 6, gz = (z >> 6) + MZ;
        if ((u32)gx < NX && (u32)gy < NY && (u32)gz < NZ) { int q = PI(gx, gy, gz); n += nachbar[q] && stoff[q]; } } return n;
}
static void regie_start(void) {              /* zurueck, tief, seitlich zur Fallrichtung (ENTWURF 6) */
    static const s16 wi[6] = {-860, -640, -400, -180, 0, 200}; s32 fx = (s32)stueck_kx, fz = (s32)stueck_kz; int best = -99999, w = -400; if (fx < 0) fx = -fx; if (fz < 0) fz = -fz;
    s32 ab = klemme(abstand + 250, 1088, 2100); for (int i = 0; i < 6; i++) { s32 s = sinus(wi[i]), c = kosinus(wi[i]); if (s < 0) s = -s; int g = (int)((s * fz + c * fx) >> 12) - 60 * verdeckt(wi[i], 60, ab) - (wi[i] - winkel > 0 ? wi[i] - winkel : winkel - wi[i]) / 24; if (g > best) { best = g; w = wi[i]; } }
    for (int i = 0; i < 6; i++) reg.heim[i] = *KAM[i]; reg.halt = 0; fahrt(R_HIN, 22); s32 weit = stueck_max > 300 ? 80 : 300; s32 z[6] = {w, ab, hoehe * 7 / 8, 58, fokus_x + (s32)stueck_kx * weit / (fx + fz + 1), fokus_z + (s32)stueck_kz * weit / (fx + fz + 1)};     /* Blickpunkt rueckt dorthin, wohin es faellt */ for (int i = 0; i < 6; i++) reg.ziel[i] = z[i];
}
/* Rueckgabe 1: eine Kamerataste ist gedrueckt */
int kamera_tasten(u32 ta) {
    int an = !!(ta & (P_L1 | P_L2)) || (ta & P_R2 && ta & (P_HOCH | P_RUNTER | P_LINKS | P_RECHTS)); if (reg.phase) { if (an) regie_aus(8); return an; }
    if (ta & P_L1) winkel -= 11; if (ta & P_L2) winkel += 11; if (ta & (P_L1 | P_L2)) hilfe_getan |= H_DREH;
    if (ta & P_R2) { if (an) hilfe_getan |= H_NEIGEN; if (ta & P_HOCH && neig < 398) neig += 4; if (ta & P_RUNTER && neig > 34) neig -= 4; if (ta & P_LINKS && abstand > 1088) abstand -= 12; if (ta & P_RECHTS && abstand < 2048) abstand += 12; }
    return an;
}
static int tempo(int n) { return n < 4 ? 2 : n < 10 ? 3 : 5; }     /* erst fein, dann schnell; test/drehbuch.py rechnet es nach */
static void fadenkreuz(u32 ta) {
    static int nx, ny; int l = !!(ta & P_LINKS), r = !!(ta & P_RECHTS), h = !!(ta & P_HOCH), u = !!(ta & P_RUNTER); if (l == r) nx = 0; else { int v = tempo(nx++); zx += r ? v : -v; if (zx < 8) { zx = 8; winkel -= 11; } if (zx > 312) { zx = 312; winkel += 11; } }     /* am Bildrand dreht die Kamera mit */
    if (h == u) ny = 0; else { int v = tempo(ny++); zy += u ? v : -v; zy = klemme(zy, 8, 230); }
}
static int hat(int w) { const LvLevel *l = haus_level((int)plan_nr); return frei_spiel || !l || (w == HAMMER ? l->hammer : w == KANONE ? l->kanone : l->ladung) > 0; }
int werkzeug_da(int w) { return hat(w); }
void spiel_start(int plan) {
    const LvLevel *l = haus_level(plan); plan_nr = (u32)plan; winkel = -400; abstand = 1720; hoehe = 330; neig = 90; fokus_x = fokus_z = 0; reg.phase = 0;
    if (l) { winkel = l->winkel; neig = l->neigung; abstand = l->abstand * B; hoehe = l->blick_y * 32; fokus_x = l->blick_x * 32 - MX * B; fokus_z = l->blick_z * 32 - MZ * B; }
    ziel = 0; lad_n = 0; zuend = -1; zuendstufe = 1; kugel.an = 0; halte = pause = knalle = tx = ty = letzter = 0; zuend_halten = 0; kosten = zuendungen = 0; lastsicht = 0; stillstand = 0; auf_ladung = 0;
    for (int i = 0; i < 3; i++) vorrat[i] = l ? (i == HAMMER ? l->hammer : i == KANONE ? l->kanone : l->ladung) : 99; werkzeug = HAMMER; while (!hat((int)werkzeug)) werkzeug++;
#ifdef PLAN
    feuer_an = 0;
#else
    feuer_an = frei_spiel || sh_an || (l && l->feuer);
#endif
    takt_ab = 0; haus_laden(plan, 0); if (sh_an) sh_start((u8)(sh_an - 1)); band_legen(); licht_start(); gitter_flaechen(); effekte_leeren(); kamera(); neustart++;
    zx = 160; zy = 120; if (l) { s32 p[3]; u32 a; mitte(PI(l->start_x, l->start_y, l->start_z), p); if (punkt(p[0], p[1], p[2] - 32, &a) > 170) { zx = klemme((s16)a, 8, 312); zy = klemme((s32)a >> 16, 8, 230); } }
}
/* --- Zug zurueck --- */
static void merken(void) { bruecke_sichern(); for (int i = 0; i < 3; i++) alt_.vorrat[i] = vorrat[i]; alt_.kosten = kosten; alt_.zuendungen = zuendungen; alt_.lad_n = lad_n; for (int i = 0; i < lad_n; i++) alt_.lad[i] = lad[i]; letzter = 1; }
int spiel_zurueck(void) {
    if (zuend >= 0 || kugel.an) return 0; if (letzter == 3 && lad_n < MAXLAD && greifbar(genommen.c)) { lad[lad_n++] = genommen; if (!frei_spiel) vorrat[LADUNG]--; letzter = 2; return 1; }     /* zuletzt weggenommene Ladung */
    if (letzter == 2 && lad_n) { lad_n--; vorrat[LADUNG]++; if (!lad_n) letzter = 1; return 1; }     /* zuletzt gelegte Ladung */
    if (!bruecke_kann_zurueck()) return 0; gpu_warten(); haus_laden((int)plan_nr, 1); band_legen(); licht_start(); gitter_flaechen(); effekte_leeren(); pakete_nachziehen(0); pakete_nachziehen(1); kamera(); laedt = 1;
    for (int i = 0; i < 3; i++) vorrat[i] = alt_.vorrat[i]; kosten = alt_.kosten; zuendungen = alt_.zuendungen; lad_n = alt_.lad_n; for (int i = 0; i < lad_n; i++) { lad[i] = alt_.lad[i]; lad[i].scharf = 0; } letzter = lad_n ? 2 : 0; halte = pause = 0; return 1;
}
int spiel_leer(void) { const LvLevel *l = haus_level((int)plan_nr); if (frei_spiel || !l) return 0; if (lad_n || kugel.an || zuend >= 0) return 0; if (l->zuendungen && zuendungen >= l->zuendungen && !vorrat[HAMMER] && !vorrat[KANONE]) return 1; return !vorrat[HAMMER] && !vorrat[KANONE] && !vorrat[LADUNG]; }
int spiel_ruht(void) { return bruecke_ruht() && !kugel.an && zuend < 0; }
/* --- Werkzeuge --- */
static void hammer(int stark) {
    if (vorrat[HAMMER] < 2 && !frei_spiel && modus != M_ZWEI) stark = 0; s32 p[3]; const s8 *q = RE_[zielseite]; mitte(ziel, p); s32 q_[3] = {p[0] + q[0] * 36, p[1] + q[1] * 36, p[2] + q[2] * 36}; int st = stoff[ziel]; block_ort(ziel, p, p); block_ort(ziel, q_, q_); s32 n[3] = {q_[0] - p[0], q_[1] - p[1], q_[2] - p[2]};     /* n: Flaechennormale, 36 lang */
    klang(st == ST_HOLZ ? TON_HAMMER_HOLZ : st == ST_BETON ? TON_HAMMER_BETON : TON_HAMMER_ZIEGEL, stark ? 127 : 92, zx, stark ? -1 : 1);
    staub_neu(q_[0], q_[1], q_[2], n[0] / 2, 0, n[2] / 2, stark ? 34 : 24, 0); splitter_neu(q_[0], p[1], q_[2], n[0] * 2, 0, n[2] * 2, 0x5070b0, stark ? 8 : 4); wackel = stark ? 5 : 3; if (st == ST_BETON) funken_neu(q_[0], p[1], q_[2], n[0] * 5 / 3, -20, n[2] * 5 / 3, 90, stark ? 6 : 3);
    kosten += (u32)(stark ? 2 : 1); if (!frei_spiel) vorrat[HAMMER] -= stark ? 2 : 1; hilfe_getan |= stark ? H_STARK : H_LEICHT; ablauf_schuss();
    pause = schlagen(ziel, zielseite < 4 ? zielseite ^ 1 : zielseite == 4 ? ST_UNTEN : ST_OBEN, stark ? LV_E_STARK : LV_E_LEICHT) ? 9 : 4;     /* Block weg: 0,3 s nimmt der dahinter keinen Schlag an */
}
static void kugel_los(void) {
    s32 p[3]; mitte(ziel, p); block_ort(ziel, p, p); kugel.an = 1; kugel.n = 9; kugel.zelle = ziel; kugel.seite = zielseite; kugel.x = cam[0] * 16; kugel.y = (cam[1] + 60) * 16; kugel.z = cam[2] * 16; kugel.dx = (p[0] * 16 - kugel.x) / 9; kugel.dy = (p[1] * 16 - kugel.y) / 9; kugel.dz = (p[2] * 16 - kugel.z) / 9;
    staub_neu(cam[0] + (kugel.dx >> 3), cam[1] + 60 + (kugel.dy >> 3), cam[2] + (kugel.dz >> 3), 0, 30, 0, 12, 1); kosten += LV_K_KANONE; if (!frei_spiel) vorrat[KANONE]--; klang(TON_KANONE, 127, 160, 0); wackel = 4; hilfe_getan |= H_KANONE; ablauf_schuss();
}
static int nur_einmal(void) { const LvLevel *l = haus_level((int)plan_nr); return !frei_spiel && l && l->zuendungen && zuendungen >= l->zuendungen; }     /* Level 6: Die eine Zuendung ist verbraucht */
static void werkzeuge(u32 ta, u32 ne, u32 los) {
    s32 p[3]; if (pause) pause--; auf_ladung = 0; for (int i = 0; i < lad_n; i++) if (ziel && lad[i].c == ziel) auf_ladung = 1;
    if (ne & P_QUADRAT && !halte) { do werkzeug = (werkzeug + 1) % 3; while (!hat((int)werkzeug)); hilfe_getan |= H_WERKZEUG; klang(TON_MENUE_WAHL, 90, 40, 0); }
    if (ne & P_DREIECK && hat(LADUNG)) { zuendstufe = zuendstufe % 4 + 1; hilfe_getan |= H_STUFE; if (werkzeug != LADUNG) werkzeug = LADUNG; klang(TON_MENUE_WAHL, 90, 60, (int)zuendstufe); }
    if (werkzeug == HAMMER || werkzeug == KANONE) {          /* druecken, halten, loslassen: erst dann passiert es */
        if (ne & P_KREUZ && !pause && ziel && !kugel.an) { if (!frei_spiel && vorrat[werkzeug] <= 0) meldung(T_MEL_AUFGEBRAUCHT); else { halte = 1; merken(); } }
        if (halte) { if (ta & P_KREUZ) { if (halte < 60) halte++; } else { if (ziel) { if (werkzeug == HAMMER) hammer(halte > 8); else kugel_los(); } halte = 0; } } (void)los; }
    else if (ne & P_KREUZ && ziel && zuend < 0) { int i = 0; while (i < lad_n && lad[i].c != ziel) i++;
        if (i < lad_n) { genommen = lad[i]; lad[i] = lad[--lad_n]; vorrat[LADUNG]++; hilfe_getan |= H_NEHMEN; klang(TON_LADUNG, 100, zx, -4); letzter = 3; } else if (nur_einmal()) meldung(T_MEL_SCHONMAL); else if (!frei_spiel && vorrat[LADUNG] <= 0) meldung(T_MEL_AUFGEBRAUCHT); else if (lad_n < MAXLAD) { lad[lad_n].c = (u16)ziel; lad[lad_n].seite = (u8)zielseite; lad[lad_n].stufe = (u8)zuendstufe; lad[lad_n++].scharf = 0; if (!frei_spiel) vorrat[LADUNG]--; hilfe_getan |= H_LADUNG; letzter = 2; klang(TON_LADUNG, 127, zx, 0); } }
    if (zuend < 0) for (int i = 0; i < lad_n; i++) if (!stoff[lad[i].c] || zu[lad[i].c] == FORT) { lad[i--] = lad[--lad_n]; vorrat[LADUNG]++; }     /* ihr Block ist weg: Ladung zurueck in die Kiste */
    if (ne & P_KREIS && zuend < 0 && nur_einmal()) meldung(T_MEL_SCHONMAL); if (ne & P_KREUZ && !ziel && !kugel.an && zuend < 0) meldung(T_MEL_ZUWEIT);     /* ins Leere */
    if (ta & P_KREIS && lad_n && zuend < 0 && !halte && !nur_einmal()) { zuend_halten++; if (zuend_halten == 2 || zuend_halten == 6) klang(TON_PIEP, 127, 160, 0); if (zuend_halten == 5) merken();
        if (zuend_halten >= 10) { zuend = 0; zuend_halten = 0; zuendungen++; kosten += (u32)lad_n * LV_K_LADUNG; hilfe_getan |= H_ZUEND; for (int i = 0; i < lad_n; i++) lad[i].scharf = 1; klang(TON_PIEP, 127, 160, 5); ablauf_schuss(); } } else zuend_halten = 0;
    (void)p;
}
void knall_bild(int c, int gross) {
    s32 p[3]; mitte(c, p); block_ort(c, p, p); u32 a; int x = punkt(p[0], p[1], p[2], &a) < 170 ? 160 : (s16)a; klang_knall(gross, x);
    for (int j = 0; j < 7; j++) staub_neu(p[0] + zufall(120) - 60, p[1] - zufall(80), p[2] + zufall(120) - 60, zufall(121) - 60, -zufall(60), zufall(121) - 60, 40 + zufall(30), 2);
    for (int j = 0; j < 2; j++) staub_neu(p[0] + zufall(80) - 40, p[1] - 30, p[2] + zufall(80) - 40, zufall(61) - 30, -70 - zufall(60), zufall(61) - 30, 40, 3);
    schein_neu(p[0], p[1] - 20, p[2], 420, 12, 0x3070c0); funken_neu(p[0], p[1], p[2], 0, -60, 0, 240, 11);
    blitz = wahl_an[O_BLITZE] ? 4 : 0; stillstand = 2; wackel = 14; welle_start(p[0], p[1], p[2]); }
/* --- Schadensmodus: Ladungen von aussen setzen und lesen (schaden_spiel.c, mac/mac.c); Zellen im Kernraster --- */
void lad_setzen(int i, u16 c, int seite, int stufe) { lad[i] = (Lad){nach_pi[c], (u8)seite, (u8)stufe, 0}; if (lad_n <= i) lad_n = i + 1; }
int lad_lesen(int i, int *seite, int *stufe) { if (i >= lad_n) return -1; *seite = lad[i].seite; *stufe = lad[i].stufe; return nach_c24[lad[i].c]; }
void spiel_fest_zuenden(void) {              /* fester Takt: Die Reihenfolge des Anbringens ist egal, die Rechnung beginnt bei Takt 0. Vorher hat seit dem Laden nichts gerechnet */
    for (int i = 1; i < lad_n; i++) for (int j = i; j && (lad[j].stufe < lad[j - 1].stufe || (lad[j].stufe == lad[j - 1].stufe && nach_c24[lad[j].c] < nach_c24[lad[j - 1].c])); j--) { Lad q = lad[j]; lad[j] = lad[j - 1]; lad[j - 1] = q; }
    for (int i = 0; i < lad_n; i++) lad[i].scharf = 1; zuend = 0; zuendungen++; stillstand = 0; takt_ab = bild_nr + 1; sh_laeuft = 1;     /* das naechste Bild ist Takt 0 */
}
void regie_punkt(const s32 *z, int n, int halt) { if (!reg.phase) for (int i = 0; i < 6; i++) reg.heim[i] = *KAM[i]; reg.halt = 170 - halt; for (int i = 0; i < 6; i++) reg.ziel[i] = z[i]; fahrt(R_HIN, n); }
int verdeckt_von(s32 w, s32 ne, s32 ab, const s32 *q) {
    s32 s = sinus(w), c = kosinus(w), ns = sinus(ne), nc = kosinus(ne); int n = 0; for (int i = 3; i <= 30; i++) { s32 d = ab * i / 30; int gx = ((q[0] + ((nc * s >> 12) * d >> 12)) >> 6) + MX, gy = (q[1] + (ns * d >> 12)) >> 6, gz = ((q[2] - ((nc * c >> 12) * d >> 12)) >> 6) + MZ; if ((u32)gx < NX && (u32)gy < NY && (u32)gz < NZ && stoff[PI(gx, gy, gz)]) n += i > 24 ? 3 : 1; } return n;
}
int NI spiel_planen(u32 ta, u32 ne, int hoechstens) {
    int los = 0; knalle = 0; int fest = reg.phase; if (ne & P_QUADRAT && !fest) { for (int i = 0; i < 6; i++) reg.heim[i] = *KAM[i]; reg.heim[0] += 2048; fahrt(R_HEIM, 24); klang(TON_MENUE_WAHL, 90, 160, 0); }     /* Rueckseite */
    kamera_tasten(ta); if (!fest && !(ta & P_R2)) fadenkreuz(ta); lastsicht = !!(ta & P_R1); fahrt_schritt(); kamera(); if (reg.phase) { ziel = 0; ziel_zelle = 0xffff; } else zielen();
    auf_ladung = 0; int da = -1; for (int i = 0; i < lad_n; i++) if (ziel && lad[i].c == ziel) { auf_ladung = 1; da = i; }
    if (ne & P_DREIECK) { zuendstufe = zuendstufe % 4 + 1; if (da >= 0) lad[da].stufe = (u8)zuendstufe; klang(TON_MENUE_WAHL, 90, 60, (int)zuendstufe); }
    if (ne & P_SELECT && lad_n) { lad_n--; klang(TON_LADUNG, 100, zx, -4); }
    if (ne & P_KREUZ && ziel && !reg.phase) { if (da >= 0) { lad[da] = lad[--lad_n]; klang(TON_LADUNG, 100, zx, -4); } else if (!sh_erlaubt(nach_c24[ziel])) meldung(T_SH_NICHTHIER); else if (lad_n >= hoechstens) meldung(T_SH_LEER); else { lad[lad_n++] = (Lad){(u16)ziel, (u8)zielseite, (u8)zuendstufe, 0}; klang(TON_LADUNG, 127, zx, 0); } }
    if (ta & P_KREIS && lad_n && !reg.phase) { zuend_halten++; if (zuend_halten == 2 || zuend_halten == 6) klang(TON_PIEP, 127, 160, 0); if (zuend_halten >= 10) { zuend_halten = 0; los = 1; } } else zuend_halten = 0;
    ablaufen(0); return los;
}
/* --- Zu zweit: eine Handlung je Zug, sofort und ohne Ruecknahme (zuzweit_spiel.c) --- */
int spiel_duell_zielen(u32 ta, u32 ne, int bereit) {      /* 1 = Kreuz auf einem Ziel gedrueckt */
    knalle = 0; if (reg.phase && ne & (P_KREUZ | P_KREIS)) { regie_aus(8); ne = 0; } kamera_tasten(ta); int fest = reg.phase; if (!fest && !(ta & P_R2)) fadenkreuz(ta); lastsicht = !!(ta & P_R1); fahrt_schritt(); kamera();
    if (reg.phase || !bereit) { ziel = 0; ziel_zelle = 0xffff; } else zielen(); if (ne & P_QUADRAT) { do werkzeug = (werkzeug + 1) % 3; while (vorrat[werkzeug] <= 0); klang(TON_MENUE_WAHL, 90, 40, 0); } return bereit && ne & P_KREUZ && ziel && !nachbar[ziel];
}
int spiel_duell_not(void) {                  /* Bedenkzeit um: getroffen wird der erreichbare Block naechst dem Kreuz */
    s32 best = 0x7fffffff; int b = 0; for (int y = 0; y < 4; y++) for (int x = 0; x < NX; x++) for (int z = 0; z < NZ; z++) { int c = PI(x, y, z); if (!stoff[c] || zu[c] || nachbar[c]) continue; if (stoff[c + DO[2]]) break; s32 p[3]; u32 a; mitte(c, p); if (punkt(p[0], p[1], p[2], &a) < 170) break; s32 dx = (s16)a - zx, dy = ((s32)a >> 16) - zy, d = dx * dx + dy * dy; if (d < best) { best = d; b = c; } break; }
    if (b) { ziel = b; zielseite = 2; } return b;
}
void spiel_duell_tun(int art) { if (art == HAMMER) hammer(1); else if (art == KANONE) kugel_los(); else { lad[0] = (Lad){(u16)ziel, (u8)zielseite, 1, 1}; lad_n = 1; zuend = 0; zuendungen++; ablauf_schuss(); } }
void spiel_duell_bild(void) { static u32 alt; if (!einsturz) alt = 0; else if (!alt) { alt = 1; if (wahl_an[O_REGIE] && !reg.phase) regie_start(); } if (reg.phase == R_HIN && reg.halt > 40 && spiel_ruht()) regie_aus(26); ablaufen(1); }
/* --- Begehen (innen.c): Die Kamera sitzt im Kopf der Figur, das Kreuz steht still in der Bildmitte --- */
int spiel_innen_zielen(u32 ne, int weit) {
    knalle = 0; reg.phase = 0; zx = 160; zy = 120; kamera(); zielen(); if (ne & P_QUADRAT) { werkzeug = werkzeug == HAMMER ? LADUNG : HAMMER; klang(TON_MENUE_WAHL, 90, 40, 0); } if (ziel) { s32 p[3], d = 0; mitte(ziel, p); block_ort(ziel, p, p); for (int i = 0; i < 3; i++) { s32 q = p[i] - cam[i]; d += q * q >> 4; } if (d > weit * weit >> 4) { ziel = 0; ziel_zelle = 0xffff; } }
    auf_ladung = 0; int da = -1; for (int i = 0; i < lad_n; i++) if (ziel && lad[i].c == ziel) { auf_ladung = 1; da = i; } if (ne & P_DREIECK) { zuendstufe = zuendstufe % 4 + 1; werkzeug = LADUNG; if (da >= 0) lad[da].stufe = (u8)zuendstufe; klang(TON_MENUE_WAHL, 90, 60, (int)zuendstufe); } return ziel != 0;
}
int spiel_innen_ladung(void) { for (int i = 0; i < lad_n; i++) if (lad[i].c == ziel) { lad[i] = lad[--lad_n]; vorrat[LADUNG]++; klang(TON_LADUNG, 100, zx, -4); return 1; } if (vorrat[LADUNG] <= 0) return 2; lad[lad_n++] = (Lad){(u16)ziel, (u8)zielseite, (u8)zuendstufe, 0}; vorrat[LADUNG]--; klang(TON_LADUNG, 127, zx, 0); return 0; }
void spiel_scharf(void) { for (int i = 0; i < lad_n; i++) lad[i].scharf = 1; zuend = 0; zuendungen++; }
void spiel_innen_bild(void) { ablaufen(1); }
void spiel_innen_aussen(void) { knalle = 0; fahrt_schritt(); kamera(); spiel_duell_bild(); }
#ifdef MAC
void spiel_zuenden_mac(void) { for (int i = 0; i < lad_n; i++) lad[i].scharf = 1; zuend = 0; zuendungen++; }
#endif
/* Kugel und Zuendschnur laufen auch weiter, wenn gerade niemand spielt (Titel, Ergebnis) */
static void unterwegs(void) {
    s32 p[3]; if (kugel.an) { kugel.x += kugel.dx; kugel.y += kugel.dy; kugel.z += kugel.dz; if (--kugel.n <= 0) { kugel.an = 0; int c = kugel.zelle; mitte(c, p); block_ort(c, p, p); wackel = 8; staub_neu(p[0], p[1], p[2], kugel.dx >> 5, -20, kugel.dz >> 5, 60, 0); splitter_neu(p[0], p[1], p[2], -kugel.dx / 10, 0, -kugel.dz / 10, 0x5070b0, 10); schlagen(c, kugel.seite < 4 ? kugel.seite ^ 1 : kugel.seite == 4 ? ST_UNTEN : ST_OBEN, LV_E_KANONE); } }
    if (zuend >= 0) { int da = 0, rest = 0; for (int i = 0; i < lad_n; i++) rest += lad[i].scharf; for (int i = 0; i < lad_n; i++) { if (!lad[i].scharf) continue; if (knalle >= 3) { da = 1; continue; } /* hoechstens drei je Bild, der Rest folgt nach dem Stillstand */ if (zuend < LV_STUFE * (lad[i].stufe - 1)) { da = 1; if ((zuend + 15) % LV_STUFE == 0 && zuend / LV_STUFE == lad[i].stufe - 2) klang(TON_PIEP, 127, 160, 5); continue; }
            lad[i].scharf = 0; int c = lad[i].c; knall_bild(c, rest >= 3); sprengen(c, haus_level((int)plan_nr) ? haus_level((int)plan_nr)->ladung_radius : 5, LV_E_LADUNG); knalle++; if (rest > 4) grossknall = 90; }
        zuend++; if (!da) { zuend = -1; lad_n = 0; } }
}
void spiel_titelknall(void) { static const u8 x[2] = {5, 10}; for (int i = 0; i < 2; i++) lad[i] = (Lad){(u16)PI(x[i], 1, 2), 2, 1, 1}; lad_n = 2; zuend = 0; }
extern u8 koe_voll;
static void ablaufen(int rechnen) {
    Zeit anf = zeit(); int steht = stillstand; if (steht) { stillstand--; anzeige_sparen = 0; } else if (rechnen) { unterwegs(); S_START bruecke_vor(); S_(12) effekte_bewegen(zeitlupe ? 5 : 8); S_(13) if (!teilt) haufen_runde(); wucht_schritt(); umgebung_schritt(); S_(14) if (wackel) wackel--; } else { anzeige_sparen = 0; takt_ab++; }     /* Pause: der Takt steht mit */
    /* Die Anzeige weicht aus: nach Knall, Uebergabe oder Teilung weniger Flaechen und kein Licht. Nach Anzahl, nicht nach Zeit */
    int eng; { static int hinten; u32 bisher = rechnen ? takte(anf, zeit()) : 0; int voll_ = bisher > 330000 && hinten < 3; eng = bisher > 190000 && n_koerper; hinten = voll_ ? hinten + 1 : 0; if (voll_) anzeige_sparen |= 2; }     /* Bruecke und Physik haben schon 29 % verbraucht: Licht und Nahbilder warten ein Bild. Nur das Bild haengt daran */
    flaechen_arbeit(knalle || teilt || koe_voll ? 14 : bild_umbau() ? (n_koerper < 6 || n_laufen < 3 ? (anzeige_sparen & 1 ? (n_laufen < 3 ? (n_koerper < 3 ? 80 : 40) : 24) : n_laufen < 3 ? (n_koerper > 5 && !sh_an ? 120 : 210) : n_laufen < 6 ? 70 : 34) : anzeige_sparen & 1 ? 20 : 30) : anzeige_sparen & 1 ? (n_koerper > 6 ? 16 : 30) : n_koerper > 6 ? 24 : n_koerper ? 56 : innen_schnitt || (innen_an && in_lunte > 45) ? 36 : 70); haus_ecken_ruecken(anzeige_sparen ? 4 : 12); if (!anzeige_sparen && !knalle) nah_runde(90); if (!anzeige_sparen && !knalle && !((kern_spitze > 290000 || (innen_an && kern_spitze > 90000)) && bild_nr & 1)) { if (!eng || bild_nr & 1) licht_runde(n_koerper > 6 ? 24 : n_koerper ? 60 : 100); if (!eng || !(bild_nr & 1)) licht_auftrag(); if (lastsicht) last_rest = 2 * MAXFL + 300; if (last_rest > 0) { last_runde(260); last_rest -= 260; } }
    S_(15) { extern volatile u32 mess_cpu; static int war; if (!rechnen || steht) {} else if (!st_ruht() || war > 0) { if (!st_ruht()) war = 20; else war--; if (mess_cpu < (sh_an ? 680000 : 780000) && kern_spitze < 230000 && zuend < 0 && takte(anf, zeit()) < 300000) hang_runde(!anzeige_sparen && !knalle && n_koerper < 4); } else if (!war) { war = -1; hang_still(); } }     /* gemessene Zeit darf hier entscheiden: Nur das Bild haengt daran */
    S_(16) if (rechnen) { klang_feuer(lv_feuer.n ? klemme(40 + lv_feuer.n * 10, 0, 120) : 0); klang_bild(); }
    S_(17)
}
void NI spiel_weiter(int rechnen) { knalle = 0; fahrt_schritt(); kamera(); ablaufen(rechnen); }
void NI spiel_schritt(u32 ta, u32 ne, u32 los) {
    static u32 alt; if (!einsturz) alt = 0; else if (!alt) { alt = 1; if (wahl_an[O_REGIE] && !reg.phase && !(ta & (P_L1 | P_L2 | P_R2))) regie_start(); }
    knalle = 0; if (reg.phase && ne & (P_KREUZ | P_KREIS)) { regie_aus(8); ne &= ~(u32)(P_KREUZ | P_KREIS); } if (reg.phase == R_HIN && reg.halt > 40 && spiel_ruht()) regie_aus(26); int fest = reg.phase; kamera_tasten(ta); if (!fest && !(ta & P_R2)) fadenkreuz(ta);
    lastsicht = !!(ta & P_R1); if (lastsicht) hilfe_getan |= H_LAST; fahrt_schritt(); kamera(); if (reg.phase) { ziel = 0; ziel_zelle = 0xffff; halte = 0; } else { S_START zielen(); S_(18) } if (!stillstand && !reg.phase) werkzeuge(ta, ne, los); ablaufen(1);
}
/* --- Zeiger in der Szene --- */
static int zelle_schirm(const s32 *p, u32 *a) { return punkt(p[0], p[1], p[2], a); }
void NI spiel_malen(u32 *o) {
    static const s8 kr[4][4] = {{-9, 0, -4, 0}, {4, 0, 9, 0}, {0, -9, 0, -4}, {0, 4, 0, 9}}; int an = (zustand == Z_SPIEL || zustand == Z_SH_PLAN || zustand == Z_ZW_SPIEL || zustand == Z_IN_GEHEN) && !reg.phase;
    if (an && zuend_halten) { int w = 44, x = zx - w / 2, y = zy + 16, v = (int)zuend_halten * w / 10; kasten(o, x + v - 1, y - 2, 4, 6, bild_nr & 1 ? 0xa0ffff : 0x40a0ff); kasten(o, x + v, y, w - v, 2, 0x4878a0); kasten(o, x - 1, y - 1, w + 2, 4, 0x181018); }     /* Zuendschnur brennt ab */
    if (an && werkzeug == HAMMER && halte > 2) { int v = halte > 8 ? 20 : (halte - 2) * 20 / 7; kasten(o, zx - 10, zy + 14, v, 3, halte > 8 ? 0x3050ff : 0x40c0ff); kasten(o, zx - 11, zy + 13, 22, 5, 0x181018); }
    if (an) for (int s = 1; s >= 0; s--) for (int i = 0; i < 4; i++) linie(o, XY(zx + kr[i][0] + s, zy + kr[i][1] + s), XY(zx + kr[i][2] + s, zy + kr[i][3] + s), s ? 0x201820 : 0xd8f0ff);
    if (an && werkzeug == KANONE && halte > 2 && ziel) {     /* Bahn: vom Rohr zum Ziel und so weit, wie drei Ziegel reichen */
        s32 p[3], q[3]; mitte(ziel, p); block_ort(ziel, p, p); q[0] = cam[0]; q[1] = cam[1] + 60; q[2] = cam[2]; const s8 *r = RE_[zielseite]; for (int i = 3; i < 12; i++) { s32 w[3]; u32 a; for (int j = 0; j < 3; j++) w[j] = q[j] + (p[j] - q[j]) * i / 12; int t = zelle_schirm(w, &a); if (t > 170) kasten(o, (s16)a - 1, ((s32)a >> 16) - 1, 3, 3, (bild_nr / 2 + (u32)i) % 4 ? 0x50b0ff : 0xffffff); }
        for (int i = 1; i < 3; i++) { s32 w[3] = {p[0] - r[0] * i * B, p[1] - r[1] * i * B, p[2] - r[2] * i * B}; u32 a; if (zelle_schirm(w, &a) > 170) kasten(o, (s16)a - 2, ((s32)a >> 16) - 2, 4, 4, 0x4050e0); } }
    if (an && ziel && !pause) { static const u8 ek[6][4] = {{0, 2, 6, 4}, {1, 3, 7, 5}, {0, 1, 3, 2}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 3, 7, 6}}; u32 e[4]; for (int i = 0; i < 4; i++) { int q = ek[zielseite][i]; s32 w[3]; ecke_welt((int)KX(ziel) + (q & 1), (int)KY(ziel) + (q >> 1 & 1), (int)KZ(ziel) + (q >> 2), w); block_ort(ziel, w, w); punkt(w[0], w[1], w[2], &e[i]); }
        u32 f = nachbar[ziel] || (sh_an && !sh_erlaubt(nach_c24[ziel])) ? 0x3030ff : halte > 8 ? 0x4060ff : 0x60d8ff; for (int i = 0; i < 4; i++) { linie(o, e[i], e[(i + 1) & 3], f); linie(o, e[i] + 0x10000, e[(i + 1) & 3] + 0x10000, 0x201820); } }
    if (kugel.an) { u32 a; int t = punkt(kugel.x >> 4, kugel.y >> 4, kugel.z >> 4, &a); if (t > 170) { s32 r = 26 * 320 / t; sprite(fach(kugel.x >> 4, kugel.y >> 4, kugel.z >> 4, 1), (s16)a - r, ((s32)a >> 16) - r, 2 * r, 2 * r, 144, 64, 16, 16, PALD(P_KUGEL), 0x808080, -1, VS_K); } }
    for (int i = 0; i < lad_n; i++) { if (zuend >= 0 && !lad[i].scharf) continue; s32 p[3]; mitte(lad[i].c, p); for (int q = 0; q < 3; q++) p[q] += RE_[lad[i].seite][q] * 38; block_ort(lad[i].c, p, p); u32 a; int t = punkt(p[0], p[1], p[2], &a); if (innen_an && t < 500) { innen_ladung(p, lad[i].seite); if (t > 40) { int q = 30 * 320 / t; ziffer_malen(o, (s16)a - 3, klemme(((s32)a >> 16) - q - 10, 4, 180), lad[i].stufe); } continue; } if (t < 170) continue; s32 r = 24 * 320 / t; u32 *f = fach(p[0], p[1], p[2], 2); int x = (s16)a, y = (s32)a >> 16;
        if (zustand != Z_KNALL) { ziffer_malen(o, x - 3, y - r - 10, lad[i].stufe); } sprite(f, x - r, y - r, 2 * r, 2 * r, 144, 80, 16, 16, PALD(P_LADUNG), bild_nr & 8 ? 0xa0a0ff : 0x808080, -1, VS_K); }
}
