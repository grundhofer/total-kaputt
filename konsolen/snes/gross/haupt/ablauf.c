/* Ablauf: Titel, Menue, Optionen, Levelwahl, Auftakt, Partie, Pause, Ergebnis. Jede Funktion ruft bild() und kehrt zurueck, wenn sie fertig ist. */
#pragma clang section text="wcode"
#include "haupt.h"
#define ANZAHL LEVEL_ZAHL
#define KARTEN (SZENEN - LEVEL_ZAHL)                    /* Schadenskarten */
enum { R_NOCHMAL, R_WEITER, R_WAHL };
static __far uint16_t fehl[ANZAHL], sterne[ANZAHL], punkte[ANZAHL], schaden_best[KARTEN], siege[2];      /* im fernen Speicher: der nahe ist voll */
static uint16_t haus, frei, art, gelernt, hilfe_t, hilfe_alt; static uint16_t platz_zweit, platz_schaden;      /* frei: ohne Wertung */
static const __far uint8_t ZWEIT[5] = {0, 1, 3, 5, 9};   /* Haeuser zu zweit: keine erste Handlung wirft sie um [gerechnet, pruefung/nachbau/zuzweit.py] */

/* ---- Merken: im BW-RAM ab $40:FF00, bleibt mit Batterie erhalten. Zwei Plaetze zu 128 Byte, abwechselnd beschrieben: faellt der Strom beim Schreiben aus, gilt der andere noch.
   Worte: Pruefsumme, Kennung, Zaehler, Optionen, Sterne, Punkte, bester Schaden je Karte, Siege zu zweit. Aeltere Fassungen hatten einen Platz ohne Kennung: Pruefsumme, Optionen, Sterne, Punkte fuer 12 oder 8 Haeuser */
#define M16(i) (*(volatile __far uint16_t *)(MERK_ADR + ((uint32_t)(i) << 1)))
#define KENNUNG 0x4702
#define SATZ_WORTE (4 + 2 * ANZAHL + KARTEN + 2)
static uint16_t merk_nr;                                /* Zaehler des letzten gueltigen Platzes, 0 = keiner */
static uint16_t summe(uint16_t ab, uint16_t n, uint16_t s) { while (n--) s = (s << 1 | s >> 15) ^ M16(ab++); return s; }
static void sichern(void) {
  uint16_t i, p, o = sprache | o_musik << 1 | o_ton << 2 | o_blitze << 3 | o_wackeln << 4; if (!++merk_nr) merk_nr = 2;
  p = merk_nr & 1 ? 64 : 0; M16(p) = 0; M16(p + 1) = 0; /* erst ungueltig, die Pruefsumme kommt zuletzt */ M16(p + 2) = merk_nr; M16(p + 3) = o;
  for (i = 0; i < ANZAHL; i++) { M16(p + 4 + i) = sterne[i]; M16(p + 4 + ANZAHL + i) = punkte[i]; }
  for (i = 0; i < KARTEN; i++) M16(p + 4 + 2 * ANZAHL + i) = schaden_best[i];
  M16(p + 4 + 2 * ANZAHL + KARTEN) = siege[0]; M16(p + 5 + 2 * ANZAHL + KARTEN) = siege[1];
  M16(p + 1) = KENNUNG; M16(p) = summe(p + 1, SATZ_WORTE - 1, 0x6b2d);
}
static uint16_t gueltig(uint16_t p) { return M16(p + 1) == KENNUNG && M16(p) == summe(p + 1, SATZ_WORTE - 1, 0x6b2d); }
static void lies(uint16_t o, uint16_t ab, uint16_t n) { /* n Haeuser: erst alle Sterne, dann alle Punkte */
  uint16_t i; sprache = o & 1; o_musik = o >> 1 & 1; o_ton = o >> 2 & 1; o_blitze = o >> 3 & 1; o_wackeln = o >> 4 & 1;
  for (i = 0; i < n; i++) { sterne[i] = M16(ab + i) & 7; punkte[i] = M16(ab + n + i); }
}
static uint16_t holen(void) {                           /* 0 = kein gueltiger Stand */
  uint16_t a = gueltig(0), b = gueltig(64), i;
  if (a || b) {
    uint16_t p = !b || (a && (int16_t)(M16(2) - M16(66)) > 0) ? 0 : 64;
    merk_nr = M16(p + 2); lies(M16(p + 3), p + 4, ANZAHL);
    for (i = 0; i < KARTEN; i++) schaden_best[i] = M16(p + 4 + 2 * ANZAHL + i);
    siege[0] = M16(p + 4 + 2 * ANZAHL + KARTEN); siege[1] = M16(p + 5 + 2 * ANZAHL + KARTEN);
    return 1;
  }
  for (i = 12; i > 7; i -= 4) if (M16(0) == summe(1, 1 + (i << 1), 0x5a17)) { lies(M16(1), 2, i); return 1; }      /* alter Stand: bleibt stehen, bis der zweite neue Platz geschrieben ist */
  return 0;
}
/* ---- Kleinkram */
static void warte(uint16_t n) { while (n--) bild(); }
static void befehl(uint16_t b) { halt = 0; X_BEFEHL = b; while (X_BEFEHL) bild(); }
static void klick(uint16_t nr) { if (o_ton) ton_spiele((uint8_t)nr, 127, 8, 0); }
static void musik(uint16_t stueck) { if (o_musik) ton_musik((uint8_t)stueck, 200); }
static uint16_t vorab;                                  /* Tasten, die waehrend des Ladens kamen */
static void lade(uint16_t modus) {
  steuern = zeig = zusatz = 0; X_LEVEL = haus + 1; X_MODUS = modus;
  if (kleid_laden(haus)) { uint16_t i; halt = 0; X_BEFEHL = B_LADEN; while (X_BEFEHL) { helligkeit = 0; bild(); vorab |= neu_t; } for (i = 0; i < 3; i++) { helligkeit = 0; bild(); vorab |= neu_t; } }      /* neue Kacheln: dunkel, bis auch die Karten neu sind, dann blendet bild() auf */
  else befehl(B_LADEN);
  alles_weg(); requisiten();
  { uint16_t c = X_STARTZ, s = (c & 15) + (c >> 4 & 15); X_MX = 124 + ((c & 15) << 3) - ((c >> 4 & 15) << 3); X_MY = 76 + (s << 2) - (c >> 8 << 3); }
}
static void sterne_malen(uint16_t z, uint16_t s, uint16_t w, uint16_t n) { uint16_t i; for (i = 0; i < 3; i++) { uint16_t v = i < n && w >> i & 1; kachel(z, s++, (v ? Z_STERN : Z_STERN_LEER) | (v ? GELB : WEISS)); kachel(z, s++, ((v ? Z_STERN : Z_STERN_LEER) + 1) | (v ? GELB : WEISS)); if (n < 9) s++; } }
/* Auswahl: Eintraege ab Zeile z alle zwei Zeilen. Rueckgabe Nummer oder KEIN bei Y. werte malt, was rechts steht */
static uint16_t auswahl(const __far uint8_t *t, uint16_t n, uint16_t z, uint16_t s, uint16_t wo, uint16_t zurueck) {
  uint16_t i, alt = KEIN;
  for (;;) {
    for (i = 0; i < n; i++) if (alt == KEIN || i == alt || i == wo) { uint16_t y = z + (i << 1), f = i == wo ? GELB : WEISS; zeile_leer(y); text(y, s, t[i], 0, f); if (i == wo) kachel(y, s - 2, Z_PFEIL_R | GELB); }
    alt = wo; text_fertig();
    for (;;) {
      bild();
      if (neu_t & T_JOY_RUNTER) { wo = wo + 1 == n ? 0 : wo + 1; break; }
      if (neu_t & T_JOY_HOCH) { wo = wo ? wo - 1 : n - 1; break; }
      if (neu_t & (T_JOY_B | T_JOY_A | T_JOY_START)) { klick(TON_MENUE_OK); return wo; }
      if (zurueck && neu_t & T_JOY_Y) { klick(TON_MENUE_WAHL); return KEIN; }
    }
    klick(TON_MENUE_WAHL);
  }
}
static void tasten_zeile(uint16_t zurueck) { zeile_leer(25); if (zurueck) { text(25, 3, T_SNES_WAEHLEN, 0, WEISS); text(25, 18, T_SNES_ZURUECK, 0, WEISS); } else text(25, MITTE, T_SNES_WAEHLEN, 0, WEISS); }

