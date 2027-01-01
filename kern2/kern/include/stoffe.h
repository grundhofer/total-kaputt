/* Stoff- und Fugenwerte. Einbinden in genau einer Datei des Kerns.
   Bedeutung und Herkunft: docs/VERTRAG.md, Abschnitt 4. */
#ifndef STOFFE_H
#define STOFFE_H
#include "statik.h"

static const StStoff ST_STOFF[ST_STOFFE] = {
  {0, 0}, {16, 60}, {4, 40}, {20, 240}, {2, 4}
#if ST_STAHLBAU
  , {6, 600}
#endif
};
/*                 Druck  Zug Schub Moment   E    G   I */
static const StFuge ST_FUGE[ST_FUGEN] = {
  /* leer     */ {    0,   0,   0,   0,     0,   0,  0 },
  /* Mauer    */ {  640,  96, 160,  16,   256, 100, 21 },
  /* Holz     */ { 1200, 800, 320, 136,    64,  24,  5 },
  /* Beton    */ { 5120, 960, 960, 800,  1024, 400, 84 },
  /* Auflager */ {  640,  16,  80,   6,    64,  24,  0 },
  /* Glas     */ {   32,   8,   8,   2,     1,   1,  1 },
  /* Boden    */ {  640,  16, 160,   6,  1024, 400, 84 }
#if ST_STAHLBAU
  /* Stahl    */ , { 8000, 8000, 2400, 800,   2048, 800, 168 }
  /* Verbund  */ , { 2400,  480,  640, 200,   1024, 400,  84 }
  /* Fuss     */ , { 8000,  320, 1600, 320,   2048, 800, 168 }
#endif
};
static const u8 ST_FUGE_VON[ST_STOFFE][ST_STOFFE] = {
  /*            leer         Ziegel         Holz           Beton          Glas */
  /* leer   */ {0, 0, 0, 0, 0 ST_MIT_STAHL(0)},
  /* Ziegel */ {0, ST_F_MAUER,    ST_F_AUFLAGER, ST_F_MAUER,    ST_F_GLAS ST_MIT_STAHL(ST_F_MAUER)},
  /* Holz   */ {0, ST_F_AUFLAGER, ST_F_HOLZ,     ST_F_AUFLAGER, ST_F_GLAS ST_MIT_STAHL(ST_F_AUFLAGER)},
  /* Beton  */ {0, ST_F_MAUER,    ST_F_AUFLAGER, ST_F_BETON,    ST_F_GLAS ST_MIT_STAHL(ST_F_VERBUND)},
  /* Glas   */ {0, ST_F_GLAS,     ST_F_GLAS,     ST_F_GLAS,     ST_F_GLAS ST_MIT_STAHL(ST_F_GLAS)}
#if ST_STAHLBAU
  /* Stahl  */ , {0, ST_F_MAUER,  ST_F_AUFLAGER, ST_F_VERBUND,  ST_F_GLAS, ST_F_STAHL}
#endif
};
#endif
