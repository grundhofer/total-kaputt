/* Feuer und Wertung stehen unveraendert in kern2/level/level.c. Nur der Aufruf in den Kern geht ueber bruecke.c, damit er im Protokoll steht. */
#include "statik.h"
void feuer_treffer(u16 zelle, u8 richtung, u16 energie);
#define st_treffer feuer_treffer
#include "level.c"
