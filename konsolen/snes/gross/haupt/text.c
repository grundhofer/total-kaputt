/* Schrift auf BG3. Der Staub nutzt dort Kacheln 16x16; in den Zeilen mit Schrift schaltet die HDMA auf 8x8, eine eigene Karte ($F800) und volle Deckung um. */
#pragma clang section text="wcode"
#include "haupt.h"
#define WELLE  0x7e7800UL
#define ZEILEN 26
__far uint16_t text_karte[ZEILEN * 32];
volatile uint16_t text_neu; uint16_t sprache;
static uint8_t schrift_an[ZEILEN]; static uint16_t geaendert, aktiv, w_n, w_off[ZEILEN + 1]; static uint16_t null_wort;
static __far uint8_t tafel[2][5][84];                   /* je Fassung: Ebenen, Art, Karte, Welle, Band */
uint16_t band; static uint16_t band_tafel, band_alt;      /* 1 dunkles Band unter jeder Schriftzeile, 2 nur unter denen ueber dem Boden, im Spiel, 3 nur unter den untersten (Schadensmodus: Preisschilder ohne Band) */
static void zeilen_neu(void) {
  uint16_t z = 0, i = 0, j = 0, n = 0, zeile = 0, ab = band == 3 ? 152 : 72; uint8_t __far *a; uint8_t __far *b; uint8_t __far *c; uint8_t __far *w; uint8_t __far *f; uint16_t neu = aktiv ^ 1;
  a = tafel[neu][0]; b = tafel[neu][1]; c = tafel[neu][2]; w = tafel[neu][3]; f = tafel[neu][4];
  while (z < ZEILEN) {
    uint16_t art = schrift_an[z] ? 2 : z < 9 ? 0 : 1, l = 0;
    while (z < ZEILEN && l < 120 && (schrift_an[z] ? 2 : z < 9 ? 0 : 1) == art) { l += 8; z++; }
    a[i] = l; b[i] = l; c[i] = l; i++; a[i] = !art ? 0x13 : art == 2 && band && zeile > ab ? 0x07 : 0x17;      /* auf dem dunklen Band keine Sprites: Baeume und Absperrung laegen hell hinter der Schrift */
    b[i] = art == 2 ? 0x09 : 0x49; c[i] = art == 2 ? 0x7c : 0x78; i++;
    if (art == 2) { w[j] = l; w[j + 1] = (uint8_t)(uint16_t)&null_wort; w[j + 2] = (uint16_t)&null_wort >> 8; w_off[n] = KEIN; }
    else { w[j] = 0x80 | l; w_off[n] = zeile << 1; w[j + 1] = (uint8_t)((uint16_t)WELLE + w_off[n]); w[j + 2] = ((uint16_t)WELLE + w_off[n]) >> 8; }
    f[j] = l; f[j + 1] = art == 2 && (band == 1 || zeile > ab) ? 0xb3 : 0x73; f[j + 2] = f[j + 1] == 0x73 ? 0xe0 : band == 1 ? 0xe8 : 0xee;      /* Band: abziehen statt mischen */
    j += 3; n++; zeile += l;
  }
  a[i] = b[i] = c[i] = 0; w[j] = 0; f[j] = 0; w_n = n; aktiv = neu;
  R16(0x4362) = (uint16_t)a; R16(0x4322) = (uint16_t)b; R16(0x4332) = (uint16_t)c; R16(0x4372) = (uint16_t)w; band_tafel = (uint16_t)f; if (band) R16(0x4342) = band_tafel;
}
void welle(void) {
  uint16_t p = (uint16_t)WELLE + (bild_zaehler & 0x7e), i, q; uint8_t __far *w = tafel[aktiv][3];
  for (i = 0; i < w_n; i++, w += 3) if (w_off[i] != KEIN) { q = p + w_off[i]; w[1] = (uint8_t)q; w[2] = q >> 8; }
}
void text_start(void) {
  uint16_t i;
  for (i = 0; i < ZEILEN * 32; i++) text_karte[i] = 0;
  for (i = 0; i < ZEILEN; i++) schrift_an[i] = 0;
  null_wort = 0; aktiv = 0;
  R8(0x4360) = 0; R8(0x4361) = 0x2c; R8(0x4364) = 0x7e;
  R8(0x4320) = 0; R8(0x4321) = 0x05; R8(0x4324) = 0x7e;
  R8(0x4330) = 0; R8(0x4331) = 0x09; R8(0x4334) = 0x7e;
  R8(0x4340) = 1; R8(0x4341) = 0x31; R8(0x4344) = 0x7e;
  R8(0x4370) = 0x42; R8(0x4371) = 0x11; R8(0x4374) = 0x7e; R8(0x4377) = 0x7e;
  zeilen_neu(); text_neu = 1;
}
static const __far uint8_t *zeichen(uint16_t nr) {
  if (sprache) nr += T_ANZAHL;
  return (const __far uint8_t *)(A_TEXTE + FERN16(A_TEXTE + (nr << 1)));
}
static uint16_t stellen(uint16_t z) { return z > 999 ? 4 : z > 99 ? 3 : z > 9 ? 2 : 1; }
uint16_t text_breite(uint16_t nr, uint16_t zahl) {
  const __far uint8_t *q = zeichen(nr); uint16_t n = 0; uint8_t c;
  while ((c = *q++)) n += c == 255 ? stellen(zahl) : 1;
  return n;
}
void kachel(uint16_t z, uint16_t s, uint16_t t) { if (s < 32) text_karte[(z << 5) + s] = t; if (!schrift_an[z]) { schrift_an[z] = 1; geaendert = 1; } }
void text(uint16_t z, uint16_t s, uint16_t nr, uint16_t zahl, uint16_t farbe) {
  const __far uint8_t *q; uint8_t c;
  if (s == MITTE) s = (32 - text_breite(nr, zahl)) >> 1;
  q = zeichen(nr);
  while ((c = *q++)) {
    if (c == 1) kachel(z, s++, 0);
    else if (c == 255) {
      static const __far uint16_t zehner[4] = {1, 10, 100, 1000}; uint16_t n = stellen(zahl), w = zahl;
      while (n--) { uint16_t d = 0; while (w >= zehner[n]) { w -= zehner[n]; d++; } kachel(z, s++, (Z_ZIFFER0 + d) | farbe); }
    } else kachel(z, s++, (uint16_t)(c - 2 + Z_ERSTE) | farbe);
  }
}
void zeile_leer(uint16_t z) { uint16_t i = z << 5, n; for (n = 0; n < 32; n++) text_karte[i++] = 0; }
void zeilen_aus(uint16_t von, uint16_t bis) { for (; von <= bis; von++) if (schrift_an[von]) { zeile_leer(von); schrift_an[von] = 0; geaendert = 1; } }
void text_fertig(void) {
  extern uint8_t hdma_an, blitz_r; if (band != band_alt) { band_alt = band; geaendert = 1; }
  if (band && !blitz_r) hdma_an |= 0x10; else hdma_an &= 0xef;      /* ohne Band stellt der IRQ die Farbrechnung */
  text_neu = 1; if (geaendert) { geaendert = 0; zeilen_neu(); } }
