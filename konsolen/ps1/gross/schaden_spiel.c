/* Schadensmodus: planen, zuenden, zusehen, Rechnung. Gerechnet wird in schaden.c, hier ist nur Ablauf und Bild.
   Gleiche Ladungen geben gleiches Geld: Vor der Zuendung rechnet nichts, und die Kamera hat keinen Einfluss. */
#include "welt.h"
#include "level.h"
#include "klang.h"
#include "modi.h"
#include "karte.h"
#include "schaden.h"
#include "kleid.h"
#include "bilder.h"
enum { WEISS = 0x909090, MATT = 0x686868, GOLD = 0x50c8ff, ROT = 0x4048ff, GRUEN = 0x60c070 };
static const u32 GRUND[SG_ZAHL] = {0x90c8e8, 0x40a0ff, 0x5060ff, 0xf0c060};       /* Farbe je Ursache */
volatile u32 geld_best[2], geld_zuletzt; static u32 alt_best, zeigt, offen[SH_MAX], warte, stoss, marke_t[3]; static u16 wo_[SH_MAX]; static u8 wdh, n_plan, still_; static struct { u16 c; u8 seite, stufe; } plan_[MAXLAD];
static struct { s32 p[3]; u32 geld; u8 alter, farbe, gross; } schild[10]; static int schild_n, ruf_t, ruf_text, ruf_ding;
static struct { u8 ding, grund, n; u32 geld; } zeile[SH_MAX]; static int zeilen;
static s32 schwenk_;