static void satz(uint16_t z, uint16_t s) { text(z, MITTE, T_L1_NAME + haus + (haus << 1) + 1, 0, s); if (haus == 5) text(z + 2, MITTE, T_SNES_SATZ6, 0, s); }      /* der Satz zu Haus 6 braucht zwei Zeilen */
static void flaeche(uint16_t von, uint16_t bis) { for (; von <= bis; von++) kachel(von, 0, 0); }      /* zusammenhaengendes dunkles Band statt einzelner Streifen */

/* ---- Titel: das echte Haus 1. Beim Druck auf Start zuenden zwei echte Ladungen, den Rest macht die Statik */
static void schriftzug(int16_t y, uint16_t t) {         /* t: Bilder seit dem Knall, die Teile fallen verschieden schnell */
  static const __far uint8_t zug[7] = {5, 9, 3, 7, 10, 4, 8}; uint16_t i;
  for (i = 0; i < 7; i++) { int16_t v = y + (int16_t)((uint16_t)(t * t) * zug[i] >> 5); if (v > 200) weg(104 + i); else sprite(104 + i, 16 + (i << 5), v, 0x3e00 | (i & 4) << 4 | (i & 3) << 2); }
}
static void titel(void) {
  uint16_t t = 0;
  haus = 0; lade(2); auf_quelle = A_LOGO; auf_ziel = 0x4000; auf_n = 4096; while (auf_n) bild();
  schriftzug(6, 0); text(24, MITTE, T_TITEL_LEER, 0, WEISS); flaeche(25, 25); band = 1; text_fertig();
  warte(20); ton_tasten = 0; ton_start();                               /* laedt 2,3 s lang, das Bild steht dabei schon */
  musik(MUSIK_TITEL);
  if (!(ton_tasten & (T_JOY_START | T_JOY_A | T_JOY_B))) for (;; t++) {      /* wer schon beim Laden gedrueckt hat, muss nicht noch einmal */
    if (!(t & 31)) { zeilen_aus(21, 21); if (!(t & 32)) text(21, MITTE, T_TITEL_START, 0, GELB); text_fertig(); }
    if (t == 420) t = 0;
    zusatz = t > 240 && t < 350 ? T_JOY_R : 0;          /* alle paar Sekunden die Lastansicht */
    bild(); if (neu_t & (T_JOY_START | T_JOY_A | T_JOY_B)) break;
  }
  zusatz = 0; zeilen_aus(0, 25); band = 0; text_fertig(); if (o_musik) ton_musik_aus(12);
  wackel = 40; blitz = 0; for (t = 0; t < 14; t++) { schriftzug(6, t); bild(); }
  X_BEFEHL = B_KNALL; for (; t < 60; t++) { schriftzug(6, t); bild(); }
  for (t = 0; t < 7; t++) weg(104 + t);
  for (t = 0; t < 100; t++) { bild(); if (neu_t & (T_JOY_START | T_JOY_A | T_JOY_B)) break; }      /* ein zweiter Druck holt das Menue gleich */
  musik(MUSIK_TITEL);
}

