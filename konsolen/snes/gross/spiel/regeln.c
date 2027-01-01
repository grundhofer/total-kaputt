/* Spielregeln: Vorrat, Kosten, gefallener Anteil, Ergebnis, Zug zurueck, Drehen, Feuer, Zeitlupe, Auftakt */
#include "welt.h"
#include "ton.h"
uint16_t br_n, modus, vorrat[5], gegeben[5];
static uint16_t br_c[BRAENDE], br_t[BRAENDE], glut_c[LADUNGEN], glut_n, glut_t;      /* Braende und Zuendstellen in Zellen von Blick 0 */
static uint16_t kranz_an, li_c[16], li_n, hell_da;      /* Feuerschein */
static uint16_t nach_t, nach_r, zl_da, zl_t, prozent, still, masse_alt, hat_zug, gemeldet, wart_t, liegt_t;
static uint16_t m_band, m_menge, m_draussen, m_fleck, m_vorrat[5], m_seil, m_seil_r, m_kosten, m_nb, m_blick, m_zuend, m_lad_n, m_br_n;
#define m_lad_c ((uint16_t *)0x7600)                    /* hinter SP, das nahe RAM ist voll */
#define m_lad_s ((uint16_t *)0x7610)
#define m_br_c  ((uint16_t *)0x7620)
#define m_br_t  ((uint16_t *)0x7630)
extern void kopie40(uint16_t ziel, uint16_t quelle, uint16_t n);      /* Sicherung der Zellen ab $F400 */

static void vorrat_zeigen(void) { X_HAMMER = vorrat[0]; X_KANONE = vorrat[1]; X_LADUNG = vorrat[2]; X_STUETZE = vorrat[3]; X_SEIL = vorrat[4]; }
void regeln_neu(void) {
  uint16_t i;
  modus = X_MODUS;
  for (i = 0; i < 3; i++) vorrat[i] = gegeben[i] = modus == 1 ? 999 : modus == MO_SCHADEN && i < 2 ? 0 : kopf[K_HAMMER + i];
  for (i = 3; i < 5; i++) { vorrat[i] = kopf[K_STUETZE - 3 + i]; if (modus == 1 && (vorrat[i] || i == 4)) vorrat[i] = 999; if (modus > MO_SCHAU) vorrat[i] = 0; gegeben[i] = vorrat[i]; }
  vorrat_zeigen(); nach_t = br_n = glut_n = li_n = kranz_an = hell_da = nach_r = zl_da = zl_t = prozent = still = hat_zug = gemeldet = wart_t = liegt_t = 0; masse_alt = BRIEF.masse;
  X_KOSTEN = X_GEFALLEN = X_NB_WEG = X_ERGEBNIS = X_BRAND_N = X_ZUENDUNGEN = X_STURZ = X_ZURUECK = X_EINGRIFFE = X_STARKE = X_BAHN = X_ZEITLUPE = X_GEWERTET = X_BAND = X_FEHLT = 0; D_ZL = 0;
  X_NB_VOLL = kopf[K_NACHBAR] | (uint16_t)kopf[K_NACHBAR + 1] << 8; X_ZUEND_MAX = modus == MO_SCHADEN ? 1 : modus ? 0 : kopf[K_ZUEND]; if (kopf[K_SCHUTZ] && modus == MO_LEVEL) X_NB_VOLL = kopf[K_SCHUTZ + 14] | (uint16_t)kopf[K_SCHUTZ + 15] << 8; X_ZIEL = kopf[K_ZIEL]; X_SPARSAM = kopf[K_SPARSAM];
  X_STARTZ = vor(kopf[K_START] | (uint16_t)kopf[K_START + 1] << 8); X_KLEIN = kopf[K_RADIUS] < 5; X_DREHBAR = 1; X_BEISEITE = BRIEF.masse; sp_neu();
}
uint16_t bewegt(void) { return fl_n || k_an || k_bau || BRIEF.stand; }

