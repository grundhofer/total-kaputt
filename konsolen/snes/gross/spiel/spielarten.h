/* Was ueber die Auftraege hinausgeht: Schadensmodus, zu zweit, Stuetzen, Seil. Laeuft auf dem SA-1 mit Datenbank $40. */
#ifndef SPIELARTEN_H
#define SPIELARTEN_H
#include "zuzweit.h"
#define ST_STAHL 5                                      /* Stoff der Stuetzen, nur hier: Kern in statik_snes.c */
#define DINGE 16                                        /* Sachen mit Preis auf einer Schadenskarte */
#define TANKS 4
enum { D_BAU, D_ZIEL, D_SACHE, D_TANK, D_WAGEN };      /* ZIEL: nur hier duerfen Ladungen hin. SACHE: geht mit dem ersten Block ganz drauf (Auto). TANK: explodiert, sobald ein Block weg ist. WAGEN: Tankwagen, beides */
/* Kopf im ROM: je Ding 12 Byte ab K_DINGE + 1: Art, x0 x1 y0 y1 z0 z1 (Kernzellen, auch ausserhalb), Preis je Block, Zuschlag (Wort), Text, frei. Preise in 100 Euro */
typedef struct {
  uint8_t weg[320];                                     /* je Zelle (Blick 0) ein Bit: schon gezaehlt */
  uint16_t da[DINGE], fort[DINGE], geld_je[DINGE], ganz[DINGE];
  uint16_t dinge, geld, tank_c[TANKS], tank_t[TANKS], los, ruhe, zuletzt;
  uint16_t seil_c, seil_r;                              /* Zelle in Blick 0, 0xffff = keins; Zugrichtung im Kern */
  uint16_t handelt;                                     /* zu zweit: Art der angenommenen Handlung + 1 */
  Zuzweit zz;
} Spielart;
#define SP (*(Spielart *)(uint8_t *)0x7300)             /* frei zwischen aussen_legen() und den Landungen bei $7800 */
extern uint16_t explodiert;
void sp_neu(void), sp_takt(void), verloren(uint16_t c), sp_los(void);
uint16_t sp_darf_laden(uint16_t c), sp_offen(void);
void stuetze(uint16_t c), seil(uint16_t c, uint16_t r), seil_zeigen(void), seil_neu(void);
uint16_t zweit_darf(uint16_t art, uint16_t c);
void zweit_zug(uint16_t art, uint16_t c);
#endif
