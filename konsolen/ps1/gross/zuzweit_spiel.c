/* Zu zweit: wer das Haus umwirft, gewinnt. Regeln und Zaehlung in erweiterung/inhalt/zuzweit/zuzweit.c, hier Ablauf und Bild.
   Haeuser 1, 2 und 4, Ziel 50 %, hoechstens 60 Zuege, je Runde zwei Kanonen und eine Ladung fuer jeden. Zwei Siege gewinnen, es beginnt immer der andere. */
#include "welt.h"
#include "level.h"
#include "klang.h"
#include "modi.h"
#include "pad.h"
#include "bilder.h"
#include "zuzweit.h"
enum { ZIEL = 50, ZUEGE = 60, KANONEN = 2, LADUNGEN = 1, WEISS = 0x909090, MATT = 0x686868, ROT = 0x4048ff }; static const u32 FARBE[3] = {0xffa050, 0x4060ff, 0xa0a0a0};      /* Spieler 1 blau, Spieler 2 rot */
volatile Zuzweit zz; volatile u32 zw_siege[2], zw_runde; static u8 beginnt; static int tafel_t, nach_, zwei_da; static u32 pad2;
#define Z ((Zuzweit *)&zz)
u32 duell_taste(u32 eins) { u32 z = pad_zwei(); zwei_da = z != ~0u; pad2 = zwei_da ? z : 0; if (zustand != Z_ZW_SPIEL) return eins | pad2; return zz.dran && zwei_da ? pad2 | (eins & P_START) : eins | (pad2 & P_START); }
static void vorrat_zeigen(void) { vorrat[HAMMER] = 99; vorrat[KANONE] = zz.vorrat[zz.dran][ZZ_KANONE]; vorrat[LADUNG] = zz.vorrat[zz.dran][ZZ_LADUNG]; if (vorrat[werkzeug] <= 0) werkzeug = HAMMER; }
void duell_los(int neu) {                    /* neu: erste Runde einer Partie */
    if (neu) { zw_siege[0] = zw_siege[1] = 0; zw_runde = 0; beginnt = (u8)(bild_nr & 1); } zw_runde++; neu_laden((int)level_wahl); zz_start(Z, beginnt, ZIEL, ZUEGE, KANONEN, LADUNGEN); beginnt ^= 1;
    werkzeug = HAMMER; vorrat_zeigen(); tafel_t = 60; nach_ = 0; meld_rest = 0; balken = 0; start_halten = 0; klang_still(); klang_musik(MUSIK_PLANUNG); wechsel(Z_ZW_SPIEL);
}
static void handeln(int art) { if (!zz_zug(Z, (zz8)art, KY(ziel))) return; spiel_duell_tun(art); tafel_t = 0; }
void duell_schritt(u32 ta, u32 ne) {
    if (zustand == Z_ZW_SPIEL) { if (ta & P_START && !start_zu) { start_halten++; } else if (!(ta & P_START)) { int kurz = start_halten > 0; start_halten = 0; start_zu = 0; if (kurz) { okton(); pause_her = Z_ZW_SPIEL; wechsel(Z_PAUSE); eingefroren = 1; klang_feuer(0); return; } }
        if (tafel_t) tafel_t--; int bereit = zz.phase == ZZ_WAHL && tafel_t < 30; if (spiel_duell_zielen(ta, ne, bereit)) { int art = (int)werkzeug; if (art == HAMMER && KY(ziel) >= ZZ_HOCH) { meldung(T_ZW_HOCH); klang(TON_MENUE_WAHL, 110, zx, -7); } else if (greifbar(ziel)) handeln(art); }
        else if (bereit && ne & P_KREUZ && !regie_an()) meldung(ziel ? T_ZW_NACHBAR : T_MEL_ZUWEIT);
        spiel_duell_bild(); int vorher = zz.letzter, m = tafel_t >= 30 ? ZZ_NICHTS : zz_takt(Z, (zz8)gefallen, (zz8)spiel_ruht(), 1); (void)vorher;
        if (m == ZZ_WECHSEL) { vorrat_zeigen(); tafel_t = 60; regie_aus(16); klang(TON_MENUE_OK, 120, 160, zz.dran ? -3 : 4); if (gefallen < ZIEL && zz.gefallen > 15) meldung(T_ZW_HAELT); }
        else if (m == ZZ_ZWANG) { meldung(T_ZW_ZWANG); werkzeug = HAMMER; if (spiel_duell_not()) handeln(HAMMER); }
        else if (m == ZZ_SIEG) { zw_siege[zz.sieger]++; nach_ = 1; klang(TON_STERN, 127, 160, 7); }
        else if (m == ZZ_REMIS) { nach_ = 1; }
        if (nach_ && ++nach_ > 75) { nach_ = 0; regie_aus(30); klang_musik(MUSIK_GEWONNEN); wechsel(Z_ZW_RUNDE); } return; }
    kamera_tasten(ta); spiel_weiter(1); int aus = zw_siege[0] >= 2 || zw_siege[1] >= 2 || zw_runde >= 5; if (uhr < 20) return; if (ne & (P_KREUZ | P_START)) { okton(); start_zu = 1; duell_los(aus); } else if (ne & P_KREIS) { okton(); zur_wahl(); }
}
static void siege(u32 *o, int x, int y, u32 n) { for (u32 i = 0; i < 2; i++) sternchen(o, x + (int)i * 13, y, n > i); }
static void name(u32 *o, int x, int y, int wer) { schreibe(o, x, y, TX(T_ZW_SPIELER), (u32)wer + 1, FARBE[wer]); }
void duell_malen(u32 *o) {
    int dran = zz.dran; static const u8 na[3] = {T_HUD_HAMMER, T_HUD_KANONE, T_HUD_LADUNG};
    if (zustand == Z_ZW_RUNDE) {
        int aus = zw_siege[0] >= 2 || zw_siege[1] >= 2 || zw_runde >= 5, s = zz.sieger == ZZ_NIEMAND ? 2 : zz.sieger, tief = uhr < 8 ? (int)(8 - uhr) * 10 : 0; if (aus) s = zw_siege[0] == zw_siege[1] ? 2 : zw_siege[1] > zw_siege[0];
        if (s == 2) gross(o, 160, 40 - tief, TX(T_ZW_REMIS), 1, 0x808080); else { char t[24]; const char *q = TX(T_ZW_SPIELER); int i = 0; for (; q[i] && i < 20; i++) t[i] = (u8)q[i] == Z_ZAHL ? (char)(Z_NULL + s + 1) : q[i]; t[i] = 0; gross(o, 160, 36 - tief, t, !s, 0x808080); mittig(o, 160, 66 - tief, TX(aus ? T_ZW_PARTIE : T_ZW_RUNDE), zw_runde, FARBE[s]); }
        name(o, 64, 88 - tief, 0); siege(o, 76, 101 - tief, zw_siege[0]); name(o, 196, 88 - tief, 1); siege(o, 208, 101 - tief, zw_siege[1]); mittig(o, 160, 120 - tief, TX(T_ZW_STAND), zz.zug + 1u, MATT); platte(o, 30, 28 - tief, 260, 108);
        mittig(o, 84, 221, TX(aus ? T_ZW_REVANCHE : T_ZW_WEITER), 0, 0xa0a0a0); mittig(o, 236, 221, TX(T_ZW_HAUS), 0, WEISS); platte(o, 6, 215, 308, 20); return; }
    /* oben: beide Spieler mit Siegen, dazwischen der Einsturzbalken */
    for (int i = 0; i < 2; i++) { int x = i ? 252 : 8; name(o, x, 7, i); siege(o, x + 4, 18, zw_siege[i]); if (dran == i && zz.phase != ZZ_ENDE) kasten(o, x, 30, 60, 2, bild_nr & 16 || zz.phase == ZZ_WIRKT ? FARBE[i] : 0x404040); platte(o, x - 4, 3, 68, 30); }
    { int w = 150, v = (int)balken * w / 1600; kasten(o, 85 + w / 2, 15, 1, 11, 0xffffff); kasten(o, 85, 17, v < w ? v : w, 7, v * 2 > w ? 0x3838ff : v * 3 > w ? 0x40a0ff : 0x50c060); kasten(o, 84, 16, w + 2, 9, 0x282028); mittig(o, 160, 5, TX(T_HUD_GEFALLEN), gefallen, WEISS); }
    if (zz.phase == ZZ_WAHL && tafel_t < 30) { u32 rest = (u32)(ZZ_BEDENK - zz.takt) / 30; if (rest < 11) { char t[3] = {(char)(Z_NULL + rest / 10), (char)(Z_NULL + rest % 10), 0}; gross(o, 160, 34, rest > 9 ? t : t + 1, 0, zz.takt % 30 < 15 ? 0x808080 : 0x505050); } else mittig(o, 160, 30, TX(T_ZW_ZEIT), rest, MATT); }
    if (meld_rest) { int t = (int)meld_text, b = breite(TX(t), 0); mittig(o, 160, 62, TX(t), 0, t == T_ZW_HAELT ? 0xa0ffff : ROT); platte(o, 152 - b / 2, 58, b + 16, 17); }
    if (zz.phase == ZZ_WIRKT && !regie_an() && bild_nr & 16) mittig(o, 160, 221, TX(T_ZW_WIRKT), 0, WEISS);
    if (tafel_t) { char t[24]; const char *q = TX(T_ZW_SPIELER); int i = 0, x = 160 + (tafel_t > 52 ? (tafel_t - 52) * 30 : tafel_t < 8 ? (tafel_t - 8) * 30 : 0) * (dran ? 1 : -1); for (; q[i] && i < 20; i++) t[i] = (u8)q[i] == Z_ZAHL ? (char)(Z_NULL + dran + 1) : q[i]; t[i] = 0; gross(o, x, 92, t, !dran, 0x808080); mittig(o, x, 118, TX(T_ZW_DRAN), 0, FARBE[dran]); dunkel(o, 0, 86, 320, 46, 0x303030); }
    if (zz.phase != ZZ_WAHL || regie_an()) return;
    for (int w = 0; w < 3; w++) { int x = 10 + w * 46, an = (int)werkzeug == w, n = w ? zz.vorrat[dran][w] : 1; tafel(o, x, 206, 24, 24, (u32)w * 24, 54, PA_WERKZEUG, VS_Z, n ? an ? 0x909090 : 0x505050 : 0x202020); static const char EINS[2] = {(char)Z_ZAHL, 0}; if (w) schreibe(o, x + 25, 216, EINS, (u32)n, an ? 0xb0b0b0 : MATT); if (an) kasten(o, x - 2, 231, 40, 2, FARBE[dran]); }
    schreibe(o, 10, 194, TX(na[werkzeug]), 0, WEISS); platte(o, 4, 190, 144, 46); { int b = breite(TX(T_ZW_REGEL), 0); schreibe(o, 312 - b, 221, TX(T_ZW_REGEL), 0, MATT); platte(o, 306 - b, 217, b + 12, 17); }
}