/* ---- Zug zurueck: ein Eingriff, solange noch kein Stueck gefallen ist */
void merken(void) {
  uint16_t i;
  X_EINGRIFFE = X_EINGRIFFE + 1; still = liegt_t = 0;             /* jeder Eingriff braucht seine Zeit, bis man ihn werten darf */
  if (BRIEF.fiel || bewegt()) { hat_zug = 0; X_ZURUECK = 0; return; }
  ereignisse(); kopie40(0xF400, B_WELT, 2560);
  k_sichern();
  for (i = 0; i < 5; i++) m_vorrat[i] = vorrat[i];
  m_seil = SP.seil_c; m_seil_r = SP.seil_r;
  m_band = band_ab; m_menge = sch_menge; m_draussen = sch_draussen; m_fleck = fleck_n; m_kosten = X_KOSTEN; m_nb = nb_weg; m_blick = blick; m_zuend = X_ZUENDUNGEN; m_lad_n = lad_n; m_br_n = br_n;
  for (i = 0; i < LADUNGEN; i++) { m_lad_c[i] = lad_c[i]; m_lad_s[i] = lad_s[i]; m_br_c[i] = br_c[i]; m_br_t[i] = br_t[i]; }
  hat_zug = 1;
}
void zug_zurueck(void) {
  uint16_t i, v = blick;
  if (!X_EINGRIFFE || modus > MO_SCHAU) return;
  if (BRIEF.fiel || bewegt()) { melde(E_MELDUNG, M_KEINZURUECK, 0, 0); return; }
  if (!hat_zug) { melde(E_MELDUNG, M_NUREINER, 0, 0); return; }
  still = liegt_t = 0;
  ereignisse(); kopie40(B_WELT, 0xF400, 2560);
  k_seil(0xffff, 0); k_zurueck();
  for (i = 0; i < 5; i++) vorrat[i] = m_vorrat[i];
  vorrat_zeigen(); X_KOSTEN = m_kosten; nb_weg = m_nb; X_ZUENDUNGEN = m_zuend; lad_n = m_lad_n; br_n = m_br_n;
  for (i = 0; i < LADUNGEN; i++) { lad_c[i] = m_lad_c[i]; lad_s[i] = m_lad_s[i]; br_c[i] = m_br_c[i]; br_t[i] = m_br_t[i]; }
  zuend_da = kugel_zeit = glut_n = 0; hat_zug = 0; prozent = 0; X_EINGRIFFE = X_EINGRIFFE - 1;
  band_ab = X_BAND = m_band; sch_menge = m_menge; sch_draussen = m_draussen; fleck_n = m_fleck; blick = m_blick; blick_setzen(v); SP.seil_c = m_seil; SP.seil_r = m_seil_r; seil_neu(); bild_neu();
  melde(E_TON, (int16_t)(100 << 8 | TON_LADUNG), 8, (uint16_t)-4);
}
void drehen(uint16_t um) { if (bewegt() || SP.los) return; ereignisse(); blick_setzen(blick + um & 3); seil_zeigen(); bild_neu(); melde(E_TON, (int16_t)(90 << 8 | TON_MENUE_WAHL), 8, 0); }

