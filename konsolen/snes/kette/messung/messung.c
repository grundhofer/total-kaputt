/* Mess-ROM: vergleicht die Uhr des Emulators mit den Angaben zur Hardware und
 * C mit Handarbeit. Ergebnisse stehen in erg_b/erg_h/erg_v und summen. */
#include "snes.h"
#include "kern.h"

typedef void stueck(void);
extern stueck t_leer, t_nop_schnell, t_nop_langsam, t_lesen, t_dma, last_asm, last_asm2;
extern void stoppen(uint16_t n);

stueck *messen_ziel;
uint16_t erg_b[32], erg_h[32], erg_v[32], summen[4];
volatile uint16_t fertig, bild_zaehler;   /* bild_zaehler: nur das untere Byte zaehlt */

static void messen(uint16_t n, stueck *f)
{
    messen_ziel = f;
    stoppen(n);
}

int main(void)
{
    NMITIMEN = 0x80;
    messen(0, t_leer);
    messen(1, t_nop_schnell);
    messen(2, t_nop_langsam);
    messen(3, t_lesen);
    messen(4, t_dma);
    last_vorbereiten();
    messen(5, last_c);
    summen[0] = last_summe();
    last_vorbereiten();
    messen(6, last_asm);
    summen[1] = last_summe();
    last_vorbereiten();
    messen(7, last_asm2);
    summen[2] = last_summe();
    last_vorbereiten();
    messen(8, last_c2);
    summen[3] = last_summe();
    NMITIMEN = 0;
    fertig = 4711;
    R8(0x2121) = 0;                     /* gruen = fertig */
    R8(0x2122) = 0xE0;
    R8(0x2122) = 0x03;
    INIDISP = 0x0F;
    for (;;)
        ;
}
