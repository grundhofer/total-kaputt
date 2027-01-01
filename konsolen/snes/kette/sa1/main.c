/* Nachweis, dass die Kette Module mit SA-1 kann, und was er bringt. */
#include "snes.h"
#include "../messung/kern.h"

typedef void stueck(void);
extern stueck sa1_starten, sa1_ruf, sa1_ruf_wram, last_asm2;
extern void stoppen(uint16_t n);

stueck *messen_ziel, *sa1_ziel;
uint16_t erg_b[32], erg_h[32], erg_v[32], summen[6];
volatile uint16_t fertig, bild_zaehler;

static void nichts(void) {}

/* WRAM $0100-$1FFF nach BW-RAM $40:0100, Bank-0-Konstanten nach $40:8000 */
static void hin(void)
{
    uint16_t i;
    for (i = 0x0400; i < 0x2000; i += 2)
        *(__far uint16_t *)(0x400000UL + i) = R16(i);
    for (i = 0x8000; i < 0x8400; i += 2)
        *(__far uint16_t *)(0x400000UL + i) = R16(i);
}
static uint16_t zurueck_summe(void)
{
    uint16_t i;
    for (i = 0; i < 800; i++)
        last[i] = *(__far uint16_t *)(0x400000UL + (uint16_t)&last[i]);
    return last_summe();
}
static void messen(uint16_t n, stueck *ruf, stueck *f)
{
    last_vorbereiten();
    hin();
    sa1_ziel = f;
    messen_ziel = ruf;
    stoppen(n);
}

int main(void)
{
    sa1_starten();
    NMITIMEN = 0x80;
    messen(0, nichts, nichts);
    messen(1, last_c, nichts);        summen[0] = last_summe();
    messen(2, last_asm2, nichts);     summen[1] = last_summe();
    messen(3, sa1_ruf, last_c);       summen[2] = zurueck_summe();
    messen(4, sa1_ruf_wram, last_c);  summen[3] = zurueck_summe();
    messen(5, sa1_ruf, last_asm2);    summen[4] = zurueck_summe();
    messen(6, sa1_ruf_wram, last_asm2); summen[5] = zurueck_summe();
    NMITIMEN = 0;
    fertig = 4711;
    R8(0x2121) = 0;
    R8(0x2122) = 0xE0;
    R8(0x2122) = 0x03;
    INIDISP = 0x0F;
    for (;;)
        ;
}
