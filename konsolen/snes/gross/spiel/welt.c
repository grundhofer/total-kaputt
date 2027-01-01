/* Zellen des Bildgitters: Ereignisse des Kerns umsetzen, loses Material, Schutt, Nachbar, Stoesse zurueck an den Kern */
#include "welt.h"
#include "ton.h"
uint16_t ev_n, fl_n, land_n, xt[LAGEN + 16], yt[LAGEN + 16], lagen[LAGEN + 1], offen;       /* kennt der erzeugte Assembler. Je 8 Plaetze fuer x und d, dahinter die Lagen */
uint16_t lad_radius;                                    /* halbe Bloecke, je Level */
uint16_t nb_weg, blick; const __far uint8_t *kopf;      /* zerstoerte Bloecke des Nachbarn; Blickrichtung 0 bis 3 */
uint16_t band_ab, sch_menge, sch_draussen;              /* Absperrband gerissen; Schutt insgesamt und ausserhalb der Baustelle, 1 Block = 10 */
static uint16_t zufall, spalte_an[256], bl_da, funken, knarrte;
#define STOESSE 6
static uint16_t st_c[STOESSE], st_v[STOESSE], st_g[STOESSE], st_n;

void zufall_neu(void) { zufall = 0x3a71; }
uint16_t rnd(void) { zufall ^= zufall << 7; zufall ^= zufall >> 9; zufall ^= zufall << 8; return zufall; }
void melde(uint16_t art, int16_t x, int16_t y, uint16_t g) {
  uint16_t p = X_RING; volatile __far uint16_t *r = (volatile __far uint16_t *)(RING_ADR + ((p & 63) << 3));
  r[0] = art; r[1] = x; r[2] = y; r[3] = g; X_RING = p + 1;
}
int16_t bx(uint16_t c) { return 128 + (((int16_t)(c & 15) - (int16_t)(c >> 4 & 15)) << 3); }
int16_t boden_y(uint16_t c) { return 72 + (((c & 15) + (c >> 4 & 15)) << 2); }
int16_t by(uint16_t c) { return boden_y(c) - ((c >> 8) << 3); }
void setze_ev(uint16_t c, uint16_t v) { uint16_t n = ev_n; EV[n >> 1] = c; EV[(n >> 1) + 1] = v; ev_n = n + 4; if (n > 4000) ereignisse(); }
uint16_t stoff(uint8_t z) { return ROLLE(z & 31) >> 4 & 3; }      /* 0 Mauer, 1 Beton und Glas, 2 Holz: Aussehen von Schutt und Splittern */
/* hoechstens ein paar je Takt, sonst verdraengen sie einander */
void splitter_bei(uint16_t c, uint16_t art) { if (funken > 7) return; funken++; melde(art, bx(c), by(c), boden_y(c) + (rnd() & 15)); }

/* Fenster sehen gleich aus, ob Mauer (16) oder Glasscheibe (2) dahinter steckt. Beim Loesen steht der Block noch an seinem Platz:
   echtes Glas bekommt Rissstufe 3, Mauer hoechstens 2, daran erkennt die Landung das Gewicht */
