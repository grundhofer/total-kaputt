/* Schadensmodus, zu zweit, Stuetzen, Seil. Das Haus faellt auch hier nur durch den Kern. */
#include "welt.h"
#include "ton.h"
#define DING(i, n) (kopf[K_DINGE + 1 + ((i) << 3) + ((i) << 2) + (n)])
#define DING16(i, n) ((uint16_t)DING(i, n) | (uint16_t)DING(i, (n) + 1) << 8)
static const __far int16_t raus[4] = {-1, 1, 16, -16};      /* Schritt im Bildgitter (Blick 0) in Richtung x-, x+, z-, z+ */

/* ---- Schaden: jede Zelle zaehlt einmal, egal ob sie zerspringt oder abstuerzt. c wie im Bild */
static uint16_t ding_bei(uint16_t c) {                  /* c in Blick 0 */
  int16_t x = (int16_t)(c & 15) - 1, z = 10 - (int16_t)(c >> 4 & 15), y = (int16_t)(c >> 8); uint16_t i;
  for (i = 0; i < SP.dinge; i++) if (x >= (int8_t)DING(i, 1) && x <= (int8_t)DING(i, 2) && y >= DING(i, 3) && y <= DING(i, 4) && z >= (int8_t)DING(i, 5) && z <= (int8_t)DING(i, 6)) return i;
  return 0xffff;
}
static void tank_an(uint16_t c, uint16_t t) { uint16_t i; for (i = 0; i < TANKS; i++) if (!SP.tank_t[i]) { SP.tank_t[i] = t; SP.tank_c[i] = c; return; } }
static uint16_t geschuetzt(uint16_t c) {                /* Teile des Hauses, die stehen bleiben muessen (Level mit K_SCHUTZ) */
  int16_t x = (int16_t)(c & 15) - 1, z = 10 - (int16_t)(c >> 4 & 15); uint16_t i, y = c >> 8, p = K_SCHUTZ + 1;
  for (i = kopf[K_SCHUTZ]; i; i--, p += 6) if (x >= kopf[p] && x <= kopf[p + 1] && y >= kopf[p + 2] && y <= kopf[p + 3] && z >= kopf[p + 4] && z <= kopf[p + 5]) return 1;
  return 0;
}
uint16_t im_schutz(uint16_t c) { return kopf[K_SCHUTZ] && geschuetzt(zur(c)); }
void verloren(uint16_t c) {
  uint16_t i, b, art; if (modus != MO_SCHADEN && !kopf[K_SCHUTZ]) return;
  c = zur(c); if (c >= 2560) return; b = (uint16_t)1 << (c & 7); if (SP.weg[c >> 3] & b) return; SP.weg[c >> 3] |= (uint8_t)b;
  if (modus != MO_SCHADEN) { if (geschuetzt(c)) nb_weg++; return; }
  i = ding_bei(c); if (i == 0xffff || SP.fort[i] >= SP.da[i]) return;
  art = DING(i, 0); SP.fort[i]++;
  if (art == D_SACHE || art == D_WAGEN) { if (SP.ganz[i]) return; SP.fort[i] = SP.da[i]; }
  else { SP.geld_je[i] += DING(i, 7); SP.geld += DING(i, 7); if (art == D_TANK && !SP.ganz[i]) tank_an(c, 12); }
  if (SP.ganz[i]) return;
  if (art < D_SACHE && (uint16_t)mul16((s16)SP.fort[i], 10) < (uint16_t)mul16((s16)SP.da[i], 7)) return;
  SP.ganz[i] = 1; b = DING16(i, 8); SP.geld_je[i] += b; SP.geld += b; SP.zuletzt = i + 1;      /* 70 % weg: Totalschaden */
  if (art == D_WAGEN) tank_an(c, 12);
}
static uint16_t masse_ding(uint16_t i) {                /* Bloecke am Anfang */
  uint16_t n = 0, y, c; int16_t x, z;
  for (y = DING(i, 3); y <= DING(i, 4); y++) for (z = (int8_t)DING(i, 5); z <= (int8_t)DING(i, 6); z++) for (x = (int8_t)DING(i, 1); x <= (int8_t)DING(i, 2); x++) {
    if (x < 0 || x > 14 || z > 9 || z < -5) continue; c = y << 8 | (uint16_t)(10 - z) << 4 | (uint16_t)(x + 1);
    if (ding_bei(c) == i) { uint8_t w = WELT[vor(c)]; if (w && w != 255 && (IST_KERN(w & 31) || IST_NACHBAR(w & 31))) n++; } }
  return n;
}
static void dinge_zeigen(void) {                        /* fuer Preisschilder und Rechnung: x, y, verloren, voller Preis, Text, Art */
  uint16_t i; volatile __far uint16_t *p = (volatile __far uint16_t *)DING_ADR;
  for (i = 0; i < SP.dinge; i++, p += 8) {
    uint16_t c = vor((uint16_t)DING(i, 4) << 8 | (uint16_t)(10 - (((int8_t)DING(i, 5) + (int8_t)DING(i, 6)) >> 1)) << 4 | (uint16_t)((((int8_t)DING(i, 1) + (int8_t)DING(i, 2)) >> 1) + 1));
    p[0] = (uint16_t)bx(c); p[1] = (uint16_t)by(c); p[2] = SP.geld_je[i]; p[3] = (uint16_t)mul16((s16)SP.da[i], DING(i, 0) == D_SACHE || DING(i, 0) == D_WAGEN ? 0 : DING(i, 7)) + DING16(i, 8); p[4] = DING(i, 10); p[5] = DING(i, 0);
  }
  X_DINGE = SP.dinge; X_GELD = SP.geld; X_DING = SP.zuletzt; X_DBLICK = blick;      /* zuletzt: die Haupt-CPU liest mitten im Takt mit und darf keine alten Orte und Betraege sehen */
}
uint16_t sp_darf_laden(uint16_t c) { uint16_t i; if (modus != MO_SCHADEN) return 1; i = ding_bei(zur(c)); return i != 0xffff && DING(i, 0) == D_ZIEL; }
uint16_t sp_offen(void) { uint16_t i; for (i = 0; i < TANKS; i++) if (SP.tank_t[i]) return 1; return 0; }
/* Gleiche Ladungen, gleicher Betrag: gezuendet wird nur aus der Ruhe, dann immer im selben Blick, mit denselben Zaehlern und derselben Zufallsfolge. Danach haengt alles nur noch vom Takt ab, nie von der Bildzeit */
void sp_los(void) {
  uint16_t i, j, t;
  for (i = 1; i < lad_n; i++) for (j = i; j && (lad_s[j] < lad_s[j - 1] || (lad_s[j] == lad_s[j - 1] && lad_c[j] < lad_c[j - 1])); j--) { t = lad_c[j]; lad_c[j] = lad_c[j - 1]; lad_c[j - 1] = t; t = lad_s[j]; lad_s[j] = lad_s[j - 1]; lad_s[j - 1] = t; }
  ereignisse(); if (blick != kopf[K_DREH]) { blick_setzen(kopf[K_DREH]); bild_neu(); }
  zufall_neu(); takt = 0; k_ordnen(); SP.los = 1; SP.ruhe = 0;
}
static void schaden_takt(void) {
  uint16_t i, r = lad_radius;
  for (i = 0; i < TANKS; i++) if (SP.tank_t[i] && !--SP.tank_t[i]) { lad_radius = 9; explodiert = 1; sprengen(vor(SP.tank_c[i])); explodiert = 0; lad_radius = r; }
  dinge_zeigen();
  if (!SP.los || X_ERGEBNIS) return;
  if (!X_RUHT || BRIEF.stand || BRIEF.ae_n || zuend_da || br_n || sp_offen()) SP.ruhe = 0; else if (++SP.ruhe == 60) X_ERGEBNIS = 1;
}

