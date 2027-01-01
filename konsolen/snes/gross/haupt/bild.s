;;; Haupt-CPU: alles hier laeuft aus dem WRAM (Abschnitt wcode), damit der SA-1 das ROM fuer sich hat.
              .rtmodel version, "1"
              .rtmodel core, "*"
              .public irq_wram, irq_ende, splitter, staub_a, staub_b, uebergabe_a, uebergabe_b
              .extern pad, pad2, pad2_da, bild_zaehler, phase, verpasst, oam, karte3, wack_x, wack_y, helligkeit
              .extern blitz_r, blitz_g, blitz_b, hdma_an, feld_da, feld_fertig, farb_da, farb_quelle
              .extern wellen_tafel, halt, auf_n, auf_ziel, auf_quelle, text_neu, text_karte
              .extern sx, sy, svx, svy, sg, sl, st, sf, feld, neu

GO:           .equ    0x3700
FERTIG:       .equ    0x3702
KARTEN:       .equ    0x3704
FELD:         .equ    0x370e
FX:           .equ    0x3710
FY:           .equ    0x3712
SPL:          .equ    48                ; Splitter
OAM_SPL:      .equ    8*4               ; erste Splitterstelle
HP:           .equ    0xc0              ; freie Direct Page der Haupt-CPU
OAM_FELD:     .equ    56*4
OAM_FUSS:     .equ    115*4             ; unterste Reihe des Pixelfelds, 8 Sprites zu 16x16

;;; --- Bildluecke ab Zeile 209. Der HV-IRQ kommt schon in Zeile 204: was nur im WRAM rechnet, ist dann vorher fertig ---------------------------------------
              .section wcode, text
irq_wram:     rep     #0x30
              pha
              phx
              phy
              phb
              pea     #0x8080
              plb
              plb
              stz     abs:feld_fertig
              lda     abs:phase         ; Sprites des Pixelfelds schon jetzt, wenn dieses Bild es uebertraegt
              ora     abs:halt
              bne     2$
              lda     abs:FERTIG
              cmp     abs:GO
              bne     2$
              lda     abs:FELD
              beq     2$
              jsr     .kbank feld_oam
              inc     abs:feld_fertig
2$:           sep     #0x20
              lda     abs:0x4211
3$:           lda     abs:0x213f        ; warten, bis Zeile 208 vorbei ist: sie ist die letzte Punktreihe der untersten Schriftzeile. Zaehler von vorn, dann erst das untere, dann das obere Byte
              lda     abs:0x2137
              lda     abs:0x213d
              xba
              lda     abs:0x213d
              lsr     a
              bcs     4$
              xba
              cmp     #209
              bcc     3$
4$:           lda     #0x8f
              sta     abs:0x2100
              stz     abs:0x420c
              rep     #0x20
              lda     abs:0x4218        ; hier steht die automatische Abfrage sicher still; ab Zeile 225 laeuft sie wieder
              sta     abs:pad
              lda     abs:0x421a        ; zweites Pad; das 17. Bit am Anschluss sagt, ob eins steckt
              sta     abs:pad2
              sep     #0x20
              lda     abs:0x4017
              sta     abs:pad2_da
              inc     abs:bild_zaehler
;;; Wackeln: BG1 auf 0/7, BG2 auf 0/3
              lda     abs:wack_x
              sta     abs:0x210d
              lda     abs:wack_x+1
              sta     abs:0x210d
              lda     abs:wack_x
              sta     abs:0x210f
              lda     abs:wack_x+1
              sta     abs:0x210f
              rep     #0x21
              lda     abs:wack_y
              adc     ##7
              sep     #0x20
              sta     abs:0x210e
              xba
              sta     abs:0x210e
              rep     #0x21
              lda     abs:wack_y
              adc     ##3
              sep     #0x20
              sta     abs:0x2110
              xba
              sta     abs:0x2110
              lda     abs:blitz_r
              ora     #0x20
              sta     abs:0x2132
              lda     abs:blitz_g
              ora     #0x40
              sta     abs:0x2132
              lda     abs:blitz_b
              ora     #0x80
              sta     abs:0x2132
              lda     #0x73             ; Farbrechnung; das Schriftband (HDMA 4) aendert sie je Zeile
              sta     abs:0x2131
              rep     #0x20
              lda     abs:farb_quelle   ; neue Farben: 512 Byte aus dem WRAM (kleid.c)
              beq     5$
              ldx     abs:phase         ; nie zusammen mit dem Pixelfeld: das reicht ueber das Bildende hinaus, und das ganze naechste Bild bliebe schwarz
              bne     6$
              ldx     abs:halt
              bne     6$
              ldx     abs:FELD
              bne     5$
