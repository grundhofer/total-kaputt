/* Was der SNES-Kern ueber statik.h hinaus kann. i = Index des Kerns: (y+1)*512 + (z+1)*32 + (x+1)*2 */
#ifndef STATIK_SNES_H
#define STATIK_SNES_H
#include "statik.h"
u8  st_stueck_teil(StStueck *s, u16 menge);   /* wie st_stueck, sucht aber hoechstens "menge" Bloecke je Aufruf: 2 = weiterrufen. Der Kern ruht solange */
u16 st_stueck_i(void);                        /* wie st_stueck_block, liefert i oder 0 */
u16 st_aenderung_i(void);                     /* wie st_aenderung, liefert i oder 0 */
u8  st_feld_b(u16 i);                         /* Stoff | Riss << 3 */
u8  st_feld_last(u16 i);                      /* Ausnutzung wie st_last */
void st_sichern(void);                        /* Stand vor einem Eingriff merken, und zurueck. Nur gueltig, solange kein Stueck gefallen ist */
void st_zurueck(void);
u16 st_index(u16 zelle);
u8  st_setzen(u16 i, u8 stoff);               /* Stuetze: traegt nur Druck, nur nach oben und unten. 1 = gesetzt */
void st_last_fest(u16 i, u16 gewicht);        /* bleibende Auflast setzen oder mit 0 wegnehmen */
u8  st_gehoert(u16 i);                        /* gehoert der Block zum gerade abgegebenen Stueck? Nur zwischen st_stueck_teil() == 1 und dem ersten st_stueck_i() */
#endif
