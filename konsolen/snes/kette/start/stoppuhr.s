;;; Stoppuhr aus den H/V-Zaehlern der PPU. So misst sich ein ROM selbst, auf
;;; jedem Emulator und auf einer echten Konsole. Der NMI muss bild_zaehler
;;; hochzaehlen. Wird nur eingebunden, wenn jemand stoppen() ruft.
              .rtmodel version, "1"
              .rtmodel core, "*"
              .public stoppen
              .extern bild_zaehler, erg_b, erg_h, erg_v, messen_ziel

              .section farcode, text, noroot
;;; stoppen(n): ruft [messen_ziel] am Beginn von Zeile 230 und legt H/V davor und
;;; danach in erg_v[2n..], erg_h[2n..] ab. n in A.
stoppen:      asl     a
              asl     a
              tax                       ; X = 4n (2 Werte zu 2 Bytes)
              sep     #0x20
10$:          lda     abs:0x2137        ; erst weg von Zeile 230
              lda     abs:0x213f
              lda     abs:0x213d
              xba
              lda     abs:0x213d
              and     #1
              xba
              rep     #0x20
              cmp     ##230
              sep     #0x20
              beq     10$
20$:          lda     abs:0x2137
              lda     abs:0x213f
              lda     abs:0x213d
              xba
              lda     abs:0x213d
              and     #1
              xba
              rep     #0x20
              cmp     ##230
              sep     #0x20
              bne     20$
              jsr     .kbank merken
              phx
              rep     #0x20
              phk                       ; dorthin kehrt das RTL des Teststuecks zurueck
              pea     #.word0 (zurueck-1)
              sep     #0x20
              lda     abs:messen_ziel+2 ; und dorthin springt unser eigenes RTL
              pha
              rep     #0x20
              lda     abs:messen_ziel
              dec     a
              pha
              rtl
zurueck:      sep     #0x20
              plx
              inx
              inx
              jsr     .kbank merken
              rep     #0x20
              rtl

merken:       lda     abs:0x2137        ; Zaehler einfrieren
              lda     abs:bild_zaehler
              sta     abs:erg_b,x
              lda     abs:0x213f        ; Umschalter zuruecksetzen
              lda     abs:0x213c
              sta     abs:erg_h,x
              lda     abs:0x213c
              and     #1
              sta     abs:erg_h+1,x
              lda     abs:0x213d
              sta     abs:erg_v,x
              lda     abs:0x213d
              and     #1
              sta     abs:erg_v+1,x
              rts

