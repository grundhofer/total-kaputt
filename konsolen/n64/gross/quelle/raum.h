/* Zu Fuss: was an einem Haus begehbar ist. Alles wird aus der Bauliste gerechnet, nichts steht je Haus im Quelltext: Raeume, Tueren, Treppen, freie Pfeiler,
 * Oeffnungen fuer die Lichtbahnen, Plaetze fuer Lampen, Grundriss. Ohne libdragon, laeuft auch auf dem Mac (pruefung/spiel/raum.sh). Nur Anzeige und Figur, der Statikkern merkt davon nichts */
#pragma once
#include "haus.h"
enum { R_DRAUSSEN, R_1, R_2, R_3, R_4, R_LOCH };      /* Luftzelle: 1 und 2 unten, 3 und 4 oben (verschiedene Tapeten); LOCH: ausgebrochen, Rand franst aus */
enum { OEFF_MAX = 12, LAMPEN_MAX = 6, BODEN_MAX = 14 };
typedef struct { u8 art, e, a0, a1, b0, b1, boden, hinten; bool kreuz, ganz; } oeffnung_t;      /* art 0 vorn (Ebene z = e), 1 rechts (x = e), 2 Dach (y = e). a: laengs (x oder z), b: hoch (Dach: z). boden: dort trifft das Licht auf; hinten: weiter reicht es nicht. ganz: Glasscheibe */
typedef struct { u8 x0, x1, z0, z1; } feld_t;
typedef struct {
	u8 von[ST_ZELLEN];                                     /* R_* je Luftzelle, am heilen Haus */
	u32 treppe[ST_NY][ST_NZ], pfeiler[ST_NY][ST_NZ];       /* Bit x: Stufe als Schraege; freistehender Pfeiler aus Ziegeln */
	u32 unter[ST_NY][ST_NZ];                               /* Bit x: irgendwo darueber liegt etwas vom Haus */
	u32 grund[ST_NZ];                                      /* Bit x: hier steht oder haengt Haus */
	oeffnung_t oeff[OEFF_MAX]; int oeff_n; u8 lampe[LAMPEN_MAX][3]; int lampe_n;      /* Lampe: Zelle der Decke, an der sie haengt */
	feld_t boden[BODEN_MAX]; int boden_n; u8 lo[3], hi[3]; bool da;
} raum_t;
extern raum_t raum;
void raum_rechnen(HausBau *b);      /* setzt auch die Stufen in b->sicht auf M_DACHV und M_DACHH */
void raum_leer(void);
float raum_abstand(float x, float z);      /* waagerecht bis zum Grundriss, 0 = darunter */
