/* Anschluss an die Tabelle quelle/modus.h: Haeuser 13 bis 17 und die vier Werkzeuge. Ohne modus.h ist diese Datei leer.
 * Bedient und gezeichnet wird weiter ueber stahl_zielen, stahl_bedienen und stahl_hud in main.c; darum haben die Werkzeuge hier kein tun und kein halten */
#if __has_include("modus.h")
#include "modus.h"
#include "stahl_bild.h"
#define P(n) {11 + n, MERK_AUFTRAG + 11 + n, T_S##n##_NAME, T_S##n##_SATZ, 0, T_S##n##_TIPP}
static const platz_t PLATZ[] = {P(1), P(2), P(3), P(4), {16, MERK_AUFTRAG + 16, T_B1_NAME, T_B1_SATZ, 0, T_B1_TIPP}};
const liste_t liste_stahl = {PLATZ, 5};
static bool brenner(void) { return stahl_hat(LV_BRENNER); }
static bool seil(void) { return stahl_hat(LV_SEIL); }
static bool stuetze(void) { return stahl_hat(LV_STUETZE); }
static bool birne(void) { return stahl_hat(LV_BIRNE); }
const werkzeug_t werkzeug_brenner = {.nr = LV_BRENNER, .art = BI_STAHL, .bild = 0, .hilfe = T_STAHL_BRENNEN, .dabei = brenner};
const werkzeug_t werkzeug_seil    = {.nr = LV_SEIL,    .art = BI_STAHL, .bild = 1, .hilfe = T_STAHL_SEIL,    .dabei = seil};
const werkzeug_t werkzeug_stuetze = {.nr = LV_STUETZE, .art = BI_STAHL, .bild = 2, .hilfe = T_STAHL_STUETZE, .dabei = stuetze};
const werkzeug_t werkzeug_birne   = {.nr = LV_BIRNE,   .art = BI_STAHL, .bild = 3, .hilfe = T_STAHL_BIRNE,   .dabei = birne};
#endif