/* ---- Sprachfrage: nur ohne gueltigen Stand, vor dem Titel, darum noch ohne Ton (der laedt erst dort). Beide Namen stehen immer in ihrer eigenen Sprache, die Knopfzeile in der gewaehlten */
static __far uint16_t gefragt;                          /* liest nur der Pruefstand */
static void frage(void) {
  uint16_t i, w;
  gefragt = 1; haus = 0; dunkel = 1; lade(2);
  for (;;) {
    text(7, MITTE, T_SNES_FRAGE, 0, WEISS); w = sprache;
    for (i = 0; i < 2; i++) { uint16_t z = 11 + (i << 1) + i; zeile_leer(z); sprache = i; text(z, 13, T_OPT_SPRACHE_WERT, 0, i == w ? GELB : WEISS); if (i == w) kachel(z, 11, Z_PFEIL_R | GELB); }
    sprache = w; tasten_zeile(0); text_fertig();
    do bild(); while (!(neu_t & (T_JOY_HOCH | T_JOY_RUNTER | T_JOY_LINKS | T_JOY_RECHTS | T_JOY_A | T_JOY_B | T_JOY_START)));
    if (neu_t & (T_JOY_A | T_JOY_B | T_JOY_START)) break;
    sprache ^= 1;
  }
  sichern(); zeilen_aus(0, 25); text_fertig(); dunkel = 0;
}

static void optionen(void) {
  static const __far uint8_t t[6] = {T_OPT_SPRACHE, T_OPT_MUSIK, T_OPT_TON, T_OPT_BLITZE, T_OPT_WACKELN, T_WORT_ZURUECK}; uint16_t i, wo = 0;
  static uint16_t w[5];
  for (;;) {
    w[1] = o_musik; w[2] = o_ton; w[3] = o_blitze; w[4] = o_wackeln;
    zeilen_aus(0, 25); text(3, MITTE, T_MENUE_OPTIONEN, 0, GELB); tasten_zeile(1);
    for (i = 0; i < 6; i++) { uint16_t y = 7 + (i << 1), f = i == wo ? GELB : WEISS; text(y, 6, t[i], 0, f); if (i == wo) kachel(y, 4, Z_PFEIL_R | GELB); if (i < 5) text(y, 20, i ? (w[i] ? T_WORT_AN : T_WORT_AUS) : T_OPT_SPRACHE_WERT, 0, f); }
    text_fertig();
    do bild(); while (!(neu_t & (T_JOY_HOCH | T_JOY_RUNTER | T_JOY_LINKS | T_JOY_RECHTS | T_JOY_A | T_JOY_B | T_JOY_Y | T_JOY_START)));
    if (neu_t & T_JOY_HOCH) wo = wo ? wo - 1 : 5; else if (neu_t & T_JOY_RUNTER) wo = wo == 5 ? 0 : wo + 1;
    else if (neu_t & T_JOY_Y || (wo == 5 && !(neu_t & (T_JOY_LINKS | T_JOY_RECHTS)))) { sichern(); klick(TON_MENUE_OK); return; }
    else if (wo == 0) sprache ^= 1; else if (wo == 1) { o_musik ^= 1; if (o_musik) musik(MUSIK_TITEL); else ton_musik_aus(0); } else if (wo == 2) { o_ton ^= 1; if (!o_ton) ton_alles_aus(); } else if (wo == 3) o_blitze ^= 1; else if (wo == 4) { o_wackeln ^= 1; if (o_wackeln) wackel = 24; }
    klick(TON_MENUE_WAHL);
  }
}

