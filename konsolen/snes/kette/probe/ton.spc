; Tonprogramm fuer den SPC700 (WLA-DX): ein Rauschschlag je neuem Wert an Port 0.
.MEMORYMAP
DEFAULTSLOT 0
SLOTSIZE $0200
SLOT 0 $0200
.ENDME
.ROMBANKSIZE $0200
.ROMBANKS 1
.EMPTYFILL $00

.BANK 0 SLOT 0
.ORG 0
start:
    clrp
    mov x,#0
lp: mov a,!tabelle+x        ; DSP-Register aus der Tabelle setzen
    bmi fertig              ; Adresse mit Bit 7 = Ende
    mov $f2,a
    inc x
    mov a,!tabelle+x
    mov $f3,a
    inc x
    bra lp
fertig:
    mov a,$f4
    mov $00,a
warten:
    mov a,$f4
    cmp a,$00
    beq warten
    mov $00,a
    mov $f4,a               ; Quittung
    mov $f2,#$4c            ; KON: Stimme 0 anschlagen
    mov $f3,#$01
    bra warten

tabelle:
    .db $6c,$3a             ; FLG: Ton an, Echo aus, Rauschtakt
    .db $0c,$60, $1c,$60    ; Gesamtlautstaerke
    .db $2c,$00, $3c,$00    ; Echo stumm
    .db $5c,$00, $2d,$00, $4d,$00
    .db $3d,$01             ; Stimme 0 rauscht
    .db $5d,$03             ; Klangverzeichnis ab $0300
    .db $00,$7f, $01,$7f    ; Stimme 0 links, rechts
    .db $02,$00, $03,$10, $04,$00
    .db $05,$ff, $06,$f4    ; Huellkurve: sofort laut, klingt aus
    .db $ff

.ORG $100                   ; $0300: Verzeichnis (Anfang, Schleife)
    .dw $0310, $0310
.ORG $110                   ; ein stiller BRR-Block in Endlosschleife
    .db $03,0,0,0,0,0,0,0,0
