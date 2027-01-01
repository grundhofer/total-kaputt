/* void spad_ruf(void (*f)(unsigned), unsigned wert) */
    .set noreorder
    .section .text.spad_ruf, "ax", @progbits
    .globl spad_ruf
    .type spad_ruf, @function
spad_ruf:
    lui   $t0, 0x1f80
    sw    $sp, 0x3f8($t0)
    sw    $ra, 0x3fc($t0)
    move  $t9, $a0
    move  $a0, $a1
    jalr  $t9
    addiu $sp, $t0, 0x3e8
    lui   $t0, 0x1f80
    lw    $ra, 0x3fc($t0)
    lw    $sp, 0x3f8($t0)
    jr    $ra
    nop
