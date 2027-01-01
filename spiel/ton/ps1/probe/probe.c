/* Hoerprobe PS1: spielt den gemeinsamen Plan ab. */
#include "ps1.h"
#include "../../probe/plan.h"
__asm__(".section .rodata\n.balign 4\n.globl ton_vb\nton_vb: .incbin \"ton.vb\"\n.balign 4\n.text");
volatile u32 bild, ladetakte, takt_max;
int main(void)
{
    ps1_start();
    Zeit a = zeit();
    ton_start();
    ladetakte = takte(a, zeit());
    for (u32 t = 0;; t++) {
        vblank_warten();
        Zeit z = zeit();
        plan_schritt((u16)(t > 60000 ? 60000 : t));
        ton_takt();
        u32 d = takte(z, zeit());
        if (d > takt_max) takt_max = d;
        bild = t;
    }
}
