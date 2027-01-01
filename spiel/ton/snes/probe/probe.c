/* Hoerprobe SNES: spielt den gemeinsamen Plan ab. Kein Bild, nur Ton. */
#include "../ton_snes.c"
#include "../../probe/plan.h"
uint16_t bild, takte_max, ladezeit;
uint8_t fertig;
extern volatile uint16_t nmi_zahl;
int main(void)
{
    P8(0x4200) = 0x80;                      /* NMI nur, um die Ladezeit zu zaehlen */
    ton_start();
    ladezeit = nmi_zahl;
    for (;;) {
        uint16_t n = nmi_zahl;
        while (nmi_zahl == n)
            ;
        plan_schritt(bild);
        ton_takt();
        bild++;
        fertig = ton_verloren;
    }
}
