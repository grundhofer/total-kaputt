/* Alles, was ueber der Szene steht: Titel, Menue, Levelwahl, Anzeige im Spiel, Pause, Ergebnis.
   Was zuerst gemalt wird, liegt oben. Texte kommen aus texte.tsv, die Belegung der Tasten als Bildzeichen. */
#include "welt.h"
#include "level.h"
#include "ablauf.h"
#include "karte.h"
#include "bilder.h"
#include "modi.h"
const LvLevel *haus_level(int nr);
static const char ZEHN[2] = {(char)Z_ZAHL, 0}, VON[3] = {(char)Z_STRICH, (char)Z_ZAHL, 0} , ALLE[4] = {Z_STERN1, (char)Z_ZAHL, 0}, TUN[2] = {Z_TUN, 0}, ZUEND[2] = {Z_ZUEND, 0};
enum { WEISS = 0x909090, MATT = 0x686868, GOLD = 0x40a0c0, ROT = 0x4048ff, GRUEN = 0x60c070 };
void ziffer_malen(u32 *o, int x, int y, int z) { schreibe(o, x, y, ZEHN, (u32)z, 0xa0ffff); }
void knopf_wort(u32 *o, int x, int y, const char *k, int t, u32 f) { schreibe(o, x, y, k, 0, f); schreibe(o, x + 15, y, TX(t), 0, f); }
void sternchen(u32 *o, int x, int y, int voll) { zeichen(o, x, y, voll ? Z_STERN1 : Z_STERN0, 0x808080); }
void sterngross(u32 *o, int mx, int my, int voll, int gr) { sprite(o, mx - gr / 2, my - gr / 2, gr, gr, voll ? 0 : 24, 214, 24, 24, PALA(PA_ZEICHEN), 0x808080, -1, VS_Z); }
static void pfeil(u32 *o, int x, int y, int links) { int w = 10; u32 *p = frei; p[1] = 0x2c808080; int a = links ? 58 : 48, b = links ? 48 : 58; p[2] = XY(x, y); p[3] = UV(a, 214, PALA(PA_ZEICHEN)); p[4] = XY(x + w, y); p[5] = UV(b, 214, VS_Z); p[6] = XY(x, y + 15); p[7] = UV(a, 229, 0); p[8] = XY(x + w, y + 15); p[9] = UV(b, 229, 0); ein(o, p, 9); frei += 10; }