/* ---- Levelwahl: das Haus steht im Bild. 1 = los, 0 = zurueck */
static uint16_t geld(uint16_t z, uint16_t s, uint16_t w, uint16_t f), marke(uint16_t i), marken_bei(uint16_t g);
#define WAHL_TASTEN (T_JOY_LINKS | T_JOY_RECHTS | T_JOY_B | T_JOY_A | T_JOY_START | T_JOY_Y)
static void wahl_name(uint16_t wo) {
  uint16_t q = T_L1_NAME + haus + (haus << 1), b = text_breite(q, 0), s = (32 - b) >> 1, z = wo + 1; zeile_leer(3); text(3, s + 1, q, 0, GELB);
  if (z > 9) { z -= 10; kachel(3, s - 2, (Z_ZIFFER0 + 1) | GELB); } kachel(3, s - 1, (Z_ZIFFER0 + z) | GELB); kachel(3, s - 4, Z_PFEIL_L | WEISS); kachel(3, s + b + 2, Z_PFEIL_R | WEISS);
}
static uint16_t wahl(void) {
  uint16_t n = art == MO_ZWEIT ? 5 : art == MO_SCHADEN ? KARTEN : ANZAHL, wo = art == MO_ZWEIT ? platz_zweit : art == MO_SCHADEN ? platz_schaden : haus, zeilen = 16, erst = 1, t, i;
  vorab = 0; if (wo >= n) wo = 0;
  for (;;) {
    haus = art == MO_ZWEIT ? ZWEIT[wo] : art == MO_SCHADEN ? ANZAHL + wo : wo; platz_zweit = art == MO_ZWEIT ? wo : platz_zweit; platz_schaden = art == MO_SCHADEN ? wo : platz_schaden;
    if (!erst) {                                        /* beim Blaettern steht der Name sofort da; das Haus kommt erst, wenn man kurz verweilt */
      for (i = zeilen; i < 24; i++) zeile_leer(i); wahl_name(wo); text_fertig(); i = 0;
      do { bild(); t = neu_t & WAHL_TASTEN; } while (!t && ++i < 12);
      if (t) goto taste;
      for (i = 11; i < 12; i -= 4) { helligkeit = i; bild(); vorab |= neu_t; }
    }
    dunkel = 0; zeilen_aus(0, 25); text_fertig(); lade(2); band = 1;
    zeilen = art == MO_FREI ? 22 : art == MO_ZWEIT ? 18 : haus == 5 ? 14 : 16; flaeche(0, 4); flaeche(zeilen, 25);
    text(1, MITTE, art == MO_FREI ? T_FREI_KOPF : art == MO_ZWEIT ? T_SNES_ZWEIT : art == MO_SCHADEN ? T_SNES_SCHADEN : T_WAHL_KOPF, 0, WEISS);
    wahl_name(wo);
    if (art == MO_LEVEL) {
      satz(haus == 5 ? 15 : 17, WEISS);
      text(19, 2, T_WAHL_ZIEL, X_ZIEL, WEISS); text(19, 30 - text_breite(T_WAHL_SPARSAM, X_SPARSAM), T_WAHL_SPARSAM, X_SPARSAM, WEISS);
      sterne_malen(21, 2, sterne[haus], 3); if (punkte[haus]) text(21, 30 - text_breite(T_ERG_BESTWERT, punkte[haus]), T_ERG_BESTWERT, punkte[haus], WEISS);
    } else if (art == MO_ZWEIT) {
      text(19, MITTE, T_ZWEI_REGEL, 0, WEISS); text(21, 3, T_ZWEI_SIEGE, 0, WEISS); { uint16_t s = 30 - text_breite(T_ZWEI_ZAHL, siege[1]); text(21, s, T_ZWEI_ZAHL, siege[1], GELB); kachel(21, s - 2, Z_DOPPELT | WEISS); text(21, s - 3 - text_breite(T_ZWEI_ZAHL, siege[0]), T_ZWEI_ZAHL, siege[0], GELB); }
    } else if (art == MO_SCHADEN) {
      uint16_t g = schaden_best[wo]; satz(17, WEISS); text(19, 2, T_SCH_DRITTE, 0, WEISS); geld(19, 30, marke(2), WEISS); sterne_malen(21, 2, marken_bei(g), 3); if (g) geld(21, 30, g, GELB);
    }
    text(23, MITTE, T_WAHL_LEER, 0, GELB); tasten_zeile(1); text_fertig();
    t = vorab & (erst ? T_JOY_LINKS | T_JOY_RECHTS : WAHL_TASTEN); erst = 0; while (!t) { bild(); t = neu_t & WAHL_TASTEN; }
taste: vorab = 0;
    if (t & T_JOY_LINKS) { wo = wo ? wo - 1 : n - 1; klick(TON_MENUE_WAHL); }
    else if (t & T_JOY_RECHTS) { wo = wo == n - 1 ? 0 : wo + 1; klick(TON_MENUE_WAHL); }
    else if (t & T_JOY_Y) { klick(TON_MENUE_WAHL); band = 0; return 0; }
    else { klick(TON_MENUE_OK); band = 0; return 1; }
  }
}

