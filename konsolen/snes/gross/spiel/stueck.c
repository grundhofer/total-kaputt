/* Das grosse Bruchstueck: kommt vom Kern, dreht um seine Kippkante oder faellt gerade, schlaegt auf und belastet, was darunter steht.
   Ein Stueck zugleich. Was nicht in den Bildkasten passt, stuerzt im Gitter hinterher. */
#include "welt.h"
#include "ton.h"
extern uint16_t xt[LAGEN + 16], yt[LAGEN + 16], lagen[LAGEN + 1], offen;
uint16_t k_an, k_bau;                                   /* 1 bewegt sich, 2 schlaegt auf; Bauschritt */
uint16_t achse, rueck, gerade, teile;                     /* offen fuer den Pruefstand */
uint16_t masse;                                         /* des grossen Stuecks samt dem, was mit ihm im Gitter faellt */
static uint16_t nx, nd, nh, nk, x0, d0, h0, frei, wi, bl_i, sinken, geleert, xa, xb, da, db, ha, hb, len, zeit, sinkt, schatten_n, ebene, liegt, ruhe, trifft_x, trifft_y, wucht, gewendet, anteil;
static int16_t om, vf, sinv, hoch;
static uint16_t je_lage[11];
#define ZOEGERN 20                                      /* Takte: das Stueck neigt sich sichtbar, haengt knarrend an seiner Kante, dann erst geht es. Haelt es nichts mehr, faellt es sofort */