/* ---- Zu zweit: Regeln in zuzweit.c. Hier nur, was sie mit dem Haus verbindet */
static void zweit_zeigen(void) { zz8 *v = SP.zz.vorrat[SP.zz.dran]; X_DRAN = SP.zz.dran; X_PHASE = SP.zz.phase; X_ZUG = SP.zz.zug; X_BEDENK = SP.zz.phase == ZZ_WAHL ? ZZ_BEDENK - SP.zz.takt : 0; vorrat[0] = 999; vorrat[1] = v[1]; vorrat[2] = v[2]; X_HAMMER = 999; X_KANONE = v[1]; X_LADUNG = v[2]; }
uint16_t zweit_darf(uint16_t art, uint16_t c) {
  if (SP.zz.phase != ZZ_WAHL) return 0;
  if (c == 0xffff) { melde(E_MELDUNG, M_NICHTS, 0, 0); return 0; }
  if (!im_haus(c)) { melde(E_MELDUNG, M_NICHTHIER, 0, 0); return 0; }
  if (zz_darf(&SP.zz, (zz8)art, (zz8)(c >> 8))) return 1;
  melde(E_MELDUNG, art ? M_LEER : M_ZUHOCH, 0, 0); return 0;
}
void zweit_zug(uint16_t art, uint16_t c) { zz_zug(&SP.zz, (zz8)art, (zz8)(c >> 8)); X_EINGRIFFE = X_EINGRIFFE + 1; }
static uint16_t irgendwo(void) {                        /* Bedenkzeit um und das Kreuz steht im Leeren: der vorderste Block in Lage 1 oder darunter */
  uint16_t h, c; for (h = 0x100; ; h = 0) { for (c = h | 0xff; c > h; c--) if (im_haus(c)) return c; if (!h) return 0xffff; }
}
static void zweit_takt(void) {
  uint16_t w = BRIEF.masse_voll - BRIEF.masse, p = 0, m; if (BRIEF.masse > BRIEF.masse_voll) w = 0;
  if (X_ERGEBNIS) return;
  if (SP.zz.phase == ZZ_ENDE) {                         /* gewonnen ist sofort, gezeigt wird es, wenn alles liegt */
    if (X_RUHT && !BRIEF.stand && !zuend_da && !br_n) SP.ruhe += 4; if (++SP.ruhe >= 240) X_ERGEBNIS = SP.zz.sieger == ZZ_NIEMAND ? 2 : 1;
    return;
  }
  p = (uint16_t)div16((s16)(w > 3200 ? 3200 : w), (uint16_t)(BRIEF.masse_voll / 100)); if (p > 100) p = 100;
  if (BRIEF.stand) p = SP.zz.gefallen;                  /* der Kern gibt gerade ein Stueck ab: die Masse stimmt erst danach wieder */
  m = zz_takt(&SP.zz, (zz8)p, X_RUHT && !zuend_da && !kugel_zeit && !br_n && !BRIEF.stand, BRIEF.steht != 0);
  if (m == ZZ_ZWANG) { uint16_t c = X_ZIELT; if (c == 0xffff || !im_haus(c) || c >= 0x400) c = irgendwo(); if (c != 0xffff) { zweit_zug(ZZ_HAMMER, c); hammerschlag(c, ST_ZP, 60); melde(E_MELDUNG, M_ZWANG, 0, 0); } }
  else if (m == ZZ_SIEG || m == ZZ_REMIS) { X_SIEGER = SP.zz.sieger; SP.ruhe = 0; }
  else if (m == ZZ_WECHSEL) klang(TON_PIEP, 110, 0x77, SP.zz.dran ? 5 : 0);
  X_ZITTER = BRIEF.voll_l; zweit_zeigen();
}