static const __far uint8_t *stoffe;
uint16_t vor(uint16_t c) { return (c & 0xff00) | ((const __far uint8_t *)A_BLICK)[blick << 8 | (c & 255)]; }
uint16_t zur(uint16_t c) { return (c & 0xff00) | ((const __far uint8_t *)A_BLICK)[0x400 + (blick << 8) + (c & 255)]; }
uint16_t kernstoff(uint16_t c) {
  uint16_t h, d, x; c = zur(c); h = c >> 8; d = c >> 4 & 15; x = c & 15;
  if (h > 7 || d < 1 || d > 10 || x < 1 || x > 10) return ST_LEER;
  return stoffe[(h << 6) + (h << 5) + (h << 2) + ((10 - d) << 3) + ((10 - d) << 1) + x - 1];
}
static uint8_t scheibe(uint16_t c, uint8_t z) {
  uint16_t a = z & 31;
  if (a < F_OL || a > F_UR) return z;
  if (kernstoff(c) == ST_GLAS) return z | 0x60;
  return (z & 0x60) == 0x60 ? (z & 0x9f) | 0x40 : z;
}
static uint16_t gewicht(uint8_t z) {                    /* wie im Kern: Mauer 16, Beton 20, Holz 4, Glas 2 Sechzehntel */
  static const __far uint8_t g[4] = {16, 20, 4, 2}; uint16_t a = z & 31;
  if (a >= F_OL && a <= F_UR) return (z & 0x60) == 0x60 ? 2 : 16;
  return g[ROLLE(a) >> 6];
}
/* Dachschraegen: die Lage (0 bis 7, 0 = faellt nach vorn, je 45 Grad weiter nach rechts) steht bei den Raeumen im ROM, Bit 0 bis 3 + 1. Beim Drehen wandert sie mit, die Zellart folgt aus ihr */
static const __far uint8_t keil[16] = {WALM_K, WALM_K, WALM_K, KEIL_KB, KEIL_KB, KEIL_KH, KEIL_KL, KEIL_KL, WALM_Z, WALM_Z, WALM_Z, KEIL_ZB, KEIL_ZB, KEIL_ZH, KEIL_ZL, KEIL_ZL};
uint16_t lage(uint16_t c) { return (kopf - 800 - 2560)[zur(c)] - 1 + (blick << 1) & 7; }
void lose(uint16_t c, uint16_t warte) {                 /* faellt im Gitter; was darauf liegt oder zum Zubehoer gehoert, kommt mit */
  uint16_t s = c & 255;
  for (;;) {
    uint8_t z = WELT[c], a;
    if (!z || z == 255) return;
    WELT[c] = (IST_KEIL(z & 31) ? DACH : scheibe(c, z)) | 0x80; if (IST_NACHBAR(z & 31)) { nb_weg++; verloren(c); }
    if (!spalte_an[s]) { spalte_an[s] = 1; FV[s] = 0; FF[s] = 0; FW[s] = warte; FL[fl_n >> 1] = s; fl_n += 2; }
    c += 256; if (c >= 2560) return;
    z = WELT[c]; a = z & 31; if (LOSE_(z) || IST_KERN(a)) return;
  }
}
void leere(uint16_t c) {                                /* Zelle ist weg */
  uint8_t z; setze_ev(c, 0); if (c >= 2304) return;
  z = WELT[c + 256]; if (z && z != 255 && !LOSE_(z) && !IST_KERN(z & 31)) lose(c + 256, 1);
}
void spalten_neu(void) { uint16_t i; for (i = 0; i < 256; i++) spalte_an[i] = 0; for (i = 0; i < fl_n; i += 2) spalte_an[FL[i >> 1]] = 1; }