/* ---- Feuer: hoechstens 8 Bloecke, jeder verliert 10 Energie je Sekunde und brennt damit rund 4 s; nach 2 s springt es auf einen Nachbarn, am Ende auf alle */
static const __far int16_t um[6] = {256, 1, -1, -16, 16, -256};
static uint16_t brennt(uint16_t c) { uint16_t i; for (i = 0; i < br_n; i++) if (br_c[i] == c) return 1; return 0; }
/* ---- Feuerschein: der brennende Block und seine Nachbarn bekommen die warme Palette, der aeussere Kranz flackert. Zellen von Blick 0; in der Lastansicht ruht er */
#define LK ((uint8_t *)B_LK)
static uint16_t ab(uint16_t a, uint16_t b) { return a > b ? a - b : b - a; }
static uint16_t beschienen(uint16_t c) {
  uint16_t i, h = c >> 8, d = c >> 4 & 15, x = c & 15, e;
  for (i = 0; i < br_n; i++) {
    uint16_t b = br_c[i]; e = ab(h, b >> 8); if (e > 1) continue;
    e += ab(d, b >> 4 & 15); if (e > 2) continue; e += ab(x, b & 15);
    if (e < 2 || (e == 2 && kranz_an >> i & 1)) return 3 << 2;
  }
  return 0;
}
static void licht_um(uint16_t c) {
  static const __far int16_t kreuz[19] = {0, 256, -256, 16, -16, 1, -1, 272, 240, -240, -272, 257, 255, -255, -257, 17, 15, -15, -17}; uint16_t i;
  for (i = 0; i < 19; i++) {
    uint16_t o = c + kreuz[i], v; uint8_t f;
    if (o >= 2560 || !(o & 15) || !(o & 0xf0)) continue;
    v = vor(o); f = (uint8_t)beschienen(o); if (LK[v] == f) continue;
    LK[v] = f; if (WELT[v] && WELT[v] != 255) setze_ev(v, WELT[v]);
  }
}
static void licht_melden(uint16_t c) { if (li_n < 16) li_c[li_n++] = c; }
void licht_neu(void) { uint16_t i; if (!br_n && !hell_da) return; for (i = 0; i < 2560; i += 2) *(uint16_t *)(B_LK + i) = 0; hell_da = br_n; D_LV = br_n ? 1 : 0; li_n = 0; for (i = 0; i < br_n; i++) licht_um(br_c[i]); }
static uint16_t zuende_an(uint16_t c) {
  uint16_t v;
  if (br_n >= BRAENDE || c >= 2048 || !(c & 15) || !(c & 0xf0) || brennt(c)) return 0;
  v = vor(c); if (kernstoff(v) != ST_HOLZ || !im_haus(v)) return 0;
  br_c[br_n] = c; br_t[br_n] = 0; br_n++; licht_melden(c); return 1;
}
void feuer(uint16_t c) { if (modus != 1 && !kopf[K_FEUER]) return; if (glut_n < LADUNGEN) { glut_c[glut_n] = zur(c); glut_n++; } glut_t = 3; }
static void glut(uint16_t c) {                          /* die naechsten Holzbloecke bis 3,5 Bloecke weit */
  static const __far uint8_t quadrat[7] = {9, 4, 1, 0, 1, 4, 9}; uint16_t r, h, d, x, n;
  for (r = 1; r < 13 && br_n < BRAENDE; r++) for (h = 0; h < 7; h++) {
    if (quadrat[h] > r) continue;
    for (d = 0; d < 7; d++) { n = quadrat[h] + quadrat[d]; if (n > r) continue; for (x = 0; x < 7; x++) if (n + quadrat[x] == r) zuende_an(c + ((h - 3) << 8) + ((d - 3) << 4) + x - 3); }
  }
}
void feuer_takt(void) {
  uint16_t i, j, n = 0; volatile __far uint16_t *p = (volatile __far uint16_t *)BRAND_ADR;
  if (glut_n && !--glut_t) { for (i = 0; i < glut_n; i++) glut(glut_c[i]); glut_n = 0; if (br_n && !(gemeldet & 1)) { gemeldet |= 1; melde(E_MELDUNG, M_BRENNT, 0, 0); } }
  for (i = 0; i < br_n; i++) {
    uint16_t c = br_c[i], t = br_t[i] + 1, v = vor(c);
    if (!im_haus(v) || t > 95) { if (t > 60) for (j = 0; j < 6; j++) zuende_an(c + um[j]); licht_melden(c); continue; }      /* verbrannt oder abgefallen */
    if (t == 20 || t == 40 || t == 60 || t == 80) k_treffer(v, ST_UNTEN, 10);      /* der Entwurf nennt 4 s je Block; hier 2,7 s, sonst wartet man in Level 7 ueber eine halbe Minute */
    if (t == 40) for (j = 0; j < 6; j++) if (zuende_an(c + um[j])) break;
    if (!((takt + i) & 15)) melde(E_STAUB, bx(v), by(v) - 10, 30);
    if (!((takt + (i << 1) + i) & 7)) melde(E_FUNKE, bx(v) + (int16_t)(rnd() & 7) - 4, by(v) - 4, 0);
    if (!((takt + i) & 3) && rnd() & 1) { kranz_an ^= 1 << i; licht_melden(c); }
    br_c[n] = c; br_t[n] = t; n++; p[0] = bx(v); p[1] = by(v); p += 2;
  }
  br_n = n; X_BRAND_N = n;
  if (n && !modus && prozent < X_ZIEL && !fl_n && !k_an) { if (++wart_t == 150) melde(E_MELDUNG, M_WARTEN, 0, 0); else if (wart_t == 390) wart_t = 0; } else wart_t = 0;      /* warten ist richtig: das sagt das Spiel auch */
  if (li_n && !X_ANSICHT) { if (!D_LV) licht_neu(); for (i = 0; i < li_n; i++) licht_um(li_c[i]); }
  li_n = 0;
}

/* ---- Zeitlupe: bis zum Aufprall, hoechstens 4 s, einmal je Versuch, wenn ein grosses Stueck geht oder ein Viertel in einer Sekunde faellt */
void zeitlupe(void) { if (zl_da) return; zl_da = 1; zl_t = 130; X_ZEITLUPE = 1; X_STURZ = 1; D_ZL = 1; }
void aufgeprallt(void) { if (zl_t > 1) zl_t = 1; nach_r = 160; }      /* mit dem Aufprall ist die Zeitlupe vorbei */

/* ---- Auftakt: 1 Zielhaus rot, 2 dazu alles, was heil bleiben soll, gruen. Nutzt die Farben der Lastansicht */
void auftakt(uint16_t was) {
  uint16_t c; uint8_t *lk = (uint8_t *)B_LK;
  if (was) for (c = 0; c < 2560; c++) { uint8_t z = WELT[c], a = z & 31, f = 0; if (z) f = IST_NACHBAR(a) || im_schutz(c) ? (was == 2 ? 5 << 2 : 0) : was == 1 ? 3 << 2 : 0; lk[c] = f; }
}

