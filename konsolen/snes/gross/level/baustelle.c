/* Nur beim Bau, auf dem Mac: schreibt je Level die Baustelle nach lv_baustelle() aus level.c als 32 x 32 Bit, damit das ROM genau die gemeinsame Regel nutzt.
   Zeile d + 8, Bit x + 8, im Bildgitter von Blick 0: x = Kern-x + 1, d = 10 - Kern-z */
#include <stdio.h>
#include "level.h"
u8 st_zelle(u16 c) { return (void)c, 0; } void st_treffer(u16 c, u8 r, u16 e) { (void)c; (void)r; (void)e; }
int main(void) {
  for (int l = 0; l < LV_ANZAHL; l++) for (int d = -8; d < 24; d++) for (int b = 0; b < 4; b++) {
    int v = 0; for (int i = 0; i < 8; i++) v |= lv_baustelle(&LV[l], (s16)(b * 8 + i - 8 - 1 + LV[l].kern_x), (s16)(10 - d + LV[l].kern_z)) << i;
    putchar(v);
  }
  return LV_DRAUSSEN != 40;               /* das Spiel rechnet mit 2/5 (schutt_sauber in spiel/welt.c) */
}