/* ---- Nachbarhaus: keine Statik, nur Risse und Loecher; was keinen Halt darunter hat, faellt (leere) */
void nachbar_treffer(uint16_t c, uint16_t stufe) {
  uint8_t z = WELT[c]; uint16_t r = (z >> 5 & 3) + stufe;
  if (LOSE_(z) || !IST_NACHBAR(z & 31)) return;
  if (r > 3) { nb_weg++; verloren(c); leere(c); splitter_bei(c, r & 1 ? E_SPLITTER : E_BLOCK); } else setze_ev(c, (z & 0x9f) | r << 5);
}
/* Schuttbild nach dem Stoff (0 Mauer, 1 Beton und Glas, 2 Holz), je drei Zeichnungen, Ziegel in zwei Koernungen */
static uint16_t schuttbild(uint16_t st, uint16_t r) { uint16_t n = r & 3; if (n == 3) n = 0; return SCHUTT + n | (st == 2 ? 3 << 5 : st == 1 && r & 12 ? 2 << 5 : (r >> 4 & 1) << 5); }
/* ---- Absperrband: der Schutt soll auf der Baustelle bleiben (kern2/level/wertung.mjs). Gezaehlt wird, wo jeder gefallene Block liegen bleibt oder zerbroeselt */
static uint16_t baustelle(int16_t x, int16_t d) {
  uint16_t v, a, b; for (v = blick; v; v--) { int16_t h = x; x = 16 - d; d = h; }      /* Bild -> Blick 0 */
  a = (uint16_t)(x + 8); b = (uint16_t)(d + 8); if (a > 31 || b > 31) return 0;
  return kopf[K_BAND + (b << 2) + (a >> 3)] >> (a & 7) & 1;
}
void schutt_zaehlen(int16_t x, int16_t d, uint16_t n) { sch_menge += n; if (!baustelle(x, d)) sch_draussen += n; }
uint16_t schutt_sauber(void) { return (sch_draussen << 2) + sch_draussen <= sch_menge << 1; }      /* lv_sauber(): hoechstens 40 % draussen */
/* Das Band reisst: der Boden mit dem haengenden Band wird untergelegt, an den Pfosten fliegen Fetzen */
void band_reissen(void) {
  uint16_t c, n = 0, d, x; if (band_ab) return;
  band_ab = 1; X_BAND = 1; boden_setzen(); alles_neu();
  for (d = 1; d < 16; d++) for (x = 1; x < 16; x++) if (!(x + d & 1) && n < 14) {
    uint16_t i = baustelle((int16_t)x, (int16_t)d); c = d << 4 | x;
    if (!WELT[c] && (i != baustelle((int16_t)x - 1, (int16_t)d) || i != baustelle((int16_t)x, (int16_t)d - 1))) { melde(n & 1 ? E_SPLITTER + 3 : E_SPLITTER, bx(c), by(c) - 6, boden_y(c) + 2); n++; }
  }
  klang(TON_BRUCH_HOLZ, 120, 0x77, 5);
}
/* Auf dem heilen Nachbarhaus bleibt nichts liegen, es zerspringt dort: Truemmer auf dem Dach und "NACHBAR HEIL" widersprechen sich */
static uint16_t aufs_dach(uint16_t c) { uint8_t z = WELT[c]; return !nb_weg && !LOSE_(z) && IST_NACHBAR(z & 31); }
void schutt(int16_t x, int16_t d, uint16_t hoch, uint16_t st, uint16_t menge) {      /* menge: so viel zaehlt der Brocken fuer das Absperrband */
  uint16_t c, h, b = schuttbild(st, rnd()); if (menge) schutt_zaehlen(x, d, menge);
  if (x < 1 || x > 15 || d < 1 || d > 15) { aussen(x, d, b); return; }
  c = (uint16_t)d << 4 | (uint16_t)x; if (aufs_dach(c)) return;
  for (h = 0; h < hoch; h++, c += 256) if (!WELT[c]) { setze_ev(c, b); ereignisse(); return; }
}