static void mitte_von(const ShDing *d, s32 *p) { p[0] = ((d->x0 + d->x1 + 1) * B >> 1) - MX * B; p[1] = -(d->y1 + 1) * B; p[2] = ((d->z0 + d->z1 + 1) * B >> 1) - MZ * B; }
void schaden_los(void) {                     /* Karte frisch, die letzten Ladungen liegen wieder da */
    neu_laden((int)level_wahl); for (int i = 0; i < n_plan; i++) lad_setzen(i, plan_[i].c, plan_[i].seite, plan_[i].stufe);
    wdh = 0; klang_still(); klang_musik(MUSIK_PLANUNG); meld_rest = 0; start_halten = 0; wechsel(Z_SH_PLAN);
}
void schaden_neue_karte(void) { n_plan = 0; }
static void los(int wiederholung) {
    if (!wiederholung) { n_plan = 0; for (int i = 0; i < lad_n; i++) { int s, t, c = lad_lesen(i, &s, &t); plan_[n_plan].c = (u16)c; plan_[n_plan].seite = (u8)s; plan_[n_plan++].stufe = (u8)t; } }
    else { neu_laden((int)level_wahl); for (int i = 0; i < n_plan; i++) lad_setzen(i, plan_[i].c, plan_[i].seite, plan_[i].stufe); schwenk_ = 0; }
    wdh = (u8)wiederholung; zeigt = warte = stoss = 0; schild_n = ruf_t = 0; still_ = 0; for (int i = 0; i < SH_MAX; i++) offen[i] = 0; for (int i = 0; i < 3; i++) marke_t[i] = 0; regie_aus(0); ablauf_schuss(); klang(TON_PIEP, 127, 160, 5); spiel_fest_zuenden(); wechsel(Z_SH_LAUF);
}
/* --- Regie: Die Kamera faehrt dorthin, wo es gleich knallt oder gerade viel kostet, und danach wieder heim --- */
static void blick(const s32 *p, int nah, int halt) {
    if (!wahl_an[O_REGIE] || wdh || still_) return; static const s16 wi[11] = {0, -260, 260, -520, 520, -800, 800, -1100, 1100, -1500, 1500}; s32 h = klemme(-p[1], 60, 420), best = 0x7fffffff, z[6] = {winkel, nah, h + 60, 130, p[0] * 3 / 4, p[2] * 3 / 4}, q[3] = {z[4], h, z[5]};
    for (int i = 0; i < 11; i++) { s32 w = winkel + wi[i], n = verdeckt_von(w, 130, nah, q) * 260 + (wi[i] < 0 ? -wi[i] : wi[i]); if (n < best) { best = n; z[0] = w; } } regie_punkt(z, 22, halt);
}
static void zu_schild(int i) {
    if (!offen[i]) return; int n = schild_n++ % 10; mitte(nach_pi[wo_[i]], schild[n].p); schild[n].p[1] -= 30; schild[n].geld = offen[i]; schild[n].alter = 1; schild[n].gross = offen[i] >= 1000; const u32 *t = sh_stand[i].teil; int g = 0; for (int k = 1; k < SG_ZAHL; k++) if (t[k] > t[g]) g = k; schild[n].farbe = (u8)g; offen[i] = 0;
}
static void ruf(int text, int ding, int t) { ruf_text = text; ruf_ding = ding; ruf_t = t; }
static void ereignisse(void) {
    ShEreignis e; while (sh_ereignis(&e)) { s32 p[3]; mitte(nach_pi[e.zelle], p); u32 a; int x = punkt(p[0], p[1], p[2], &a) < 170 ? 160 : (s16)a; if (e.geld) { offen[e.ding] += e.geld; wo_[e.ding] = e.zelle; }
        if (e.art == SE_TOTAL) { zu_schild(e.ding); stoss = 10; klang(TON_STERN, 120, x, (int)(sh_kette < 9 ? sh_kette : 9)); if (!ruf_t || ruf_text == T_SH_TOTAL) ruf(T_SH_TOTAL, e.ding, 50); if (sh_karte->ding[e.ding].ganz >= 1000) { s32 m[3]; mitte_von(&sh_karte->ding[e.ding], m); m[1] /= 2; blick(m, 1560, 60); } }
        else if (e.art == SE_LUNTE) { klang(TON_PIEP, 127, x, 2); ruf(T_SH_LUNTE, e.ding, 40); blick(p, 1480, 46); }
        else if (e.art == SE_LECK) { ruf(T_SH_AUSLAUF, e.ding, 60); nass_los(p[0], p[2]); } }
    for (int i = 0; i < sh_karte->n; i++) if (offen[i] && (bild_nr + (u32)i * 3) % 18 == 0) zu_schild(i);
}
static void rechnung(void) {                 /* gleiche Namen zusammen, das Teuerste oben */
    zeilen = 0; for (int i = 0; i < sh_karte->n; i++) { const ShStand *s = &sh_stand[i]; if (!s->geld) continue; int g = 0, k = 0; for (int j = 1; j < SG_ZAHL; j++) if (s->teil[j] > s->teil[g]) g = j; while (k < zeilen && sh_karte->ding[zeile[k].ding].name != sh_karte->ding[i].name) k++; if (k == zeilen) { zeile[k].ding = (u8)i; zeile[k].grund = (u8)g; zeile[k].n = 0; zeile[k].geld = 0; zeilen++; } zeile[k].n++; zeile[k].geld += s->geld; }
    for (int i = 1; i < zeilen; i++) for (int j = i; j && zeile[j].geld > zeile[j - 1].geld; j--) { __typeof__(zeile[0]) q = zeile[j]; zeile[j] = zeile[j - 1]; zeile[j - 1] = q; }
    int k = (int)level_wahl - SH_LV; u32 g = sh_summe(); geld_zuletzt = g; alt_best = geld_best[k]; if (g > alt_best) { geld_best[k] = g; stand_sichern(); } regie_aus(24); klang_feuer(0); klang_musik(sh_marken(g) ? MUSIK_GEWONNEN : MUSIK_VERLOREN); wechsel(Z_SH_ENDE);
}
void schaden_schritt(u32 ta, u32 ne, u32 los_) {
    (void)los_;
    if (zustand != Z_SH_ENDE) { if (ta & P_START && !start_zu) { if (++start_halten == 15) { start_zu = 1; schaden_los(); return; } } else if (!(ta & P_START)) { int kurz = start_halten > 0; start_halten = 0; start_zu = 0; if (kurz) { okton(); pause_her = zustand; wechsel(Z_PAUSE); eingefroren = 1; klang_feuer(0); return; } } }
    switch (zustand) {
    case Z_SH_PLAN: if (spiel_planen(ta, ne, sh_karte->ladungen)) los(0); break;
    case Z_SH_LAUF: {
        if (wdh) { schwenk_ += 5; winkel += 5; if (ne & (P_KREUZ | P_KREIS | P_DREIECK | P_START)) { okton(); wechsel(Z_SH_ENDE); uhr = 999; return; } }
        else { if (ta & (P_L1 | P_L2 | P_R2)) still_ = 1; kamera_tasten(ta); if (ne & P_SELECT) { okton(); schaden_los(); return; } }
        spiel_weiter(1); ereignisse(); u32 g = sh_summe(); zeigt += (g - zeigt + 5) / 6; if (stoss) stoss--; if (ruf_t) ruf_t--; for (u32 i = 0; i < 3; i++) if (!marke_t[i] && g >= sh_karte->marke[i]) { marke_t[i] = bild_nr; klang(TON_STERN, 127, 160, 5 + (int)i * 4); }
        for (int i = 0; i < 10; i++) if (schild[i].alter && ++schild[i].alter > 54) schild[i].alter = 0;
        if (sh_ende && ++warte > 40) { if (wdh) { wechsel(Z_SH_ENDE); uhr = 999; } else rechnung(); } } break;
    case Z_SH_ENDE: kamera_tasten(ta); spiel_weiter(1); while (sh_ereignis(&(ShEreignis){0})) {} if (uhr < 900 && uhr % 9 == 8 && (int)(uhr / 9) <= zeilen) klang(TON_LADUNG, 90, 160, (int)(uhr / 9)); { u32 t = (u32)zeilen * 9 + 20; for (u32 i = 0; i < 3; i++) if (uhr == t + 12 * i && sh_marken(geld_zuletzt) > i) klang(TON_STERN, 127, (int)(80 + 80 * i), (int)i * 3); }
        if (ne & (P_KREUZ | P_START)) { okton(); start_zu = 1; schaden_los(); } else if (ne & P_DREIECK) { okton(); los(1); } else if (ne & P_KREIS) { okton(); zur_wahl(); } break;
    }
}
/* --- Bild --- */
static void leiste(u32 *o, int x, int y, int w, u32 g) {      /* Geld gegen die drei Marken */
    u32 voll_ = sh_karte->marke[2] + sh_karte->marke[2] / 8; for (u32 i = 0; i < 3; i++) { int m = x + (int)(sh_karte->marke[i] * (u32)w / voll_), da = g >= sh_karte->marke[i], gr = 12; if (da && marke_t[i] && bild_nr - marke_t[i] < 12) gr = 12 + (int)(12 - (bild_nr - marke_t[i])) * 2; sterngross(o, m, y + 2, da, gr); } int v = (int)(g * (u32)w / voll_); kasten(o, x, y, v < w ? v : w, 4, g >= sh_karte->marke[2] ? 0x40e8ff : 0x40a0e0); kasten(o, x - 1, y - 1, w + 2, 6, 0x281820);
}
static void plan_malen(u32 *o) {
    char z[16]; int unter = ziel ? sh_wem(nach_c24[ziel]) : -1; mittig(o, 160, 8, TX(T_SH_K0_NAME + ((int)level_wahl - SH_LV) * 2), 0, 0xa0a0a0); u32 alles = 0; for (int i = 0; i < sh_karte->n; i++) alles += sh_wert(i);
    { const char *q = geld_text(alles, z, 0); schreibe(o, 10, 8, TX(T_SH_HOLEN), 0, MATT); schreibe(o, 10, 19, q, 0, GOLD); u32 b = geld_best[level_wahl - SH_LV]; if (b) { char y[16]; const char *r = geld_text(b, y, 0); int w = breite(r, 0); schreibe(o, 310 - breite(TX(T_SH_BEST), 0), 8, TX(T_SH_BEST), 0, MATT); schreibe(o, 310 - w, 19, r, 0, 0x80e0a0); } platte(o, 0, 3, 320, 29); }
    for (u32 i = 0; i < sh_karte->ladungen; i++) tafel(o, 8 + (int)i * 22, 205, 24, 24, 48, 54, PA_WERKZEUG, VS_Z, i < (u32)lad_n ? 0x282828 : 0x909090); schreibe(o, 84, 208, TX(T_SH_STUFE), zuendstufe, 0xa0ffff); schreibe(o, 84, 221, TX(auf_ladung ? T_HILF_NEHMEN : T_SH_LEGEN), 0, WEISS); schreibe(o, 212, 208, TX(T_SH_SEITE), 0, WEISS); { u32 f = lad_n && bild_nr % 30 < 20 ? 0xb0b0b0 : lad_n ? 0x808080 : 0x404040; schreibe(o, 212, 221, TX(T_SH_ZUENDEN), 0, f); } platte(o, 4, 202, 312, 32);
    if (meld_rest) { int t = (int)meld_text, b = breite(TX(t), 0); mittig(o, 160, 186, TX(t), 0, ROT); platte(o, 152 - b / 2, 182, b + 16, 17); }
    /* Preisschilder: nahe zuerst, wer sich ueberdeckt, rueckt nach oben */
    static struct { s16 x0, x1, y; } r[SH_MAX]; int n = 0; for (int i = 0; i < sh_karte->n; i++) { const ShDing *d = &sh_karte->ding[i]; u32 w = sh_wert(i); if (w < 50 || d->art == SH_ZIEL) continue; s32 p[3]; u32 a; mitte_von(d, p); int t = punkt(p[0], p[1] - 20, p[2], &a); if (t < 300) continue; int x = (s16)a, fuss = (s32)a >> 16, y = fuss - 20, an = i == unter; const char *q = an ? TX(T_SH_N0 + d->name) : geld_text(w, z, 0); int b = breite(q, 0) + 8, x0 = x - b / 2; if (x < -20 || x > 340) continue; x0 = klemme(x0, 2, 318 - b); y = klemme(y, 36, 168);
        for (int k = 0; k < n; k++) if (x0 < r[k].x1 + 2 && x0 + b > r[k].x0 - 2 && y < r[k].y + 14 && y > r[k].y - 14) { y = r[k].y - 14; k = -1; if (y < 22) break; } if (y < 22) continue; r[n].x0 = (s16)x0; r[n].x1 = (s16)(x0 + b); r[n++].y = (s16)y; u32 f = an ? 0xffffff : w >= 2500 ? 0x50c8ff : w >= 1000 ? 0x80d0e8 : 0x98a8a8; if (fuss > y + 13) { kasten(o, x - 1, fuss - 1, 3, 3, f); kasten(o, x, y + 13, 1, fuss - y - 13, f); } schreibe(o, x0 + 4, y + 2, q, 0, f); kasten(o, x0, y + 12, b, 1, f); platte(o, x0, y, b, 13); }
    if (unter >= 0 && sh_karte->ding[unter].art == SH_ZIEL) {} else if (ziel && !(bild_nr & 16)) { const ShDing *d = 0; for (int i = 0; i < sh_karte->n; i++) if (sh_karte->ding[i].art == SH_ZIEL) d = &sh_karte->ding[i]; s32 p[3]; u32 a; mitte_von(d, p); if (punkt(p[0], p[1] - 24, p[2], &a) > 300) sprite(o, (s16)a - 6, ((s32)a >> 16) - 12, 12, 12, 0, 214, 24, 24, PALA(PA_ZEICHEN), 0x808080, -1, VS_Z); }
    if (start_halten > 5) kasten(o, 130, 120, (int)start_halten * 4, 4, GOLD);
}
static void lauf_malen(u32 *o) {
    char z[16]; gross(o, 160, 8 + (stoss > 6 ? 1 : 0), geld_text(zeigt, z, 0), 0, stoss && stoss & 2 ? 0xa0a0a0 : 0x808080); leiste(o, 60, 36, 200, zeigt); platte(o, 46, 4, 228, 42);
    if (sh_kette > 1) { schreibe(o, 276, 52, TX(T_SH_MAL), sh_kette, stoss ? 0xffffff : GOLD); schreibe(o, 272 - breite(TX(T_SH_KETTE), 0), 52, TX(T_SH_KETTE), 0, WEISS); }
    if (ruf_t) { const ShDing *d = &sh_karte->ding[ruf_ding]; int b1 = breite(TX(T_SH_N0 + d->name), 0), b2 = breite(TX(ruf_text), 0), x = 160 - (b1 + b2 + 8) / 2; u32 f = ruf_text == T_SH_LUNTE ? (bild_nr & 4 ? 0x3030ff : 0x60c0ff) : ruf_text == T_SH_AUSLAUF ? 0xf0c060 : 0x60d0ff; schreibe(o, x, 206, TX(T_SH_N0 + d->name), 0, WEISS); schreibe(o, x + b1 + 8, 206, TX(ruf_text), 0, f); platte(o, x - 8, 202, b1 + b2 + 24, 17); }
    for (int i = 0; i < 10; i++) { if (!schild[i].alter) continue; u32 a; int t = punkt(schild[i].p[0], schild[i].p[1] - schild[i].alter * 3, schild[i].p[2], &a); if (t < 250) continue; const char *q = geld_text(schild[i].geld, z, 1); int x = klemme((s16)a, 30, 290), y = klemme((s32)a >> 16, 64, 190); u32 f = GRUND[schild[i].farbe]; if (schild[i].alter > 40) f = toenen(f, (u32)(54 - schild[i].alter) * 9 * 0x10101); if (schild[i].gross && schild[i].alter < 44) gross(o, x, y - 8, q, 0, 0x808080); else mittig(o, x, y, q, 0, f); }
    { int i = sh_naechster(); if (i >= 0) { s32 p[3]; u32 a; mitte(nach_pi[sh_stand[i].wo], p); if (punkt(p[0], p[1], p[2], &a) > 250) { int r = 8 + sh_stand[i].lunte * 2, x = (s16)a, y = (s32)a >> 16; u32 f = bild_nr & 2 ? 0x3030ff : 0x80e0ff; linie(o, XY(x - r, y), XY(x, y - r), f); linie(o, XY(x, y - r), XY(x + r, y), f); linie(o, XY(x + r, y), XY(x, y + r), f); linie(o, XY(x, y + r), XY(x - r, y), f); } } }
    if (wdh) { if (bild_nr % 30 < 20) schreibe(o, 10, 222, TX(T_SH_WIEDERHOLUNG), 0, ROT); }
}
static void ende_malen(u32 *o) {
    char z[16]; gross(o, 160, 10, TX(T_SH_RECHNUNG), 0, 0x808080); u32 g = 0, fertig = (u32)zeilen * 9 + 12; for (int i = 0; i < zeilen; i++) { if (uhr < (u32)i * 9 + 8) break; int y = 38 + i * 11; const ShDing *d = &sh_karte->ding[zeile[i].ding]; g += zeile[i].geld; int x = 30; if (zeile[i].n > 1) { schreibe(o, x, y, TX(T_SH_MAL), zeile[i].n, MATT); x += breite(TX(T_SH_MAL), zeile[i].n) + 4; } schreibe(o, x, y, TX(T_SH_N0 + d->name), 0, WEISS); schreibe(o, 148, y, TX(T_SH_G0 + zeile[i].grund), 0, GRUND[zeile[i].grund]); const char *q = geld_text(zeile[i].geld, z, 0); schreibe(o, 290 - breite(q, 0), y, q, 0, 0xa0a0a0); }
    int y = 152; kasten(o, 28, y - 3, 264, 1, 0x7090b8); schreibe(o, 30, y + 7, TX(T_SH_SUMME), 0, WEISS); { const char *q = geld_text(uhr >= fertig ? geld_zuletzt : g, z, 0); gross(o, 290 - gross_breite(q) / 2, y, q, 0, 0x808080); }
    u32 m = sh_marken(geld_zuletzt); for (u32 i = 0; i < 3; i++) { int x = 70 + (int)i * 90, da = m > i && uhr >= fertig + 8 + 12 * i, gr = 20; if (da && uhr < fertig + 16 + 12 * i) gr = 20 + (int)(fertig + 16 + 12 * i - uhr) * 4; const char *q = geld_text(sh_karte->marke[i], z, 0); int b = breite(q, 0) + 24; sterngross(o, x - b / 2 + 10, 185, da, gr); schreibe(o, x - b / 2 + 24, 181, q, 0, da ? 0xa0ffff : MATT); }
    if (uhr >= fertig + 40) { if (geld_zuletzt > alt_best) { if (bild_nr % 24 < 18) mittig(o, 160, 199, TX(T_SH_NEU), 0, 0x60ff90); } else { const char *q = geld_text(geld_best[level_wahl - SH_LV], z, 0); int b = breite(TX(T_SH_BEST), 0) + 8 + breite(q, 0); schreibe(o, 160 - b / 2, 199, TX(T_SH_BEST), 0, MATT); schreibe(o, 168 - b / 2 + breite(TX(T_SH_BEST), 0), 199, q, 0, 0x80e0a0); } }
    platte(o, 16, 4, 288, 208); mittig(o, 58, 221, TX(T_SH_NOCHMAL), 0, 0xa0a0a0); mittig(o, 162, 221, TX(T_SH_WDH), 0, WEISS); mittig(o, 262, 221, TX(T_SH_KARTEN), 0, WEISS); platte(o, 6, 215, 308, 20);
}
void schaden_malen(u32 *o) { if (zustand == Z_SH_PLAN) plan_malen(o); else if (zustand == Z_SH_LAUF) lauf_malen(o); else ende_malen(o); }
void schaden_wahl_malen(u32 *o, int y) {
    char z[16]; int k = (int)level_wahl - SH_LV; u32 b = geld_best[k], m = 0; while (m < 3 && b >= SH_KARTE[k].marke[m]) m++; mittig(o, 160, y + 4, TX(T_SH_K0_SATZ + k * 2), 0, 0xa0a0a0);
    for (u32 i = 0; i < 3; i++) { const char *q = geld_text(SH_KARTE[k].marke[i], z, 0); int x = 70 + (int)i * 90, w = breite(q, 0) + 24; sterngross(o, x - w / 2 + 10, y + 23, m > i, 18); schreibe(o, x - w / 2 + 24, y + 19, q, 0, m > i ? 0xa0ffff : MATT); } if (b) { const char *q = geld_text(b, z, 0); int w = breite(TX(T_SH_BEST), 0) + 8 + breite(q, 0); schreibe(o, 160 - w / 2, y + 35, TX(T_SH_BEST), 0, MATT); schreibe(o, 168 - w / 2 + breite(TX(T_SH_BEST), 0), y + 35, q, 0, 0x80e0a0); } else mittig(o, 160, y + 35, TX(T_SH_KOPF), 0, MATT);
}
