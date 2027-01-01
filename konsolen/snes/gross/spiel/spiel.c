/* SA-1: Ablauf eines Takts (zwei Bilder). Kern rechnet, Spiel setzt um, Bildmodul schlaegt nach. */
#include "welt.h"
uint16_t takt, level; static uint16_t last_h, last_an, klar;      /* klar: die Nachbarn sind ausgeblendet */
/* Rechenbudget des Kerns in AE. Gemessen im Spiel, siehe LIESMICH.md: 650 AE sind im Mittel rund 50.000 SA-1-Takte, die 90-%-Marke liegt bei 120.000 */
#define BUDGET_RUHE   650
#define BUDGET_STURZ  320
static void sehen(void) { if (klar) strahlen_ohne(); else strahlen(); }
/* Solange die Lastansicht an ist und alles steht, sieht und zielt man durch die Nachbarn hindurch */
static void durchblick(void) {
  uint16_t n = X_TASTE & 0x0010 && modus != MO_SCHAU && !bewegt() && (klar || X_RUHT);
  if (n != klar) { klar = n; ereignisse(); sehen(); alles_neu(); }
}
static void lastansicht(void) {
  uint16_t i, alt = last_an;
  if (X_TASTE & 0x0010) {
    if (!alt) { last_an = alt = 3; last_h = 0; }        /* erst alle Lagen einfaerben, drei je Takt, dann umschalten: auf einmal reicht ein Takt nicht */
    if (alt == 3) { for (i = 0; i < 3 && last_h < 8; i++) k_lastbild(last_h++); if (last_h == 8) { last_an = 1; last_h = 0; X_ANSICHT = 1; D_LV = 1; alles_neu(); } }
    else { k_lastbild(last_h); last_h = last_h + 1 & 7; }
  } else if (alt == 1) { last_an = 2; D_LV = 0; licht_neu(); alles_neu(); }
  else if (alt == 3) last_an = 0;
  else if (alt == 2 && D_QT == D_QH) { last_an = 0; X_ANSICHT = 0; }       /* erst die Kacheln, dann die Farben */
}
static void karten_frei(void) { while (X_KARTEN != X_GO) ; }              /* Karten sind unterwegs: noch nicht anfassen */
void bild_neu(void) { karten_frei(); if (!last_an) licht_neu(); sehen(); alles_neu(); nachschlagen(1728); if (last_an) { uint16_t i; for (i = 0; i < 8; i++) k_lastbild(i); } }
static void laden(void) {
  extern uint16_t k_an, k_bau; uint16_t v;
  level = X_LEVEL - 1; karten_frei(); welt_laden(level); k_an = k_bau = 0; X_FELD = 0; last_an = klar = 0; X_ANSICHT = 0;
  D_TIEF = 255; D_GRAV = 12; D_ZL = 0; D_QH = 0; D_LV = 0;
  v = kopf[K_DREH]; blick_setzen(v);
  strahlen(); alles_neu(); nachschlagen(1728);
  BRIEF.haus = level; k_laden(); X_STEHT = X_VOLL = BRIEF.steht;
  regeln_neu(); werkzeug_neu(); klang_neu(); X_RUHT = 0; X_NEU = 0;
}
static void befehl(uint16_t b) {
  uint16_t i;
  if (b == B_LADEN) laden();
  else if (b == B_KNALL) { X_EINGRIFFE = 1; sprengen(vor(1 << 8 | 8 << 4 | 3)); sprengen(vor(1 << 8 | 8 << 4 | 7)); }      /* Titel: zwei Ladungen an die vorderen Pfeiler von Haus 1 */
  else if (b == B_AUFTAKT1 || b == B_AUFTAKT2) { auftakt(b == B_AUFTAKT1 ? 1 : 2); X_ANSICHT = 1; D_LV = 1; karten_frei(); alles_neu(); nachschlagen(1728); }
  else if (b == B_AUFTAKT0) { for (i = 0; i < 10; i++) k_lastbild_aus(i); D_LV = 0; karten_frei(); alles_neu(); nachschlagen(1728); X_ANSICHT = 0; }
}
void sa1_spiel(void) {
  uint16_t n, neu_da;
  while (!X_LEVEL)
    ;
  laden(); X_BEREIT = 4711;
  for (;;) {
    while (X_GO == X_FERTIG)
      ;
    takt++;
    if (X_BEFEHL) { befehl(X_BEFEHL); karten_frei(); X_BEFEHL = 0; X_FERTIG = X_GO; continue; }
    bedienen(); feuer_takt(); lastansicht(); durchblick();
    k_takt(k_an || fl_n ? BUDGET_STURZ : BUDGET_RUHE); kern_lesen();
    X_STEHT = BRIEF.steht; X_BODEN = BRIEF.boden; X_RUHT = BRIEF.ruht && !fl_n && !k_an && !k_bau;
    neu_da = stueck_schritt();
    if (fl_n) {
      if (k_an && takt & 1) landungen();                /* Fallen und Landen wechseln sich ab, solange das grosse Stueck Zeit braucht */
      else { fallen(); if (!k_an) landungen(); spalten_neu(); }
      stoesse_abgeben();
    } else stoesse_abgeben();
    ereignisse();
    stueck_bau(); ereignisse(); regeln_takt(); klang_takt();
    karten_frei();
    n = k_an && fl_n ? 200 : k_an || fl_n || last_an ? 420 : 160; if (D_QT != D_QH && n < 300) n = 300; if (neu_da) n = 900;
    nachschlagen(n);
    X_FERTIG = X_GO;
  }
}