/* ---- Boden: je Dreieck ein Eintrag in AB, der den festen Boden ersetzt. 1 Schatten des grossen Stuecks, 2 Brandfleck, sonst Schutt, der ausserhalb des Gitters liegt */
#define AB ((uint16_t *)B_AB)
#define AUSSEN 72
static int8_t au_x[AUSSEN], au_d[AUSSEN]; static uint8_t au_z[AUSSEN]; static uint16_t au_n, au_neu, flecken[LADUNGEN]; uint16_t fleck_n;      /* Orte in Blick 0 */
static const __far int16_t dreieck[6] = {-2, 0, 62, 126, 64, 128};
extern void warteschlange(uint16_t platz);              /* Dreieck neu nachschlagen */
static int16_t platz(int16_t x, int16_t d, int16_t h) { /* wie eslot.bin, aber auch ausserhalb des Gitters; -1 nicht im Bild */
  int16_t s = x + d - (h << 1) + 18, c = x - d + 16;
  if (s < 0 || s > 50 || c < 1 || c > 31) return -1;
  return (s << 6) + (c << 1);
}
static void boden_setz(int16_t x, int16_t d, uint16_t v, uint16_t statt) {      /* beide Dreiecke eines Bodenfelds, aber nur, wo gerade statt steht */
  int16_t p = platz(x, d, -1); if (p < 0) return;
  if (AB[p >> 1] == statt) { AB[p >> 1] = v; warteschlange((uint16_t)p); } p -= 2; if (AB[p >> 1] == statt) { AB[p >> 1] = v; warteschlange((uint16_t)p); }
}
void schatten(int16_t x, int16_t d) { boden_setz(x, d, 1, 0); }
void schatten_weg(void) { uint16_t i; for (i = 0; i < 3456; i += 2) if (AB[i >> 1] == 1) { AB[i >> 1] = 0; warteschlange(i); } }
void brandfleck(uint16_t c) { if (c < 512 && fleck_n < LADUNGEN) flecken[fleck_n++] = zur(c); flecken_legen(); }
void flecken_legen(void) {
  uint16_t i; int16_t a, b;
  for (i = 0; i < fleck_n; i++) { uint16_t c = vor(flecken[i]); int16_t x = (int16_t)(c & 15), d = (int16_t)(c >> 4 & 15); for (a = -1; a < 2; a++) for (b = -1; b < 2; b++) if (!(a && b)) boden_setz(x + a, d + b, 2, 0); }
}
void aussen(int16_t x, int16_t d, uint16_t b) {
  uint16_t i, v; int16_t p = platz(x, d, 0); if (p < 0) return;
  for (v = blick; v; v--) { int16_t h = x; x = 16 - d; d = h; }      /* Bild -> Blick 0 */
  for (i = 0; i < au_n; i++) if (au_x[i] == x && au_d[i] == d) return;
  if (au_n == AUSSEN) return;
  au_x[au_n] = (int8_t)x; au_d[au_n] = (int8_t)d; au_z[au_n] = (uint8_t)b; au_n++; au_neu = 1;
}
void aussen_legen(uint16_t immer) {                     /* alles neu, von hinten nach vorn: jede Zeichnung deckt die dahinter */
  uint8_t *reihe = (uint8_t *)0x7180; int16_t *ort = (int16_t *)0x7200;      /* Arbeitsplatz, bis $7290 */
  uint16_t i, k, t, von = 255, bis = 0; if ((!au_neu && !immer) || !au_n) return;
  au_neu = 0;
  for (i = 0; i < au_n; i++) {
    int16_t x = au_x[i], d = au_d[i]; for (k = blick; k; k--) { int16_t h = x; x = d; d = 16 - h; }
    ort[i] = platz(x, d, 0); t = (uint16_t)(x + d + 20); reihe[i] = (uint8_t)t; if (t < von) von = t; if (t > bis) bis = t;
  }
  for (t = von; t <= bis; t++) for (i = 0; i < au_n; i++) {
    int16_t p; if (reihe[i] != (uint8_t)t || (p = ort[i]) < 0) continue;
    for (k = 0; k < 6; k++) {
      uint16_t q = (uint16_t)(p + dreieck[k]), e;
      if (q >= 3456) continue;
      e = *(const __far uint16_t *)(((uint32_t)ORT[level].tab << 16) + ((uint32_t)(au_z[i] | k << 7 | (k < 4 ? 0x4000 : 0)) << 1));
      if (AB[q >> 1] != e) { AB[q >> 1] = e; warteschlange(q); }
    }
  }
}
void boden_leer(uint16_t auch) { uint16_t i; for (i = 0; i < 1728; i++) AB[i] = 0; if (auch) au_n = fleck_n = 0; else { flecken_legen(); aussen_legen(1); } }