/* ---- Anzeige im Spiel. Nur zeichnen, was sich geaendert hat */
static uint16_t a_werk, a_rest, a_kosten, a_gef, a_stufe, a_last, a_sturz, a_hilfe, a_meld, a_bal, meld_t;
static void anzeige_neu(void) { a_werk = a_rest = a_kosten = a_gef = a_stufe = a_last = a_sturz = a_hilfe = a_meld = a_bal = KEIN; }
static void balken(uint16_t p, uint16_t m) {            /* 100 % = 240 Punkte, m: Spalte der Zielmarke */
  uint16_t i, px = ((p << 3) + (p << 2) + 2) / 5;
  for (i = 0; i < 30; i++) { uint16_t t = px > 7 ? Z_BALKEN8 : Z_BALKEN0 + px; if (i == m) t = px > 4 ? Z_BALKEN_M8 : Z_BALKEN_M0; kachel(25, i + 1, t | (px ? GELB : WEISS)); px = px > 8 ? px - 8 : 0; }
}
static uint16_t hilfe(void) {                           /* was als Naechstes zu lernen ist; jede Hilfe verschwindet, wenn man es getan hat */
  uint16_t w = X_WERKZEUG, n = KEIN, b = 0, mehr = X_STUETZE || X_SEIL || (X_HAMMER || X_KANONE) && (X_LADUNG || X_LAD_N || (X_HAMMER && X_KANONE));
  if (X_ERGEBNIS || X_STURZ == 1 || !X_DREHBAR) return KEIN;      /* solange etwas faellt, schaut man zu */
  if (X_FEHLT && !frei) return hilfe_alt = T_MEL_NEUSTART;      /* bleibt stehen, bis wieder etwas geschieht */
  if (X_STARKE) gelernt |= 8; if (X_EINGRIFFE > 1 && w == 0) gelernt |= 4; if (X_ZUENDUNGEN) gelernt |= 3; if (X_LAD_N) gelernt |= 1;
  if (w == 1 && neu_t & T_JOY_B) gelernt |= 16; if (taste & T_JOY_R) gelernt |= 32; if (neu_t & T_JOY_L) gelernt |= taste & T_JOY_LINKS ? 1024 : 64; if (neu_t & T_JOY_Y) gelernt |= 128; if (neu_t & T_JOY_SEL) gelernt |= 256; if (neu_t & T_JOY_X) gelernt |= 512; if (taste & (T_JOY_LINKS | T_JOY_RECHTS | T_JOY_HOCH | T_JOY_RUNTER) && X_ZIELT != KEIN) gelernt |= 2048;
  if (X_ZIELT == KEIN && !(gelernt & 2048)) n = T_SNES_ZIELEN;      /* der Block unter dem Kreuz ist weg: wer nicht weiss, dass man zielen kann, steht sonst hier fest */
  else if ((w == 0 && !X_HAMMER) || (w == 1 && !X_KANONE) || (w == 2 && !X_LADUNG && !X_LAD_N)) { if (X_RUHT && (X_HAMMER || X_KANONE || X_LADUNG || X_LAD_N || X_STUETZE || X_SEIL)) n = T_HILF_WERKZEUG; }      /* leeres Werkzeug: nicht erklaeren, wie man es benutzt. Solange es knarrt, draengt nichts */
  else if (w == 3) n = X_STUETZE && (!X_KOSTEN || bild_zaehler & 128) ? T_SNES_HSTUETZE : T_HILF_WERKZEUG; else if (w == 4) n = X_SEIL ? T_SNES_HSEIL : T_HILF_WERKZEUG;
  else if (w == 2) {
    if (!(gelernt & 1) || (!X_LAD_N && X_LADUNG && !(gelernt & 2))) { n = T_HILF_LEGEN; b = 0; }      /* auch wer sie mit B wieder weggenommen hat */
    else if (X_LAD_N && X_ZUEND < 9) {
      if (!(gelernt & 512) && X_ZUEND_MAX) { n = T_HILF_STUFE; b = 512; }
      else if (!(gelernt & 2)) { n = bild_zaehler & 128 ? T_HILF_ZUENDEN : T_HILF_NEHMEN; b = 0; }
    }
  } else if (w == 1) { if (!(gelernt & 16)) { n = T_HILF_KANONE; b = 0; } }
  else if (w == 0 && !(gelernt & 4)) { n = T_HILF_TUN; b = 0; } else if (!(gelernt & 64)) { n = T_SNES_DREHEN; b = 64; } else if (!(gelernt & 8)) { n = T_HILF_HALTEN; b = 8; }      /* die Kamera gleich nach dem ersten Schlag: sonst findet sie keiner */
  if (n == KEIN) { if (!(gelernt & 64)) { n = T_SNES_DREHEN; b = 64; } else if (!(gelernt & 32)) { n = T_HILF_LAST; b = 32; } else if (!(gelernt & 128) && mehr) { n = T_HILF_WERKZEUG; b = 128; } else if (!(gelernt & 256) && X_ZURUECK) { n = T_HILF_ZURUECK; b = 256; } else if (!(gelernt & 1024)) { n = T_SNES_ANDERSRUM; b = 1024; } }
  if (n != hilfe_alt) { hilfe_alt = n; hilfe_t = 0; } else if (++hilfe_t == 480) gelernt |= b;
  return n;
}
#define MELDUNGEN 21
static const __far uint8_t MELD[MELDUNGEN + 1] = {0, T_MEL_AUFGEBRAUCHT, T_MEL_ZUWEIT, T_MEL_SCHONMAL, T_MEL_KEINZURUECK, T_MEL_NACHBAR, T_MEL_KNARRT, T_MEL_BRENNT, T_SNES_WARTEN, T_SNES_NICHTS, T_SNES_NUREINER, T_SNES_NICHTHIER, T_SNES_BAND, T_SNES_HAELT, T_SNES_KNAPP, T_SNES_ZUWENIG, T_SNES_ZUHOCH, T_SNES_ZWANG, T_SNES_KEINPLATZ, T_SNES_WAND, T_SNES_NURZIEL, T_SNES_SCHUTZ};
static void anzeige(void) {
  uint16_t w = X_WERKZEUG, r = w == 0 ? X_HAMMER : w == 1 ? X_KANONE : w == 2 ? X_LADUNG : w == 3 ? X_STUETZE : X_SEIL, k = X_KOSTEN, g = X_GEFALLEN, l = X_ANSICHT, h, neu = 0;
  if (X_STURZ == 1) { if (a_sturz != 1) { zeilen_aus(0, 25); weg(112); weg(113); weg(114); text_fertig(); anzeige_neu(); a_sturz = 1; meldung = 0; meld_t = 0; } return; }
  a_sturz = 0;
  if (w != a_werk || r != a_rest || k != a_kosten) {
    zeile_leer(1); text(1, 5, w == 0 ? T_HUD_HAMMER : w == 1 ? T_HUD_KANONE : w == 3 ? T_SNES_STUETZE : w == 4 ? T_SNES_SEIL : X_KLEIN ? T_HUD_KLEIN : T_HUD_LADUNG, 0, WEISS);
    if (frei) text(1, 13, T_HUD_UNBEGRENZT, 0, WEISS); else { text(1, 12, T_SNES_VON, r, r ? GELB : GRAU); kachel(1, 12, 0); { uint16_t b = text_breite(T_SNES_VON, X_SPARSAM), f = k > X_SPARSAM ? WEISS : GELB; text(1, 31 - b - text_breite(T_HUD_KOSTEN, k), T_HUD_KOSTEN, k, f); text(1, 31 - b, T_SNES_VON, X_SPARSAM, f); } }
    if (w != a_werk) { a_stufe = KEIN; zeilen_aus(2, 2); }
    if (w == 4) { kachel(1, 1, Z_SEIL_O); kachel(1, 2, Z_SEIL_O + 1); kachel(2, 1, Z_SEIL_U); kachel(2, 2, Z_SEIL_U + 1); }
    a_werk = w; a_rest = r; a_kosten = k; text_fertig(); return;               /* je Bild nur ein Teil, sonst ruckelt es, wenn alles zugleich kommt */
  }
  if (X_STUFE != a_stufe || l != a_last) {
    a_stufe = X_STUFE; a_last = l; zeilen_aus(3, 3);
    if (w == 2) text(3, 5, T_HUD_STUFE, a_stufe + 1, GELB);
    zeilen_aus(5, 5); weg(112); weg(113); weg(114);
    if (l) { text(5, 5, T_LAST_GRUEN, 0, WEISS); text(5, 13, T_LAST_GELB, 0, WEISS); text(5, 21, T_LAST_ROT, 0, WEISS); sprite(112, 30, 40, 0x36e0); sprite(113, 94, 40, 0x36e2); sprite(114, 158, 40, 0x36e4); }
    text_fertig(); return;
  }
  if (g != a_gef) {
    a_gef = g; if (g != a_bal) { a_bal = g; balken(g, frei ? 99 : (((uint16_t)X_ZIEL << 3) + ((uint16_t)X_ZIEL << 2)) / 40); text_fertig(); a_gef = KEIN; return; } zeile_leer(24); text(24, 1, T_HUD_GEFALLEN, g, WEISS);
    if (!frei) { uint16_t s = 28 - text_breite(T_HUD_ZIEL, X_ZIEL), v = g >= X_ZIEL; text(24, s, T_HUD_ZIEL, X_ZIEL, v ? GELB : WEISS); kachel(24, 29, (v ? Z_STERN : Z_STERN_LEER) | (v ? GELB : WEISS)); kachel(24, 30, ((v ? Z_STERN : Z_STERN_LEER) + 1) | (v ? GELB : WEISS)); }
    neu = 1;
  }
  h = hilfe(); if (h != a_hilfe) { a_hilfe = h; zeilen_aus(22, 22); if (h != KEIN) text(22, MITTE, h, 0, GELB); neu = 1; }
  if (meldung) { a_meld = meldung; meldung = 0; meld_t = 110; zeilen_aus(20, 20); text(20, MITTE, MELD[a_meld > MELDUNGEN ? 0 : a_meld], 0, a_meld >= M_NACHBAR && a_meld <= M_WARTEN || a_meld >= M_BAND ? GELB : WEISS); neu = 1; }
  else if (meld_t && !--meld_t) { zeilen_aus(20, 20); neu = 1; }
  if (neu) text_fertig();
}
static void anzeige_aus(void) { zeilen_aus(0, 25); weg(112); weg(113); weg(114); text_fertig(); anzeige_neu(); meld_t = 0; }

