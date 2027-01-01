/* Zu zweit und Schadensmodus auf der Haupt-CPU: Ablauf und Anzeige. Wird nur von ablauf.c eingebunden. Die Regeln rechnet der SA-1 (spiel/spielarten.c). */

/* ---- Geld in 100 Euro: 1726 -> 172.600 €. Rechtsbuendig bis vor Spalte s, Rueckgabe: erste Spalte */
static uint16_t geld(uint16_t z, uint16_t s, uint16_t w, uint16_t f) {
  uint16_t t = w / 10; w -= (t << 3) + (t << 1);
  if (!w && !t) { kachel(z, --s, Z_EURO | f); s--; kachel(z, s, 0); kachel(z, --s, Z_ZIFFER0 | f); return s; }
  kachel(z, --s, Z_EURO | f); s--; kachel(z, s, 0); kachel(z, --s, Z_ZIFFER0 | f); kachel(z, --s, Z_ZIFFER0 | f); kachel(z, --s, (Z_ZIFFER0 + w) | f);
  if (t) { kachel(z, --s, (sprache ? Z_KOMMA : Z_PUNKT) | f); while (t) { w = t / 10; kachel(z, --s, (Z_ZIFFER0 + t - (w << 3) - (w << 1)) | f); t = w; } }
  return s;
}
static uint16_t geld_breite(uint16_t w) { return w > 9999 ? 10 : w > 999 ? 9 : w > 99 ? 8 : w > 9 ? 7 : w ? 5 : 3; }
static void geld_mitte(uint16_t z, uint16_t w, uint16_t f) { geld(z, 16 + (geld_breite(w) >> 1), w, f); }

/* ---- Ergebnis ansehen: Bild hell, L dreht, B kehrt um */
static void ansehen(void) {
  static __far uint16_t merk[25 * 32]; uint16_t i; for (i = 0; i < 25 * 32; i++) merk[i] = text_karte[i];
  dunkel = 0; band = 2; zeilen_aus(0, 25); text(24, 3, T_HILF_DREHEN, 0, WEISS); text(24, 18, T_SNES_FERTIG, 0, WEISS); text_fertig(); steuern = 2;
  do bild(); while (!(neu_t & (T_JOY_B | T_JOY_START)));
  steuern = band = 0; dunkel = 1; zeilen_aus(0, 25);
  for (i = 0; i < 25 * 32; i++) if (merk[i]) kachel(i >> 5, i & 31, merk[i]);
  text_fertig();
}
static void erst_ruhe(void) { uint16_t i; for (i = 0; i < 30; i++) { bild(); if (neu_t) i = 0; } }      /* wer noch auf die Knoepfe haemmert, soll die Wertung nicht wegdruecken: erst eine halbe Sekunde Ruhe */
static uint16_t meldung_zeigen(void) {                  /* Zeile 20 */
  if (meldung) { uint16_t m = meldung; meldung = 0; meld_t = 110; zeilen_aus(20, 20); text(20, MITTE, MELD[m > MELDUNGEN ? 0 : m], 0, GELB); return 1; }
  if (meld_t && !--meld_t) { zeilen_aus(20, 20); return 1; }
  return 0;
}
static const __far uint8_t WERKZEUG[5] = {T_HUD_HAMMER, T_HUD_KANONE, T_HUD_LADUNG, T_SNES_STUETZE, T_SNES_SEIL};

