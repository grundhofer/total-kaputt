;;; Kopie von kette/start/kopf.s fuer das Spiel: 2 MB, 128 KB BW-RAM, IRQ statt NMI, Code im WRAM.
;;; ROM-Kopf, Vektoren, Start. Grundlage: cstartup.s der Calypsi-Bibliothek,
;;; erweitert um FastROM, Datenbank $80 und das Loeschen der Hardware.
              .rtmodel cstartup,"bruchlast"
              .rtmodel version, "1"
              .rtmodel core, "*"

              .section stack
              .section data_init_table
              .extern main
              .extern _Dp, _Vfp
              .extern _DirectPageStart
              .extern __initialize_sections
              .extern irq_wram

;;; --- Kopf ---------------------------------------------------------------
              .section snesheaderextended, rodata, root
              .ascii  "BL"              ; Hersteller (frei gewaehlt)
              .ascii  "BRCH"            ; Spielkennung
              .byte   0,0,0,0,0,0,0,0,0,0

              .section snesheader, rodata, root
              .ascii  "TOTAL KAPUTT         "   ; 21 Zeichen
#ifdef SA1
              .byte   0x23              ; SA-1
              .byte   0x35              ; ROM + SA-1 + RAM mit Batterie
              .byte   0x0c              ; 4 MB
              .byte   0x07              ; 128 KB BW-RAM
#else
              .byte   0x31              ; HiROM + FastROM
              .byte   0x00              ; nur ROM
              .byte   0x09              ; 512 KB
              .byte   0x00              ; kein SRAM
#endif
              .byte   0x01              ; NTSC, Nordamerika
              .byte   0x33              ; erweiterter Kopf
              .byte   0x00
              .word   0xffff            ; Pruefsummen setzt rom_fertig.py
              .word   0x0000

              .section vektoren, rodata, root
              .pubweak __program_root_section
__program_root_section:
              .word   0,0, leer,leer,leer, leer, leer, irq_bank0      ; native
              .word   0,0, leer,leer,leer, leer, __program_start, leer ; Emulation

;;; --- Start --------------------------------------------------------------
              .section code, text, root, noreorder
              .public __program_start
__program_start:
              sei
              clc
              xce
              rep     #0x38
              ldx     ##.sectionEnd stack
              txs
              lda     ##_DirectPageStart
              tcd
              lda     ##0x8080          ; Datenbank $80: dieselben Register und
              pha                       ; derselbe Speicher wie Bank 0, aber
              plb                       ; ROM-Daten mit 3,58 MHz
              plb
              sep     #0x20
#ifndef SA1
              lda     #1
              sta     abs:0x420d        ; FastROM an (beim SA-1 nicht erlaubt)
#endif
              lda     #0x8f
              sta     abs:0x2100        ; Bild aus
              stz     abs:0x4200        ; kein NMI, kein Joypad
              stz     abs:0x420b
              stz     abs:0x420c        ; keine DMA, keine HDMA
              jmp     long:weiter

              .section farcode, text, root
weiter:
;;; Register $2101-$2133 auf 0 (die Paarregister zweimal)
              ldx     ##0x2101
10$:          stz     abs:0,x
              stz     abs:0,x
              inx
              cpx     ##0x2134
              bne     10$
              lda     #0x80
              sta     abs:0x2115
              lda     #0x01             ; Mode-7-Einheitsmatrix
              stz     abs:0x211b
              sta     abs:0x211b
              stz     abs:0x211e
              sta     abs:0x211e
              lda     #0x30
              sta     abs:0x2130
              lda     #0xe0
              sta     abs:0x2132
              lda     #0xff
              sta     abs:0x4201
;;; VRAM, CGRAM loeschen (DMA mit fester Quelle)
              rep     #0x20
              stz     abs:0x2116
              lda     ##0x1809          ; 2 Register, Quelle fest -> $2118
              sta     abs:0x4300
              lda     ##.word0 null_wort
              sta     abs:0x4302
              stz     abs:0x4305        ; 0 = 65536 Bytes
              sep     #0x20
              lda     #.byte2 null_wort
              sta     abs:0x4304
              lda     #1
              sta     abs:0x420b
              stz     abs:0x2121
              rep     #0x20
              lda     ##0x2208
              sta     abs:0x4300
              lda     ##512
              sta     abs:0x4305
              sep     #0x20
              lda     #1
              sta     abs:0x420b
              rep     #0x30
;;; Programm der Haupt-CPU aus Bank $CC ins WRAM kopieren, damit das ROM dem SA-1 gehoert
              lda     ##0x8000
              sta     abs:0x2181
              lda     ##0x8000          ; 1 Register, vorwaerts -> $2180
              sta     abs:0x4300
              lda     ##0x8000
              sta     abs:0x4302
              sta     abs:0x4305
              sep     #0x20
              stz     abs:0x2183
              lda     #0xcc
              sta     abs:0x4304
              lda     #1
              sta     abs:0x420b
              rep     #0x30
;;; C-Laufzeit: Speicherbereiche fuellen und main() rufen
              .public __data_initialization_needed   ; so fordert die Bibliothek das an
__data_initialization_needed:
              stz     dp:.tiny(_Vfp+2)
              lda     ##.word2 (.sectionEnd data_init_table)
              sta     dp:.tiny(_Dp+6)
              lda     ##.word0 (.sectionEnd data_init_table)
              sta     dp:.tiny(_Dp+4)
              lda     ##.word2 (.sectionStart data_init_table)
              sta     dp:.tiny(_Dp+2)
              lda     ##.word0 (.sectionStart data_init_table)
              sta     dp:.tiny(_Dp+0)
              jsl     long:__initialize_sections
              lda     ##0
              jsl     long:main
20$:          bra     20$

              .section cfar, rodata
null_wort:    .word   0

;;; Vektoren zeigen nach Bank 0; von dort sofort in den schnellen Bereich.
              .section code, text, root
irq_bank0:    jmp     long:irq_wram
leer:         rti
