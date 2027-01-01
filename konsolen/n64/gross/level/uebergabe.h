/* Bruchlast: Bruchstuecke aus dem Statikkern an die Starrkoerper uebergeben. Fuer PS1, N64 und den Spieler auf dem Mac.
   Ersetzt die Schleife "alle Bruchstuecke holen" aus dem Vertrag, Abschnitt 5. Braucht koerper.h; Koerperraster = Szene. */
#ifndef UEBERGABE_H
#define UEBERGABE_H
#include "level.h"
#include "koerper.h"

#ifndef LV_BROESEL
#define LV_BROESEL 4                     /* so kleine Stuecke hat der Kern zerdrueckt: sofort Schutt, sonst tragen sie das Haus weiter */
#endif
void lv_ue_start(void);                  /* nach st_laden */
u16  lv_uebergabe(const LvLevel *l, void (*melden)(const StStueck *s));   /* je Spieltakt einmal, nach st_tick. melden darf 0 sein */
void lv_ue_danach(void);                 /* je Spieltakt einmal, nach koe_tick */
u8   lv_liegt(const LvLevel *l, const u8 *haus);      /* gefallener Anteil in Prozent, den man sieht; zaehlt fuer den Stern. haus: Szene nur mit dem Haus */
extern u16 lv_ue_grenze;                 /* N64: nach so vielen Bloecken ist fuer diesen Tick Schluss; Rueckgabe von lv_uebergabe: geholte Bloecke */
extern u8 lv_haerte, lv_stoss_ab;
extern u16 lv_zerdrueckt;                /* Zaehler: so viele Fuesse sind beim Sturz zerquetscht worden */
#endif
