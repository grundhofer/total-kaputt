/* Vom Ereignis zum Klang, nach spiel/ton/ton_regeln.h. Eigene Fassung, weil der SA-1 Tabellen nur fern lesen darf und nichts vorbelegt ist.
   Klaenge gehen durch den Ereignisring an die Haupt-CPU; gespielt wird dort. */
#include "welt.h"
#include "ton.h"
enum { TR_HOLZ, TR_STAHL, TR_MAUER, TR_VORBOTEN };
static uint16_t v_wunsch[TR_VORBOTEN], v_zelle[TR_VORBOTEN], v_stufe[TR_VORBOTEN], v_pause[TR_VORBOTEN];
static uint16_t bruch[5], fuge, auf[3], riesel, spreng, wucht, folge, stille, knarrt_n;      /* knarrt_n: so oft schon nur aus Last geknarrt, seit sich zuletzt etwas tat */
static const __far int16_t hoehe[8] = {0, -2, 1, -1, 2, -3, 0, 1};
static const __far uint8_t erster[TR_VORBOTEN] = {TON_KNARREN_1, TON_AECHZEN_1, TON_KNISTERN_1};
static const __far uint8_t pause[12] = {20, 34, 58, 0, 34, 52, 86, 0, 10, 22, 38, 0};
static const __far uint8_t brueche[5] = {TON_KEIN, TON_BRUCH_ZIEGEL, TON_BRUCH_HOLZ, TON_BRUCH_BETON, TON_BRUCH_GLAS};
static int16_t naechste(void) { return hoehe[folge++ & 7]; }
static uint16_t leiser(uint16_t l) { return wucht ? ((l << 2) + l) >> 3 : l; }
void klang_neu(void) {
  uint16_t i; for (i = 0; i < TR_VORBOTEN; i++) v_wunsch[i] = v_stufe[i] = v_pause[i] = auf[i] = 0;
  for (i = 0; i < 5; i++) bruch[i] = 0;
  fuge = riesel = spreng = wucht = stille = knarrt_n = 0;
}
void klang(uint16_t nr, uint16_t laut, uint16_t c, int16_t stufe) {
  int16_t s = (bx(c) + 8) >> 4; if (s < 0) s = 0; if (s > 15) s = 15; stille = 0;
  melde(E_TON, (int16_t)(laut << 8 | nr), s, (uint16_t)stufe);
}
static void vorbote(uint16_t s, uint16_t staerke, uint16_t c) {
  uint16_t i = s == ST_HOLZ ? TR_HOLZ : s == ST_BETON ? TR_STAHL : TR_MAUER;
  if (s == ST_LEER || staerke <= v_wunsch[i]) return;
  v_wunsch[i] = staerke; v_zelle[i] = c;
}
void klang_ereignis(uint16_t art, uint16_t c, uint16_t wert) {
  uint16_t s = kernstoff(c);
  if (art == ST_E_KNARREN) vorbote(s, 1, c);
  else if (art == ST_E_RISS) { uint16_t r = WELT[c] >> 5 & 3; vorbote(s, r ? r : 1, c); }
  else if (art == ST_E_BRUCH) { if (fuge || !s || bruch[s]) return; fuge = 3; klang(brueche[s], leiser(80), c, naechste()); }
  else if (art == ST_E_ZERSTOERT && wert && wert < 5) { if (bruch[wert]) return; bruch[wert] = 4; klang(brueche[wert], leiser(127), c, naechste()); }
}
void klang_sprengung(uint16_t c) {
  if (spreng > 26) return;                              /* geht im Knall davor unter; zwei gleiche zugleich uebersteuern */
  if (spreng) klang(TON_KNALL_NAH, 60, c, naechste()); else { klang(TON_KNALL_LANG, 127, 0x77, 0); klang(TON_KNALL_NAH, 70, c, 3); }
  spreng = 30; wucht = 15;
}
void klang_aufprall(uint16_t bloecke, uint16_t tempo, uint16_t c) {
  uint16_t g = bloecke > 20 ? 2 : bloecke > 3 ? 1 : 0, laut = tempo >= 128 ? 127 : 48 + (tempo >> 1) + (tempo >> 3);
  if (tempo < 16) return;
  if (g == 1 && k_an == 1) laut = ((laut << 2) + laut) >> 3;      /* das grosse Stueck ist noch in der Luft: sein Aufprall soll der lauteste sein */
  if (g == 2 && bloecke <= 60) laut -= laut >> 3;
  if (!auf[g]) { auf[g] = g == 2 ? 8 : 3 + g; klang(TON_AUFPRALL_KLEIN + g, bloecke > 60 ? 127 : leiser(laut), c, bloecke > 60 ? -3 : naechste()); if (g == 2) wucht = 20; }
  if (bloecke > 8 && !riesel) { riesel = 12; klang(TON_RIESELN, leiser(((laut << 1) + laut) >> 2), c, naechste()); }
}
uint16_t knall_da(void) { return spreng; }
/* Stille fuellen, solange das angeschlagene Haus steht: der am staerksten belastete Block meldet sich, je naeher am Bruch, desto oefter und lauter. Kein Zufall, wer hinhoert, weiss, wie knapp es ist.
   Ruht das Haus, werden die Pausen mit der Zeit laenger, aber nie ueber 2,4 s. Unter halber Last rieselt nur leise Putz (Totenstille beim Planen klingt wie ein Fehler); ob noch etwas kommt, sagt dann die Meldung aus regeln_takt() */