/* ================ Zu zweit: ein Pad zum Weitergeben oder zwei. Zwei Runden zum Sieg */
static uint16_t runden[2], b_dran, b_phase, b_werk, b_rest, b_gef, b_bal, b_zeit, b_last, b_hilfe;
static void siege_malen(uint16_t z, uint16_t s, uint16_t wer, uint16_t f) { kachel(z, s++, (Z_ZIFFER0 + 1 + wer) | f); { uint16_t i, n = runden[wer]; for (i = 0; i < 2; i++, s += 2) { uint16_t k = (i < n ? Z_STERN : Z_STERN_LEER) | (i < n ? GELB : WEISS); kachel(z, s, k); kachel(z, s + 1, k + 1); } } }
static void zweit_neu(void) { b_dran = b_phase = b_werk = b_rest = b_gef = b_bal = b_zeit = b_last = b_hilfe = KEIN; meld_t = 0; }
static void zweit_anzeige(void) {
  uint16_t w = X_WERKZEUG, r = w == 1 ? X_KANONE : w == 2 ? X_LADUNG : 0, d = X_DRAN, p = X_PHASE, g = X_GEFALLEN, l, neu = 0;
  if (X_STURZ == 1) { if (b_phase != 9) { zeilen_aus(0, 25); text_fertig(); zweit_neu(); b_phase = 9; meldung = 0; } return; }
  if (b_phase == 9) b_phase = KEIN;
  if (w != b_werk || r != b_rest || d != b_dran) {      /* je Bild nur ein Teil */
    zeile_leer(1); text(1, 5, WERKZEUG[w], 0, WEISS); if (w) text(1, 12, T_SNES_VON, r, r ? GELB : GRAU); if (w) kachel(1, 12, 0);
    siege_malen(1, 19, 0, d ? GRAU : GELB); siege_malen(1, 25, 1, d ? GELB : GRAU); b_werk = w; b_rest = r; if (d != b_dran) { b_dran = d; b_phase = KEIN; } text_fertig(); return;
  }
  if (p != b_phase) { b_phase = p; zeile_leer(3); if (p == 0) text(3, MITTE, T_ZWEI_DRAN, d + 1, GELB); else if (p == 1) text(3, 4, T_ZWEI_LAST, 0, WEISS); b_last = KEIN; text_fertig(); return; }
  if (p == 1) {                                         /* solange es arbeitet: wie nah die am staerksten belastete Fuge an der Bruchgrenze ist */
    l = X_ZITTER; if (l > 128) l = 128; if (b_last == KEIN) b_last = 0; if (b_last != l) { uint16_t q = b_last; b_last = q < l ? q + ((l - q) >> 3) + 1 : q - ((q - l) >> 3) - 1; { uint16_t i, px = b_last - (b_last >> 2); for (i = 0; i < 12; i++) { kachel(3, 17 + i, (px > 7 ? Z_BALKEN8 : Z_BALKEN0 + px) | (px && b_last > 100 ? GELB : WEISS)); px = px > 8 ? px - 8 : 0; } } neu = 1; }
  }
  if (g != b_gef) { b_gef = g; if (g != b_bal) { b_bal = g; balken(g, 15); text_fertig(); b_gef = KEIN; return; } zeile_leer(24); text(24, 1, T_HUD_GEFALLEN, g, WEISS); text(24, 31 - text_breite(T_HUD_ZIEL, 50), T_HUD_ZIEL, 50, WEISS); neu = 1; }
  l = p ? 99 : (uint16_t)X_BEDENK / 30; if (l > 10) l = 99;
  { uint16_t h = l != 99 ? T_ZWEI_ZEIT : !p && X_ZIELT == KEIN ? T_SNES_ZIELEN : p || X_ZUG > 3 ? KEIN : bild_zaehler & 256 ? T_HILF_WERKZEUG : w ? T_ZWEI_TUN : T_HILF_TUN; if (h != b_hilfe || l != b_zeit) { b_hilfe = h; b_zeit = l; zeilen_aus(22, 22); if (h != KEIN) text(22, MITTE, h, l, GELB); neu = 1; if (l != 99) klick(TON_PIEP); } }
  if (meldung_zeigen()) neu = 1;
  if (neu) text_fertig();
}
/* KEIN = die Runde ist zu Ende */
static uint16_t zweit_runde(void) {
  uint16_t still = 0, ruhig = 0, start = 0;
  steuern = zeig = 1; band = 2; zwei = 1; zweit_neu();
  for (;;) {
    bild(); zweit_anzeige();
    if (X_EINGRIFFE && !ruhig) { ruhig = 1; if (o_musik) ton_musik_aus(4); }
    if (X_ERGEBNIS) { zwei = 0; still++; if (still > 20 && (still > 400 || (!(still & 7) && staub_dicht() < 3))) return KEIN; continue; }
    if (taste & T_JOY_START) start = 1; else if (start) { uint16_t r; start = zwei = 0; r = pause(); if (r != KEIN) return r; zwei = 1; zweit_neu(); }
  }
}
static uint16_t zweit(void) {
  uint16_t beginnt = 0, runde = 1, r, s, ende;
  runden[0] = runden[1] = 0;
  for (;;) {
    anzeige_aus(); X_BEGINNT = beginnt; lade(MO_ZWEIT); musik(MUSIK_PLANUNG);
    flaeche(0, 6); flaeche(20, 25); text(1, MITTE, T_ZWEI_RUNDE, runde, WEISS); text(3, MITTE, T_ZWEI_BEGINNT, beginnt + 1, GELB); siege_malen(5, 9, 0, WEISS); siege_malen(5, 18, 1, WEISS);
    text(21, MITTE, T_ZWEI_REGEL, 0, WEISS); text(25, MITTE, T_ZWEI_LOS, 0, GELB); band = 1; ende = KEIN;
    do { s = zwei_pads() ? T_ZWEI_PADS : bild_zaehler & 128 ? T_ZWEI_KNOPF : T_ZWEI_EINPAD; if (s != ende) { ende = s; zeile_leer(23); text(23, MITTE, s, 0, WEISS); text_fertig(); } bild(); } while (!(neu_t & (T_JOY_B | T_JOY_A | T_JOY_START | T_JOY_Y)));
    band = 0; if (neu_t & T_JOY_Y) return R_WAHL; klick(TON_MENUE_OK); anzeige_aus();
    r = zweit_runde(); if (r != KEIN) return r;
    s = X_SIEGER; steuern = zeig = band = 0; anzeige_aus(); dunkel = 1; ende = 0;
    if (s < 2) { runden[s]++; ende = runden[s] == 2; if (ende) { siege[s]++; sichern(); } if (o_musik) ton_musik(MUSIK_GEWONNEN, 150); } else musik(MUSIK_VERLOREN);
    text(6, MITTE, s > 1 ? T_ZWEI_NIEMAND : ende ? T_ZWEI_SIEGT : T_ZWEI_HOLT, s + 1, GELB); siege_malen(9, 9, 0, s ? WEISS : GELB); siege_malen(9, 18, 1, s == 1 ? GELB : WEISS); text(12, MITTE, T_HUD_GEFALLEN, X_GEFALLEN, WEISS); text(14, MITTE, T_ZWEI_ZUEGE, X_ZUG + 1, WEISS);
    if (ende) { text(16, MITTE, T_ZWEI_SIEGE, 0, WEISS); text(18, 9, T_ZWEI_SPIELER, 1, WEISS); text(18, 21, T_ZWEI_ZAHL, siege[0], GELB); text(20, 9, T_ZWEI_SPIELER, 2, WEISS); text(20, 21, T_ZWEI_ZAHL, siege[1], GELB); }
    text_fertig(); erst_ruhe();
    text(22, 3, ende ? T_ERG_NOCHMAL : T_ZWEI_WEITER, 0, WEISS); text(22, 18, T_SNES_ZURUECK, 0, WEISS); text(24, 3, T_ERG_ANSEHEN, 0, WEISS); text_fertig();
    for (;;) { bild(); if (neu_t & (T_JOY_B | T_JOY_A | T_JOY_START)) break; if (neu_t & T_JOY_L) ansehen(); if (neu_t & T_JOY_Y) { klick(TON_MENUE_OK); dunkel = 0; anzeige_aus(); return R_WAHL; } }
    klick(TON_MENUE_OK); dunkel = 0; anzeige_aus(); if (ende) return R_NOCHMAL;
    if (s < 2) { runde++; beginnt ^= 1; }               /* unentschieden: dieselbe Runde noch einmal, derselbe beginnt */
  }
}

