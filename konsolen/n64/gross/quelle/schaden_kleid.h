/* Aussehen des Schadensmodus: Fahrzeuge und Tanks, Pfuetzen. Liest den Rechenteil, aendert ihn nie */
#pragma once
#include "welt.h"
#include "schaden.h"
void schaden_laden_bild(void); void schaden_bild_weg(void);                            /* am Anfang von welt_bauen: Fahrzeuge und Schild */
void schaden_bild_takt(int i, int art);                   /* Ereignis SE_* am Ding i */
void schaden_bild_tick(void);                             /* je Tick: Pfuetzen, Rauch der Wracks */
void schaden_boden(int bild);                             /* nach dem Boden, ohne Z */
void schaden_szene(int bild);                             /* nach den Stuecken */