6$:           sta     abs:0x4302
              stz     abs:farb_quelle
              inc     abs:farb_da
              lda     ##0x2200
              sta     abs:0x4300
              lda     ##512
              sta     abs:0x4305
              sep     #0x20
              stz     abs:0x2121
              lda     #0x7e
              sta     abs:0x4304
              lda     #1
              sta     abs:0x420b
              rep     #0x20
5$:           lda     abs:phase
              beq     10$
              jmp     .kbank karten
10$:          lda     abs:halt          ; angehalten: kein neuer Takt
              beq     12$
              jsr     .kbank oam_dma
              jsr     .kbank auftrag
              jmp     .kbank ende
12$:          lda     abs:FERTIG
              cmp     abs:GO
              beq     20$
              inc     abs:verpasst      ; SA-1 nicht fertig: altes Bild bleibt stehen
              jsr     .kbank oam_dma
              jsr     .kbank auftrag
              jmp     .kbank ende
;;; Bild A: Pixelfeld des grossen Stuecks und OAM
20$:
uebergabe_a:  lda     abs:FELD
              bne     30$
              ldx     ##44              ; kein Stueck: Sprites wegstellen
              lda     ##0xe000          ; Zeile 224: mit 240 taucht die untere Haelfte grosser Sprites oben auf
25$:          sta     abs:oam+OAM_FELD,x
              dex
              dex
              dex
              dex
              bpl     25$
              ldx     ##28
26$:          sta     abs:oam+OAM_FUSS,x
              dex
              dex
              dex
              dex
              bpl     26$
              jsr     .kbank oam_dma
              jsr     .kbank auftrag
              jmp     .kbank 40$
30$:          pha
              lda     abs:feld_fertig
              bne     31$
              pla                       ; SA-1 erst nach Zeile 204 fertig: die Sprites jetzt noch zu rechnen, kostet zwei Zeilen zu viel. Das Bild kommt eins spaeter
              inc     abs:verpasst
              jsr     .kbank oam_dma
              jsr     .kbank auftrag
              jmp     .kbank ende
31$:
              jsr     .kbank oam_dma
              pla
;;; Umwandlungs-DMA: Pixelfeld im BW-RAM -> Kacheln
              tay
              sep     #0x20
              lda     #0x11             ; 16 Kacheln breit, 4 Bit
              sta     abs:0x2231
              rep     #0x20
              sty     abs:0x2232
              sep     #0x20
              lda     #0x40
              sta     abs:0x2234
              rep     #0x20
              lda     ##0x0600          ; Puffer im I-RAM
              sta     abs:0x2235
              lda     ##0x4000
              sta     abs:0x2116
              lda     ##0x1801
              sta     abs:0x4300
              sty     abs:0x4302
              lda     ##7168
              sta     abs:0x4305
              sep     #0x20
              lda     #0x40
              sta     abs:0x4304
35$:          lda     abs:0x2300
              and     #0x20
              beq     35$
              lda     #1
              sta     abs:0x420b
              lda     #0x80
              sta     abs:0x2231
              lda     #0x20             ; Meldung "erste Kachel fertig" loeschen, sonst wartet 35$ nur beim ersten Mal
              sta     abs:0x2202
              rep     #0x20
40$:          inc     abs:GO
              inc     abs:phase
              jmp     .kbank ende
;;; Bild B: beide Hauskarten aus dem BW-RAM, Staubkarte aus dem WRAM, OAM
karten:
uebergabe_b:  stz     abs:phase
              jsr     .kbank oam_dma
              lda     ##0x7000
              sta     abs:0x2116
              lda     ##0x1801
              sta     abs:0x4300
              lda     ##0x9000
              sta     abs:0x4302
              lda     ##1728
              sta     abs:0x4305
              sep     #0x20
              lda     #0x40
              sta     abs:0x4304
              lda     #1
              sta     abs:0x420b
              rep     #0x20
              lda     ##0x7400
              sta     abs:0x2116
              lda     ##0x9800
              sta     abs:0x4302
              lda     ##1728
              sta     abs:0x4305
              sep     #0x20
              lda     #1
              sta     abs:0x420b
              rep     #0x20
              lda     ##0x7800
              sta     abs:0x2116
              lda     ##karte3+64
              sta     abs:0x4302
              lda     ##832
              sta     abs:0x4305
              sep     #0x20
              stz     abs:0x4304
              lda     #1
              sta     abs:0x420b
              rep     #0x20
              lda     abs:GO
              sta     abs:KARTEN
              jsr     .kbank schrift
