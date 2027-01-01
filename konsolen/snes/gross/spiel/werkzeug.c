/* Zielkreuz und Werkzeuge. B tun (halten = stark), Y Werkzeug, X Zuendstufe, A 0,3 s halten = zuenden, L drehen, Select Zug zurueck.
   Ladungen und Kugelziel stehen in Zellen von Blick 0, damit das Drehen sie nicht beruehrt. */
#include "welt.h"
#include "ton.h"
uint16_t kugel_zeit, zuend_da, lad_n, lad_c[LADUNGEN], lad_s[LADUNGEN], sperre, schlag_zelle, explodiert;
static uint16_t kugel_ziel, kugel_r, halt, stufe, zuend, zuend_t, abkling, schlag, schlag_c, schlag_r;
void werkzeug_neu(void) {
  kugel_zeit = zuend_da = lad_n = sperre = halt = zuend = zuend_t = abkling = schlag = stufe = 0; schlag_zelle = 0xffff;
  X_WERKZEUG = modus == MO_LEVEL && gegeben[3] ? 3 : modus == MO_LEVEL && gegeben[4] ? 4 : gegeben[0] ? 0 : gegeben[1] ? 1 : gegeben[2] ? 2 : gegeben[3] ? 3 : 4; X_STUFE = 0; X_LAD_N = 0; X_ZUEND = 0; X_BAHN = 0;
}
/* Was sieht man an der Zielmarke? Zelle, dazu die Richtung in den Block hinein */
static uint16_t ziel(uint16_t *r) {
  static const __far uint8_t links[4] = {ST_ZP, ST_XP, ST_ZM, ST_XM}, rechts[4] = {ST_XM, ST_ZP, ST_XP, ST_ZM};      /* sichtbare Seiten je Blick */
  int16_t c = (int16_t)(X_MX >> 3), s = (int16_t)(X_MY + 8 - 4) >> 2; uint16_t t;
  if (c < 0 || c > 31 || s < 0 || s > 53) return 0xffff;
  t = *(uint16_t *)(B_BUF + ((s << 6) + (c << 1))); if (t >= 0x6000) return 0xffff;
  *r = t < 0x2000 ? ST_UNTEN : t < 0x4000 ? links[blick] : rechts[blick]; t &= 0x0fff;
  return WELT[t] && WELT[t] != 255 && !IST_SCHUTT(WELT[t] & 31) ? t : 0xffff;
}
uint16_t im_haus(uint16_t c) { uint8_t z = WELT[c]; return z && !LOSE_(z) && IST_KERN(z & 31); }
static void nehmen(uint16_t w, uint16_t n) { if (vorrat[w] != 999) vorrat[w] = vorrat[w] > n ? vorrat[w] - n : 0; }
void hammerschlag(uint16_t c, uint16_t r, uint16_t e) {
  uint16_t s = kernstoff(c);
  melde(E_HAMMER, bx(c), by(c), 0); melde(E_SPLITTER + stoff(WELT[c]), bx(c), by(c), boden_y(c) + 6); melde(E_WACKEL, 1, 0, 0);
  klang(s == ST_HOLZ ? TON_HAMMER_HOLZ : s == ST_BETON ? TON_HAMMER_BETON : TON_HAMMER_ZIEGEL, e > 40 ? 127 : 104, c, e > 40 ? -2 : (int16_t)(rnd() & 1));
  if (im_haus(c)) { schlag_zelle = c; k_treffer(c, r, e); } else nachbar_treffer(c, e > 40 ? 2 : 1);
}
void sprengen(uint16_t c) {
  static const __far uint8_t quadrat[5] = {4, 1, 0, 1, 4}; uint16_t h, d, x, n;
  melde(E_BLITZ, bx(c), by(c), 0); melde(E_WACKEL, 6, 0, 0); klang_sprengung(c);
  melde(E_STAUB, bx(c), by(c), 60); melde(E_STAUB, bx(c) - 14, by(c) + 6, 50); melde(E_STAUB, bx(c) + 14, by(c) + 6, 50);
  melde(E_WELLE, bx(c), boden_y(c), 1); brandfleck(c); k_sprengung(c, lad_radius, explodiert ? 1300 : 300); feuer(c);
  for (h = 0; h < 5; h++) for (d = 0; d < 5; d++) for (x = 0; x < 5; x++) {       /* der Nachbar steht nicht im Kern: bis 2 Bloecke weit zerstoert, bis 2,5 rissig */
    uint16_t z = c + ((h - 2) << 8) + ((d - 2) << 4) + x - 2; n = quadrat[h] + quadrat[d] + quadrat[x]; if (n > (explodiert ? 12 : lad_radius > 4 ? 6 : 2) || z >= 2560) continue;
    if (IST_NACHBAR(WELT[z] & 31)) nachbar_treffer(z, n > (explodiert ? 8 : lad_radius > 4 ? 4 : 1) ? 1 : 4);
  }
}
static void kugel_los(uint16_t c, uint16_t r) { kugel_ziel = zur(c); kugel_r = r; kugel_zeit = 9; melde(E_KUGEL, bx(c), by(c), 0); klang(TON_KANONE, 127, 0x77, 0); }
void marken(void) {                                     /* fuer die Haupt-CPU */
  uint16_t i; volatile __far uint16_t *p = (volatile __far uint16_t *)LAD_ADR;
  for (i = 0; i < lad_n; i++, p += 4) { uint16_t c = vor(lad_c[i]); p[0] = bx(c); p[1] = by(c); p[2] = lad_s[i]; p[3] = c; }
  X_LAD_N = lad_n;
}
void bedienen(void) {
  uint16_t neu = X_NEU, t = X_TASTE, c, i, n; static uint16_t r;
  if (neu) X_NEU = 0;
  if (X_PRUEF) {                                        /* nur Pruefstand: auch verdeckte Zellen, ohne Vorrat und Kosten */
    c = X_PRUEF & 0x0fff; i = X_PRUEF >> 12 & 7; X_PRUEF = 0; X_EINGRIFFE = X_EINGRIFFE + 1;
    if (i == 1) hammerschlag(c, X_PRUEF_R, 60); else if (i == 4) hammerschlag(c, X_PRUEF_R, 30); else if (i == 2) kugel_los(c, X_PRUEF_R); else if (i == 3) sprengen(c);
    else if (i == 5) { lad_c[lad_n] = zur(c); lad_s[lad_n] = X_PRUEF_R; lad_n++; } else if (i == 6) { if (modus == MO_SCHADEN) sp_los(); zuend_da = 1; zuend_t = 0; X_ZUENDUNGEN = X_ZUENDUNGEN + 1; }
    else if (i == 7) { X_EINGRIFFE = X_EINGRIFFE - 1; if (X_PRUEF_R > 3) stuetze(c); else seil(c, X_PRUEF_R); }
  }
  if (kugel_zeit && --kugel_zeit == 0) {
    c = vor(kugel_ziel); melde(E_WACKEL, 3, 0, 0); melde(E_STAUB, bx(c), by(c), 36);
    if (im_haus(c)) k_treffer(c, kugel_r, 180); else nachbar_treffer(c, 4);
  }
  for (i = 0, n = 0; i < lad_n; i++) {                  /* Ladungen, deren Wand weg ist, fallen ab */
    c = vor(lad_c[i]);
    if (zuend_da && zuend_t == (lad_s[i] << 5) + (lad_s[i] << 3) + (lad_s[i] << 2) + lad_s[i]) { sprengen(c); continue; }
    if (!im_haus(c)) { if (!zuend_da && vorrat[2] != 999) vorrat[2]++; continue; }
    lad_c[n] = lad_c[i]; lad_s[n] = lad_s[i]; n++;
  }
  lad_n = n; if (zuend_da) { if (n && !(zuend_t & 15)) klang(TON_PIEP, 56, 0x77, zuend_t >> 5); zuend_t++; if (!n) zuend_da = 0; }      /* solange noch Stufen warten, tickt die Uhr: sonst klaenge die Pause wie das Ende */
  if (sperre) sperre--; if (abkling) abkling--;
  if (neu & 0x0020) drehen(t & 0x0200 ? 3 : 1);         /* mit Kreuz links andersherum */
  X_ZIELT = c = ziel(&r);
  if (modus == 2 || X_ERGEBNIS) { X_ZUEND = 0; X_BAHN = 0; halt = schlag = 0; marken(); return; }
  if (neu & 0x2000) { zug_zurueck(); marken(); return; }
  if (neu & 0x4000) { i = X_WERKZEUG; do i = i == 4 ? 0 : i + 1; while (!gegeben[i] && i != X_WERKZEUG); if (i != X_WERKZEUG) klang(TON_MENUE_WAHL, 110, 0x77, (int16_t)i); X_WERKZEUG = i; halt = 0; }
  if (neu & 0x0040) {                                   /* Zuendstufe: die der Ladung unter dem Kreuz, sonst die fuer die naechste */
    for (i = 0; i < lad_n; i++) if (vor(lad_c[i]) == c) break;
    if (i < lad_n && !zuend_da) stufe = lad_s[i] = lad_s[i] + 1 & 3; else stufe = stufe + 1 & 3;
    klang(TON_MENUE_WAHL, 110, 0x77, (int16_t)(stufe << 1));
  }
  X_STUFE = stufe;
  if (modus == MO_ZWEIT) {                              /* ein Druck, eine Handlung */
    X_ZUEND = zuend_da ? 9 : 0; X_BAHN = X_WERKZEUG == 1 && t & 0x8000 && c != 0xffff && !kugel_zeit; i = X_WERKZEUG; if (t & 0x8000) halt = 1;
    if (halt && !(t & 0x8000)) { halt = 0; if (!zuend_da && !kugel_zeit && zweit_darf(i, c)) {
      zweit_zug(i, c); if (i == 0) hammerschlag(c, r, 60); else if (i == 1) kugel_los(c, r); else { lad_c[0] = zur(c); lad_s[0] = 1; lad_n = 1; zuend_da = 1; zuend_t = 0; klang(TON_LADUNG, 127, c, 0); } } }
    marken(); return;
  }
  if (modus == MO_SCHADEN && !X_RUHT) t &= 0xff7f;      /* gezuendet wird nur aus der Ruhe */
  if (t & 0x0080 && !zuend_da && (lad_n || neu & 0x0080)) {
    if (X_ZUEND_MAX && X_ZUENDUNGEN >= X_ZUEND_MAX) { if (neu & 0x0080) melde(E_MELDUNG, M_SCHONMAL, 0, 0); }
    else if (lad_n) {
      zuend++; if (zuend == 1 || zuend == 5) klang(TON_PIEP, 120, 0x77, 0);
      if (zuend == 9) { if (modus == MO_SCHADEN) sp_los(); merken(); klang(TON_PIEP, 127, 0x77, 5); zuend_da = 1; zuend_t = 0; X_ZUENDUNGEN = X_ZUENDUNGEN + 1; X_KOSTEN = X_KOSTEN + (lad_n << 2) + (lad_n << 1); }
    }
  } else zuend = 0;
  X_ZUEND = zuend_da ? 9 : zuend;
  if (X_WERKZEUG == 0) {                                /* Hammer: Schlag beim Loslassen, nach 0,25 s der starke. Ein Schlag wartet, bis der Hammer wieder oben ist */
    if (t & 0x8000) { if (!sperre && halt < 100) halt++; }
    else if (halt) { schlag = halt > 7 ? 2 : 1; schlag_c = c; schlag_r = r; halt = 0; }
    if (schlag && !abkling && !sperre) {
      n = schlag; schlag = 0; c = schlag_c;
      if (c == 0xffff) melde(E_MELDUNG, M_NICHTS, 0, 0);
      else if (!vorrat[0]) melde(E_MELDUNG, M_LEER, 0, 0);
      else if (WELT[c] && !LOSE_(WELT[c])) {
        if (n > vorrat[0]) n = 1;
        merken(); nehmen(0, n); X_KOSTEN = X_KOSTEN + n; if (n == 2) X_STARKE = X_STARKE + 1; abkling = 7; hammerschlag(c, schlag_r, n == 2 ? 60 : 30);
      }
    }
  } else if (X_WERKZEUG == 1) {                         /* Kanone: halten zeigt die Bahn, loslassen schiesst */
    if (t & 0x8000) { if (halt < 100) halt++; X_BAHN = c != 0xffff && !kugel_zeit; }
    else {
      if (halt && !kugel_zeit) {
        if (c == 0xffff) melde(E_MELDUNG, M_NICHTS, 0, 0); else if (!vorrat[1]) melde(E_MELDUNG, M_LEER, 0, 0);
        else { merken(); nehmen(1, 1); X_KOSTEN = X_KOSTEN + 4; kugel_los(c, r); }
      }
      halt = 0; X_BAHN = 0;
    }
  } else if (X_WERKZEUG > 2) { if (neu & 0x8000 && !zuend_da) { if (X_WERKZEUG == 3) stuetze(c); else seil(c, r); } }
  else if (neu & 0x8000) {
    if (modus == MO_SCHADEN && (SP.los || c == 0xffff || !im_haus(c) || !sp_darf_laden(c))) { if (!SP.los) melde(E_MELDUNG, M_NURZIEL, 0, 0); marken(); return; }
    if (c == 0xffff || !im_haus(c)) melde(E_MELDUNG, c == 0xffff ? M_NICHTS : M_NICHTHIER, 0, 0);
    else {
      for (i = 0; i < lad_n; i++) if (vor(lad_c[i]) == c) { if (zuend_da) return; lad_n--; lad_c[i] = lad_c[lad_n]; lad_s[i] = lad_s[lad_n]; if (vorrat[2] != 999) vorrat[2]++; klang(TON_LADUNG, 100, c, -3); c = 0xffff; break; }      /* noch einmal: wieder abnehmen */
      if (c != 0xffff && !zuend_da) {
        if (!vorrat[2] || lad_n == LADUNGEN) melde(E_MELDUNG, M_LEER, 0, 0);
        else { lad_c[lad_n] = zur(c); lad_s[lad_n] = stufe; lad_n++; nehmen(2, 1); klang(TON_LADUNG, 127, c, (int16_t)stufe); }
      }
    }
  }
  marken();
}