/* ---- Stoesse: sammeln je Takt, dann als Schlag und als Auflast an den Kern. v in 1/256 Block je Takt */
void stoss_melden(uint16_t c, uint16_t v, uint16_t g) {
  uint16_t i, m = 0;
  for (i = 0; i < st_n; i++) { if (st_c[i] == c) { st_g[i] += g; if (v > st_v[i]) st_v[i] = v; return; } if (st_g[i] < st_g[m]) m = i; }
  if (st_n < STOESSE) m = st_n++; else if (st_g[m] >= g) return;
  st_c[m] = c; st_v[m] = v; st_g[m] = g;
}
void stoesse_abgeben(void) {
  uint16_t i;
  for (i = 0; i < st_n; i++) {
    uint16_t v = st_v[i]; u32 w = (u32)mul16((s16)v, (s16)st_g[i]) >> 4;       /* Vertrag: masse * v / (n * 0,0218), n = 3 Takte, v in 1/256 */
    k_treffer(st_c[i], ST_UNTEN, (uint16_t)(mul16((s16)v, (s16)v) >> 9));      /* Energie: ein Ziegel mit 0,7 Block je Takt bricht einen Ziegel [angenommen] */
    k_auflast(st_c[i], w > 8000 ? 8000 : (uint16_t)w, 3);
  }
  st_n = 0;
}

static const __far uint8_t haufen[10] = {6, 11, 14, 15, 15, 15, 15, 15, 15, 15};      /* von 16 Bloecken zerfallen so viele, je nach Hoehe */
void landungen(void) {
  uint16_t i, n = land_n;
  for (i = 0; i < n; i += 4) {
    uint16_t c = LAND[i >> 1], v = LAND[(i >> 1) + 1], r = rnd(), u = c - 256, m; uint8_t z = WELT[c];
    if (!LOSE_(z)) continue;
    if (c >= 256) {
      uint8_t w = WELT[u], a = w & 31;
      if (w && w != 255 && !LOSE_(w)) { if (IST_NACHBAR(a)) { if (v > 80) nachbar_treffer(u, v > 180 ? 2 : 1); } else if (IST_KERN(a) && v > 30) stoss_melden(u, v, gewicht(z)); }
    }
    m = IST_NACHBAR(z & 31) || IST_SCHUTT(z & 31) ? 0 : 10;      /* Schutt, der nachrutscht, ist schon gezaehlt */
    if (v > 60 && (r & 15) < haufen[c >> 8]) {
      setze_ev(c, 0);
      if (c >= 512 && !(r & 0x3000)) schutt((int16_t)(c & 15) + (int16_t)(r >> 8 & 3) - 1, (int16_t)(c >> 4 & 15) + (int16_t)(r >> 10 & 3) - 1, 2, stoff(z), m); else if (m) schutt_zaehlen((int16_t)(c & 15), (int16_t)(c >> 4 & 15), m);
      if ((z & 31) >= F_OL && (z & 31) <= F_UR && r & 0x40) splitter_bei(c, E_SPLITTER + 3);
      else if ((r & 0xc0) == 0x40) splitter_bei(c, (r & 0x20 ? E_SPLITTER : E_BLOCK) + stoff(z));
    } else {                                            /* Schutt bleibt nicht als Turm stehen: er rutscht dorthin, wo daneben zwei Bloecke Luft sind */
      static const __far int16_t seite[8] = {16, 1, -1, -16, 1, 16, -16, -1}; uint16_t j, w = r >> 9 & 4;
      if (c >= 256) for (j = 0; j < 4; j++) {
        uint16_t nb = c + seite[w + j]; if (!(nb & 15) || !(nb & 0xf0) || WELT[nb] || WELT[nb - 256]) continue;
        setze_ev(c, 0); c = nb - 256; while (c >= 256 && !WELT[c - 256]) c -= 256;
        break;
      }
      if (c >= 256 && aufs_dach(c - 256)) { setze_ev(c, 0); splitter_bei(c, E_SPLITTER + stoff(z)); } else setze_ev(c, schuttbild(stoff(z), r >> 4));
      if (m) schutt_zaehlen((int16_t)(c & 15), (int16_t)(c >> 4 & 15), m);
    }
    if (!(r & 0x0c00) || i == 0) melde(E_STAUB, bx(c), by(c) + 4, 40);
  }
  land_n = 0; if (n) klang_aufprall(n >> 2, LAND[1], LAND[0]);
  if (n > 40) melde(E_WACKEL, 2 + (n > 80), 0, 0);
}