ende:         stz     abs:farb_da
              sep     #0x20
              lda     abs:hdma_an       ; Bodenwelle auf Kanal 0: nach der letzten DMA stellen
              lsr     a
              bcc     ende_warten
              lda     #2
              sta     abs:0x4300
              lda     #0x0e
              sta     abs:0x4301
              rep     #0x21              ; beide Ebenen aus derselben Tafel (BG2 liegt 80 Byte dahinter) und beide hier: stellt eine davon das Hauptprogramm, laufen sie ein Bild lang auseinander, und das Dreiecksgitter reisst auf
              lda     abs:wellen_tafel
              sta     abs:0x4302
              adc     ##80
              sta     abs:0x4352
              sep     #0x20
              lda     #0x7e
              sta     abs:0x4304
;;; Vor Zeile 225 darf weder das Bild noch die HDMA wieder angehen: die HDMA laese hinter dem Tabellenende weiter
ende_warten:  lda     abs:0x4212
              bpl     ende_warten
              lda     abs:hdma_an
              sta     abs:0x420c
              lda     abs:helligkeit
              sta     abs:0x2100
              rep     #0x30
              plb
              ply
              plx
              pla
irq_ende:     rti

;;; Kacheln nachladen (hoechstens 4 KB) oder die Schriftkarte, nur in Bildern mit wenig anderer DMA
auftrag:      lda     abs:auf_n
              beq     schrift
              sta     abs:0x4305
              lda     abs:auf_ziel
              sta     abs:0x2116
              lda     abs:auf_quelle
              sta     abs:0x4302
              lda     ##0x1801
              sta     abs:0x4300
              sep     #0x20
              lda     abs:auf_quelle+2
              sta     abs:0x4304
              lda     #1
              sta     abs:0x420b
              rep     #0x20
              stz     abs:auf_n
              rts
schrift:      lda     abs:text_neu
              beq     9$
              lda     abs:farb_da       ; Farben gingen in diesem Bild schon: die Schrift kommt im naechsten
              bne     9$
              stz     abs:text_neu
              lda     ##0x7c00
              sta     abs:0x2116
              lda     ##0x1801
              sta     abs:0x4300
              lda     ##.word0 text_karte
              sta     abs:0x4302
              lda     ##1664
              sta     abs:0x4305
              sep     #0x20
              lda     #0x7e
              sta     abs:0x4304
              lda     #1
              sta     abs:0x420b
              rep     #0x20
9$:           rts

oam_dma:      stz     abs:0x2102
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
              rts

;;; Pixelfeld 128x112: 12 Sprites zu 32x32, darunter 8 zu 16x16
feld_oam:     lda     abs:FY            ; wackelt mit dem Boden
              sec
              sbc     abs:wack_y
              dec     a
              xba
              and     ##0xff00
              sta     abs:feld_da       ; Merker, zugleich Hilfszelle
              lda     abs:FX
              sec
              sbc     abs:wack_x
              and     ##0x00ff
              ora     abs:feld_da
              tax
              clc
              sta     abs:oam+OAM_FELD+0+0
              adc     ##32
              sta     abs:oam+OAM_FELD+0+4
              adc     ##32
              sta     abs:oam+OAM_FELD+0+8
              adc     ##32
              sta     abs:oam+OAM_FELD+0+12
              txa
              clc
              adc     ##0x2000
              tax
              clc
              sta     abs:oam+OAM_FELD+16+0
              adc     ##32
              sta     abs:oam+OAM_FELD+16+4
              adc     ##32
              sta     abs:oam+OAM_FELD+16+8
              adc     ##32
              sta     abs:oam+OAM_FELD+16+12
              txa
              clc
              adc     ##0x2000
              tax
              clc
              sta     abs:oam+OAM_FELD+32+0
              adc     ##32
              sta     abs:oam+OAM_FELD+32+4
              adc     ##32
              sta     abs:oam+OAM_FELD+32+8
              adc     ##32
              sta     abs:oam+OAM_FELD+32+12
              txa
              clc
              adc     ##0x2000
              tax
              clc
              sta     abs:oam+OAM_FUSS+0
              adc     ##16
              sta     abs:oam+OAM_FUSS+4
              adc     ##16
              sta     abs:oam+OAM_FUSS+8
              adc     ##16
              sta     abs:oam+OAM_FUSS+12
              adc     ##16
              sta     abs:oam+OAM_FUSS+16
              adc     ##16
              sta     abs:oam+OAM_FUSS+20
              adc     ##16
              sta     abs:oam+OAM_FUSS+24
              adc     ##16
              sta     abs:oam+OAM_FUSS+28
              rts

