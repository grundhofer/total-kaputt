;;; Start des SA-1. Grundlage: kette/sa1/sa1.s
              .rtmodel version, "1"
              .rtmodel core, "*"
              .public sa1_starten
              .extern sa1_spiel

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
              ldx     ##254
10$:          stz     abs:0x3700,x
              dex
              dex
              bpl     10$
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
              ldx     ##0x05ff          ; Stapel im I-RAM; ab $0600 Puffer der Umwandlungs-DMA, ab $0700 Austausch
              txs
              lda     ##0
              tcd
              sep     #0x20
              lda     #0x80
              sta     long:0x002227     ; BW-RAM fuer den SA-1 beschreibbar
              lda     #0xff
              sta     long:0x00222a     ; I-RAM ebenso
              lda     #0xb1             ; DMA an, Umwandlung Art 1 (Pixelfeld -> Kacheln)
              sta     long:0x002230
              lda     #0x40
              pha
              plb
              rep     #0x20
              ldx     ##0x1efe          ; Variablen des C-Codes im BW-RAM loeschen
10$:          stz     abs:0,x
              dex
              dex
              bpl     10$
              ldx     ##0
20$:          stz     abs:0xa000,x      ; Merker und Warteschlange
              inx
              inx
              cpx     ##0x2000
              bne     20$
              pea     #0x4141           ; Seite des Kerns: Variablen, Zustand, Briefkasten
              plb
              plb
              ldx     ##0x1ffe
30$:          stz     abs:0,x
              dex
              dex
              bpl     30$
              ldx     ##0x03fe
40$:          stz     abs:0xec00,x
              dex
              dex
              bpl     40$
              pea     #0x4040
              plb
              plb
              jmp     long:sa1_los
              .section farcode, text
sa1_los:      jsl     long:sa1_spiel
