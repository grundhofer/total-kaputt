;;; SA-1: Zusatzprozessor 65816 mit 10,74 MHz im Modul.
;;; Kniff: Datenbank $40 (BW-RAM). Eine C-Variable liegt dort an derselben
;;; 16-Bit-Adresse wie im WRAM der Haupt-CPU. Derselbe C-Code laeuft deshalb
;;; unveraendert auf beiden Prozessoren, jeder auf seiner eigenen Kopie.
              .rtmodel version, "1"
              .rtmodel core, "*"
              .public nmi_schnell, sa1_starten, sa1_ruf, sa1_ruf_wram, last_asm2
              .extern messen_ziel, bild_zaehler

AUFTRAG:      .equ    0x3700            ; I-RAM: Adresse (24 Bit) der Funktion
START:        .equ    0x3704            ; Haupt-CPU zaehlt hoch
FERTIG:       .equ    0x3706            ; SA-1 zieht nach

              .section farcode, text
nmi_schnell:  sep     #0x20
              inc     abs:bild_zaehler
              rti

;;; --- Haupt-CPU: SA-1 einrichten und loslassen -----------------------------
              .section farcode, text
sa1_starten:  sep     #0x20
              lda     #0x20             ; SA-1 anhalten
              sta     abs:0x2200
              lda     #0x80             ; ROM-Fenster $C0-$FF gerade durchschalten
              sta     abs:0x2220
              inc     a
              sta     abs:0x2221
              inc     a
              sta     abs:0x2222
              inc     a
              sta     abs:0x2223
              stz     abs:0x2224        ; BW-RAM-Fenster bei $6000: Block 0
              lda     #0x80
              sta     abs:0x2226        ; BW-RAM fuer die Haupt-CPU beschreibbar
              lda     #0xff
              sta     abs:0x2229        ; I-RAM fuer die Haupt-CPU beschreibbar
              stz     abs:0x2228        ; kein geschuetzter Bereich
              rep     #0x20
              stz     abs:START
              stz     abs:FERTIG
              lda     ##.word0 sa1_anfang
              sta     abs:0x2203        ; Startadresse
              lda     ##.word0 sa1_leer
              sta     abs:0x2205
              sta     abs:0x2207
              sep     #0x20
              stz     abs:0x2200        ; los
              rep     #0x20
              rtl

;;; --- SA-1 ------------------------------------------------------------------
              .section code, text, root
sa1_leer:     rti
sa1_anfang:   sei
              clc
              xce
              rep     #0x38
              ldx     ##0x06ff          ; Stapel im I-RAM ($0000-$07FF)
              txs
              lda     ##0
              tcd
              sep     #0x20
              lda     #0x80
              sta     long:0x002227     ; BW-RAM fuer den SA-1 beschreibbar
              lda     #0xff
              sta     long:0x00222a     ; I-RAM ebenso
              lda     #0x40
              pha
              plb
              rep     #0x20
              jmp     long:sa1_warten

              .section farcode, text
sa1_warten:   lda     long:START
              cmp     long:FERTIG
              beq     sa1_warten
              phk
              pea     #.word0 (10$-1)
              sep     #0x20
              lda     long:AUFTRAG+2
              pha
              rep     #0x20
              lda     long:AUFTRAG
              dec     a
              pha
              rtl
10$:          lda     long:START
              sta     long:FERTIG
              bra     sa1_warten

;;; --- Haupt-CPU: Auftrag geben und warten ----------------------------------
;;; Funktion in sa1_ziel ausfuehren. Die Warteschleife liegt im ROM und
;;; bremst den SA-1, weil beide dann um das ROM streiten.
              .extern sa1_ziel
              .section farcode, text
sa1_ruf:      lda     abs:sa1_ziel
              sta     abs:AUFTRAG
              lda     abs:sa1_ziel+2
              sta     abs:AUFTRAG+2
              inc     abs:START
              lda     abs:START
10$:          cmp     abs:FERTIG
              bne     10$
              rtl

;;; Dasselbe, aber die Warteschleife laeuft im WRAM: das ROM gehoert dem SA-1.
              .section farcode, text
sa1_ruf_wram: ldx     ##14
10$:          lda     long:schleife,x
              sta     long:0x7e2000,x
              dex
              dex
              bpl     10$
              lda     abs:sa1_ziel
              sta     abs:AUFTRAG
              lda     abs:sa1_ziel+2
              sta     abs:AUFTRAG+2
              jmp     long:0x7e2000
              .section farcode, text
schleife:     inc     abs:START
              lda     abs:START
-:            cmp     abs:FERTIG
              bne     -
              rtl
              .byte   0,0,0

;;; Der handgeschriebene Durchlauf aus messung/takt.s, hier fuer den SA-1.
              .section farcode, text
              .extern gew, last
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