;;; --- Splitter: Flug, Aufprall, Sprite-Eintrag in einem Durchgang --------------
;;; Orte in 1/16 Bildpunkt. Vom juengsten zum aeltesten; je 16 Zeilen duerfen es hoechstens spl_max sein, die aelteren entfallen:
;;; sonst laesst der Bildchip ganze Streifen aus (34 je Zeile, das grosse Stueck braucht allein 16).
              .extern zeil, spl_max, naechster, sa
splitter:     phb
              pea     #0x8080
              plb
              plb
              ldx     ##32
5$:           stz     abs:zeil,x
              dex
              dex
              bpl     5$
              lda     ##SPL
              sta     dp:HP
              lda     abs:naechster
              asl     a
              tax
10$:          dex
              dex
              bpl     15$
              ldx     ##(SPL-1)*2
15$:          lda     abs:sl,x
              bne     20$
              jmp     .kbank 90$
20$:          dec     a
              sta     abs:sl,x
              bne     30$
              jmp     .kbank 80$
30$:          lda     abs:svy,x
              clc
              adc     abs:sa,x
              sta     abs:svy,x
              clc
              adc     abs:sy,x
              cmp     abs:sg,x
              bmi     40$
              lda     abs:sf,x
              bpl     32$
              jmp     .kbank 80$        ; Rieselkorn: am Boden zu Ende
32$:          lda     abs:svy,x         ; Boden: halbe Kraft zurueck, seitlich bremsen
              bmi     35$
              lsr     a
              eor     ##0xffff
              inc     a
              sta     abs:svy,x
              lda     abs:svx,x
              cmp     ##0x8000
              ror     a
              sta     abs:svx,x
35$:          lda     abs:sg,x
40$:          sta     abs:sy,x
              lda     abs:sx,x
              clc
              adc     abs:svx,x
              sta     abs:sx,x
              cmp     ##0x0f80
              bcs     80$               ; aus dem Bild
              txa
              asl     a
              tay
              lda     abs:sy,x
              asl     a
              asl     a
              asl     a
              asl     a
              and     ##0xff00
              sta     abs:oam+OAM_SPL,y
              xba
              lsr     a
              lsr     a
              lsr     a
              and     ##0x001e
              stx     dp:HP+2
              tax
              lda     abs:zeil,x
              inc     a
              cmp     abs:spl_max
              bcs     70$
              sta     abs:zeil,x
              lda     abs:zeil+2,x
              inc     a
              cmp     abs:spl_max
              bcs     70$
              sta     abs:zeil+2,x
              ldx     dp:HP+2
              lda     abs:sx,x
              lsr     a
              lsr     a
              lsr     a
              lsr     a
              ora     abs:oam+OAM_SPL,y
              sta     abs:oam+OAM_SPL,y
              lda     abs:svx,x         ; liegt still: Drehstufe bleibt
              beq     90$
              lda     abs:sl,x
              and     abs:sf,x
              lsr     a
              and     ##0x000e
              ora     abs:st,x
              sta     abs:oam+OAM_SPL+2,y
              bra     90$
70$:          ldx     dp:HP+2
80$:          stz     abs:sl,x
              txa
              asl     a
              tay
              lda     ##0xe000          ; Zeile 224: mit 240 taucht die untere Haelfte grosser Sprites oben auf
              sta     abs:oam+OAM_SPL,y
90$:          dec     dp:HP
              beq     99$
              jmp     .kbank 10$
99$:          plb
              rtl

;;; --- Staub: 16x13 Zellen, Zeile = 18 Byte (Rand je 1), Wert 0..63, zwei Zellen je Wort --------
;;; staub_a: Mittel aus links, rechts, selbst und unten (steigt) oder oben (sinkt).
ZEILE:        .equ    18
              .extern rausch