static void nur_last(void) {
  uint16_t l = BRIEF.voll_l, c = BRIEF.voll_c, s, w, n;
  stille++; if (!BRIEF.ruht) knarrt_n = 0; else if (l > 127) l = 127;      /* genau an der Grenze, aber es haelt */
  n = l > 127 ? 14 : l > 63 ? 40 + ((128 - l) << 1) + (knarrt_n << 3) : 60; if (n > 72) n = 72;
  if (stille < n) return;
  if (knarrt_n < 20) knarrt_n++;
  s = kernstoff(c); if (!s) c = 4 << 8 | 0x55; if (l < 64 || !s) { klang(TON_RIESELN, 48, c, naechste()); if (s) melde(E_RIESEL, bx(c), by(c), boden_y(c) + 4); return; }
  if (l < 96) klang(TON_RIESELN, l, c, naechste()); else { w = s == ST_HOLZ ? 0 : s == ST_BETON ? 1 : 2; klang(erster[w] + (l > 127 ? 1 : 0), l > 127 ? 110 : 40 + (l >> 1), c, naechste()); }
  melde(E_RIESEL, bx(c), by(c), boden_y(c) + 4); if (l > 107) melde(E_STAUB, bx(c), by(c), 26 + (l >> 4)); if (l > 127) melde(E_WACKEL, 1, 0, 0);
}
void klang_takt(void) {
  uint16_t i;
  for (i = 0; i < TR_VORBOTEN; i++) {
    uint16_t w = v_wunsch[i], l = 127;
    if (v_pause[i]) v_pause[i]--; else v_stufe[i] = 0;
    v_wunsch[i] = 0; if (w <= v_stufe[i]) continue;
    v_stufe[i] = w; v_pause[i] = pause[(i << 2) + w - 1];
    if (w == 3 && (v_stufe[0] == 3) + (v_stufe[1] == 3) + (v_stufe[2] == 3) > 1) l = 96;
    klang(erster[i] + w - 1, leiser(l), v_zelle[i], naechste());
  }
  for (i = 0; i < 5; i++) if (bruch[i]) bruch[i]--;
  for (i = 0; i < 3; i++) if (auf[i]) auf[i]--;
  if (fuge) fuge--; if (riesel) riesel--; if (spreng) spreng--; if (wucht) wucht--;
  if (X_EINGRIFFE && !X_ERGEBNIS && !k_an) nur_last();
}