static void rest_lose(uint16_t m) {                     /* Zellen mit Marke m (1 ausserhalb des Kastens, 3 zweites Stueck) stuerzen einzeln: Welle von der Kippseite her */
  uint16_t h, d, x, c;
  for (h = ha; h <= hb; h++) for (d = da; d <= db; d++) for (c = h << 8 | d << 4 | xa, x = xa; x <= xb; x++, c++) if (MK[c] && (m == 1 || MK[c] == m)) {
    if (MK[c] == m) { uint16_t w = gerade ? rnd() & 3 : achse ? (rueck ? d - da : db - d) : (rueck ? x - xa : xb - x); lose(c, (w << 1) + (rnd() & 1)); }
    MK[c] = 0;
  }
}
void stueck_neu(void) {
  static uint16_t alt[10]; uint16_t i, n = BRIEF.bl_n, k = 0, zweites = k_an || k_bau || n < 20; uint8_t m = zweites ? 3 : 1; int16_t kx = BRIEF.kopf.kx, kd = -(int16_t)BRIEF.kopf.kz, ax = kx < 0 ? -kx : kx, ad = kd < 0 ? -kd : kd;
  if (zweites) { alt[0] = xa; alt[1] = xb; alt[2] = da; alt[3] = db; alt[4] = ha; alt[5] = hb; alt[6] = achse; alt[7] = rueck; alt[8] = gerade; alt[9] = frei; }
  xa = da = ha = 15; xb = db = hb = 0; for (i = 0; i < 11; i++) je_lage[i] = 0;
  for (i = 0; i < n; i++) {
    uint16_t c = BLOCK[i], x = c & 15, d = c >> 4 & 15, h = c >> 8; uint8_t o;
    MK[c] = m; je_lage[h]++;
    for (c += 256; c < 2560; c += 256) { o = WELT[c]; if (LOSE_(o) || !IST_ZUBEHOER(o & 31)) break; MK[c] = m; WELT[c] = o | 0x80; if (c >> 8 > hb) hb = c >> 8; }      /* Bruestung, Kamin und Klima gehen mit */
    if (x < xa) xa = x; if (x > xb) xb = x; if (d < da) da = d; if (d > db) db = d; if (h < ha) ha = h; if (h > hb) hb = h;
  }
  achse = ad > ax; rueck = achse ? kd < 0 : kx < 0; gerade = !kx && !kd; frei = !BRIEF.kopf.kippt;
  if (zweites) {                                        /* es fliegt schon eins, oder es ist nur ein Brocken (er soll dem Haus den Platz nicht wegnehmen): stuerzt im Gitter, die Werte des ersten bleiben */
    rest_lose(3); xa = alt[0]; xb = alt[1]; da = alt[2]; db = alt[3]; ha = alt[4]; hb = alt[5]; achse = alt[6]; rueck = alt[7]; gerade = alt[8]; frei = alt[9]; return;
  }
  nx = xb - xa + 1; nd = db - da + 1; nh = hb - ha + 1;
  while (nx > 8 || nd > 8 || nx + nd > 12) if (nx > nd || (nx == nd && achse)) nx--; else nd--;
  i = (112 - ((nx + nd) << 2)) >> 3; if (nx + nd > 10) i--; h0 = ha;
  while (nh > i) { nh--; h0++; }                        /* zu hoch: die unteren Lagen werden zerdrueckt und fallen einzeln, das Stueck sackt nach */
  sinkt = (h0 - ha) << 11;
  {                                                     /* nk: Hoehe ohne Kamin und Bruestung. So weit reicht der Schlag, das Zubehoer trifft niemanden */
    uint16_t h, d, x, c, da_n = 0;
    for (h = hb; h > h0; h--) {
      for (d = da; d <= db; d++) for (c = h << 8 | d << 4 | xa, x = xa; x <= xb; x++, c++) if (MK[c] && !IST_ZUBEHOER(WELT[c] & 31)) da_n = 1;
      if (da_n) break;
    }
    nk = h - h0 + 1;
  }
  x0 = achse || !rueck ? xb - nx + 1 : xa; d0 = !achse || !rueck ? db - nd + 1 : da;
  for (i = 0; i < n; i++) { uint16_t c = BLOCK[i], x = (c & 15) - x0, d = (c >> 4 & 15) - d0, h = (c >> 8) - h0; if (x < nx && d < nd && h < nh) k++; }
  if (k < KLEIN) { rest_lose(1); return; }
  teile = k; masse = (uint16_t)BRIEF.kopf.masse; if ((n << 2) + n >= X_VOLL) zeitlupe(); k_bau = 1; bl_i = 0;
}
static uint16_t stempelplatz(uint16_t a, uint16_t c) { a = ROLLE(a) & 15; return a < ST_KEIL ? a : ST_KEIL + lage(c); }      /* Blockbild, siehe werkzeug/arten.py */
/* Blockliste fuer den Stempel, zwei Lagen je Takt; dann Zellen leeren und los */
void stueck_bau(void) {
  uint16_t h, d, x, c, a, b, i = bl_i, bis, st = k_bau - 1;
  if (!k_bau) return;
  h = st << 1; bis = h + 2; if (bis > nh) bis = nh;
  if (h < nh) {
    for (; h < bis; h++) {
      lagen[h] = (i << 1);
      for (a = 0; a < (achse ? nx : nd); a++) for (b = 0; b < (achse ? nd : nx); b++) {      /* die Kippachse laeuft innen, damit wenden() sie umdrehen kann */
        uint8_t z; uint16_t m = 0; if (achse) { x = a; d = b; } else { x = b; d = a; } c = (h0 + h) << 8 | (d0 + d) << 4 | (x0 + x);
        if (!MK[c]) continue;
        MK[c] = 2; z = WELT[c] & 127;
        if (x == nx - 1 || !MK[c + 1]) m |= 1; if (x == 0 || !MK[c - 1]) m |= 2;
        if (d == nd - 1 || !MK[c + 16]) m |= 4; if (d == 0 || !MK[c - 16]) m |= 8;
        if (h == nh - 1 || !MK[c + 256]) m |= 16; if (h == 0 || !MK[c - 256]) m |= 32;
        BL[i] = x << 1; BL[i + 1] = d << 1; BL[i + 2] = h << 1; BL[i + 3] = m; BL[i + 4] = stempelplatz(z & 31, c) << 8; i += 5;
      }
    }
    lagen[h] = i << 1; bl_i = i; k_bau++; return;
  }
  k_bau = 0; k_an = 1; geleert = 0; offen = nh << 1; wi = 0; om = 0; vf = 0; sinken = 0; zeit = 0; schatten_n = 0; liegt = 0; gewendet = 0;
  ebene = D_TIEF = x0 + d0 + h0 + 8;                    /* Trennebene: naehere Bloecke verdecken das Stueck */
  if (gerade || frei) { zeit = ZOEGERN; vf = 160; klang(TON_AECHZEN_1 + 1, 127, h0 << 8 | d0 << 4 | x0, -2); }      /* unter ihm steht nichts mehr: in der Luft darf es nicht stehen bleiben */
  melde(E_WACKEL, 2, 0, 0);
}
/* Das Stueck neigt sich vor oder hinter andere Bloecke: Trennebene mitfuehren und nur nachschlagen, was die Seite wechselt */
static void ebene_setzen(uint16_t neu) {
  uint16_t lo = neu < ebene ? neu : ebene, hi = neu < ebene ? ebene : neu, h, d, x, c, a, e;
  if (lo == hi) return;
  ebene = D_TIEF = neu; a = x0 > 3 ? x0 - 3 : 1; e = x0 + nx + 6; if (e > 16) e = 16;
  for (h = 0; h < 8; h++) for (d = d0 > 3 ? d0 - 3 : 1; d < 16 && d < d0 + nd + 6; d++) for (c = h << 8 | d << 4 | a, x = a; x < e; x++, c++) { uint16_t s = x + d + h; if (s >= lo && s < hi && WELT[c]) setze_ev(c, WELT[c]); }
}
static void zellen_leeren(void) {                       /* im selben Takt wie das erste Bild des Koerpers, sonst fehlt das Haus einen Takt lang */
  uint16_t h, d, x, c;
  for (h = 0; h < nh; h++) for (d = 0; d < nd; d++) for (c = (h0 + h) << 8 | (d0 + d) << 4 | x0, x = 0; x < nx; x++, c++) if (MK[c] == 2) leere(c);
  rest_lose(1); geleert = 1;
}

