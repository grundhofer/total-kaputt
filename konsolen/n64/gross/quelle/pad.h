#pragma once
#include "ziel.h"
enum { TA = 1, TB = 2, TZ = 4, TL = 8, TR = 16, TSTART = 32, SO = 64, SU = 128, SL = 256, SR = 512, CO = 1024, CU = 2048, CL = 4096, CR = 8192 };
typedef struct { uint16_t halten, neu, los; int8_t sx, sy; int nx, ny, nw, nn; } pad_t;      /* Stick roh, etwa -85 bis 85. nx bis nn nur vom Piloten: so viele VI Stick, Drehen, Neigen */
/* pilot.c: spielt einen Loesungsweg der Leveltabelle, indem er Tasten drueckt und den Stick bewegt. Er sieht nur, was auch das Zielkreuz trifft.
 * Laeuft nur, wenn das Pruefprogramm pruef_pilot setzt. Seine Eingaben stehen im Protokoll; pruefung/skripte.mjs macht daraus ein Skript,
 * das dieselben Tasten durch den nachgebildeten Controller schickt. Der Beweis ist der zweite Lauf, ohne Pilot. */
typedef struct { const kamera_t *k; float zx, zy; int werkzeug, stufe, sperre; bool nah; } blick_t;
extern volatile int pruef_pilot, pruef_pilot_schritt, pruef_pilot_irr;
void pilot_start(void);
pad_t pilot(const blick_t *b, float winkel, float neigung);
