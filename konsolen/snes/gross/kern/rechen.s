;;; Rechenwerk des SA-1 fuer den Kern. Betriebsart 0 (malnehmen) ist die Ruhelage, div16 stellt sie wieder her.
              .rtmodel version, "1"
              .rtmodel core, "*"
              .public mul16, div16, kopie, kopie40
              .extern _Dp
              .section farcode, text
;;; Aufruf wie bei Calypsi: erstes Argument in A, zweites in _Dp, 32 Bit zurueck in X:A.
;;; s32 mul16(s16 a, s16 b)
mul16:        sta     long:0x002251
              lda     dp:.tiny _Dp
              sta     long:0x002253
              nop
              lda     long:0x002308
              tax
              lda     long:0x002306
              rtl
;;; s16 div16(s16 a, u16 b), zur Null gerundet
div16:        tay
              lda     ##1
              sta     long:0x002250
              tya
              bpl     1$
              eor     ##0xffff
              inc     a
1$:           sta     long:0x002251
              lda     dp:.tiny _Dp
              sta     long:0x002253
              lda     ##0
              sta     long:0x002250     ; das Ergebnis bleibt stehen
              cpy     ##0
              bmi     2$
              lda     long:0x002306
              rtl
2$:           lda     ##0
              sec
              sbc     long:0x002306
              rtl
;;; void kopie(u16 ziel, u16 quelle, u16 n): n Byte innerhalb der Bank $41, kopie40 in Bank $40
kopie:        tay
              ldx     dp:.tiny _Dp
              lda     dp:.tiny(_Dp+2)
              dec     a
              mvn     #0x41, #0x41
              rtl
kopie40:      tay
              ldx     dp:.tiny _Dp
              lda     dp:.tiny(_Dp+2)
              dec     a
              mvn     #0x40, #0x40
              rtl
