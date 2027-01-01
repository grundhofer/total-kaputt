/* Ton: Fassung aus spiel/ton/snes, hier aus dem WRAM */
#pragma clang section text="wcode"
#include "haupt.h"
uint16_t ton_tasten;                                    /* was waehrend des Ladens gedrueckt war: die Konsole liest das Pad in jedem Bild von selbst */
#define TON_ZWISCHEN() do { if (!(R8(0x4212) & 1)) ton_tasten |= R16(0x4218); } while (0)
#include "ton_snes.c"