/* ---- Stuetze: eine Saeule aus Stahlbloecken vom Boden (oder vom naechsten festen Block) bis unter die Stelle, auf die man zeigt. Im Kern ein eigener Stoff, der nur druecken kann */
void stuetze(uint16_t c) {
  uint16_t u, n = 0;
  if (c == 0xffff || !im_haus(c)) { melde(E_MELDUNG, c == 0xffff ? M_NICHTS : M_NICHTHIER, 0, 0); return; }
  if ((WELT[c] & 31) == STUETZE) {                      /* noch einmal darauf: wieder wegnehmen, die ganze Saeule */
    merken(); while (c >= 256 && (WELT[c - 256] & 31) == STUETZE) c -= 256;
    for (; (WELT[c] & 31) == STUETZE && !LOSE_(WELT[c]); c += 256) { k_entfernen(c); setze_ev(c, 0); }
    if (vorrat[3] != 999) vorrat[3]++; if (X_KOSTEN >= 3 && !X_ZUENDUNGEN) X_KOSTEN = X_KOSTEN - 3; klang(TON_LADUNG, 110, c, -4); return;
  }
  for (u = c; u >= 256 && WELT[u - 256]; u -= 256) if (LOSE_(WELT[u - 256])) return;      /* unterster Block dieser Saeule */
  if (u < 256) { melde(E_MELDUNG, M_KEINPLATZ, 0, 0); return; }
  if (!vorrat[3]) { melde(E_MELDUNG, M_LEER, 0, 0); return; }
  merken(); if (vorrat[3] != 999) vorrat[3]--; X_KOSTEN = X_KOSTEN + 3;
  for (c = u - 256; ; c -= 256) { if (WELT[c]) break; k_setzen(c, ST_STAHL); setze_ev(c, STUETZE); melde(E_RIESEL, bx(c), by(c), boden_y(c)); if (++n > 7 || c < 256) break; }
  klang(TON_LADUNG, 127, u, -6); klang(TON_HAMMER_BETON, 100, u, 4);
}