/* ---- Auftakt: 2 s, jede Taste bricht ab */
static uint16_t auf_warten(uint16_t n) { while (n--) { bild(); if (neu_t) return 1; } return 0; }
static void auftakt(void) {
  uint16_t n = T_L1_NAME + haus + (haus << 1), ab;
  flaeche(0, haus == 5 ? 6 : 4); flaeche(20, 24); text(1, MITTE, n, 0, GELB); satz(3, WEISS); text(21, MITTE, T_SNES_WEG, 0, GELB); text(23, MITTE, T_HUD_ZIEL, X_ZIEL, WEISS); band = 1; text_fertig();
  befehl(B_AUFTAKT1); ab = auf_warten(65);
  if (!ab) { zeile_leer(21); zeile_leer(23); text(21, MITTE, T_SNES_NACHBAR, 0, GELB); text(23, MITTE, T_SNES_BANDREGEL, 0, WEISS); text_fertig(); befehl(B_AUFTAKT2); auf_warten(65); }
  befehl(B_AUFTAKT0); band = 0; anzeige_aus();
}

/* ---- Pause: der SA-1 bekommt keinen neuen Takt. Rueckgabe wie partie(), KEIN = weiter */
static uint16_t pause(void) {
  uint16_t n = 0, wo = 0, i, tipp = art == MO_LEVEL && fehl[haus] >= 2, st = steuern; static __far uint8_t t[4];
  halt = 1; steuern = zeig = band = 0; dunkel = 1; anzeige_aus(); klick(TON_MENUE_OK);
  t[n++] = T_PAUSE_WEITER; t[n++] = art == MO_FREI ? T_FREI_NEU : T_PAUSE_NOCHMAL; if (tipp) t[n++] = T_PAUSE_TIPP; t[n++] = art == MO_FREI ? T_FREI_ANDERES : T_PAUSE_WAHL;
  text(haus == 5 && art != MO_ZWEIT ? 3 : 5, MITTE, T_PAUSE_KOPF, 0, GELB); if (art == MO_ZWEIT) text(7, MITTE, T_ZWEI_REGEL, 0, WEISS); else if (!frei) satz(haus == 5 ? 5 : 7, WEISS);
  text(19, 1, T_SNES_KAMERA, 0, GELB); text(19, 16, T_SNES_LINKS, 0, GELB); text(21, 1, T_HILF_LAST, 0, WEISS); if (art == MO_ZWEIT) text(21, 20, T_HILF_WERKZEUG, 0, WEISS); else { text(21, 16, T_HILF_STUFE, 0, WEISS); text(23, 1, T_HILF_ZUENDEN, 0, WEISS); text(23, 20, T_HILF_WERKZEUG, 0, WEISS); if (art != MO_SCHADEN) text(25, 1, T_HILF_ZURUECK, 0, WEISS); }
  for (;;) {
    i = auswahl(t, n, 9, 11, wo, 1);
    if (i == KEIN || i == 0) { i = KEIN; break; }
    if (i == 1) { i = R_NOCHMAL; break; }
    if (i == n - 1) { i = R_WAHL; break; }
    wo = i; text(17, MITTE, T_L1_NAME + haus + (haus << 1) + 2, 0, GELB);
  }
  anzeige_aus(); dunkel = 0; halt = 0; if (i == KEIN) { steuern = st; zeig = 1; band = 2; }
  return i;
}

