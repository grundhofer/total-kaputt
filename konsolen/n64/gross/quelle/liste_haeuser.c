/* Level 9 bis 12 fuer die Spielarten (modus.h). Ohne ihn ist diese Datei leer, dann blaettert main.c selbst bis LV_ANZAHL. */
#if __has_include("modus.h")
#include "modus.h"
#include "texte_daten.h"
#define PLATZ(h, m) {h, m, T_KLEID_L9_NAME + ((h) - 8) * 3, T_KLEID_L9_SATZ + ((h) - 8) * 3, 0, T_KLEID_L9_TIPP + ((h) - 8) * 3}
static const platz_t P[] = {PLATZ(8, MERK_AUFTRAG + 8), PLATZ(9, MERK_AUFTRAG + 9), PLATZ(10, MERK_AUFTRAG + 10), PLATZ(11, MERK_AUFTRAG + 11)};
const liste_t liste_haeuser = {P, 4};
#else
typedef int leer_t;
#endif