staub_a:      lsr     a                 ; A: Bit 0 sinken, darueber der Versatz im Rauschen (gerade)
              php
              asl     a
              clc
              adc     ##.word0 rausch
              sta     dp:HP
              lda     ##.word2 rausch
              sta     dp:HP+2
              ldy     ##ZEILE*13-2
              ldx     ##ZEILE*13-2
              plp
              bcs     50$
10$:          lda     abs:feld+ZEILE-1,x
              clc
              adc     abs:feld+ZEILE+1,x
              adc     abs:feld+ZEILE,x
              adc     abs:feld+2*ZEILE,x
              adc     [HP],y      ; Rundung 0 bis 3, im Mittel 1: ohne sie ist der Staub nach 1 s weg, und der Zufall darin zerfranst die Wolke
              lsr     a
              lsr     a
              and     ##0x3f3f
              sta     abs:neu+ZEILE,x
              dey
              dey
              dex
              dex
              bpl     10$
              rtl
50$:          lda     abs:feld+ZEILE-1,x
              clc
              adc     abs:feld+ZEILE+1,x
              adc     abs:feld+ZEILE,x
              adc     abs:feld,x
              adc     [HP],y
              lsr     a
              lsr     a
              and     ##0x3f3f
              sta     abs:neu+ZEILE,x
              dey
              dey
              dex
              dex
              bpl     50$
              rtl

;;; staub_b(A): neu -> feld, Stufen und Karteneintraege. A = Teil
              .extern st27, st9, st3, st1, muster, wahl3
staub_b:      sta     dp:HP+4           ; A = 0, 1, 2: Zeilen 0..3, 4..7, 8..12
              xba                       ; 256 A = 64 * 4 A
              sta     dp:HP+2
              lda     dp:HP+4
              asl     a
              asl     a
              asl     a
              sta     dp:HP             ; 8 A
              asl     a
              asl     a
              asl     a
              adc     dp:HP             ; 72 A = 18 * 4 A
              sta     dp:HP
              lda     dp:HP+4
              lsr     a
              clc
              adc     ##4
              sta     dp:HP+4
10$:          ldx     dp:HP+0
              ldy     dp:HP+2
              lda     ##16
              sta     dp:HP+6
              stz     dp:HP+8
              stz     dp:HP+10
20$:          sep     #0x20
              lda     abs:neu+ZEILE+1,x
              sta     abs:feld+ZEILE+1,x
              sta     dp:HP+8
              lda     abs:neu+ZEILE+2,x
              sta     dp:HP+10
              phx
              ldx     dp:HP+8
              lda     long:st27,x
              ldx     dp:HP+10
              clc
              adc     long:st9,x
              plx
              phx
              xba
              lda     abs:neu+2*ZEILE+1,x
              sta     dp:HP+8
              lda     abs:neu+2*ZEILE+2,x
              sta     dp:HP+10
              xba
              ldx     dp:HP+8
              adc     long:st3,x
              ldx     dp:HP+10
              adc     long:st1,x
              plx
              rep     #0x20
              and     ##0x00ff
              asl     a
              adc     abs:wahl3,y       ; Fassung nach Lage: gespiegelt oder anderes Bild, sonst sieht man das Raster
              phx
              tax
              lda     abs:karte3,y      ; Zelle darueber (eine Zeile Vorlauf): ist sie dicht, liegt diese im Schatten der Wolke
              bit     ##0x2000
              beq     40$
              bit     ##0x0400
              bne     30$
              txa                       ; die darueber liegt im Licht: Uebergangsbild
              clc
              adc     ##1296
              tax
30$:          lda     ##0x0400
              ora     long:muster,x
              bra     45$
40$:          lda     long:muster,x
45$:          plx
              sta     abs:karte3+64,y
              iny
              iny
              inx
              dec     dp:HP+6
              bne     20$
              lda     dp:HP+0
              clc
              adc     ##ZEILE
              sta     dp:HP+0
              lda     dp:HP+2
              clc
              adc     ##64
              sta     dp:HP+2
              dec     dp:HP+4
              beq     90$
              brl     10$
90$:
              rtl

              .public ton_daten
ton_daten:    .equ    0xc30000          ; rom_bau.py legt ton.bin dort ab
