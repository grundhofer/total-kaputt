/* Register und kleine Helfer. Eigene Datei, keine Nintendo-Quellen. */
#ifndef BL_SNES_H
#define BL_SNES_H
#include <stdint.h>

#define R8(a)  (*(volatile uint8_t *)(a))
#define R16(a) (*(volatile uint16_t *)(a))

#define INIDISP R8(0x2100)
#define OBSEL   R8(0x2101)
#define OAMADDR R16(0x2102)
#define BGMODE  R8(0x2105)
#define BG1SC   R8(0x2107)
#define BG2SC   R8(0x2108)
#define BG12NBA R8(0x210b)
#define VMAIN   R8(0x2115)
#define VMADD   R16(0x2116)
#define CGADD   R8(0x2121)
#define TM      R8(0x212c)
#define TS      R8(0x212d)
#define CGWSEL  R8(0x2130)
#define CGADSUB R8(0x2131)
#define NMITIMEN R8(0x4200)
#define MDMAEN  R8(0x420b)
#define HDMAEN  R8(0x420c)

#define TASTE_B      0x8000
#define TASTE_Y      0x4000
#define TASTE_SELECT 0x2000
#define TASTE_START  0x1000
#define TASTE_HOCH   0x0800
#define TASTE_RUNTER 0x0400
#define TASTE_LINKS  0x0200
#define TASTE_RECHTS 0x0100
#define TASTE_A      0x0080
#define TASTE_X      0x0040
#define TASTE_L      0x0020
#define TASTE_R      0x0010
#endif
