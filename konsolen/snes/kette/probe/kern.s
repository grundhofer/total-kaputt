;;; Zeitkritische Teile in Maschinensprache: Bildwechsel (NMI) und Truemmer.
              .rtmodel version, "1"
              .rtmodel core, "*"
              .public nmi_schnell, truemmer_schritt
              .extern bild_zaehler, bereit, verpasst, taste, taste_neu
              .extern oam, karte, karte_neu, rollen_x
              .extern tx, ty, tvx, tvy, tlebt

ANZAHL:       .equ    32
SCHWERE:      .equ    40              ; 8.8 Pixel je Bild^2

;;; --- NMI: alles, was nur in der Bildluecke geht ---------------------------
;;; Kein C-Code, deshalb muessen nur A, X und Y gerettet werden.
              .section farcode, text
nmi_schnell:  rep     #0x30
              pha
              phx
              phy
              phb
              pea     #0x8080
              plb
              plb
              sep     #0x20
              lda     abs:0x4210
              rep     #0x20
              inc     abs:bild_zaehler
              lda     abs:bereit
              bne     10$
              inc     abs:verpasst      ; Spiel war nicht fertig: altes Bild bleibt
              jmp     .kbank 90$
10$:          stz     abs:bereit
;;; OAM, 544 Bytes ueber Kanal 0
              stz     abs:0x2102
              lda     ##0x0400
              sta     abs:0x4300
              lda     ##oam
              sta     abs:0x4302
              lda     ##544
              sta     abs:0x4305
              sep     #0x20
              stz     abs:0x4304
              lda     #1
              sta     abs:0x420b
              rep     #0x20
;;; Kachelkarte nur wenn sie sich geaendert hat, 2048 Bytes
              lda     abs:karte_neu
              beq     20$
              stz     abs:karte_neu
              lda     ##0x5000
              sta     abs:0x2116
              lda     ##0x1801
              sta     abs:0x4300
              lda     ##karte
              sta     abs:0x4302
              lda     ##2048
              sta     abs:0x4305
              sep     #0x20
              lda     #1
              sta     abs:0x420b
              rep     #0x20
20$:          sep     #0x20
              lda     abs:rollen_x
              sta     abs:0x210f        ; BG2 waagrecht
              lda     abs:rollen_x+1
              sta     abs:0x210f
;;; Joypad: warten, bis die Hardware fertig gelesen hat
30$:          lda     abs:0x4212
              lsr     a
              bcs     30$
              rep     #0x20
              lda     abs:taste
              eor     ##0xffff
              and     abs:0x4218
              sta     abs:taste_neu
              lda     abs:0x4218
              sta     abs:taste
90$:          rep     #0x30
              plb
              ply
              plx
              pla
              .public nmi_ende
nmi_ende:     rti

;;; --- void truemmer_schritt(void) -------------------------------------------
;;; 32 Brocken: Schwerkraft, Bewegung, Aufprall mit halber Geschwindigkeit.
              .section farcode, text
truemmer_schritt:
              ldx     ##(ANZAHL-1)*2
10$:          lda     abs:tlebt,x
              beq     30$
              lda     abs:tvy,x
              clc
              adc     ##SCHWERE
              sta     abs:tvy,x
              clc
              adc     abs:ty,x
              cmp     ##200*256
              bcc     20$
              lda     abs:tvy,x         ; Boden: zurueckwerfen, halbe Kraft
              lsr     a
              eor     ##0xffff
              inc     a
              sta     abs:tvy,x
              dec     abs:tlebt,x
              lda     ##200*256
20$:          sta     abs:ty,x
              lda     abs:tx,x
              clc
              adc     abs:tvx,x
              sta     abs:tx,x
30$:          dex
              dex
              bpl     10$
              rtl