/* ---- Was der Kern gemeldet hat */
static const __far uint8_t bruch_art[8] = {0, 0, 2, 1, 1, 0, 0, 0};
void kern_lesen(void) {
  uint16_t i, n; funken = 0;
  n = BRIEF.kr_n; for (i = 0; i < n; i++) { verloren(BRIEF.kr[i]); lose(BRIEF.kr[i], rnd() & 3); }
  n = BRIEF.bl_n; for (; bl_da < n; bl_da++) { uint16_t c = BLOCK[bl_da]; verloren(c); if (WELT[c] && WELT[c] != 255) WELT[c] |= 0x80; }      /* gehoert dem Stueck: Aenderungen gehen es nichts mehr an */
  if (BRIEF.stand == 3) { stueck_neu(); BRIEF.stand = 0; BRIEF.bl_n = 0; bl_da = 0; }
  n = BRIEF.ae_n;
  for (i = 0; i < n; i++) {
    uint16_t c = BRIEF.ae[i].zelle; uint8_t z = WELT[c], r = BRIEF.ae[i].riss;
    if (!z || LOSE_(z) || !IST_KERN(z & 31)) continue;
    if (!BRIEF.ae[i].stoff) { verloren(c); leere(c); } else if ((z >> 5 & 3) != r) setze_ev(c, (z & 0x1f) | (uint16_t)r << 5);
  }
  n = BRIEF.er_n;
  for (i = 0; i < n; i++) {
    uint16_t c = BRIEF.er[i].zelle, w = BRIEF.er[i].wert, r = rnd(); uint8_t a = BRIEF.er[i].art;
    klang_ereignis(a, c, w); if (a == ST_E_ZERSTOERT && c == schlag_zelle) { sperre = 10; schlag_zelle = 0xffff; }
    if (a == ST_E_ZERSTOERT) { splitter_bei(c, (r & 0x30 ? E_SPLITTER : E_BLOCK) + bruch_art[w & 7]); if (w == ST_GLAS) splitter_bei(c, E_SPLITTER + 3); if (!(r & 3)) melde(E_STAUB, bx(c), by(c), 34); }
    else if (a == ST_E_BRUCH) { splitter_bei(c, E_SPLITTER + stoff(WELT[c])); if (!(r & 7)) { melde(E_STAUB, bx(c), by(c), 28); melde(E_WACKEL, 1, 0, 0); } }
    else if (a == ST_E_RISS) { if (!(r & 3)) splitter_bei(c, E_RIESEL); if (!(r & 0x70)) melde(E_STAUB, bx(c), by(c), 26); }
    else if (a == ST_E_KNARREN) { if (!knarrte) { knarrte = 1; melde(E_MELDUNG, M_KNARRT, 0, 0); } if (!(r & 7)) splitter_bei(c, E_RIESEL); }
    else if (a == ST_E_GELOEST) melde(E_WACKEL, 2, 0, 0);
  }
}

void welt_laden(uint16_t nr) {
  uint16_t i; const __far uint8_t *q = (const __far uint8_t *)SATZ_ADR(nr);
  D_TB = 0; *(volatile __far uint8_t *)(0x000002UL + TB_ADR) = ORT[nr].tab;
  for (i = 0; i < 4096; i += 2) { *(uint16_t *)(B_WELT + i) = 0; *(uint16_t *)(B_RAUM + i) = 0; }
  for (i = 0; i < 2560; i += 2) { *(uint16_t *)(B_WELT + i) = *(const __far uint16_t *)(q + i); *(uint16_t *)(B_RAUM + i) = *(const __far uint16_t *)(q + 2560 + i) & 0x3030; *(uint16_t *)(B_LK + i) = 0; *(uint16_t *)(0xEA00 + i) = 0; }
  for (i = 0; i < 256; i++) WELT[(int16_t)i - 256] = 255;
  boden_leer(1); stoffe = q + 0x1400; kopf = q + 0x1400 + 800; lad_radius = kopf[K_RADIUS]; nb_weg = band_ab = sch_menge = sch_draussen = 0; blick = BRIEF.blick = 0;
  zufall = 0x3a71; ev_n = fl_n = land_n = 0; bl_da = 0; st_n = knarrte = 0; spalten_neu();
}

