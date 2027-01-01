/* Begehen: Der Spieler ist der Sprengmeister, geht durchs Haus, bringt Ladungen von Hand an und muss hinaus, bevor es faellt.
   Haeuser 15 bis 17 (level/zusatz.txt). Gerechnet wird wie im Hauptspiel. Knarrt es drinnen, ist das die Warnung.
   Bild: Was weiter weg ist als NAH_Z, malt gitter.c wie immer. Nahe Waende, Decken und der Boden kommen von hier: in kleine Stuecke geteilt, damit sich die Textur nicht verzieht,
   und mit Ecken, die vor dem Auge nie naeher als ZN gerechnet werden. Die Figur bleibt ABSTAND_W von jeder Wand weg, darum liegt alles Verbogene ausserhalb des Bildes. */
#include "welt.h"
#include "level.h"
#include "klang.h"
#include "kleid.h"
#include "modi.h"
#include "bilder.h"
#include "schaden.h"
extern int lampen_haus; const LvLevel *haus_level(int nr); extern u8 dach_ueber[NZ][NX];
enum { ZN = 18, ABSTAND_W = 27, AUGE = 104, HOCH = 2, WEIT = 282, WEISS = 0x909090, MATT = 0x686868, ROT = 0x4048ff };
int innen_an; volatile s32 fig_x, fig_y, fig_z, fig_w, fig_n; volatile u32 in_zeit, in_best[3], in_sterne[3], in_erg, in_lunte, in_deckung; static s32 v_vor, v_dreh, schritt_, y_ziel; static int last_, heim_t, schlag_t, rutsch, schnitt_z, leer_t; static u32 alt_knarr, gewarnt, tot_t;
typedef struct { s8 sx, sz, dx, dz; u8 lunte; } Ort; static const Ort ORT[3] = {{7, -9, -2, -8, 12}, {-5, 6, -2, -8, 12}, {13, -4, 5, -9, 13}};      /* Start, Deckung (Saecke), Lunte in s */
const u8 LAMPE[3][4][3] = {{{7, 4, 6}, {3, 4, 6}, {12, 4, 6}}, {{3, 4, 6}, {8, 4, 6}, {13, 4, 6}, {8, 8, 6}}, {{9, 4, 6}, {9, 9, 6}}};      /* je Haus hoechstens vier, Ecke des Rasters */
/* Einrichtung: Kisten in Einheiten (Haus, x0, x1, Fuss, Hoehe, z0, z1). Die Statik kennt sie nicht, die Figur stoesst daran an. SAECKE: die Deckung */
typedef struct { u8 haus; s16 x0, x1, y, h, z0, z1; u8 bild; u32 ton; } Kiste;
static const Kiste KI[] = {
#define SAECKE(h, x, z) {h, (x) - 84, (x) - 30, 0, 21, (z) - 20, (z) + 20, W_OCKER, 0x6090a0}, {h, (x) - 27, (x) + 27, 0, 22, (z) - 20, (z) + 20, W_OCKER, 0x6898a8}, {h, (x) + 30, (x) + 84, 0, 21, (z) - 20, (z) + 20, W_OCKER, 0x5c8c9c}, {h, (x) - 56, (x) - 2, 22, 20, (z) - 17, (z) + 17, W_OCKER, 0x6898a8}, {h, (x) + 2, (x) + 56, 22, 20, (z) - 17, (z) + 17, W_OCKER, 0x6090a0}
    SAECKE(0, -635, -535), SAECKE(1, -635, -535), SAECKE(2, -235, -985),
    {0, 190, 236, 0, 56, -170, 110, W_BALKEN, 0x808080}, {0, -424, -350, 0, 44, 250, 320, W_ROTHOLZ, 0x808080}, {0, -420, -364, 44, 40, 262, 312, W_GRUENHOLZ, 0x808080},
    {1, -400, -290, 0, 46, -300, -236, W_BALKEN, 0x808080}, {1, 250, 380, 0, 46, 236, 300, W_BALKEN, 0x808080}, {1, 372, 436, 0, 100, -310, -200, W_GRUENHOLZ, 0x808080}, {1, -436, -380, 0, 52, 240, 310, W_ROTHOLZ, 0x808080}};
#define O (&ORT[level_wahl - 15])