#include "neben.h"

static uint16_t ergebnis(void) {
  uint16_t e = X_ERGEBNIS, s = 0, p = 0, g = X_GEFALLEN, i, spar = X_SPARSAM, k = X_KOSTEN, nb = X_NB_WEG;
  X_GEWERTET = 1; steuern = zeig = band = 0; anzeige_aus(); dunkel = 1;
  if (e == 1) {
    s = 1 | (k <= spar ? 2 : 0) | (nb || X_BAND ? 0 : 4);
    p = (g << 3) + (g << 1); if (k < spar) { i = spar - k; if (i > 10) i = 10; while (i--) p += 50; }
    if (!nb) p += 500; else { i = nb * 20; p = p > i ? p - i : 0; }
    if (o_musik) ton_musik(MUSIK_GEWONNEN, 150); fehl[haus] = 0;
  } else { musik(MUSIK_VERLOREN); fehl[haus]++; }
  text(4, MITTE, e == 1 ? T_ERG_GESCHAFFT : e == 2 ? T_ERG_STEHT : haus == 12 ? T_SNES_SCHUTZ : T_ERG_NACHBAR, 0, GELB); text(6, MITTE, T_HUD_GEFALLEN, g, WEISS); if (e != 1) text(8, MITTE, T_HUD_ZIEL, X_ZIEL, WEISS);
  text_fertig(); warte(30);
  if (e == 1) {
    for (i = 0; i < 3; i++) {
      static const __far uint8_t t[3] = {T_ERG_GEFALLEN, T_ERG_SPARSAM, T_ERG_HEIL}; uint16_t v = s >> i & 1, z = 9 + (i << 1);
      { uint16_t b = i == 2 && !nb && !v; text(z, 9, b ? T_SNES_BANDWEG : i == 2 && haus == 12 ? T_SNES_DACHHEIL : t[i], 0, v ? GELB : b ? WEISS : GRAU); }      /* warum der dritte Stern fehlt, soll man lesen koennen */ if (!v) { kachel(z, 9, Z_STERN_LEER | WEISS); kachel(z, 10, (Z_STERN_LEER + 1) | WEISS); }
      text_fertig(); if (v && o_ton) ton_spiele(TON_STERN, 127, 8, (int8_t)(i << 1)); warte(24);
    }
    text(15, MITTE, T_ERG_PUNKTE, p, WEISS); if (p > punkte[haus]) punkte[haus] = p; text(17, MITTE, T_ERG_BESTWERT, punkte[haus], WEISS); sterne[haus] |= s; sichern();
    if (haus == ANZAHL - 1) { uint16_t n = 0, j; for (i = 0; i < ANZAHL; i++) for (j = sterne[i]; j; j >>= 1) n += j & 1; text(19, MITTE, T_ERG_ALLE, n, GELB); }
  } else if (fehl[haus] >= 2) text(12, MITTE, T_L1_NAME + haus + (haus << 1) + 2, 0, GELB);
  erst_ruhe();
  text(21, 3, T_ERG_NOCHMAL, 0, WEISS); if (e == 1) text(21, 18, T_ERG_WEITER, 0, WEISS); text(23, 18, T_SNES_ZURUECK, 0, WEISS); text(23, 3, T_ERG_ANSEHEN, 0, WEISS); text_fertig();
  for (;;) {
    bild();
    if (neu_t & (T_JOY_B | T_JOY_START)) { klick(TON_MENUE_OK); i = R_NOCHMAL; break; }
    if (e == 1 && neu_t & T_JOY_A) { klick(TON_MENUE_OK); i = R_WEITER; break; }
    if (neu_t & T_JOY_Y) { klick(TON_MENUE_OK); i = R_WAHL; break; }
    if (neu_t & T_JOY_L) ansehen();
  }
  dunkel = 0; anzeige_aus(); return i;
}

