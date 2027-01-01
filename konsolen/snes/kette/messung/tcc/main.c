/* Vergleich: derselbe kern.c durch 816-tcc (PVSnesLib). Gemessen wird von aussen. */
#include <snes.h>
#include "../kern.h"
u16 fertig, summe0, summe1, summe2;
int main(void)
{
    u16 i;
    for (i = 0; i < 3; i++) {
        last_vorbereiten();
        summe0 = last_summe();
        last_c();
        summe1 = last_summe();
        last_vorbereiten();
        last_c2();
        summe2 = last_summe();
    }
    fertig = 4711;
    while (1)
        WaitForVBlank();
    return 0;
}