static int voll_(s32 x, int y, s32 z) { int gx = (x >> 6) + MX, gz = (z >> 6) + MZ; if ((u32)gx >= NX || (u32)gz >= NZ || (u32)y >= NY) return 0; int c = PI(gx, y, gz); return stoff[c] && zu[c] == 0; }
static int boden_hoch(s32 x, s32 z, s32 ab) { for (int y = (int)(ab >> 6); y >= 0; y--) for (int i = 0; i < 4; i++) if (voll_(x + (i & 1 ? 18 : -18), y, z + (i & 2 ? 18 : -18))) return (y + 1) * 64; return 0; }
static int passt(s32 x, s32 z, s32 y0) {     /* steht die Figur hier frei? y0: Fuss in Einheiten */
    for (const Kiste *k = KI; k < KI + sizeof KI / sizeof *KI; k++) if (k->haus == level_wahl - 15 && y0 < k->y + k->h && x > k->x0 - 24 && x < k->x1 + 24 && z > k->z0 - 24 && z < k->z1 + 24) return 0;
    int u = (int)((y0 + 8) >> 6); for (int y = u; y <= u + HOCH - 1; y++) for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++) if (voll_(x + i * ABSTAND_W, y, z + j * ABSTAND_W)) return 0; return 1;
}
static void gehen(s32 dx, s32 dz) {
    for (int a = 0; a < 2; a++) { s32 nx = fig_x + (a ? 0 : dx), nz = fig_z + (a ? dz : 0), px = nx >> 4, pz = nz >> 4; if (px < -1100 || px > 1500 || pz < -1100 || pz > 900) continue; if (passt(px, pz, fig_y)) { fig_x = nx; fig_z = nz; } else if (passt(px, pz, fig_y + 64)) { fig_x = nx; fig_z = nz; }
        else for (int q = 4; q <= 24; q += 4) { int r = 0; for (int v = -1; v < 2; v += 2) if (passt(px + (a ? v * q : 0), pz + (a ? 0 : v * q), fig_y)) r = v; if (r) { s32 sx = fig_x + (a ? r * 48 : 0), sz = fig_z + (a ? 0 : r * 48); if (passt(sx >> 4, sz >> 4, fig_y)) { fig_x = sx; fig_z = sz; } break; } } }      /* an der Kante einer Tuer haengen geblieben: seitlich daran vorbei */
    y_ziel = boden_hoch(fig_x >> 4, fig_z >> 4, fig_y + 72);
    if (fig_y < y_ziel) fig_y += 8; else if (fig_y > y_ziel) { fig_y -= 12; if (fig_y < y_ziel) fig_y = y_ziel; } if (fig_y > y_ziel - 8 && fig_y < y_ziel) fig_y = y_ziel;
}
int innen_drin, innen_schnitt; static int drinnen(void) { int x = (int)(fig_x >> 10) + MX, z = (int)(fig_z >> 10) + MZ; if ((u32)x >= NX || (u32)z >= NZ) return 0; for (int y = (int)(fig_y >> 6) + 2; y < NY; y++) { int c = PI(x, y, z); if (heil[c] && !nachbar[c]) return 1; } return 0; }
static s32 zum_haus(void) { s32 best = 99999; for (int i = 0; i < kasten_n && i < 1; i++) { s32 x = fig_x >> 4, z = fig_z >> 4, a = (kasten_[i].x0 - MX) * B - x, b = x - (kasten_[i].x1 + 1 - MX) * B, c = (kasten_[i].z0 - MZ) * B - z, d = z - (kasten_[i].z1 + 1 - MZ) * B; s32 u = a > b ? a : b, v = c > d ? c : d; if (u < 0) u = 0; if (v < 0) v = 0; best = u > v ? u : v; } return best; }
static int gedeckt(void) { s32 dx = (fig_x >> 4) - (O->dx - MX) * B, dz = (fig_z >> 4) - (O->dz - MZ) * B; return dx * dx + dz * dz < 150 * 150; }
/* Trifft ein fallendes Stueck die Figur? Umkreis des Stuecks gegen Kopf und Schultern */
static int getroffen(void) {
    s32 x = fig_x >> 4, z = fig_z >> 4, y = -fig_y - 60; for (int i = 1; i < MAXK; i++) { const K *k = &koerper[i]; if (!k->da || k->ruht || k->nz < 2) continue; const KoeKoerper *p = koe_koerper((u8)(i - 1)); if (p->zustand == KOE_FREI || p->halten || p->tempo < 1200) continue;
        s32 a = (k->pos[0] >> 8) - x, b = (k->pos[2] >> 8) - z, c = (k->pos[1] >> 8) - y, r = (k->halb[0] + k->halb[2]) / 2; if (a < 0) a = -a; if (b < 0) b = -b; if (a < r + 16 && b < r + 16 && c > -k->halb[1] - 90 && c < k->halb[1] + 40) return 1; }
    return 0;
}
static void auge(void) {
    s32 wipp = v_vor ? sinus(schritt_ * 340) * 4 >> 12 : 0; winkel = fig_w; neig = fig_n; abstand = 0; fokus_x = fig_x >> 4; fokus_z = fig_z >> 4; hoehe = fig_y + AUGE + wipp - (schlag_t > 6 ? 3 : 0);
}
void innen_los(void) {
    innen_an = innen_schnitt = schnitt_z = 0; neu_laden((int)level_wahl); fig_x = ((O->sx - MX) * B + 32) * 16; fig_z = ((O->sz - MZ) * B + (O->sz < 0 ? 32 : 0)) * 16; fig_y = 0; s32 zx_ = ((kasten_[0].x0 + kasten_[0].x1 + 1) * 32 - MX * B) - (fig_x >> 4), zz_ = ((kasten_[0].z0 + kasten_[0].z1 + 1) * 32 - MZ * B) - (fig_z >> 4); (void)zz_;
    fig_w = 0; fig_n = 20; if (O->sz >= 0 && zx_ > 0) fig_w = -1024; v_vor = v_dreh = schritt_ = 0; last_ = heim_t = schlag_t = rutsch = leer_t = 0; in_lunte = in_zeit = in_erg = in_deckung = gewarnt = tot_t = 0; alt_knarr = 0; zx = 160; zy = 120; meld_rest = 0; start_halten = 0; werkzeug = LADUNG; innen_an = 1; klang_still(); klang_musik(MUSIK_PLANUNG); wechsel(Z_IN_GEHEN);
}
static void raus_regie(void) { const LvLevel *l = haus_level((int)level_wahl); innen_an = 0; innen_schnitt = level_wahl < 17; while (innen_schnitt && schnitt_z < NZ) luft_scheibe(schnitt_z++); winkel = l->winkel; neig = l->neigung; abstand = l->abstand * B; hoehe = l->blick_y * 32; fokus_x = l->blick_x * 32 - MX * B; fokus_z = l->blick_z * 32 - MZ * B; }
static void ende(u32 grund) {                /* 0 geschafft, 1 steht noch, 2 verschuettet */
    int nr = (int)level_wahl - 15; const LvLevel *l = haus_level((int)level_wahl); in_erg = grund; u32 s = 0; if (!grund) { s = 1 | (in_deckung ? 2u : 0) | (kosten <= l->sparsam ? 4u : 0); in_sterne[nr] |= s; u32 t = in_zeit / 30; if (!in_best[nr] || t < in_best[nr]) in_best[nr] = t; stand_sichern(); } erg_sterne = s; klang_feuer(0); klang_musik(grund ? MUSIK_VERLOREN : MUSIK_GEWONNEN); wechsel(Z_IN_ENDE);
}
void innen_schritt(u32 ta, u32 ne) {
    static int ruhig;
    if (zustand == Z_IN_GEHEN || zustand == Z_IN_FALL) { if (ta & P_START && !start_zu) { if (++start_halten == 15) { start_zu = 1; innen_los(); return; } } else if (!(ta & P_START)) { int kurz = start_halten > 0; start_halten = 0; start_zu = 0; if (kurz) { okton(); pause_her = zustand; wechsel(Z_PAUSE); eingefroren = 1; klang_feuer(0); return; } } }
    if (zustand == Z_IN_GEHEN) {
        in_zeit++; s32 soll = ta & P_R2 ? 0 : ta & P_HOCH ? 116 : ta & P_RUNTER ? -84 : 0, d = ta & P_RECHTS ? -26 : ta & P_LINKS ? 26 : 0, q = ta & P_L2 ? 84 : ta & P_L1 ? -84 : 0; v_vor += (soll - v_vor) / 4; if (!soll && v_vor < 4 && v_vor > -4) v_vor = 0; v_dreh += (d - v_dreh) / 3; if (!d && v_dreh < 3 && v_dreh > -3) v_dreh = 0; fig_w += v_dreh;
        if (ta & P_R2) { if (ta & P_HOCH && fig_n > -360) fig_n -= 12; if (ta & P_RUNTER && fig_n < 300) fig_n += 12; } s32 s = sinus(fig_w), c = kosinus(fig_w); if (v_vor || q) { gehen((-s * v_vor + c * q) >> 12, (c * v_vor + s * q) >> 12); if (++schritt_ % 12 == 0) klang(TON_LADUNG, 34, 160, drinnen() ? -12 : -18); } else gehen(0, 0);
        if (schlag_t) schlag_t--; auge(); int weit = spiel_innen_zielen(ne, WEIT), tun = ne & P_KREUZ && ziel && !schlag_t; lastsicht = !!(ta & P_R1);
        if (tun && nachbar[ziel]) { tun = 0; meldung(T_ZW_NACHBAR); } if (ne & P_KREUZ && !ziel) meldung(T_IN_WEIT); (void)weit;
        if (tun && werkzeug == HAMMER) { if (vorrat[HAMMER] > 1) { spiel_duell_tun(HAMMER); schlag_t = 14; } else meldung(T_MEL_AUFGEBRAUCHT); } else if (tun) { int r = spiel_innen_ladung(); if (r == 2) meldung(T_MEL_AUFGEBRAUCHT); schlag_t = 6; }
        /* Zuenden: draussen sofort, drinnen nur mit Lunte */
        if (ta & P_KREIS && lad_n && !in_lunte) { if (++zuend_halten >= 14) { zuend_halten = 0; in_lunte = drinnen() || zum_haus() < 128 ? (u32)O->lunte * 30 : 45; klang(TON_PIEP, 127, 160, 5); klang_musik_aus(4); } else if (zuend_halten % 5 == 1) klang(TON_PIEP, 110, 160, 0); } else zuend_halten = 0;
        if (in_lunte && !lad_n) { in_lunte = 0; klang_musik(MUSIK_PLANUNG); }      /* die letzte Ladung wieder abgenommen: Es knallt nichts */
        if (in_lunte) { in_lunte--; if (in_lunte < 160 && schnitt_z < NZ && level_wahl < 17) luft_scheibe(schnitt_z++); /* Innenflaechen fuer die Schnittansicht, je Bild eine Scheibe: braucht rund 1 s, sonst schwebt nach dem Knall das Dach */ if (in_lunte % (in_lunte < 90 ? 10 : 30) == 0) klang(TON_PIEP, 127, 160, in_lunte < 90 ? 7 : 3); if (!in_lunte) { in_deckung = gedeckt(); kosten += (u32)lad_n * LV_K_LADUNG; last_ = drinnen() || zum_haus() < 64; if (last_) tot_t = 1; else raus_regie(); spiel_scharf(); wechsel(Z_IN_FALL); ruhig = 0; } }
        /* Warnung: Staub rieselt von der Decke, das Bild bebt, je mehr es arbeitet */
        u32 k = n_ereignisse[ST_E_KNARREN]; if (k < alt_knarr) alt_knarr = k; if (k != alt_knarr && drinnen()) { s32 x = fig_x >> 4, z = fig_z >> 4; for (int i = 0; i < 3; i++) splitter_neu(x + zufall(200) - 100, -fig_y - 250, z + zufall(200) - 100, 0, 40, 0, 0x90a0b0, 2); staub_neu(x + zufall(160) - 80, -fig_y - 230, z + zufall(160) - 80, 0, 24, 0, 22, 1); if (wackel < 3) wackel = 3; gewarnt = 90; } alt_knarr = k; if (gewarnt) gewarnt--;
        spiel_innen_bild(); if (getroffen()) { tot_t = 1; wackel = 12; klang(TON_LADUNG, 127, 160, -12); wechsel(Z_IN_FALL); ruhig = 0; return; } if (zustand != Z_IN_GEHEN) return;
        /* Nichts mehr da, was wirken koennte: von aussen zeigen, dass es steht, dann das Ergebnis. Knarrt es noch, bleiben 20 s, um hinauszugehen */
        if (!lad_n && vorrat[LADUNG] <= 0 && vorrat[HAMMER] < 2 && !einsturz) { leer_t += spiel_ruht() ? 13 : 1; if (leer_t > 600) { leer_t = 0; in_deckung = 0; raus_regie(); wechsel(Z_IN_FALL); ruhig = 0; return; } } else leer_t = 0;
        if ((einsturz || (gefallen >= haus_level((int)level_wahl)->ziel && !drinnen())) && !tot_t) { last_ = drinnen() || zum_haus() < 64; if (last_) tot_t = 1; else { in_deckung = gedeckt(); raus_regie(); } wechsel(Z_IN_FALL); ruhig = 0; } return; }
    if (zustand == Z_IN_FALL) {
        if (tot_t) { tot_t++; if (tot_t < 75) auge(); fig_n += fig_n < 300 && tot_t > 24 ? 6 : 0; if (tot_t > 20 && wackel < 9) wackel = 9; if (tot_t % 5 == 0) staub_neu((fig_x >> 4) + zufall(160) - 80, -fig_y - 200, (fig_z >> 4) + zufall(160) - 80, 0, 50, 0, 40, 1); if (tot_t < 75) spiel_innen_bild(); else spiel_innen_aussen(); if (tot_t == 75) { raus_regie(); } if (tot_t > 190) ende(2); return; }
        kamera_tasten(ta); spiel_innen_aussen(); const LvLevel *l = haus_level((int)level_wahl); if (gefallen >= l->ziel ? ohne_koerper > 40 || uhr > 600 : (spiel_ruht() && uhr > 90) || uhr > 1800) ruhig++; else ruhig = 0;
        if (ruhig > 24) { if (gefallen >= l->ziel) ende(einsturz && drinnen() ? 2 : 0); else if (vorrat[LADUNG] > 0 || vorrat[HAMMER] > 1) { s32 w = fig_w, n = fig_n; innen_an = 1; innen_schnitt = 0; fig_w = w; fig_n = n; in_lunte = 0; meldung(T_ERG_STEHT); wechsel(Z_IN_GEHEN); } else ende(1); } return; }
    kamera_tasten(ta); spiel_weiter(1); if (uhr < 15) return; if (ne & (P_KREUZ | P_START)) { okton(); start_zu = 1; innen_los(); } else if (ne & P_KREIS) { okton(); zur_wahl(); }
}
/* --- nahe Flaechen ------------------------------------------------------------------------------------------------------------------ */
typedef struct { s32 x, y, z; } Ps; static u32 stuecke;
#ifdef STOPPEN
volatile u32 zahl_[6]; static u32 zz_z[6];      /* Flaechen, teilen gerufen, sichtbar, Ecken, Stuecke, Haus */
#define Z_(i, n) zz_z[i] += (n);
#else
#define Z_(i, n)
#endif
static Ps sicht(s32 x, s32 y, s32 z) { s32 v[2] = {(s32)((u32)x & 0xffff) | y << 16, z}; Ps p; lwc2(0, &v[0]); lwc2(1, &v[1]); gte_rtps(); p.x = (s32)mfc2(9); p.y = (s32)mfc2(10); p.z = (s32)mfc2(11); return p; }
static inline u32 mischen(u32 a, u32 b, u32 w) { return ((a & 0xff00ff) * (16 - w) + (b & 0xff00ff) * w) >> 4 & 0xff00ff | (((a & 0xff00) * (16 - w) + (b & 0xff00) * w) >> 4 & 0xff00); }
/* e: vier Ecken im Blick (oben links, oben rechts, unten links, unten rechts), uv: dazu, f: Farben, w3, w5: Palette und Seite */
static void NI teilen(u32 *o, const Ps *e, const u32 *uv, const u32 *f, u32 pal, u32 seite) {
    Z_(1, 1) s32 z = e[0].z, zm = z; for (int i = 1; i < 4; i++) { if (e[i].z < z) z = e[i].z; if (e[i].z > zm) zm = e[i].z; } if (zm <= ZN) return; if (frei - liste_ab > 5600) return;
    { int l = 1, r = 1, ob = 1, un = 1; for (int i = 0; i < 4; i++) { s32 h = (e[i].z > 0 ? e[i].z : 0) / 2 + 12, k = (e[i].z > 0 ? e[i].z : 0) * 3 / 8 + 12; l &= e[i].x < -h; r &= e[i].x > h; ob &= e[i].y < -k; un &= e[i].y > k; } if (l | r | ob | un) return; }
    /* So fein wie noetig: Was gerade vor dem Auge steht, verzieht sich nicht. Entscheidend ist das Verhaeltnis der Tiefen, dazu die Groesse (mehr als 511 Zeilen malt die GPU nicht) */
    int n = z <= ZN || zm * 4 > z * 11 ? 8 : zm * 2 > z * 3 || z < 24 ? 4 : zm * 8 > z * 9 || z < 46 ? 2 : 1; if (n == 8 && z > 150) n = 4; int s = n == 8 ? 2 : n == 4 ? 4 : n == 2 ? 8 : 16; static u32 xy[2][9], t[2][9], c[2][9]; static s16 tz[2][9];
    Z_(2, 1) Z_(3, (u32)((n + 1) * (n + 1)))
    /* Alles laeuft in gleichen Schritten: Orte in 1/16 Einheiten, Texturecken in 1/256 Punkten (sie bilden immer ein Parallelogramm) */
    int sh = n == 8 ? 3 : n == 4 ? 2 : n == 2 ? 1 : 0; s32 lx = e[0].x * 16, ly = e[0].y * 16, lz = e[0].z * 16, rx = e[1].x * 16, ry = e[1].y * 16, rz = e[1].z * 16;
    s32 lxs = (e[2].x - e[0].x) * s, lys = (e[2].y - e[0].y) * s, lzs = (e[2].z - e[0].z) * s, rxs = (e[3].x - e[1].x) * s, rys = (e[3].y - e[1].y) * s, rzs = (e[3].z - e[1].z) * s;
    s32 u0 = (s32)(uv[0] & 255) << 8, v0 = (s32)(uv[0] & 0xff00), uq = (((s32)(uv[1] & 255) << 8) - u0) >> sh, vq = ((s32)(uv[1] & 0xff00) - v0) >> sh, ur = (((s32)(uv[2] & 255) << 8) - u0) >> sh, vr = ((s32)(uv[2] & 0xff00) - v0) >> sh; u0 += 128; v0 += 128; int glatt = f[0] == f[1] && f[2] == f[3];
    for (int j = 0; j <= n; j++, lx += lxs, ly += lys, lz += lzs, rx += rxs, ry += rys, rz += rzs, u0 += ur, v0 += vr) { int a = j & 1; u32 cl = mischen(f[0], f[2], (u32)(j * s)), cr = glatt ? cl : mischen(f[1], f[3], (u32)(j * s));
        s32 x = lx, y = ly, z_ = lz, xs = (rx - lx) >> sh, ys = (ry - ly) >> sh, zs = (rz - lz) >> sh, u = u0, v = v0; u32 *px = xy[a], *pt = t[a], *pc = c[a]; s16 *pz = tz[a];
        for (int i = 0; i <= n; i++, x += xs, y += ys, z_ += zs, u += uq, v += vq) { s32 zz_ = z_ >> 4, d = (320 << 12) / (zz_ < ZN ? ZN : zz_), sx = 160 + ((x >> 4) * d >> 12), sy = 120 + ((y >> 4) * d >> 12); if (sx < -900) sx = -900; else if (sx > 1000) sx = 1000; if (sy < -900) sy = -900; else if (sy > 1000) sy = 1000;
            px[i] = (u32)(sx & 0xffff) | (u32)sy << 16; pz[i] = (s16)zz_; pt[i] = (u32)(u >> 8 & 255) | (u32)(v & 0xff00); pc[i] = glatt ? cl : mischen(cl, cr, (u32)(i * s)); }
        if (!j) continue; const u32 *x0 = xy[a ^ 1], *x1 = xy[a];
        for (int i = 0; i < n; i++) { if (tz[a ^ 1][i] <= ZN && tz[a ^ 1][i + 1] <= ZN && tz[a][i] <= ZN && tz[a][i + 1] <= ZN) continue; u32 A = x0[i], B_ = x0[i + 1], C = x1[i], D = x1[i + 1];
            if ((s16)A < 0 && (s16)B_ < 0 && (s16)C < 0 && (s16)D < 0) continue; if ((s16)A > 319 && (s16)B_ > 319 && (s16)C > 319 && (s16)D > 319) continue; if ((s32)A < 0 && (s32)B_ < 0 && (s32)C < 0 && (s32)D < 0) continue; if ((s32)A >> 16 > 239 && (s32)B_ >> 16 > 239 && (s32)C >> 16 > 239 && (s32)D >> 16 > 239) continue;
            u32 *p = frei; p[1] = 0x3c000000 | c[a ^ 1][i]; p[2] = A; p[3] = t[a ^ 1][i] | pal; p[4] = c[a ^ 1][i + 1]; p[5] = B_; p[6] = t[a ^ 1][i + 1] | seite; p[7] = c[a][i]; p[8] = C; p[9] = t[a][i]; p[10] = c[a][i + 1]; p[11] = D; p[12] = t[a][i + 1]; ein(o, p, 12); frei += 13; stuecke++; Z_(4, 1) } }
}
/* von gitter.c: eine Flaeche des stehenden Hauses, deren Ecken zum Teil naeher sind als NAH_Z. q: ihr fertiges Paket mit Farben und Textur */
void innen_flaeche(u32 *o, const Fl *f, const SVek *const *ek, const u32 *q) {
    Z_(0, 1) Ps e[4]; for (int i = 0; i < 4; i++) e[i] = sicht(ek[i]->x, ek[i]->y, ek[i]->z); u32 uv[4], c[4]; if (f->gt & 1) { for (int i = 0; i < 4; i++) { uv[i] = q[3 + 3 * i]; c[i] = q[1 + 3 * i] & 0xffffff; } } else for (int i = 0; i < 4; i++) { uv[i] = q[3 + 2 * i]; c[i] = q[1] & 0xffffff; }
    teilen(o, e, uv, c, uv[0] & 0xffff0000u, uv[1] & 0xffff0000u);
}
/* Liegt ueber (unter) dem Raum eine geschlossene Decke, ist alles dahinter verdeckt: gar nicht erst malen. Ein Loch in der Decke gibt den Blick sofort wieder frei */
void innen_grenzen(int *yu, int *yo) {
    static int gu, go, wo = -1; int hier = ccx | ccy << 8 | ccz << 16; if (hier == wo && bild_nr & 7) { *yu = gu; *yo = go; return; } wo = hier; gu = 0; go = NY - 1;
    *yu = 0; *yo = NY - 1; int cy = ccy, x = ccx, z = ccz; if ((u32)x >= NX || (u32)z >= NZ || (u32)cy >= NY || !innen[PI(x, cy, z)]) return;
    for (int r = -1; r < 2; r += 2) for (int y = cy + r; y >= 0 && y < NY; y += r) { int zu_ = 1; for (int b = 0; b < NZ && zu_; b++) for (int a = 0; a < NX; a++) { int c = PI(a, cy, b); if (innen[c] && !stoff[PI(a, y, b)]) { zu_ = 0; break; } } if (zu_) { if (r > 0) *yo = go = y; else *yu = gu = y; break; } }
}
void innen_boden(u32 *o) {                   /* Dielen unter allen Zellen, die ein Dach haben */
    innen_drin = drinnen(); stuecke = 0;
#ifdef STOPPEN
    for (int i = 0; i < 6; i++) { zahl_[i] = zz_z[i]; zz_z[i] = 0; }
#endif
    u32 bild = art_bild[W_DIELE], pal = (u32)PALW(W_DIELE, 0) << 16, seite = (u32)(VS_NAH1 + (bild >> 4)) << 16; static Ps r[2][NX + 1]; static u32 xy[2][NX + 1]; static u8 da[2][NX + 1];
    if (-cam[1] > 320 && innen_drin) return;      /* vom Obergeschoss aus liegt eine Decke dazwischen */
    for (int z = 0; z < NZ; z++) { int a = z & 1; for (int x = 0; x <= NX; x++) da[a ^ 1][x] = 0; if (!z) for (int x = 0; x <= NX; x++) da[a][x] = 0;
#define ECK(k, x_, z_) if (!da[k][x_]) { da[k][x_] = 1; r[k][x_] = sicht(((x_) - MX) * B, 0, ((z_) - MZ) * B); xy[k][x_] = mfc2(14); }
      for (int x = 0; x < NX; x++) { int c = PI(x, 0, z); if (!dach_ueber[z][x] || stoff[c]) continue; s32 x0 = (x - MX) * B, z0 = (z - MZ) * B; ECK(a, x, z) ECK(a, x + 1, z) ECK(a ^ 1, x, z + 1) ECK(a ^ 1, x + 1, z + 1)
        const Ps *p0 = &r[a ^ 1][x], *p2 = &r[a][x]; if (p0[0].z < ZN && p0[1].z < ZN && p2[0].z < ZN && p2[1].z < ZN) continue; int weit = p0[0].z > 260 && p0[1].z > 260 && p2[0].z > 260 && p2[1].z > 260; u32 A = xy[a ^ 1][x], B_ = xy[a ^ 1][x + 1], C = xy[a][x], D = xy[a][x + 1];
        if (weit && (((s16)A < 0 && (s16)B_ < 0 && (s16)C < 0 && (s16)D < 0) || ((s16)A > 319 && (s16)B_ > 319 && (s16)C > 319 && (s16)D > 319) || ((s32)A >> 16 > 239 && (s32)B_ >> 16 > 239 && (s32)C >> 16 > 239 && (s32)D >> 16 > 239) || ((s32)A < 0 && (s32)B_ < 0 && (s32)C < 0 && (s32)D < 0))) continue;
        u32 u = (bild & 3) * 64 + (u32)(x & 1) * 32, v = (bild >> 2 & 3) * 64 + (u32)(~z & 1) * 32; u32 uv[4] = {u | v << 8, (u + 31) | v << 8, u | (v + 31) << 8, (u + 31) | (v + 31) << 8}; s32 dx = x0 + 32 - cam[0], dz = z0 + 32 - cam[2], w = (dx < 0 ? -dx : dx) + (dz < 0 ? -dz : dz); u32 h = (u32)klemme(0x70 - w / 12, 0x38, 0x70) * 0x10101; if (weit) { u32 *p = frei; p[1] = 0x2c000000 | h; p[2] = A; p[3] = uv[0] | pal; p[4] = B_; p[5] = uv[1] | seite; p[6] = C; p[7] = uv[2]; p[8] = D; p[9] = uv[3]; ein(o, p, 9); frei += 10; continue; }
        Ps e[4] = {p0[0], p0[1], p2[0], p2[1]}; u32 g[4] = {h, h, h, h}; teilen(o, e, uv, g, pal, seite); } }
}
/* ein Kasten aus geteilten Flaechen, nur die zugewandten Seiten */
static void kiste(const s32 *m, int a, u32 ton) {
    u32 *o = fach((m[0] + m[1]) / 2, -(m[2] + m[3]) / 2, (m[4] + m[5]) / 2, 2), bild = art_bild[a], pal = (u32)PALW(a, 0) << 16, seite = (u32)(VS_NAH1 + (bild >> 4)) << 16; static const u8 EK[5][4] = {{2, 3, 0, 1}, {7, 6, 5, 4}, {6, 2, 4, 0}, {3, 7, 1, 5}, {6, 7, 2, 3}}, AN[5] = {100, 70, 84, 84, 128};      /* Bit 0 x, Bit 1 oben, Bit 2 z */
    int an[5] = {cam[2] < m[4], cam[2] > m[5], cam[0] < m[0], cam[0] > m[1], -cam[1] > m[3]};
    for (int s = 0; s < 5; s++) { if (!an[s]) continue; Ps e[4]; for (int i = 0; i < 4; i++) { int q = EK[s][i]; e[i] = sicht(m[q & 1], -m[2 + (q >> 1 & 1)], m[4 + (q >> 2)]); } s32 l = s < 2 || s == 4 ? m[1] - m[0] : m[5] - m[4], h = s == 4 ? m[5] - m[4] : m[3] - m[2]; l = klemme(l / 2, 4, 63); h = klemme(h / 2, 4, 63);
        u32 u = (bild & 3) * 64, v = (bild >> 2 & 3) * 64, uv[4] = {u | v << 8, (u + (u32)l) | v << 8, u | (v + (u32)h) << 8, (u + (u32)l) | (v + (u32)h) << 8}, w = toenen(ton, (u32)AN[s] * 0x10101), g[4] = {w, w, toenen(w, 0x606060), toenen(w, 0x606060)}; if (s == 4) g[2] = g[3] = w; teilen(o, e, uv, g, pal, seite); }
}
void schein(s32 x, s32 y, s32 z, int r, u32 f, int naeher);
void innen_einrichtung(void) {
    int n = (int)level_wahl - 15; for (const Kiste *k = KI; k < KI + sizeof KI / sizeof *KI; k++) { if (k->haus != n) continue; s32 m[6] = {k->x0, k->x1, k->y, k->y + k->h, k->z0, k->z1}, dx = (m[0] + m[1]) / 2 - cam[0], dz = (m[4] + m[5]) / 2 - cam[2]; if (dx * dx + dz * dz < 800 * 800) kiste(m, k->bild, k->ton); }
    for (int i = 0; i < 4; i++) { const u8 *l = LAMPE[n][i]; if (!l[1]) continue; s32 x = (l[0] - MX) * B, y = l[1] * B, z = (l[2] - MZ) * B; if (!innen[PI(l[0], l[1], l[2])] || stoff[PI(l[0], l[1], l[2])]) continue; int q = l[1] + 1; while (q < NY && !stoff[PI(l[0], q, l[2])]) q++; if (q >= NY) continue;
        s32 dx = x - cam[0], dz = z - cam[2]; if (dx * dx + dz * dz > 700 * 700) continue; s32 ob = q * B, un = ob - 54, m[6] = {x - 13, x + 13, un, un + 12, z - 13, z + 13}, s[6] = {x - 1, x + 1, un + 12, ob, z - 1, z + 1}; kiste(m, W_MARKISE, 0xd0ffff); kiste(s, W_TEER, 0x404040); schein(x, -un + 4, z, 70, 0x305070, 4); }
}
void innen_ladung(const s32 *p, int seite) { /* drei rote Stangen an der Wand, aus der Naehe als Koerper */
    int a = seite < 2 ? 2 : 0; for (int i = -1; i < 2; i++) { s32 x = p[0] + (a ? 0 : i * 10), z = p[2] + (a ? i * 10 : 0), m[6] = {x - 4, x + 4, -p[1] - 15, -p[1] + 15, z - 4, z + 4}; kiste(m, W_ROT, 0x8080ff); } s32 m[6] = {p[0] - (a ? 6 : 16), p[0] + (a ? 6 : 16), -p[1] - 3, -p[1] + 3, p[2] - (a ? 16 : 6), p[2] + (a ? 16 : 6)}; kiste(m, W_TEER, bild_nr & 8 ? 0x80c0ff : 0x606060);
}
/* --- Bild darueber ------------------------------------------------------------------------------------------------------------------ */
static void karte_klein(u32 *o) {            /* Grundriss: Waende in Augenhoehe, Figur, Ladungen, Deckung */
    int x0 = 250, y0 = 36; s32 fx = (fig_x >> 10) + MX, fz = (fig_z >> 10) + MZ; for (int i = 0; i < lad_n; i++) { int s, t, c = lad_lesen(i, &s, &t); kasten(o, x0 + (c % NX) * 2 + 6, y0 + (11 - c / NX % NZ) * 2 + 4, 3, 3, bild_nr & 8 ? 0x4040ff : 0x80c0ff); } if (bild_nr % 16 < 11) kasten(o, x0 + (int)fx * 2 + 6, y0 + (11 - (int)fz) * 2 + 4, 3, 3, 0x80ff80); kasten(o, x0 + O->dx * 2 + 5, y0 + (11 - O->dz) * 2 + 4, 4, 2, 0x50c8ff);
    for (int z = 0; z < NZ; z++) { int an = -1; for (int x = 0; x <= NX; x++) { int v = x < NX && stoff[PI(x, 1, z)]; if (v && an < 0) an = x; if (!v && an >= 0) { kasten(o, x0 + an * 2 + 6, y0 + (11 - z) * 2 + 4, (x - an) * 2, 2, 0x707070); an = -1; } } } platte(o, x0 - 6, y0 - 2, 70, 54);
}
void innen_malen(u32 *o) {
    static const u8 g[3] = {T_ERG_GESCHAFFT, T_ERG_STEHT, T_IN_VERSCHUETTET}, s[3] = {T_ERG_GEFALLEN, T_IN_DECKUNG, T_ERG_SPARSAM}; const LvLevel *l = haus_level((int)level_wahl);
    if (meld_rest && zustand != Z_IN_ENDE) { int t = (int)meld_text, b = breite(TX(t), 0); mittig(o, 160, 62, TX(t), 0, 0xa0a0ff); platte(o, 152 - b / 2, 58, b + 16, 17); }
    if (zustand == Z_IN_GEHEN) {
        if (in_lunte) { char z[4]; u32 r = (in_lunte + 29) / 30; int k = 0; if (r > 9) z[k++] = (char)(Z_NULL + r / 10); z[k++] = (char)(Z_NULL + r % 10); z[k] = 0; gross(o, 160, 12, z, 0, in_lunte % 30 > 14 ? 0x909090 : 0x606060); mittig(o, 160, 38, TX(drinnen() ? T_IN_RAUS : gedeckt() ? T_IN_GUT : T_IN_LAUF), 0, drinnen() ? (bild_nr & 8 ? 0x4040ff : 0x80c0ff) : 0xa0ffff); platte(o, 70, 8, 180, 44); }
        else if (gewarnt) { mittig(o, 160, 38, TX(T_IN_KNARRT), 0, bild_nr & 8 ? 0x4040ff : 0x80c0ff); platte(o, 70, 34, 180, 17); }
        karte_klein(o); schreibe(o, 10, 8, TX(T_HUD_GEFALLEN), gefallen, WEISS); schreibe(o, 10, 20, TX(T_WAHL_ZIEL), l->ziel, MATT); platte(o, 4, 4, 92, 28);
        static const u8 na[3] = {T_HUD_HAMMER, 0, T_HUD_LADUNG}; int x = 10; static const char N_[2] = {(char)Z_ZAHL, 0}; for (int w = 0; w < 3; w += 2) { int an = (int)werkzeug == w; u32 n = (u32)(w ? vorrat[w] : vorrat[w] / 2); tafel(o, x, 206, 24, 24, (u32)w * 24, 54, PA_WERKZEUG, VS_Z, n ? an ? 0x909090 : 0x505050 : 0x242424); schreibe(o, x + 25, 216, N_, n, an ? 0xb0b0b0 : MATT); if (an) kasten(o, x - 2, 231, 40, 2, 0x50c0ff); x += 46; } schreibe(o, 10, 194, TX(na[werkzeug]), 0, WEISS); if (werkzeug == LADUNG) schreibe(o, 62, 194, TX(T_HUD_STUFE), zuendstufe, 0xa0ffff); platte(o, 4, 190, 116, 46);
        int h = ziel ? werkzeug == HAMMER ? T_IN_SCHLAG : auf_ladung ? T_HILF_NEHMEN : T_SH_LEGEN : T_IN_GEH; if (lad_n && !in_lunte && !(bild_nr >> 6 & 1)) h = drinnen() ? T_IN_LUNTE : T_SH_ZUENDEN; if (leer_t) h = drinnen() ? T_IN_RAUS : T_MEL_AUFGEBRAUCHT; int b = breite(TX(h), 0); schreibe(o, 312 - b, 221, TX(h), 0, WEISS); platte(o, 306 - b, 217, b + 12, 17); return; }
    if (zustand == Z_IN_FALL) { if (tot_t > 14) { u32 v = (u32)klemme(((int)tot_t - 14) * 5, 0, 240); if (tot_t < 75) dunkel(o, -16, -16, 352, 272, v * 0x10101); else if (tot_t < 105) dunkel(o, -16, -16, 352, 272, (105 - tot_t) * 7 * 0x10101); } int b = breite(TX(T_HUD_GEFALLEN), gefallen); schreibe(o, 312 - b, 8, TX(T_HUD_GEFALLEN), gefallen, WEISS); return; }
    int tief = uhr < 8 ? (int)(8 - uhr) * 10 : 0; gross(o, 160, 34 - tief, TX(in_erg == 2 && !einsturz ? T_IN_NAH : g[in_erg]), in_erg != 0, 0x808080); for (u32 i = 0; i < 3; i++) { int x = 74 + (int)i * 86, da = erg_sterne >> i & 1 && uhr >= 18 + 12 * i, gr = 24; if (da && uhr < 26 + 12 * i) gr = 24 + (int)(26 + 12 * i - uhr) * 4; sterngross(o, x, 76 - tief, da, gr); mittig(o, x, 92 - tief, TX(s[i]), 0, da ? 0xa0a0a0 : 0x606060); }
    schreibe(o, 40, 110 - tief, TX(T_HUD_GEFALLEN), gefallen, WEISS); schreibe(o, 160, 110 - tief, TX(T_WAHL_ZIEL), l->ziel, MATT); schreibe(o, 40, 122 - tief, TX(T_IN_ZEIT), in_zeit / 30, WEISS); if (in_best[level_wahl - 15]) schreibe(o, 160, 122 - tief, TX(T_IN_BEST), in_best[level_wahl - 15], MATT); platte(o, 20, 28 - tief, 280, 112); mittig(o, 84, 221, TX(T_SH_NOCHMAL), 0, 0xa0a0a0); mittig(o, 236, 221, TX(T_ZW_HAUS), 0, WEISS); platte(o, 6, 215, 308, 20);
}
void innen_wahl_malen(u32 *o, int y) { int k = (int)level_wahl - 15; mittig(o, 160, y + 4, TX(T_IN_K0_SATZ + k * 2), 0, 0xa0a0a0); for (int i = 0; i < 3; i++) sterngross(o, 100 + i * 26, y + 28, (int)in_sterne[k] >> i & 1, 22); if (in_best[k]) schreibe(o, 190, y + 24, TX(T_IN_BEST), in_best[k], 0x80e0a0); else mittig(o, 226, y + 24, TX(T_IN_KOPF), 0, MATT); }