/* Nach dem Aufprall rieselt es noch, erst dicht, dann einzeln: Koerner loesen sich oben von Schutt und rissigen Bloecken */
static void nachrieseln(void) {
  uint16_t r = rnd(), c; uint8_t z = 0;
  nach_r--; if (nach_r == 90 || nach_r == 40) klang(TON_RIESELN, nach_r == 90 ? 56 : 34, 0x77, nach_r == 90 ? -1 : 1);
  if ((r >> 8 & 127) > nach_r || takt & 1 || !(r & 15) || !(r & 0xf0)) return;
  for (c = 0x700 | (r & 255); c >= 256; c -= 256) if ((z = WELT[c]) != 0) break;
  if (c < 256 || z == 255 || !(IST_SCHUTT(z & 31) || z & 0x40)) return;
  melde(E_RIESEL, bx(c), by(c), boden_y(c) + 4);
}

void regeln_takt(void) {
  uint16_t weg, voll = BRIEF.masse_voll, m = BRIEF.masse;
  if (zl_t && !--zl_t) { X_ZEITLUPE = 0; D_ZL = 0; nach_t = 50; nach_r = 160; }
  if (nach_r) nachrieseln();
  if (nach_t && !--nach_t) X_STURZ = 2;                 /* die Anzeige kommt erst wieder, wenn sich der Staub gelegt hat */
  if (!(takt & 31)) { weg = masse_alt > m ? masse_alt - m : 0; masse_alt = m; if (weg << 2 >= voll && !knall_da()) zeitlupe(); }      /* was der Sprengstoff selbst zertruemmert, ist kein Sturz: sonst ist die Zeitlupe schon vorbei, wenn das Haus faellt */
  weg = voll - m; X_BEISEITE = m; 
  /* der Kern gibt ein Stueck ab, bevor man es fallen sieht: das grosse zaehlt erst ab dem Aufprall, der Rest, sobald er faellt, und nichts auf einen Schlag */
  if (k_an == 1) { extern uint16_t masse; weg = weg > masse ? weg - masse : 0; }
  if (!BRIEF.stand && !k_bau) { uint16_t n = bewegt() ? 2 : 100; while (n-- && prozent < 100 && mul16((s16)(prozent + 1), (s16)voll) <= mul16(100, (s16)weg)) prozent++; }
  X_GEFALLEN = prozent; vorrat_zeigen(); X_ZURUECK = hat_zug && !BRIEF.fiel && !fl_n; X_DREHBAR = !bewegt();
  if (nb_weg && modus != MO_SCHADEN && !(gemeldet & 2)) { gemeldet |= 2; melde(E_MELDUNG, kopf[K_SCHUTZ] ? M_SCHUTZ : M_NACHBAR, 0, 0); band_reissen(); }
  X_NB_WEG = nb_weg; sp_takt();
  if (X_ERGEBNIS == 2 && !X_GEWERTET && (bewegt() || BRIEF.ae_n)) X_ERGEBNIS = still = 0;      /* es bricht doch noch, und die Wertung steht noch nicht im Bild */
  if (modus || X_ERGEBNIS || !X_EINGRIFFE) return;
  if (bewegt() || BRIEF.ae_n || zuend_da || kugel_zeit || ((br_n || glut_n) && prozent < X_ZIEL)) still = 0; else still += X_RUHT ? 8 : 1;      /* kommt der Kern nicht zur Ruhe, zaehlt nach 8 s, was liegt */
  if (still < 240) { X_FEHLT = 0; return; }
  still = 240;
  if ((nb_weg << 3) + (nb_weg << 1) > X_NB_VOLL) X_ERGEBNIS = 3;
  else if (prozent >= X_ZIEL) { X_ERGEBNIS = 1; if (!band_ab && !schutt_sauber()) { melde(E_MELDUNG, M_BAND, 0, 0); band_reissen(); } }
  else if (!vorrat[0] && !vorrat[1] && !(vorrat[4] && SP.seil_c == 0xffff) && (X_ZUEND_MAX ? X_ZUENDUNGEN >= X_ZUEND_MAX : !vorrat[2] && !lad_n)) X_ERGEBNIS = 2;
  else {                                                /* es ruht, und es ist noch Werkzeug da: dem Spieler sagen, woran er ist. Nach einem Schlag erst, wenn er 3 s nichts tut */
    uint16_t liegt = prozent > 24 || X_STURZ; if (liegt) X_FEHLT = 1;
    if (liegt_t < 60 && ++liegt_t == (liegt ? 1 : 60)) { melde(E_MELDUNG, liegt ? M_ZUWENIG : BRIEF.voll_l > 95 ? M_KNAPP : M_HAELT, 0, 0); liegt_t = 60; }
  }
}
