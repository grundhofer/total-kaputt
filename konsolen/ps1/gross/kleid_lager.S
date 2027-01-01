/* Startdaten: Ueberlagerung mit .bss, siehe platte/ps1.ld */
    .section .einmal, "a"
    .align 4
    .global kleid_bin
kleid_bin:
    .incbin "kleid.bin"