/* ================ Schadensmodus: wenige Ladungen, eine Zuendung, dann laeuft das Geld */
#define DING_W(i, n) (*(volatile __far uint16_t *)(DING_ADR + ((uint32_t)(i) << 4) + ((n) << 1)))      /* x, y, verloren, voller Preis, Text, Art */
static uint16_t marke(uint16_t i) { return FERN16(ORT[haus].satz + 0x1400 + 800 + 184 + (i << 1)); }      /* K_MARKEN in spiel/welt.h */
static uint16_t marken_bei(uint16_t g) { return g >= marke(2) ? 7 : g >= marke(1) ? 3 : g >= marke(0) ? 1 : 0; }
static uint16_t c_geld, c_ding, c_ding_w, c_ding_t, c_rest, c_stufe, c_blick, c_balken, c_unter, c_piep;
static void schaden_neu(void) { c_geld = c_ding_t = c_piep = 0; c_ding = X_DING; c_rest = c_stufe = c_blick = c_balken = c_unter = KEIN; meld_t = 0; }
/* Preisschilder: an jedem Ding der volle Preis in Tausendern. Liegt schon eins dort, rutscht das naechste eine Zeile hoeher */
static void preise(void) {
  uint16_t i, n = X_DINGE; zeilen_aus(5, 19);
  for (i = 0; i < n; i++) {
    int16_t x = (int16_t)DING_W(i, 0), y = (int16_t)DING_W(i, 1) - 10; uint16_t w = (DING_W(i, 3) + 5) / 10, z, s, k, b = w > 99 ? 5 : w > 9 ? 4 : 3;
    if (DING_W(i, 5) == 1 || x < 0 || x > 255) continue;      /* der Schornstein ist das Werkzeug, nicht die Beute */
    if (y < 48) y = 48; z = (uint16_t)y >> 3; if (z > 19) z = 19; s = (uint16_t)x >> 3; s = s > b >> 1 ? s - (b >> 1) : 0; if (s + b > 31) s = 31 - b;
    for (;;) { for (k = 0; k <= b; k++) if (text_karte[(z << 5) + s + k]) break; if (k > b || z == 5) break; z--; }
    text(z, s, T_SCH_TAUSEND, w, GELB);
  }
}
static uint16_t unter_kreuz(void) {                     /* naechstes Ding am Kreuz, hoechstens 28 Punkte weit */
  uint16_t i, n = X_DINGE, wo = KEIN, best = 28; for (i = 0; i < n; i++) { int16_t a = (int16_t)DING_W(i, 0) - (int16_t)X_MX, b = (int16_t)DING_W(i, 1) - (int16_t)X_MY; uint16_t q = (uint16_t)(a < 0 ? -a : a) + (uint16_t)(b < 0 ? -b : b); if (q < best) { best = q; wo = i; } } return wo;
}
static void schaden_balken(uint16_t g) {                /* die dritte Marke steht bei vier Fuenfteln */
  uint16_t i, m = marke(2) >> 3, p; g >>= 3; if (g > 700) g = 700; p = ((g << 6) + (g << 4)) / m; if (p > 100) p = 100; if (p == c_balken) return;
  c_balken = p; zeile_leer(24); balken(p, 99); m = marken_bei(X_GELD);
  for (i = 0; i < 3; i++) { uint16_t s = i == 2 ? 24 : (uint16_t)((marke(i) >> 1) * 12) / (marke(2) >> 2), k = (m >> i & 1 ? Z_STERN | GELB : Z_STERN_LEER | WEISS); kachel(24, s, k); kachel(24, s + 1, k + 1); }
}
static void schaden_anzeige(uint16_t los) {
  uint16_t neu = 0, g = X_GELD, r = X_LADUNG, s = X_STUFE, u;
  if (!los) {
    if (X_DBLICK != c_blick) { c_blick = X_DBLICK; preise(); text_fertig(); return; }
    if (r != c_rest || s != c_stufe) { c_rest = r; c_stufe = s; zeile_leer(1); text(1, 5, T_HUD_LADUNG, 0, WEISS); text(1, 12, T_SNES_VON, r, r ? GELB : GRAU); kachel(1, 12, 0); text(1, 31 - text_breite(T_HUD_STUFE, s + 1), T_HUD_STUFE, s + 1, GELB); text_fertig(); return; }
    u = unter_kreuz(); if (u == KEIN) u = 0x100 | (X_LAD_N ? bild_zaehler >> 7 & 3 : bild_zaehler >> 8 & 1);
    if (u != c_unter) { c_unter = u; zeilen_aus(22, 22);
      if (u < 0x100) { uint16_t t = T_D_SCHORNSTEIN + DING_W(u, 4), b = text_breite(t, 0), w = DING_W(u, 3), q = (30 - b - geld_breite(w)) >> 1; text(22, q, t, 0, WEISS); geld(22, q + b + 2 + geld_breite(w), w, GELB); }
      else { static const __far uint8_t h[4] = {T_HILF_ZUENDEN, T_HILF_STUFE, T_HILF_ZUENDEN, T_SNES_DREHEN}; text(22, MITTE, X_LAD_N ? h[u & 3] : u & 1 ? T_SNES_DREHEN : T_HILF_LEGEN, 0, GELB); }
      neu = 1; }
    if (meldung_zeigen()) neu = 1;
  } else {
    if (!(bild_zaehler & 1)) {
      if (c_geld != g) { uint16_t d = (g - c_geld) >> 4; c_geld += d + 1; if (c_geld > g) c_geld = g; zeile_leer(1); text(1, 2, T_SCH_SCHADEN, 0, WEISS); geld(1, 30, c_geld, GELB); schaden_balken(c_geld); neu = 1; if (++c_piep == 5) { c_piep = 0; if (o_ton) ton_spiele(TON_PIEP, 60, 8, (int8_t)(c_geld >> 8)); } }
      else if (c_geld == 0 && c_balken == KEIN) { zeile_leer(1); text(1, 2, T_SCH_SCHADEN, 0, WEISS); geld(1, 30, 0, GELB); schaden_balken(0); neu = 1; }
    } else if (X_DING != c_ding || (c_ding_t && DING_W(c_ding - 1, 2) != c_ding_w)) { uint16_t t; if (c_ding != X_DING) c_ding_t = 100; c_ding = X_DING; c_ding_w = DING_W(c_ding - 1, 2); t = T_D_SCHORNSTEIN + DING_W(c_ding - 1, 4); zeilen_aus(3, 3); u = text_breite(t, 0); r = (30 - u - geld_breite(c_ding_w)) >> 1; text(3, r, t, 0, WEISS); geld(3, r + u + 2 + geld_breite(c_ding_w), c_ding_w, GELB); neu = 1; }
    else if (c_ding_t && !--c_ding_t) { zeilen_aus(3, 3); neu = 1; }
    meldung = 0;
  }
  if (neu) text_fertig();
}
static uint16_t rechnung(void) {
  uint16_t i, n = X_DINGE, g = X_GELD, z = 3, m = marken_bei(g), neu = g > schaden_best[haus - ANZAHL], sum = 0, dicht = 0;
  steuern = zeig = band = 0; anzeige_aus(); dunkel = 1; if (o_musik) ton_musik(MUSIK_GEWONNEN, 150);
  text(1, MITTE, T_SCH_RECHNUNG, 0, GELB); text(16, 3, T_SCH_SUMME, 0, WEISS); text_fertig(); warte(20);
  for (i = 0; i < n; i++) if (DING_W(i, 2)) dicht++;
  for (i = 0; i < n; i++) { uint16_t w = DING_W(i, 2); if (!w) continue; text(z, 3, T_D_SCHORNSTEIN + DING_W(i, 4), 0, WEISS); geld(z, 29, w, WEISS); z += dicht > 6 ? 1 : 2; sum += w; zeile_leer(16); text(16, 3, T_SCH_SUMME, 0, WEISS); geld(16, 29, sum, GELB); text_fertig(); if (o_ton) ton_spiele(TON_PIEP, 100, 8, (int8_t)i); warte(12); }
  zeile_leer(16); text(16, 3, T_SCH_SUMME, 0, WEISS); geld(16, 29, g, GELB); text_fertig(); warte(16);
  for (i = 0; i < 3; i++) { uint16_t v = m >> i & 1, s = 2 + (i << 3) + (i << 1); { uint16_t k = v ? Z_STERN | GELB : Z_STERN_LEER | WEISS; kachel(18, s + 3, k); kachel(18, s + 4, k + 1); } geld(19, s + 4 + (geld_breite(marke(i)) >> 1), marke(i), v ? GELB : WEISS); text_fertig(); if (v && o_ton) ton_spiele(TON_STERN, 127, 8, (int8_t)(i << 1)); warte(18); }
  if (neu) { schaden_best[haus - ANZAHL] = g; sichern(); text(21, MITTE, T_SCH_REKORD, 0, GELB); } else { text(21, 3, T_SCH_BESTE, 0, WEISS); geld(21, 29, schaden_best[haus - ANZAHL], WEISS); }
  text_fertig(); erst_ruhe();
  text(23, 3, T_ERG_NOCHMAL, 0, WEISS); text(23, 18, T_SNES_ZURUECK, 0, WEISS); text(25, 3, T_ERG_ANSEHEN, 0, WEISS); text_fertig();
  for (;;) { bild(); if (neu_t & (T_JOY_B | T_JOY_START)) { i = R_NOCHMAL; break; } if (neu_t & T_JOY_Y) { i = R_WAHL; break; } if (neu_t & T_JOY_L) ansehen(); }      /* ansehen zuletzt: das B, das es schliesst, gilt sonst gleich noch einmal */
  klick(TON_MENUE_OK); dunkel = 0; anzeige_aus(); return i;
}
static uint16_t schaden(void) {
  uint16_t still = 0, start = 0, los = 0;
  anzeige_aus(); lade(MO_SCHADEN); X_WERKZEUG = 2; musik(MUSIK_PLANUNG); steuern = zeig = 1; band = 3; schaden_neu();
  for (;;) {
    bild(); if (!los && X_ZUENDUNGEN) { los = 1; zeig = 0; band = 2; anzeige_aus(); schaden_neu(); if (o_musik) ton_musik_aus(4); }
    schaden_anzeige(los);
    if (X_ERGEBNIS && c_geld == X_GELD) { still++; if (still > 60 && (still > 400 || neu_t & (T_JOY_A | T_JOY_B | T_JOY_START) || (!(still & 7) && staub_dicht() < 3))) return rechnung(); continue; }
    if (taste & T_JOY_START) start = 1; else if (start) { uint16_t r; start = 0; r = pause(); if (r != KEIN) return r; if (los) zeig = 0; else band = 3; schaden_neu(); if (los) c_geld = X_GELD; }
  }
}