/* ---- Durchblick: Sichtstrahlen, als stuende kein Nachbar da. Danach steht er wieder im Gitter: Statik, Schatten und Kanten merken nichts, und sein Grundriss bleibt als Schatten am Boden.
   MK ist frei, solange kein Stueck faellt */
void strahlen_ohne(void) {
  uint16_t c;
  for (c = 0; c < 2560; c++) { uint8_t z = WELT[c]; MK[c] = 0; if (z && IST_NACHBAR(z & 31) && !LOSE_(z)) { MK[c] = z; WELT[c] = 0; } }
  strahlen();
  for (c = 0; c < 2560; c += 2) if (*(uint16_t *)(MK + c)) { if (MK[c]) WELT[c] = MK[c]; if (MK[c + 1]) WELT[c + 1] = MK[c + 1]; *(uint16_t *)(MK + c) = 0; }
}

/* ---- Ansicht drehen: das Bildgitter wird umsortiert, der Kern bleibt, wie er ist. Nur wenn nichts faellt */
#define ZWISCHEN ((uint8_t *)0xFE00)
void boden_setzen(void) {
  uint16_t o = ORT[level].grund_ab, i, b = ORT[level].grund; for (i = blick + (band_ab && ORT[level].boeden > 4 ? 4 : 0); i; i--) o += GRUND_SATZ;      /* je Level eine Bank: erst vier Blicke mit heilem, dann vier mit gerissenem Band */
  D_GZ = o; *(volatile __far uint8_t *)0x0000bcUL = (uint8_t)b; D_GD = o + GRUND_SATZ / 2; *(volatile __far uint8_t *)0x0000bfUL = (uint8_t)b;
}
void blick_setzen(uint16_t v) {
  uint16_t c, b; const __far uint8_t *t, *q = kopf - 800 - 2560;
  if (blick != v) {                                     /* die Tabelle fuer k Vierteldrehungen gilt von jedem Blick aus: ein Durchgang reicht */
    t = (const __far uint8_t *)(A_BLICK + ((v - blick & 3) << 8));
    for (c = 0; c < 2560; c += 256) {
      uint8_t *w = WELT + c;
      for (b = 0; b < 256; b += 2) *(uint16_t *)(ZWISCHEN + b) = *(uint16_t *)(w + b);
      for (b = 16; b < 256; b += 2) *(uint16_t *)(w + b) = b & 15 ? 0 : 255;      /* leer, Rand links bleibt 255. Danach nur, wo etwas steht: neun von zehn Zellen sind Luft */
      for (b = 16; b < 256; b += 2) if (*(uint16_t *)(ZWISCHEN + b)) { uint8_t a; if (b & 15 && (a = ZWISCHEN[b])) w[t[b]] = a; if ((a = ZWISCHEN[b + 1])) w[t[b + 1]] = a; }
    }
    blick = v;
  }
  t = (const __far uint8_t *)(A_BLICK + (blick << 8));
  for (c = 0; c < 2560; c += 256, q += 256) {
    uint8_t *w = RAUM + c; const uint16_t um = blick << 1; uint16_t e;
    for (b = 0; b < 256; b += 2) *(uint16_t *)(w + b) = 0;
    for (e = 16; e < 256; e += 2) if (*(const __far uint16_t *)(q + e)) for (b = e; b < e + 2; b++) {
      uint8_t r = q[b]; if (!r) continue; w[t[b]] = r & 0x30;
      if (r & 15) { uint8_t *z = WELT + (c | t[b]), a = *z & 31; if (IST_KEIL(a) && !LOSE_(*z)) *z = (*z & 0x60) | keil[((r & 15) - 1 + um & 7) + (IST_ZUBEHOER(a) ? 8 : 0)]; }
    }
  }
  BRIEF.blick = blick; X_BLICK = blick; boden_setzen(); boden_leer(0);
}