static uint16_t partie(void) {
  uint16_t still = 0, start = 0, ruhig = 0;
  steuern = zeig = 1; band = 2; anzeige_neu(); hilfe_alt = 0;
  for (;;) {
    bild(); anzeige();
    if (X_EINGRIFFE && !ruhig) { ruhig = 1; if (o_musik) ton_musik_aus(4); }      /* ab dem ersten Schlag gehoert die Stille dem Knarren */
    if (X_ERGEBNIS) { still++; if (still > 20 && (still > 400 || neu_t & (T_JOY_A | T_JOY_B | T_JOY_START) || (!(still & 7) && staub_dicht() < 3))) return ergebnis(); continue; } else still = 0;      /* erst sehen, was liegt: der Staub zieht ab, dann die Wertung. Ein Knopf kuerzt ab */
    if (taste & T_JOY_START) { if (++start == 30) { if (X_EINGRIFFE) fehl[haus]++; klick(TON_MENUE_OK); return R_NOCHMAL; } }
    else if (start) { start = 0; { uint16_t r = pause(); if (r != KEIN) { if (r == R_NOCHMAL && X_EINGRIFFE) fehl[haus]++; return r; } } }
  }
}
static void spielen(void) {
  while (wahl()) {
    uint16_t neu = 1, r;
    for (;;) {
      if (art == MO_ZWEIT) r = zweit(); else if (art == MO_SCHADEN) r = schaden();
      else { anzeige_aus(); lade(frei); musik(MUSIK_PLANUNG); if (neu && !frei) auftakt(); r = partie(); }
      neu = 0; steuern = zeig = band = dunkel = 0; anzeige_aus();
      if (r == R_WAHL) break;
      if (r == R_WEITER) { if (haus == ANZAHL - 1) break; haus++; neu = 1; }
    }
    musik(MUSIK_TITEL);
  }
}
void ablauf(void) {
  static const __far uint8_t t[5] = {T_MENUE_SPIELEN, T_SNES_ZWEIT, T_SNES_SCHADEN, T_MENUE_FREI, T_MENUE_OPTIONEN}, welche[4] = {MO_LEVEL, MO_ZWEIT, MO_SCHADEN, MO_FREI}; uint16_t i, wo = 0;
  extern const volatile __far uint16_t LEVEL_START, pruef_ohne_frage;      /* pruef_ohne_frage: die Pruefplaene beginnen ohne Stand und rechnen mit dem Titel */
  if (LEVEL_START) { haus = LEVEL_START - 1; o_ton = o_musik = 0; gelernt = KEIN; do { lade(0); i = partie(); anzeige_aus(); } while (i == R_NOCHMAL); ton_start(); musik(MUSIK_TITEL); }      /* nur Pruefstand: ohne Titel gleich ins Haus */
  else { if (!holen() && !pruef_ohne_frage) frage(); titel(); }
  sprites_klein();                                      /* der Schriftzug ist weg: seine Plaetze gehoeren jetzt dem Seil */
  for (;;) {
    dunkel = 1; zeilen_aus(0, 25); text(4, MITTE, T_TITEL_NAME, 0, GELB); tasten_zeile(0);
    i = auswahl(t, 5, 8, 10, wo, 0); wo = i;
    if (i == 4) { optionen(); continue; }
    art = welche[i]; frei = art == MO_FREI; if (haus > ANZAHL - 1) haus = 0; spielen();
  }
}
