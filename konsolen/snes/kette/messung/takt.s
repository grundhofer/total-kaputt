;;; Kleine Codestuecke mit bekannter Laufzeit und der Vergleichskern von Hand.
              .rtmodel version, "1"
              .rtmodel core, "*"
              .public nmi_schnell
              .public t_leer, t_nop_schnell, t_nop_langsam, t_lesen, t_dma, last_asm, last_asm2
              .extern bild_zaehler, mat, last, gew

              .section farcode, text
nmi_schnell:  sep     #0x20             ; nur Bilder zaehlen, sonst laeuft die Stoppuhr
              inc     abs:bild_zaehler  ; nach 262 Zeilen ueber
              rti

t_leer:       rtl

              .section farcode, text
t_nop_schnell:
              .space  1024, 0xea
              rtl
t_nop_langsam: .equlab t_nop_schnell - 0x800000   ; derselbe Code ueber Bank $41

              .section farcode, text
lies          .macro
              lda     abs:mat
              lda     abs:mat
              lda     abs:mat
              lda     abs:mat
              .endm
lies16        .macro
              lies
              lies
              lies
              lies
              .endm
t_lesen:      lies16
              lies16
              lies16
              lies16
              lies16
              lies16
              lies16
              lies16
              rtl                       ; 128 x LDA abs, 16 Bit

              .section farcode, text
t_dma:        lda     ##0x1801
              sta     abs:0x4300
              stz     abs:0x4302
              stz     abs:0x2116
              lda     ##2048
              sta     abs:0x4305
              sep     #0x20
              lda     #0x7f
              sta     abs:0x4304
              lda     #1
              sta     abs:0x420b
              rep     #0x20
              rtl

;;; Derselbe Lastdurchlauf wie last_c in kern.c, von Hand geschrieben.
;;; Y zaehlt in Bytes (mat), X in Worten (last). Gleicher Datenaufbau wie in C.
              .section farcode, text
last_asm:     ldy     ##699             ; 700 Zellen, oberste Schicht zuerst
              ldx     ##699*2
10$:          lda     abs:mat+100,y
              and     ##0xff
              beq     80$
              asl     a
              phx
              tax
              lda     long:gewicht_rom,x
              plx
              clc
              adc     abs:last+200,x    ; eigenes Gewicht + Last von oben
              sta     dp:.tiny(_Dp)
              lda     abs:mat,y
              and     ##0xff
              beq     20$
              lda     dp:.tiny(_Dp)     ; Stein darunter traegt alles
              clc
              adc     abs:last,x
              sta     abs:last,x
              bra     80$
20$:          lsr     dp:.tiny(_Dp)     ; sonst je die Haelfte an die Nachbarn
              lda     dp:.tiny(_Dp)
              clc
              adc     abs:last+198,x
              sta     abs:last+198,x
              lda     dp:.tiny(_Dp)
              clc
              adc     abs:last+202,x
              sta     abs:last+202,x
80$:          dey
              dex
              dex
              bpl     10$
              rtl
              .extern _Dp
              .section cfar, rodata
gewicht_rom:  .word   0, 10, 24, 6

;;; Dasselbe Ergebnis mit besserem Datenaufbau: gew[] haelt das Gewicht jeder
;;; Zelle als Wort (0 = leer). Damit genuegt ein Zaehler, und keine Tabelle.
              .section farcode, text
last_asm2:    ldx     ##699*2
10$:          lda     abs:gew+200,x
              beq     30$
              clc
              adc     abs:last+200,x
              ldy     abs:gew,x
              beq     20$
              clc
              adc     abs:last,x
              sta     abs:last,x
              dex
              dex
              bpl     10$
              rtl
20$:          lsr     a
              tay
              clc
              adc     abs:last+198,x
              sta     abs:last+198,x
              tya
              clc
              adc     abs:last+202,x
              sta     abs:last+202,x
30$:          dex
              dex
              bpl     10$
              rtl