/* ---- Seil mit Winde: haengt an einer Wand und zieht schraeg nach unten vom Haus weg. Im Kern ist es die senkrechte Haelfte des Zugs (Auflast); reisst das Stueck mit dem Haken ab, gibt das Seil die Kipprichtung vor */
void seil_zeigen(void) {
  uint16_t c = SP.seil_c, h, v, n; int16_t x, d, a;
  if (c == 0xffff) { X_SEILX = 0; return; }
  h = c >> 8; n = h + 2; x = (int16_t)(c & 15); d = (int16_t)(c >> 4 & 15); a = raus[SP.seil_r];
  { uint16_t e = vor(c); X_SEILX = (uint16_t)bx(e); X_SEILY = (uint16_t)by(e); }
  for (; n; n--) { if (a == 1 || a == -1) x += a; else d += a >> 4; }
  for (v = blick; v; v--) { int16_t t = x; x = d; d = 16 - t; }      /* Blick 0 -> Bild */
  X_WINDEX = (uint16_t)(128 + ((x - d) << 3)); X_WINDEY = (uint16_t)(72 + ((x + d) << 2) + 4);
}
void seil_neu(void) { if (SP.seil_c != 0xffff) k_seil(vor(SP.seil_c), SP.seil_r); else k_seil(0xffff, 0); seil_zeigen(); }
void seil(uint16_t c, uint16_t r) {                     /* r: Richtung in den Block hinein, gezogen wird andersherum */
  if (c == 0xffff || !im_haus(c)) { melde(E_MELDUNG, c == 0xffff ? M_NICHTS : M_NICHTHIER, 0, 0); return; }
  if (SP.seil_c != 0xffff && vor(SP.seil_c) == c) { merken(); SP.seil_c = 0xffff; if (vorrat[4] != 999) vorrat[4]++; if (X_KOSTEN >= 3 && !X_ZUENDUNGEN) X_KOSTEN = X_KOSTEN - 3; seil_neu(); klang(TON_LADUNG, 100, c, -3); return; }
  if (r > ST_ZP) { melde(E_MELDUNG, M_WAND, 0, 0); return; }
  if (!vorrat[4]) { melde(E_MELDUNG, M_LEER, 0, 0); return; }
  merken(); if (vorrat[4] != 999) vorrat[4]--; else if (SP.seil_c != 0xffff) SP.seil_c = 0xffff;
  X_KOSTEN = X_KOSTEN + 3; SP.seil_c = zur(c); SP.seil_r = r ^ 1; seil_neu(); klang(TON_LADUNG, 127, c, 4); klang(TON_AECHZEN_1, 100, c, 3);
}

/* ---- Anfang und Takt */
void sp_neu(void) {
  uint16_t i; uint8_t *p = (uint8_t *)&SP; for (i = 0; i < sizeof(Spielart); i++) p[i] = 0;
  SP.seil_c = 0xffff; explodiert = 0; X_GELD = X_DINGE = X_DING = X_DRAN = X_PHASE = X_ZUG = X_BEDENK = X_SEILX = X_ZITTER = 0; X_SIEGER = ZZ_NIEMAND; k_seil(0xffff, 0);
  if (modus == MO_ZWEIT) { zz_start(&SP.zz, (zz8)X_BEGINNT, 50, 60, 2, level == 0 || level == 3 ? 0 : 1); gegeben[0] = gegeben[1] = 1; gegeben[2] = SP.zz.vorrat[0][2]; X_ZIEL = 50;      /* Haus 1 und 4 fielen durch eine einzige Ladung: da gewaenne immer der Erste [gerechnet, pruefung/nachbau/zuzweit.py] */ zweit_zeigen(); }
  if (modus != MO_SCHADEN) return;
  SP.dinge = kopf[K_DINGE]; if (SP.dinge > DINGE) SP.dinge = DINGE;
  for (i = 0; i < SP.dinge; i++) SP.da[i] = masse_ding(i);
  dinge_zeigen();
}
void sp_takt(void) {
  if (modus == MO_ZWEIT) zweit_takt(); else if (modus == MO_SCHADEN) schaden_takt();
  if (SP.seil_c != 0xffff && !im_haus(vor(SP.seil_c))) { SP.seil_c = 0xffff; k_seil(0xffff, 0); X_SEILX = 0; }      /* der Haken ist ausgerissen oder das Stueck ist unterwegs */
}
