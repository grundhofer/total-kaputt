/* Schadensmodus: zaehlt Schaden in Geld. C99, nur Ganzzahlen, kein malloc, eine Instanz. Alle Betraege in 100 Euro.
   Regeln: LIESMICH.md, Abschnitt Schadensmodus. Zellen sind Kernzellen (ST_IDX). */
#ifndef SCHADEN_H
#define SCHADEN_H
#include "statik.h"
enum { SH_BAU, SH_AUTO, SH_GAS, SH_TANK };
typedef struct { u8 art, stoff, x0, x1, y0, y1, z0, z1; u8 block; u16 ganz, nass; const char *name; } ShDing;
/* stoff: 0 = jeder Stoff im Kasten, sonst nur dieser (Schaufenster = ST_GLAS). block: je verlorenem Block. ganz: einmal, wenn der Anteil SH_GANZ weg ist
   (Auto, Gastank: beim ersten Block, Auto auch durch sh_last). nass: einmal, wenn ein Wassertank leerlaeuft und das Ding hoechstens SH_FLUT Bloecke entfernt steht.
   Der erste passende Kasten gilt: eine Zelle zaehlt nie doppelt. */
#define SH_GANZ 70                       /* Prozent der Bloecke */
#define SH_FLUT 6
#define SH_KNALL 12                      /* Ticks zwischen Leck und Explosion */
#define SH_RADIUS 6                      /* halbe Bloecke; Ladung: 5 */
#define SH_ENERGIE 400                   /* Ladung: 300 */
extern const ShDing SH[]; extern const u8 SH_N; extern const u16 SH_MARKE[3];
void sh_start(void);                     /* nach st_laden und Einschwingen */
void sh_weg(u16 zelle);                  /* jede Zelle, die st_aenderung() meldet und die jetzt leer ist */
void sh_last(u16 zelle, u16 gewicht, u16 energie);   /* jede KoeLast auf eine stehende Zelle: ein Auto ist schon hin, wenn etwas darauf liegt (ein Ziegel) oder es ordentlich trifft */
u8   sh_tick(void);                      /* einmal je Takt vor st_tick; 1 = es knallt gleich noch etwas, also nicht abbrechen */
u8   sh_offen(void);                     /* 1 = ein Tank brennt noch */
u32  sh_summe(void);                     /* 100 Euro */
u8   sh_marken(void);                    /* 0..3 */
typedef struct { u16 da, weg; u32 geld; u8 ganz, nass; } ShStand;
extern ShStand sh_stand[];               /* je Ding, fuer die Anzeige */
extern void (*sh_knall)(u16 zelle);      /* Konsole: Blitz, Ton, Druckwelle */
#endif
