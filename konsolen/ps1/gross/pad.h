/* Pad: digital, DualShock (analog und digital) und Ruettler. Bits wie in ps1.h. */
#ifndef PAD_H
#define PAD_H
#include "ps1.h"
u32 pad_alles(void);                         /* einmal je Bild; linker Stick = Steuerkreuz, rechter = L1/L2 */
u32 pad_zwei(void);                          /* Schacht 2, ~0 = kein Pad */
int pad_byte(u8 aus, int letztes, int geduld_); void pad_waehlen(int an_);
extern u8 pad_gross, pad_klein;              /* Ruettler: grosser Motor 0..255, kleiner 0/1 */
#endif
