/* Bruchlast: Level auspacken, Feuer, Wertung. Laeuft unveraendert auf dem Mac (spieler.c) und auf den Konsolen. */
#include "level.h"

void lv_bauen(const LvKasten *k, u8 n, u8 *zellen) {
  u8 x, y, z;
  for (; n; n--, k++) {
    u8 st = k->stoff & (u8)~LV_WAND;
    for (y = k->y0; y <= k->y1; y++) for (z = k->z0; z <= k->z1; z++) {
      u8 *q = zellen + LV_IDX(k->x0, y, z), innen = k->stoff & LV_WAND && z != k->z0 && z != k->z1;
      for (x = k->x0; x <= k->x1; x++, q++) if (!innen || x == k->x0 || x == k->x1) *q = st;
    }
  }
}

void lv_kern(const LvLevel *l, const u8 *szene, u8 *haus) {
  u16 c = 0; u8 x, y, z;
  for (y = 0; y < ST_NY; y++) for (z = 0; z < ST_NZ; z++) for (x = 0; x < ST_NX; x++, c++) {
    u8 sx = (u8)(x + l->kern_x), sz = (u8)(z + l->kern_z);
    haus[c] = sx < LV_NX && sz < LV_NZ && y < LV_NY ? szene[LV_IDX(sx, y, sz)] : ST_LEER;
  }
}

/* ---- Feuer: hoechstens 8 brennende Holzbloecke. Jeder bekommt je Sekunde 10 Energie, nach 4 s ist er weg.
   Nach 2 s springt es auf einen Nachbarn ueber, beim Durchbrennen auf alle. Reihenfolge: oben, rechts, links, hinten, vorn, unten ---- */
LvFeuer lv_feuer;

static u8 brennt(u16 c) { u8 i; for (i = 0; i < lv_feuer.n; i++) if (lv_feuer.b[i].zelle == c) return 1; return 0; }
static void anzuenden(u16 c) {
  if (lv_feuer.n < LV_BRAENDE && st_zelle(c) == ST_HOLZ && !brennt(c)) { lv_feuer.b[lv_feuer.n].zelle = c; lv_feuer.b[lv_feuer.n].alter = 0; lv_feuer.n++; }
}
void lv_feuer_an(u16 zelle) {            /* die naechsten acht Holzbloecke bis 3,46 Bloecke weit */
  u16 beste[LV_BRAENDE]; u8 weite[LV_BRAENDE], n = 0, i; s8 dx, dy, dz;
  s16 x = (s16)(zelle % ST_NX), z = (s16)(zelle / ST_NX % ST_NZ), y = (s16)(zelle / ST_LAGE);
  for (dx = -3; dx <= 3; dx++) for (dy = -3; dy <= 3; dy++) for (dz = -3; dz <= 3; dz++) {
    u8 w = (u8)(dx * dx + dy * dy + dz * dz); s16 a = (s16)(x + dx), b = (s16)(y + dy), c = (s16)(z + dz); u16 q;
    if (w > 12 || a < 0 || b < 0 || c < 0 || a >= ST_NX || b >= ST_NY || c >= ST_NZ) continue;
    q = ST_IDX(a, b, c); if (st_zelle(q) != ST_HOLZ || (n == LV_BRAENDE && weite[n - 1] <= w)) continue;
    if (n < LV_BRAENDE) n++;
    for (i = (u8)(n - 1); i && weite[i - 1] > w; i--) { weite[i] = weite[i - 1]; beste[i] = beste[i - 1]; }
    weite[i] = w; beste[i] = q;
  }
  for (i = 0; i < n; i++) anzuenden(beste[i]);
}
static void springen(u16 c, u8 alle) {
  static const s8 D[6][3] = {{0, 1, 0}, {1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}, {0, -1, 0}};
  s16 x = (s16)(c % ST_NX), z = (s16)(c / ST_NX % ST_NZ), y = (s16)(c / ST_LAGE); u8 k;
  for (k = 0; k < 6; k++) {
    s16 a = (s16)(x + D[k][0]), b = (s16)(y + D[k][1]), d = (s16)(z + D[k][2]); u8 n = lv_feuer.n;
    if (a < 0 || b < 0 || d < 0 || a >= ST_NX || b >= ST_NY || d >= ST_NZ) continue;
    anzuenden(ST_IDX(a, b, d)); if (!alle && lv_feuer.n > n) return;
  }
}
void lv_feuer_tick(void) {
  u8 i = 0;
  while (i < lv_feuer.n) {
    LvBrand *b = &lv_feuer.b[i]; u16 c = b->zelle; b->alter++;
    if (st_zelle(c) == ST_HOLZ) { if (b->alter % 30 == 0) st_treffer(c, ST_UNTEN, 10); if (b->alter == 60) springen(c, 0); }
    if (st_zelle(c) != ST_HOLZ) { lv_feuer.n--; lv_feuer.b[i] = lv_feuer.b[lv_feuer.n]; springen(c, 1); } else i++;
  }
}

/* ---- Wertung ---- */
u8 lv_gefallen(u16 heil, u16 steht) { return steht >= heil ? 0 : (u8)((u32)(heil - steht) * 100 / heil); }
u8 lv_sterne(const LvLevel *l, u8 gefallen, u16 kosten, u16 nachbar_weg) {
  if (gefallen < l->ziel || nachbar_weg * (u32)10 > l->nachbar_bloecke) return 0;
  return (u8)(1 | (kosten <= l->sparsam ? 2 : 0) | (nachbar_weg ? 0 : 4));
}
u16 lv_punkte(const LvLevel *l, u8 gefallen, u16 kosten, u16 nachbar_weg) {
  s32 p = (s32)gefallen * 10; u16 spar = kosten < l->sparsam ? (u16)(l->sparsam - kosten) : 0; if (spar > 10) spar = 10;
  p += (s32)spar * 50; if (nachbar_weg) p -= (s32)nachbar_weg * 20; else p += 500;
  return p < 0 ? 0 : (u16)p;
}
u8 lv_baustelle(const LvLevel *l, s16 x, s16 z) {
  u8 i;
  for (i = 0; i < l->haus_n; i++) { const LvKasten *k = &l->haus[i]; if (x >= k->x0 - LV_BAND && x <= k->x1 + LV_BAND && z >= k->z0 - LV_BAND && z <= k->z1 + LV_BAND) return 1; }
  for (i = 0; i < l->sand_n; i++) { const LvSand *k = &l->sand[i]; if (x >= k->x0 && x <= k->x1 && z >= k->z0 && z <= k->z1) return 1; }
  return 0;
}
u8 lv_sauber(u32 menge, u32 draussen) { return draussen * 100 <= menge * LV_DRAUSSEN; }