/* Gemalt wird von hinten nach vorn. Kippt das Stueck auf den Betrachter zu, liegt ab 45 Grad das andere Ende der Kippachse vorn: jede Reihe der Blockliste einmal umdrehen */
static void wenden(void) {
  uint16_t p = 0, q, a, b, k, o = achse ? 0 : 1;
  gewendet = 1;
  while (p < bl_i) {
    uint16_t r = BL[p + o], h = BL[p + 2];
    for (q = p + 5; q < bl_i && BL[q + o] == r && BL[q + 2] == h; q += 5) ;
    for (a = p, b = q - 5; a < b; a += 5, b -= 5) for (k = 0; k < 5; k++) { uint16_t t = BL[a + k]; BL[a + k] = BL[b + k]; BL[b + k] = t; }
    p = q;
  }
}
/* Bild: Vektoren je Achse, Mitte im Feld 64,56 */
static uint16_t bild_y;
static void stueck_bild(void) {
  uint16_t w = (wi + 128) >> 8, a, i; int16_t mx, my, hs, hc; const __far int16_t *v; uint16_t s;
  static int16_t sx[3], sy[3]; static uint16_t n[3];
  n[0] = nx; n[1] = nd; n[2] = nh;
  v = (const __far int16_t *)(A_VEKTOREN + (((rueck ? 512 : 0) + (achse ? 256 : 0) + (wi >> 6)) << 4));
  mx = (64 - 16) << 8; my = (56 - 16) << 8;
  for (a = 0; a < 3; a++) {
    int16_t ux = v[a + a], uy = v[a + a + 1], x = 0, y = 0;
    for (i = 1; i < n[a]; i++) { x += ux; y += uy; }
    x = -(x >> 1); y = -(y >> 1); sx[a] = x - (ux >> 1); sy[a] = y - (uy >> 1);
    if (a == 0) { x += mx + 128; y += my + 128; }
    for (i = 0; i < n[a]; i++) { xt[(a << 3) + i] = x; yt[(a << 3) + i] = y; x += ux; y += uy; }
  }
  s = v[6]; if (!gewendet && s & 3) wenden(); D_SICHT = (s & 1 ? 2 : 1) | (s & 2 ? 8 : 4) | (s & 4 ? 32 : 16);
  D_STB = (achse ? 4096 : 0) + (rueck ? 8192 : 0) + ((w & 31) << 3);
  D_BX = 0x0800;
  loeschen(); stempeln();
  if (rueck) { sx[achse] = -sx[achse]; sy[achse] = -sy[achse]; }
  mx = sx[achse] - sx[2]; my = sy[achse] - sy[2];
  {
    int16_t px = x0 << 1, pd = d0 << 1, X, Y;           /* Drehpunkt: Mitte der Kippkante */
    if (achse) { px += nx; if (!rueck) pd += nd << 1; } else { pd += nd; if (!rueck) px += nx << 1; }
    X = 128 + ((px - pd) << 2); Y = 72 + ((px + pd) << 1) - (h0 << 3);
    X_FX = X + (mx >> 8) - 64; bild_y = Y + (my >> 8) - 56; X_FY = bild_y + (sinken >> 8);
  }
  hs = v[4]; if (hs < 0) hs = -hs; hc = (rueck ? -(hs >> 1) : hs >> 1) - v[5];      /* 8 sin und 8 cos des Kippwinkels, 1/256 */
  sinv = hs; hoch = hc; X_FELD = 0x4000;
}
/* Kippt oder faellt das Stueck auf etwas? Drei Punkte an der vorauseilenden Kante, beim geraden Fall die Unterseite */
static uint16_t trifft(void) {
  uint16_t r, c, a, b = achse ? x0 + (nx >> 1) : d0 + (nd >> 1); int16_t h;
  if (gerade) {
    h = (int16_t)(h0 << 3) - (int16_t)(sinken >> 8); if (h <= 0) return 1;
    h = h >> 3; for (a = 0; a < nx; a++) { c = (uint16_t)h << 8 | (d0 + (nd >> 1)) << 4 | (x0 + a); if (WELT[c] && !LOSE_(WELT[c])) return 1; }
    for (a = 0; a < nd; a++) { c = (uint16_t)h << 8 | (d0 + a) << 4 | (x0 + (nx >> 1)); if (WELT[c] && !LOSE_(WELT[c])) return 1; }
    return 0;
  }
  if ((int16_t)(h0 << 3) + (int16_t)(mul16(nk, hoch) >> 8) - (int16_t)(sinken >> 8) <= 2) return 1;      /* Spitze am Boden */
  for (r = nk; r > 1; r -= 2) {
    int16_t w = (int16_t)(mul16(r, sinv) >> 11); if (!w) continue;
    h = ((int16_t)(h0 << 3) + (int16_t)(mul16(r, hoch) >> 8) - (int16_t)(sinken >> 8)) >> 3; if (h < 0 || h > 9) continue;
    if (achse) { w = rueck ? (int16_t)d0 - w : (int16_t)(d0 + nd - 1) + w; if (w < 1 || w > 15) continue; c = (uint16_t)h << 8 | (uint16_t)w << 4 | b; }
    else { w = rueck ? (int16_t)x0 - w : (int16_t)(x0 + nx - 1) + w; if (w < 1 || w > 15) continue; c = (uint16_t)h << 8 | b << 4 | (uint16_t)w; }
    { uint8_t z = WELT[c]; if (z && z != 255 && !LOSE_(z)) return 1; }
  }
  return 0;
}
/* Feld i Schritte vor der Kippkante, j daneben */
static int16_t feld_x(uint16_t i, uint16_t j) { return achse ? (int16_t)(x0 + j) : (int16_t)x0 + (gerade ? (int16_t)i : rueck ? -1 - (int16_t)i : (int16_t)(nx + i)); }
static int16_t feld_d(uint16_t i, uint16_t j) { return achse ? (int16_t)d0 + (gerade ? (int16_t)i : rueck ? -1 - (int16_t)i : (int16_t)(nd + i)) : (int16_t)(d0 + j); }
static int16_t ort_x(int16_t x, int16_t d) { return 128 + ((x - d) << 3); }
static int16_t ort_y(int16_t x, int16_t d) { return 72 + ((x + d) << 2); }
/* Aufprall: der Schlag geht sofort an Nachbar und Kern. Das Stueck bleibt noch ein paar Takte zu sehen und sackt in sich zusammen, waehrend vom fernen Ende her Schutt daraus wird */
static uint16_t haufen(uint16_t i, uint16_t j, uint16_t nb) {      /* Anteil eines Feldes am Schutt: aussen flach, innen hoch */
  static const __far uint8_t hoehe[5] = {4, 9, 16, 22, 26}; uint16_t a = i < len - 1 - i ? i : len - 1 - i, b = j < nb - 1 - j ? j : nb - 1 - j;
  a = a > 2 ? 2 : a; b = b > 2 ? 2 : b; return hoehe[a + b];
}
static void aufschlag(void) {
  uint16_t i, j, nb = achse ? nx : nd, je, n = 0; int16_t weit = gerade ? 0 : (int16_t)(mul16(nk, sinv) >> 11), mx, my;
  wucht = (uint16_t)(mul16(nk, om) >> 4) + ((uint16_t)vf >> 3); if (wucht > 255) wucht = 255;       /* Tempo der Spitze, 1/256 Block je Takt */
  len = weit < 1 ? (gerade ? (achse ? nd : nx) : 1) : (uint16_t)weit;
  je = (uint16_t)div16((s16)(masse > 8000 ? 8000 : masse), 6);
  for (i = 0; i < len; i++) for (j = 0; j < nb; j++) {
    int16_t x = feld_x(i, j), d = feld_d(i, j); uint16_t c;
    if ((i ^ j) & 1 && (j == 0 || j == nb - 1 || i == len - 1)) melde(E_STAUB, ort_x(x, d), ort_y(x, d) - 4, 6 << 6 | 62);
    if (x < 1 || x > 15 || d < 1 || d > 15) continue;
    for (c = 0x900 | (uint16_t)d << 4 | (uint16_t)x; ; c -= 256) {
      uint8_t z = WELT[c];
      if (z && z != 255 && !LOSE_(z)) {
        if (IST_NACHBAR(z & 31)) {   /* je schwerer, desto tiefer: ab 90 Bloecken zwei Lagen weg und die dritte rissig, sonst eine */
          uint16_t u = c; if ((teile >= 90 || modus == MO_SCHADEN) && u >= 256) { u -= 256; nachbar_treffer(u, 4); } if (u >= 256) nachbar_treffer(u - 256, 2);
          nachbar_treffer(c, 4); ereignisse();
        }
        else if (!IST_SCHUTT(z & 31)) { if (n < 6 || !(rnd() & 3)) stoss_melden(c, wucht, je); n++; }
        break;
      }
      if (c < 256) break;
    }
  }
  { int16_t x = feld_x(len >> 1, nb >> 1), d = feld_d(len >> 1, nb >> 1); mx = ort_x(x, d); my = ort_y(x, d); trifft_x = (uint16_t)mx; trifft_y = (uint16_t)my;
    klang_aufprall(teile, wucht, x > 0 && x < 16 && d > 0 && d < 16 ? (uint16_t)d << 4 | (uint16_t)x : d0 << 4 | x0); }
  for (i = 0; i < 12; i++) { uint16_t r = rnd(); int16_t px = mx + (int16_t)(r & 63) - 32, py = my - (int16_t)(r >> 6 & 31); melde(i > 7 ? E_SPLITTER + 3 : (i & 1 ? E_BLOCK : E_SPLITTER) + (i & 2 ? 0 : r >> 12 & 1), px, py, py + 24); }
  melde(E_WELLE, mx, my, teile > 40 ? 2 : 1); melde(E_WACKEL, teile > 40 ? 6 : 3, 0, 0); liegt = 1; ruhe = 4; aufgeprallt();
  for (i = 0, n = 0; i < len; i++) for (j = 0; j < nb; j++) n += haufen(i, j, nb);
  anteil = (uint16_t)div16((s16)((teile << 6) + (teile << 4)), n);      /* Achtel: lose geschuettet bleibt gut die Haelfte, verteilt nach haufen() */
}
/* Aus dem Stueck wird Schutt: je Takt zwei Reihen, so viel, wie das Stueck Bloecke hatte (lose geschuettet gut die Haelfte), mit seinen Stoffen */
static uint16_t zerfallen(void) {
  uint16_t j, k, nb = achse ? nx : nd, i = liegt - 1;
  for (k = 0; k < 2; k++, i++) {
    if (i >= len) return 1;
    for (j = 0; j < nb; j++) {
      uint16_t r = rnd(), q = rnd() & 127, m = ((uint16_t)mul16((s16)haufen(i, j, nb), (s16)anteil) >> 3) + (r & 15);      /* 16tel Bloecke */
      static const __far uint8_t wird[16] = {0, 0, 2, 0, 1, 1, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2};
      int16_t x = feld_x(len - 1 - i, j), d = feld_d(len - 1 - i, j);
      if (m > 79) m = 79; while (q >= teile) q -= teile;
      q = wird[BL[(q << 2) + q + 4] >> 8 & 15];
      schutt_zaehlen(x, d, m); for (; m > 15; m -= 16) schutt(x, d, 5, q, 0);
      if (!(r & 0x300)) schutt(x + (int16_t)(r >> 10 & 3) - 1, d + (int16_t)(r >> 12 & 3) - 1, 1, q, 0);      /* einzelne Brocken springen weiter */
    }
  }
  aussen_legen(0); liegt = i + 1; return i >= len;
}
uint16_t stueck_schritt(void) {                         /* 1 = erster Takt des Koerpers: viele Zellen sind neu */
  uint16_t zl = X_ZEITLUPE;
  if (!k_an) { X_FELD = 0; return 0; }
  if (k_an == 2) {
    if (!liegt) { aufschlag(); return 0; }
    if (ruhe) { ruhe--; if (sinken < 0x7000) sinken += 2 << 8; stueck_bild(); return 0; }      /* liegt, bis der Staub hoch genug steht */
    if (sinken < 0x7000) sinken += 5 << 8;
    if (zerfallen()) { k_an = 0; X_FELD = 0; ebene = D_TIEF = 255; schatten_weg(); alles_neu(); } else stueck_bild();
    return 0;
  }
  if (zeit < ZOEGERN) {                                 /* erst ein Spalt, dann Stillstand, es knarrt und rieselt */
    zeit++;
    if (zeit < 9) wi += 100; else if (zeit & 1) wi += zeit & 2 ? 56 : -16;
    if ((zeit & 3) == 2) { uint16_t r = rnd(), j = r & 7; int16_t x = feld_x(0, j), d = feld_d(0, j); if (j < (achse ? nx : nd)) { int16_t y = ort_y(x, d) - (int16_t)(h0 << 3); melde(E_RIESEL, ort_x(x, d), y, ort_y(x, d)); melde(E_STAUB, ort_x(x, d), y, 30); } }
    if (zeit == 3) { uint16_t c = h0 << 8 | d0 << 4 | x0; klang(TON_AECHZEN_1 + 1, 127, c, -2); }
  } else {
    if (!gerade) { om += 12 + (wi >> 8); if (om > 420) om = 420; wi += zl ? om >> 1 : om; if (wi > 44 << 8) wi = 44 << 8; }
    if (gerade || frei || wi > 5 << 8 || sinken < sinkt)      /* ab 14 Grad gibt die Kante nach: es sackt, statt sich wie an einem Scharnier hochzuheben */
      { vf += zl ? 24 : 48; if (vf > 2000) vf = 2000; sinken += zl ? vf >> 1 : vf; } else vf = 0;
  }
  if (zl && geleert && fl_n > 6 && !(takt & 1)) X_FY = bild_y + (sinken >> 8);      /* Zeitlupe: in den Takten, in denen auch loses Zeug faellt, wird nur verschoben. Zeichnen und Fallen zusammen kosten sonst jeden vierten Takt */
  else stueck_bild();
  if (!gerade) {
    uint16_t weit = (uint16_t)(mul16(nk, sinv) >> 11), j, nb = achse ? nx : nd;
    if (schatten_n < weit && schatten_n < 9) { for (j = 0; j < nb; j++) schatten(feld_x(schatten_n, j), feld_d(schatten_n, j)); schatten_n++; }
    j = x0 + d0 + h0 + 8; ebene_setzen(rueck ? (j > weit << 1 ? j - (weit << 1) : 0) : j + (weit << 1));
  }
  if (!geleert) { zellen_leeren(); return 1; }
  if (trifft()) k_an = 2;
  return 0;
}