static void titel(u32 *o) {
    mittig(o, 160, 190, TX(T_TITEL_START), 0, uhr % 40 < 24 ? 0xb0b0b0 : 0x606060); mittig(o, 160, 220, TX(T_TITEL_LEER), 0, 0x787078); { int b = breite(TX(T_TITEL_START), 0); platte(o, 150 - b / 2, 186, b + 20, 17); b = breite(TX(T_TITEL_LEER), 0); platte(o, 152 - b / 2, 216, b + 16, 17); }
    schriftzug(o, 32, 6, 0x808080);
}
/* Erster Start ohne Spielstand: Jede Sprache steht in ihrer eigenen */
KALT void frage(u32 *o) {
    static const char S[2] = {(char)Z_STRICH, 0}; const char *a = TEXTE[0][T_OPT_SPRACHE], *b = TEXTE[1][T_OPT_SPRACHE]; int w = breite(a, 0) + 17 + breite(b, 0), x = 160 - w / 2; schreibe(o, x, 82, a, 0, 0xa0ffff); schreibe(o, x + breite(a, 0) + 5, 82, S, 0, MATT); schreibe(o, x + w - breite(b, 0), 82, b, 0, 0xa0ffff);
    for (u32 i = 0; i < 2; i++) { const char *t = TEXTE[i][T_OPT_SPRACHE_WERT]; int y = 102 + (int)i * 28, an = i == punkt_nr; gross(o, 160, y, t, !an, an ? 0x808080 : 0x606468); if (an) pfeil(o, 160 - gross_breite(t) / 2 - 18 + (int)(bild_nr / 6 % 3), y + 3, 0); }
    mittig(o, 160, 164, FRAGE_OK, 0, WEISS); platte(o, 60, 74, 200, 106);
}
static void menue(u32 *o) {
    static const u8 t[6] = {T_MENUE_SPIELEN, T_MENUE_SCHADEN, T_MENUE_ZWEI, T_MENUE_INNEN, T_MENUE_FREI, T_MENUE_OPTIONEN}; int schub = uhr < 10 ? (int)(10 - uhr) * 12 : 0; schriftzug(o, 32, 6, 0x808080);
    for (u32 i = 0; i < 6; i++) { int y = 88 + (int)i * 24, an = i == punkt_nr; gross(o, 160, y + schub, TX(t[i]), !an, an ? 0x808080 : 0x606468); if (an) pfeil(o, 160 - gross_breite(TX(t[i])) / 2 - 18 + (int)(bild_nr / 6 % 3), y + 3 + schub, 0); }
    platte(o, 24, 82 + schub, 272, 150);
}
static void optionen(u32 *o) {
    static const u8 t[O_ANZAHL] = {T_OPT_SPRACHE, T_OPT_MUSIK, T_OPT_TON, T_OPT_BLITZE, T_OPT_WACKELN, T_OPT_RUETTLER, T_OPT_REGIE, T_WORT_ZURUECK};
    gross(o, 160, 22, TX(T_MENUE_OPTIONEN), 0, 0x808080);
    for (u32 i = 0; i < O_ANZAHL; i++) { int y = 58 + (int)i * 18 + (i == O_ZURUECK ? 4 : 0), an = i == punkt_nr; u32 f = an ? 0xa8a8a8 : 0x686868; if (an) { pfeil(o, 58, y - 3, 0); } schreibe(o, 76, y, TX(t[i]), 0, f); if (i == O_ZURUECK) continue; const char *w = i == O_SPRACHE ? TX(T_OPT_SPRACHE_WERT) : TX(wahl_an[i] ? T_WORT_AN : T_WORT_AUS); schreibe(o, 252 - breite(w, 0), y, w, 0, i == O_SPRACHE ? f : wahl_an[i] ? (an ? 0x80ffa0 : 0x50a068) : (an ? 0x7070ff : 0x5050a8)); }
    platte(o, 40, 50, 240, 154); knopf_wort(o, 212, 212, ZUEND, T_WORT_ZURUECK, 0x808080);
}
static u32 sterne_alle(void) { u32 n = 0; for (int i = 0; i < SPIEL_LV; i++) n += (sterne_[i] & 1) + (sterne_[i] >> 1 & 1) + (sterne_[i] >> 2 & 1); return n; }
static void wahl(u32 *o) {
    const LvLevel *l = haus_level((int)level_wahl); int nr = (int)level_wahl - 1; int i;
    if (modus == M_ZWEI) { mittig(o, 160, 12, TX(T_MENUE_ZWEI), 0, 0x707070); gross(o, 160, 24, TX(T_L1_NAME + nr * 3), 0, 0x808080); platte(o, 0, 6, 320, 44); pfeil(o, 14 - (int)(bild_nr / 6 % 3), 108, 1); pfeil(o, 296 + (int)(bild_nr / 6 % 3), 108, 0); mittig(o, 160, 166, TX(T_ZW_KOPF), 0, 0xa0ffff); for (i = 0; i < 3; i++) mittig(o, 160, 180 + i * 12, TX(T_ZW_REGEL1 + i), 0, 0x909090); platte(o, 16, 161, 288, 56); knopf_wort(o, 24, 224, TUN, T_MENUE_SPIELEN, 0x909090); knopf_wort(o, 212, 224, ZUEND, T_WORT_ZURUECK, 0x909090); platte(o, 16, 221, 288, 16); return; }
    if (modus == M_INNEN) { mittig(o, 160, 12, TX(T_MENUE_INNEN), 0, 0x707070); gross(o, 160, 24, TX(T_IN_K0_NAME + ((int)level_wahl - 15) * 2), 0, 0x808080); platte(o, 0, 6, 320, 44); stempel(o, 206, 76, TX(T_WAHL_LEER)); pfeil(o, 14 - (int)(bild_nr / 6 % 3), 108, 1); pfeil(o, 296 + (int)(bild_nr / 6 % 3), 108, 0); innen_wahl_malen(o, 168); platte(o, 10, 166, 300, 50); knopf_wort(o, 24, 224, TUN, T_MENUE_SPIELEN, 0x909090); knopf_wort(o, 212, 224, ZUEND, T_WORT_ZURUECK, 0x909090); platte(o, 16, 221, 288, 16); return; }
    if (modus == M_SCHADEN) { mittig(o, 160, 12, TX(T_MENUE_SCHADEN), 0, 0x707070); gross(o, 160, 24, TX(T_SH_K0_NAME + ((int)level_wahl - 13) * 2), 0, 0x808080); platte(o, 0, 6, 320, 44); stempel(o, 206, 76, TX(T_WAHL_LEER)); pfeil(o, 14 - (int)(bild_nr / 6 % 3), 108, 1); pfeil(o, 296 + (int)(bild_nr / 6 % 3), 108, 0); schaden_wahl_malen(o, 168); platte(o, 10, 166, 300, 50); knopf_wort(o, 24, 224, TUN, T_MENUE_SPIELEN, 0x909090); knopf_wort(o, 212, 224, ZUEND, T_WORT_ZURUECK, 0x909090); platte(o, 16, 221, 288, 16); return; }
    mittig(o, 160, 12, TX(frei_spiel ? T_FREI_KOPF : T_WAHL_KOPF), 0, 0x707070); gross(o, 160, 24, TX(T_L1_NAME + nr * 3), 0, 0x808080); platte(o, 0, 6, 320, 44);
    stempel(o, 206, 76, TX(T_WAHL_LEER));
    pfeil(o, 14 - (int)(bild_nr / 6 % 3), 108, 1); pfeil(o, 296 + (int)(bild_nr / 6 % 3), 108, 0);
    for (i = 0; i < SPIEL_LV; i++) { int x = 160 - SPIEL_LV * 11 / 2 + i * 11 + 2; kasten(o, x, 164, 7, 5, i == nr ? 0x50c0ff : sterne_[i] & 1 ? 0x508050 : 0x604850); }
    if (!frei_spiel) {
        mittig(o, 160, 176, TX(T_L1_SATZ + nr * 3), 0, 0xa0a0a0); schreibe(o, 30, 192, TX(T_WAHL_ZIEL), l->ziel, 0x808080); schreibe(o, 30, 204, TX(T_WAHL_SPARSAM), l->sparsam, 0x808080);
        for (i = 0; i < 3; i++) sterngross(o, 196 + i * 28, 201, sterne_[nr] >> i & 1, 24); if (bestwert[nr]) { schreibe(o, 272, 197, ZEHN, bestwert[nr], 0x70c0e0); }
        platte(o, 16, 170, 288, 48); }
    knopf_wort(o, 24, 224, TUN, T_MENUE_SPIELEN, 0x909090); knopf_wort(o, 212, 224, ZUEND, T_WORT_ZURUECK, 0x909090); if (!frei_spiel) mittig(o, 160, 224, ALLE, sterne_alle(), 0x70c0e0); platte(o, 16, 221, 288, 16);
}
static void auftakt(u32 *o) {                /* erst blinkt das Haus, dann was heil bleiben soll (ENTWURF 1) */
    int nr = (int)level_wahl - 1; u32 u = uhr; gross(o, 160, 20, TX(T_L1_NAME + nr * 3), 0, 0x808080); const LvLevel *l = haus_level((int)level_wahl); if (!frei_spiel) mittig(o, 160, 46, TX(T_WAHL_ZIEL), l->ziel, 0xa0a0a0); platte(o, 0, 12, 320, frei_spiel ? 34 : 48);
    if (u >= 6 && u < 28) { int s = (int)(u - 6) * 256 / 22; s = s < 128 ? s * 2 : (255 - s) * 2; rahmen_malen(0, s, 0x50c8ff); } else if (u >= 28) { int s = (int)(u - 28) % 16; s = 255 - s * 14; for (int k = 1; k < kasten_n; k++) rahmen_malen(k, s, 0x3838ff); }
}
/* --- im Spiel --- */
static void lastlegende(u32 *o, int y) {     /* y: Oberkante */
    static const u32 f[3] = {0x50a048, 0x34b8d8, 0x3838ff}; static const u8 t[3] = {T_LAST_GRUEN, T_LAST_GELB, T_LAST_ROT}; schreibe(o, 12, y + 4, TX(T_LAST_KOPF), 0, WEISS); for (int i = 0; i < 3; i++) { kasten(o, 12, y + 17 + i * 12, 10, 8, i == 2 && bild_nr % 30 < 10 ? 0x2020a0 : f[i]); schreibe(o, 27, y + 16 + i * 12, TX(t[i]), 0, WEISS); } platte(o, 6, y, 84, 54);
}
static void im_spiel(u32 *o) {
    const LvLevel *l = haus_level((int)level_wahl); int voll = !regie_an(), wertung = !frei_spiel && l; static const u8 na[3] = {T_HUD_HAMMER, T_HUD_KANONE, T_HUD_LADUNG};
    /* rechts oben: gefallener Anteil, Marke am Ziel, Stern */
    { int b = breite(TX(T_HUD_GEFALLEN), gefallen), da = wertung && gefallen >= l->ziel; schreibe(o, 312 - b, 8, TX(T_HUD_GEFALLEN), gefallen, da ? 0x60e8ff : WEISS); if (wertung) { int x0 = 200, w = 112, m = x0 + w * l->ziel / 100, v = (int)balken * w / 1600; sternchen(o, m - 5, 27, da); kasten(o, m, 18, 1, 10, 0xffffff); kasten(o, x0, 20, v < w ? v : w, 5, da ? 0x40c8ff : 0x4080e0); kasten(o, x0 - 1, 19, w + 2, 7, 0x282028); }
      if (nachbar_weg) { static const char MINUS[2] = {(char)Z_ZAHL, 0}; int y = wertung ? 40 : 20; schreibe(o, 300, y, MINUS, nachbar_weg, ROT); zeichen(o, 286, y, Z_HAUS, 0x4060ff); } }
    if (meld_rest) { int t = (int)meld_text, b = breite(TX(t), 0); mittig(o, 160, 62, TX(t), 0, t == T_MEL_NACHBAR || t == T_MEL_BAND ? ROT : 0xa0a0a0); platte(o, 160 - b / 2 - 8, 58, b + 16, 17); }
    if (!voll) return; static int rechts;
    if (wertung) { int gut = kosten + (u32)(lad_n > 0 && zuend < 0 ? lad_n * LV_K_LADUNG : 0) <= l->sparsam; u32 k = kosten; sternchen(o, 10, 7, gut); int x = 26; schreibe(o, x, 8, TX(T_HUD_KOSTEN), k, gut ? WEISS : 0x5070ff); x += breite(TX(T_HUD_KOSTEN), k); schreibe(o, x, 8, VON, l->sparsam, MATT); }
    if (lastsicht) lastlegende(o, 34);
    /* unten: Werkzeuge mit Rest, das gewaehlte hell */
    { static int re; int breit = 26 + (frei_spiel ? 34 : 48) * (werkzeug_da(0) + werkzeug_da(1) + werkzeug_da(2)); if (zy > 176 && zx < breit + 30) re = 1; else if (zy > 176 && zx > 290 - breit) re = 0; rechts = re;
      { int z = 36 + breite(TX(na[werkzeug]), 0) + (werkzeug == LADUNG ? 22 + breite(TX(T_HUD_STUFE), zuendstufe) : 0) + (frei_spiel ? breite(TX(T_HUD_UNBEGRENZT), 0) + 6 : 0); if (breit < z) breit = z; if (breit < 172) breit = 172; }     /* die obere Zeile kann laenger sein als die Werkzeuge */
      int l0 = re ? 316 - breit : 0, x = l0 + 26; zeichen(o, l0 + 9, 214, Z_WERKZEUG, 0x808080);     /* steht das Kreuz an der Tafel, wechselt sie die Seite */
      for (int w = 0; w < 3; w++) { if (!werkzeug_da(w)) continue; int an = (int)werkzeug == w, leer = !frei_spiel && vorrat[w] <= 0; tafel(o, x, 206, 24, 24, (u32)w * 24, 54, PA_WERKZEUG, VS_Z, leer ? 0x303030 : an ? 0x909090 : 0x505050); if (!frei_spiel) schreibe(o, x + 25, 216, ZEHN, (u32)(vorrat[w] > 0 ? vorrat[w] : 0), leer ? 0x4040a0 : an ? 0xb0b0b0 : MATT); if (an) { kasten(o, x - 2, 231, frei_spiel ? 28 : 42, 2, 0x50c0ff); } x += frei_spiel ? 34 : 48; }
      int ty = 194; schreibe(o, l0 + 26, ty, TX(na[werkzeug]), 0, WEISS); int q = l0 + 26 + breite(TX(na[werkzeug]), 0) + 10; if (werkzeug == LADUNG) { zeichen(o, q, ty, Z_STUFE, 0x808080); schreibe(o, q + 14, ty, TX(T_HUD_STUFE), zuendstufe, 0xa0ffff); q += 14 + breite(TX(T_HUD_STUFE), zuendstufe) + 8; } if (frei_spiel) { schreibe(o, q, ty, TX(T_HUD_UNBEGRENZT), 0, MATT); q += breite(TX(T_HUD_UNBEGRENZT), 0) + 6; } platte(o, l0 + 4, 190, (q > x ? q : x) - l0, 46); }
    if (hinweis_text != KEIN_TEXT) { int t = (int)hinweis_text, b = breite(TX(t), 0), r = 312, y = rechts ? 174 : 221, puls = bild_nr % 40 < 20; schreibe(o, r - b, y, TX(t), 0, puls ? 0xb0b0b0 : 0x808080); platte(o, r - b - 6, y - 4, b + 12, 17); }
    if (start_halten > 5) { kasten(o, 130, 120, (int)start_halten * 4, 4, 0x50c0ff); kasten(o, 129, 119, 62, 6, 0x181018); }
}
static void pause(u32 *o) {
    u8 l[6]; int n = pause_liste(l); static const u8 hi[8] = {T_IN_H1, T_IN_H2, T_IN_H3, T_IN_H4, T_SH_ZUENDEN, T_HILF_WERKZEUG, T_IN_H5, T_MEL_NEUSTART}, hs[8] = {T_SH_LEGEN, T_SH_ZUENDEN, T_SH_SEITE, T_SH_DREHEN, T_SH_WEG, T_HILF_NEIGEN, T_HILF_LAST, T_MEL_NEUSTART}, hz[7] = {T_HILF_TUN, T_HILF_WERKZEUG, T_HILF_LAST, T_HILF_DREHEN, T_HILF_NEIGEN, T_ZW_NACHBAR, T_ZW_KOPF}, h[12] = {T_HILF_TUN, T_HILF_HALTEN, T_HILF_LEGEN, T_HILF_ZUENDEN, T_HILF_WERKZEUG, T_HILF_STUFE, T_HILF_LAST, T_HILF_DREHEN, T_HILF_ZURUECK, T_HILF_NEIGEN, T_MEL_NEUSTART, T_HILF_BAND};
    gross(o, 160, 14, TX(T_PAUSE_KOPF), 0, 0x808080);
    if (tipp_an) { mittig(o, 160, 78, TX(T_L1_TIPP + (int)(level_wahl - 1) * 3), 0, 0xa0ffff); mittig(o, 160, 56, TX(T_PAUSE_TIPP), 0, 0x808080); platte(o, 36, 48, 248, 48); }
    else { for (int i = 0; i < n; i++) { int an = i == (int)punkt_nr, y = 46 + i * 16; mittig(o, 160, y, TX(l[i]), 0, an ? 0xc0c0c0 : 0x686868); if (an) pfeil(o, 160 - breite(TX(l[i]), 0) / 2 - 16, y - 3, 0); } platte(o, 76, 40, 168, n * 16 + 6); }
    for (int i = 0; i < (modus == M_ZWEI ? 7 : modus ? 8 : 12); i++) schreibe(o, i & 1 ? 166 : 14, 140 + i / 2 * 14, TX(modus == M_SCHADEN ? hs[i] : modus == M_INNEN ? hi[i] : modus ? hz[i] : h[i]), 0, 0x8c8c8c); platte(o, 6, 134, 308, 88); dunkel(o, 0, 0, 320, 240, 0x202020);
}
static void ergebnis(u32 *o) {
    static const u8 g[3] = {T_ERG_GESCHAFFT, T_ERG_STEHT, T_ERG_NACHBAR}, s[3] = {T_ERG_GEFALLEN, T_ERG_SPARSAM, T_ERG_HEIL}; const LvLevel *l = haus_level((int)level_wahl); int nr = (int)level_wahl - 1, tief = uhr < 8 ? (int)(8 - uhr) * 10 : 0;
    gross(o, 160, 30 - tief, TX(g[erg_grund]), !erg_gewonnen, 0x808080);
    for (u32 i = 0; i < 3; i++) { int x = 74 + (int)i * 86, da = erg_sterne >> i & 1 && uhr >= 18 + 12 * i, gr = 24; if (da && uhr < 26 + 12 * i) gr = 24 + (int)(26 + 12 * i - uhr) * 4; sterngross(o, x, 74 - tief, da, gr); mittig(o, x, 90 - tief, TX(i == 2 && band_ab && !nachbar_weg ? T_ERG_BAND : s[i]), 0, da ? 0xa0a0a0 : 0x606060); }
    if (nachbar_weg && uhr >= 42) { int b = 13 + breite(ZEHN, nachbar_weg), x = 246 - b / 2; zeichen(o, x, 102 - tief, Z_HAUS, 0x4060ff); schreibe(o, x + 14, 102 - tief, ZEHN, nachbar_weg, ROT); }     /* darum fehlt der dritte Stern */
    schreibe(o, 40, 108 - tief, TX(T_HUD_GEFALLEN), gefallen, 0x909090); schreibe(o, 160, 108 - tief, TX(T_WAHL_ZIEL), l->ziel, 0x707070); schreibe(o, 40, 120 - tief, TX(T_HUD_KOSTEN), kosten, 0x909090); schreibe(o, 160, 120 - tief, TX(T_WAHL_SPARSAM), l->sparsam, 0x707070);
    if (erg_gewonnen) { schreibe(o, 40, 134 - tief, TX(T_ERG_PUNKTE), erg_punkte, 0x70d0ff); schreibe(o, 160, 134 - tief, TX(T_ERG_BESTWERT), bestwert[nr], 0x707070); if (level_wahl == SPIEL_LV) mittig(o, 160, 146 - tief, TX(T_ERG_ALLE), sterne_alle(), 0xa0ffff); }
    else if (fehlversuche[nr] >= 2) { if (tipp_an) mittig(o, 160, 134 - tief, TX(T_L1_TIPP + nr * 3), 0, 0xa0ffff); else { static const char S[2] = {Z_START, 0}; int b = breite(S, 0) + 6, w = b + breite(TX(T_PAUSE_TIPP), 0); schreibe(o, 160 - w / 2, 134 - tief, S, 0, 0x808080); schreibe(o, 160 - w / 2 + b, 134 - tief, TX(T_PAUSE_TIPP), 0, 0xa0ffff); } }
    platte(o, 20, 24 - tief, 280, erg_gewonnen && level_wahl == SPIEL_LV ? 134 : 124);
    if (erg_gewonnen && uhr > 50 && karte_zustand != KARTE_DA) { static const u8 kt[5] = {T_KARTE_KEINE, 0, T_KARTE_GUT, T_KARTE_VOLL, T_KARTE_FEHLER}; const char *q = TX(kt[karte_zustand]); int w = breite(q, 0); schreibe(o, 160 - w / 2, 200, q, 0, 0x707070); platte(o, 154 - w / 2, 196, w + 12, 15); }
    const u8 k[3] = {T_ERG_NOCHMAL, erg_offen && !erg_gewonnen ? T_ERG_OFFEN : T_ERG_WEITER, T_ERG_ANSEHEN}; static const u16 kx[3] = {58, 156, 256}; for (int i = 0; i < 3; i++) mittig(o, kx[i] - (k[i] == T_ERG_OFFEN ? 7 : 0), 220, TX(k[i]), 0, 0x909090); platte(o, 6, 214, 308, 20);
}
static void ansehen(u32 *o) { mittig(o, 80, 222, TX(T_ERG_NOCHMAL), 0, 0x808080); mittig(o, 240, 222, TX(T_HILF_DREHEN), 0, 0x808080); }
void NI oben_bild(u32 *o) {
    switch (zustand) { case Z_TITEL: titel(o); if (lastsicht) lastlegende(o, 118); break; case Z_MENUE: menue(o); break; case Z_OPTIONEN: optionen(o); break; case Z_WAHL: wahl(o); break; case Z_AUFTAKT: auftakt(o); break; case Z_SPIEL: im_spiel(o); break; case Z_PAUSE: pause(o); break; case Z_ERGEBNIS: ergebnis(o); break; case Z_ANSEHEN: ansehen(o); break; case Z_SH_PLAN: case Z_SH_LAUF: case Z_SH_ENDE: schaden_malen(o); break; case Z_ZW_SPIEL: case Z_ZW_RUNDE: duell_malen(o); break; case Z_IN_GEHEN: case Z_IN_FALL: case Z_IN_ENDE: innen_malen(o); break; default: break; }
}
