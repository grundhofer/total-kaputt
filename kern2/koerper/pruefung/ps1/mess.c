/* PS1: rechnet Szene MESS_SZENE und misst jeden koe_tick mit dem Zaehler der Konsole. Kein Bild. */
#include "ps1.h"
#include "../szenen.h"
volatile u32 fertig, summe_hash, spitze, spitze_tick, ueber_170, ueber_200, ticks_an, mittel, ram;
static u32 summe;
static u32 t_an; static Zeit t0;
void mess_vor(void) { t0 = zeit(); }
void mess_nach(void) { u32 t = takte(t0, zeit()); t_an++; if (t > 6000) { summe += t; ticks_an++; } if (t > spitze) { spitze = t; spitze_tick = t_an; } ueber_170 += t > 170000; ueber_200 += t > 200000; }
int main(void) {
  ps1_start(); I_MASK = 0; koe_zustand((u32 *)&ram); pr_start(MESS_SZENE); while (pr_schritt()) ;
  summe_hash = pr_hash(); mittel = ticks_an ? summe / ticks_an : 0; I_MASK = 1; fertig = 1; for (;;) ;
}
