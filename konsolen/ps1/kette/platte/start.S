/* Einsprung, Ausnahmebehandlung und kleine Speicherroutinen. Kein BIOS noetig ausser FlushCache. */
    .set noreorder
    .set noat

    .section .start, "ax", @progbits
    .global _start
_start:
    mtc0  $zero, $12            /* Unterbrechungen aus */
    nop
    lui   $gp, %hi(_gp)
    addiu $gp, $gp, %lo(_gp)
    lui   $sp, %hi(_stapel)
    addiu $sp, $sp, %lo(_stapel)
    lui   $t0, %hi(_bss_anfang)
    addiu $t0, $t0, %lo(_bss_anfang)
    lui   $t1, %hi(_bss_ende)
    addiu $t1, $t1, %lo(_bss_ende)
1:  sltu  $t2, $t0, $t1
    beqz  $t2, 2f
    nop
    sw    $zero, 0($t0)
    b     1b
    addiu $t0, $t0, 4
2:  jal   main
    nop
3:  b     3b
    nop

    .text
/* Wird nach 0x80000080 kopiert (4 Befehle). */
    .global irq_sprung
irq_sprung:
    lui   $k0, %hi(irq_eingang)
    addiu $k0, $k0, %lo(irq_eingang)
    jr    $k0
    nop

irq_eingang:
    lui   $k0, %hi(irq_rahmen)
    addiu $k0, $k0, %lo(irq_rahmen)
    sw    $at,  0($k0)
    sw    $v0,  4($k0)
    sw    $v1,  8($k0)
    sw    $a0, 12($k0)
    sw    $a1, 16($k0)
    sw    $a2, 20($k0)
    sw    $a3, 24($k0)
    sw    $t0, 28($k0)
    sw    $t1, 32($k0)
    sw    $t2, 36($k0)
    sw    $t3, 40($k0)
    sw    $t4, 44($k0)
    sw    $t5, 48($k0)
    sw    $t6, 52($k0)
    sw    $t7, 56($k0)
    sw    $t8, 60($k0)
    sw    $t9, 64($k0)
    sw    $ra, 68($k0)
    sw    $sp, 72($k0)
    sw    $gp, 76($k0)
    mfhi  $v0
    mflo  $v1
    sw    $v0, 80($k0)
    sw    $v1, 84($k0)
    mfc0  $a0, $13              /* Ursache */
    mfc0  $a1, $14              /* EPC */
    nop
    andi  $v0, $a0, 0x7c
    bnez  $v0, absturz_asm
    nop
    /* Eigenheit der Hardware: Ein GTE-Befehl an der Unterbrechungsstelle lief schon
       und darf nicht noch einmal laufen. */
    lw    $v0, 0($a1)
    lui   $v1, 0xfe00
    and   $v0, $v0, $v1
    lui   $v1, 0x4a00
    bne   $v0, $v1, 1f
    nop
    addiu $a1, $a1, 4
1:  sw    $a1, 88($k0)
    lui   $gp, %hi(_gp)
    addiu $gp, $gp, %lo(_gp)
    lui   $sp, %hi(irq_stapel_ende - 32)
    jal   irq_c
    addiu $sp, $sp, %lo(irq_stapel_ende - 32)

    lui   $k0, %hi(irq_rahmen)
    addiu $k0, $k0, %lo(irq_rahmen)
    lw    $v0, 80($k0)
    lw    $v1, 84($k0)
    nop
    mthi  $v0
    mtlo  $v1
    lw    $at,  0($k0)
    lw    $v0,  4($k0)
    lw    $v1,  8($k0)
    lw    $a0, 12($k0)
    lw    $a1, 16($k0)
    lw    $a2, 20($k0)
    lw    $a3, 24($k0)
    lw    $t0, 28($k0)
    lw    $t1, 32($k0)
    lw    $t2, 36($k0)
    lw    $t3, 40($k0)
    lw    $t4, 44($k0)
    lw    $t5, 48($k0)
    lw    $t6, 52($k0)
    lw    $t7, 56($k0)
    lw    $t8, 60($k0)
    lw    $t9, 64($k0)
    lw    $ra, 68($k0)
    lw    $sp, 72($k0)
    lw    $gp, 76($k0)
    lw    $k1, 88($k0)
    nop
    jr    $k1
    rfe

/* Echte Ausnahme (Adressfehler, unbekannter Befehl): festhalten und stehen bleiben.
   Der Testlauf liest absturz_* und meldet den Fehler mit Zeilennummer. */
absturz_asm:
    lui   $k0, %hi(absturz_ursache)
    sw    $a0, %lo(absturz_ursache)($k0)
    lui   $k0, %hi(absturz_pc)
    sw    $a1, %lo(absturz_pc)($k0)
    mfc0  $a2, $8
    nop
    lui   $k0, %hi(absturz_adresse)
    sw    $a2, %lo(absturz_adresse)($k0)
9:  b     9b
    nop

/* Muss aus dem BIOS heraus geschehen, weil waehrenddessen kein Code aus dem Cache laufen darf. */
    .global cache_leeren
cache_leeren:
    addiu $t2, $zero, 0xa0
    jr    $t2
    addiu $t1, $zero, 0x44

    .set reorder
    .global memset
memset:
    move  $v0, $a0
    addu  $t0, $a0, $a2
1:  beq   $a0, $t0, 2f
    sb    $a1, 0($a0)
    addiu $a0, $a0, 1
    b     1b
2:  jr    $ra

    .global memcpy
    .global memmove
memcpy:
    move  $v0, $a0
    addu  $t0, $a0, $a2
    or    $t1, $a0, $a1
    or    $t1, $t1, $a2
    andi  $t1, $t1, 3
    bnez  $t1, 3f
1:  beq   $a0, $t0, 2f
    lw    $t2, 0($a1)
    addiu $a1, $a1, 4
    sw    $t2, 0($a0)
    addiu $a0, $a0, 4
    b     1b
2:  jr    $ra
3:  beq   $a0, $t0, 2b
    lbu   $t2, 0($a1)
    addiu $a1, $a1, 1
    sb    $t2, 0($a0)
    addiu $a0, $a0, 1
    b     3b
memmove:
    sltu  $t0, $a1, $a0
    beqz  $t0, memcpy
    move  $v0, $a0
    addu  $t0, $a0, $a2
    addu  $a1, $a1, $a2
4:  beq   $a0, $t0, 5f
    addiu $t0, $t0, -1
    addiu $a1, $a1, -1
    lbu   $t2, 0($a1)
    sb    $t2, 0($t0)
    b     4b
5:  jr    $ra

    .bss
    .align 3
irq_rahmen:      .space 96
irq_stapel:      .space 1024
irq_stapel_ende: .space 8
    .global absturz_ursache, absturz_pc, absturz_adresse
absturz_ursache: .space 4
absturz_pc:      .space 4
absturz_adresse: .space 4
