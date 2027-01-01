; Bruchlast: Tonprogramm fuer den SPC700 (WLA-DX). Spielt Geraeusche und Musik mit 8 Stimmen.
; skript/snes.py uebersetzt es und haengt Tabellen, Klaenge und Noten an (ton.bin, laeuft ab $0200).
; Befehle: Anschluss 1 = Befehl, 2 und 3 = Werte, zuletzt Anschluss 0 = neue Nummer. Quittung: Anschluss 0 gleich.
.INCLUDE "ton_adr.inc"          ; EFF, INS, LIEDER, KLANGSEITE, HALLSEITE, HALLTAKT
.MEMORYMAP
DEFAULTSLOT 0
SLOTSIZE $0500
SLOT 0 $0200
.ENDME
.ROMBANKSIZE $0500
.ROMBANKS 1
.EMPTYFILL $00

.DEFINE letzt  $00
.DEFINE b1     $01              ; Befehl und Werte
.DEFINE b2     $02
.DEFINE b3     $03
.DEFINE t0     $04
.DEFINE t1     $05
.DEFINE zl     $06              ; Zeiger
.DEFINE zh     $07
.DEFINE en     $08              ; Geraeusch: Nummer, Lautstaerke, Seite, Stufe
.DEFINE el     $09
.DEFINE es     $0a
.DEFINE eh     $0b
.DEFINE ep     $0c              ; Vorrang
.DEFINE anz    $0d
.DEFINE wahl   $0e
.DEFINE wahlw  $0f
.DEFINE stim   $10              ; Stimme und ihre DSP-Basis
.DEFINE basis  $11
.DEFINE seite  $12
.DEFINE eon    $13
.DEFINE kon    $14
.DEFINE kof    $15
.DEFINE mn     $16              ; Musik: Stimmen (0 = keine), Lautstaerke, Ausblenden, Zeile
.DEFINE ml     $17
.DEFINE mf     $18
.DEFINE mt     $19
.DEFINE mtempo $1a
.DEFINE menden $1b
.DEFINE pl     $1c
.DEFINE ph     $1d
.DEFINE merkx  $1e
.DEFINE merky  $1f
.DEFINE vb     $20              ; je Stimme: Geraeusch, Vorrang, Alter
.DEFINE vp     $28
.DEFINE va     $30
.DEFINE qn     $38              ; Warteschlange fuer zweite Lagen
.DEFINE qt     $3c
.DEFINE ql     $40
.DEFINE qs     $44
.DEFINE qh     $48
.DEFINE cpl    $50              ; je Musikstimme
.DEFINE cph    $58
.DEFINE cw     $60
.DEFINE cd     $68
.DEFINE ci     $70
.DEFINE cv     $78
.DEFINE cs     $80
.DEFINE MVORRANG 5              ; ab diesem Vorrang darf ein Geraeusch der Musik eine Stimme nehmen

.BANK 0 SLOT 0
.ORG 0
start:
    clrp
    mov x,#$cf
    mov sp,x
    mov a,#0
    mov x,#$8f
-   mov $00+x,a
    dec x
    bne -
    mov $00,a
    mov x,#0
-   mov a,!dspstart+x
    bmi +
    mov $f2,a
    inc x
    mov a,!dspstart+x
    mov $f3,a
    inc x
    bra -
+   mov $f1,#0
    mov $fa,#133                ; 8000 Hz / 133 = 60,15 Takte je Sekunde
    mov $f1,#1
    ; Hallpuffer ist beim Einschalten voll Zufall: einmal durchlaufen lassen, dann freigeben
    mov t0,#10
-   mov a,$fd
    beq -
    dbnz t0,-
    mov $f2,#$6c
    mov $f3,#$00
    mov a,$f4
    mov letzt,a
    mov $f5,#$aa                ; bereit: erst jetzt duerfen Befehle kommen

haupt:
    mov a,$f4
    cmp a,$f4                   ; zweimal lesen: mitten im Schreiben kommt sonst ein Mischwert
    bne haupt
    cmp a,letzt
    beq +
    mov letzt,a
    mov b1,$f5
    mov b2,$f6
    mov b3,$f7
    mov $f4,a                   ; Quittung sofort, der Absender muss nicht warten
    call !befehl
+   mov a,$fd
    beq haupt
    mov menden,a
-   call !takt
    dbnz menden,-
    bra haupt

; ---------------------------------------------------------------- Befehle
befehl:
    mov a,b1
    bpl +
    jmp !musikbefehl
+   cmp a,#$40
    bcs steuern
    mov en,a                    ; $01-$3F Geraeusch: b2 Lautstaerke 0-127, b3 = Stufe<<4 | Seite
    mov el,b2
    mov a,b3
    and a,#$0f
    mov es,a
    mov a,b3
    xcn a
    and a,#$0f
    mov eh,a
    jmp !effekt
steuern:
    beq alles_aus
    ; $41 Schleife b2 ausklingen, $42 Schleife b2 auf Lautstaerke b3 (startet sie, wenn noetig)
    mov x,#7
-   mov a,vb+x
    cmp a,b2
    beq gefunden
    dec x
    bpl -
    mov a,b1
    cmp a,#$42
    bne +
    mov en,b2
    mov el,b3
    mov es,#8
    mov eh,#8
    jmp !effekt
+   ret
gefunden:
    mov a,x
    xcn a
    mov basis,a
    mov a,b1
    cmp a,#$42
    beq +
    mov a,basis
    or a,#$07
    mov $f2,a
    mov $f3,#$b4                ; GAIN: exponentiell leiser, rund 1 s
    mov a,basis
    or a,#$05
    mov $f2,a
    mov $f3,#0
    ret
+   mov a,basis                 ; klang sie gerade aus, steigt sie in 0,2 s wieder; sonst ohne Wirkung
    or a,#$07
    mov $f2,a
    mov $f3,#$ce
    mov en,b2
    mov el,b3
    mov es,#8
    call !effzeiger
    jmp !efflaut
alles_aus:
    mov x,#7
-   mov a,vb+x
    beq +
    mov a,#0
    mov vb+x,a
    mov a,!bits+x
    or a,kof
    mov kof,a
+   dec x
    bpl -
    mov a,#0                    ; wartende zweite Lagen verwerfen
    mov x,#3
-   mov qn+x,a
    dec x
    bpl -
    jmp !kofsenden

; ---------------------------------------------------------------- Geraeusch starten
effzeiger:
    mov a,en
    mov y,#10
    mul ya
    clrc
    adc a,#<EFF
    mov zl,a
    mov a,y
    adc a,#>EFF
    mov zh,a
    ret

effekt:
    call !effzeiger
    mov y,#8
    mov a,[zl]+y
    beq ohne2
    mov x,#3                    ; zweite Lage in die Warteschlange
-   mov a,qn+x
    beq +
    dec x
    bpl -
    bra ohne2
+   mov a,[zl]+y
    mov qn+x,a
    inc y
    mov a,[zl]+y
    mov qt+x,a
    mov a,el
    mov ql+x,a
    mov a,es
    mov qs+x,a
    mov a,eh
    mov qh+x,a
ohne2:
    mov y,#6
    mov a,[zl]+y
    and a,#$0f
    mov ep,a
    ; laeuft dasselbe Geraeusch schon so oft wie erlaubt? Dann das aelteste ersetzen
    mov anz,#0
    mov wahlw,#0
    mov x,#7
-   mov a,vb+x
    cmp a,en
    bne +
    inc anz
    mov a,va+x
    cmp a,wahlw
    bcc +
    mov wahlw,a
    mov wahl,x
+   dec x
    bpl -
    mov y,#7
    mov a,[zl]+y
    mov t0,a
    mov a,anz
    cmp a,t0
    bcc suchen
    mov x,wahl
    bra nimm
suchen:                         ; sonst: freie Stimme, dann der kleinste Vorrang, dort die aelteste
    mov wahlw,#$ff
    mov x,#7
s1: mov a,vb+x
    bne belegt
    mov a,x
    cmp a,mn
    bcs nimm                    ; frei
    mov a,#(MVORRANG*16+15)
    bra werten
belegt:
    mov a,va+x
    xcn a
    and a,#$0f
    eor a,#$0f
    mov t0,a
    mov a,vp+x
    xcn a
    or a,t0
werten:
    cmp a,wahlw
    bcs +
    mov wahlw,a
    mov wahl,x
+   dec x
    bpl s1
    mov a,wahlw
    xcn a
    and a,#$0f
    mov t0,a
    mov a,ep
    cmp a,t0
    bcs +
    ret                         ; alle Stimmen wichtiger
+   mov x,wahl
nimm:
    mov stim,x
    mov a,en
    mov vb+x,a
    mov a,ep
    mov vp+x,a
    mov a,#0
    mov va+x,a
    mov a,x
    xcn a
    mov basis,a
    ; Klang und Huellkurve
    mov y,#0
    or a,#$04
    mov $f2,a
    mov a,[zl]+y
    mov $f3,a
    inc $f2
    inc y
    mov a,[zl]+y
    mov $f3,a
    inc $f2
    inc y
    mov a,[zl]+y
    mov $f3,a
    ; Tonhoehe * Stufe
    mov x,eh
    inc y
    mov a,[zl]+y
    mov y,a
    mov a,!stufen+x
    mul ya
    mov t0,y
    mov y,#4
    mov a,[zl]+y
    mov y,a
    mov a,!stufen+x
    mul ya
    clrc
    adc a,t0
    mov pl,a
    mov a,y
    adc a,#0
    mov ph,a
    asl pl
    rol ph
    mov a,basis
    or a,#$02
    mov $f2,a
    mov $f3,pl
    inc $f2
    mov $f3,ph
    call !efflaut
    ; Hall an oder aus, anschlagen
    mov x,stim
    mov y,#6
    mov a,[zl]+y
    call !hallbit
    mov a,!bits+x
    mov $f2,#$4c
    mov $f3,a
    ret

efflaut:                        ; Lautstaerke = el * Tabelle * Seite
    mov y,#5
    mov a,[zl]+y
    mov y,a
    mov a,el
    asl a
    mul ya
    mov t0,y
    mov seite,es
lautsetzen:                     ; t0 0-255, seite 0-15, basis
    mov x,seite
    mov a,!links+x
    mov y,t0
    mul ya
    mov a,basis
    mov $f2,a
    mov $f3,y
    mov a,!rechts+x
    mov y,t0
    mul ya
    inc $f2
    mov $f3,y
    ret

hallbit:                        ; a Bit 7 = Hall fuer Stimme x
    bmi +
    mov a,!bits+x
    eor a,#$ff
    and a,eon
    bra ++
+   mov a,!bits+x
    or a,eon
++  mov eon,a
    mov $f2,#$4d
    mov $f3,a
    ret

kofsenden:                      ; Tasten loslassen; der DSP schaut nur alle 64 Takte hin
    mov $f2,#$5c
    mov $f3,kof
    mov y,#16
-   dbnz y,-
    mov $f3,#0
    mov kof,#0
    ret

; ---------------------------------------------------------------- 60-mal je Sekunde
takt:
    mov x,#7
t1x:
    mov a,vb+x
    beq t1w
    mov a,va+x
    inc a
    beq +
    mov va+x,a
+   cmp a,#3
    bcc t1w
    mov a,x
    xcn a
    or a,#$08
    mov $f2,a
    mov a,$f3                   ; Huellkurve auf null: Stimme ist frei
    bne t1w
    mov vb+x,a
t1w:
    dec x
    bpl t1x

    mov x,#3                    ; Warteschlange
t2x:
    mov a,qn+x
    beq t2w
    mov a,qt+x
    beq +
    dec qt+x
    bra t2w
+   mov a,qn+x
    mov en,a
    mov a,ql+x
    mov el,a
    mov a,qs+x
    mov es,a
    mov a,qh+x
    mov eh,a
    mov a,#0
    mov qn+x,a
    mov merkx,x
    call !effekt
    mov x,merkx
t2w:
    dec x
    bpl t2x

    mov a,mn
    bne +
    ret
+   mov a,mf                    ; Ausblenden
    beq t3
    mov a,ml
    setc
    sbc a,mf
    bcs +
    jmp !musik_aus
+   mov ml,a
    mov x,mn
-   dec x
    bmi t3
    mov a,vb+x
    bne -
    mov a,x
    xcn a
    mov basis,a
    mov merkx,x
    call !musiklaut
    mov x,merkx
    bra -
t3: dec mt
    beq +
    ret
+   mov mt,mtempo
    mov kon,#0
    mov x,mn
t4: dec x
    bmi t5
    dec cw+x
    bne t4
    mov merkx,x
    call !lesen
    mov x,merkx
    bra t4
t5: mov a,kof
    beq +
    call !kofsenden
+   mov $f2,#$4c
    mov $f3,kon
    ret

; ---------------------------------------------------------------- Noten lesen (Stimme x)
lesen:
    mov stim,x
    mov a,x
    xcn a
    mov basis,a
    mov a,cpl+x
    mov zl,a
    mov a,cph+x
    mov zh,a
l1: mov y,#0
    mov a,[zl]+y
    incw zl
    cmp a,#$60
    bcc note
    beq warten                  ; $60 weiterklingen
    cmp a,#$61
    beq loslassen
    cmp a,#$c0
    bcc laenge
    cmp a,#$d0
    bcc instr
    cmp a,#$e0
    bcc lautst
    cmp a,#$f0
    bcc seitest
    beq sprung
    mov a,#$ff                  ; Ende des Stuecks
    mov cw+x,a
    mov a,x
    bne +
    mov mn,a
+   ret
sprung:
    mov a,[zl]+y
    mov t0,a
    inc y
    mov a,[zl]+y
    mov zh,a
    mov zl,t0
    bra l1
laenge:
    and a,#$3f
    inc a
    mov cd+x,a
    bra l1
instr:
    and a,#$0f
    mov ci+x,a
    bra l1
lautst:
    and a,#$0f
    mov cv+x,a
    bra l1
seitest:
    and a,#$0f
    mov cs+x,a
    bra l1
loslassen:
    mov a,vb+x
    bne warten
    mov a,!bits+x
    or a,kof
    mov kof,a
warten:
    mov a,cd+x
    mov cw+x,a
    mov a,zl
    mov cpl+x,a
    mov a,zh
    mov cph+x,a
    ret
note:
    mov merky,a
    call !warten
    mov a,vb+x                  ; Stimme gerade von einem Geraeusch belegt: Note faellt aus
    beq +
    ret
+   call !inszeiger
    mov y,#0
    mov a,basis
    or a,#$04
    mov $f2,a
    mov a,[zl]+y
    mov $f3,a
    inc $f2
    inc y
    mov a,[zl]+y
    mov $f3,a
    inc $f2
    inc y
    mov a,[zl]+y
    mov $f3,a
    mov y,#4
    mov a,[zl]+y
    call !hallbit
    mov x,stim
    mov y,#6                    ; Tonhoehe aus der Tabelle des Instruments
    mov a,[zl]+y
    mov t0,a
    inc y
    mov a,[zl]+y
    mov t1,a
    mov y,#5
    mov a,merky
    setc
    sbc a,[zl]+y
    asl a
    mov y,a
    mov a,basis
    or a,#$02
    mov $f2,a
    mov a,[t0]+y
    mov $f3,a
    inc $f2
    inc y
    mov a,[t0]+y
    mov $f3,a
    mov a,!bits+x
    or a,kon
    mov kon,a
    ; faellt durch
musiklaut:                      ; Stimme x: cv * Instrument * ml * Seite
    call !inszeiger
    mov y,#3
    mov a,[zl]+y
    mov y,a
    mov a,cv+x
    xcn a
    mul ya
    mov a,ml
    mul ya
    mov t0,y
    mov a,cs+x
    mov seite,a
    jmp !lautsetzen
inszeiger:
    mov a,ci+x
    asl a
    asl a
    asl a
    clrc
    adc a,#<INS
    mov zl,a
    mov a,#>INS
    adc a,#0
    mov zh,a
    ret

; ---------------------------------------------------------------- Musikbefehle
; $80+n Stueck n von vorn (b2 = Lautstaerke 1-255), $90 aus, $91 ausblenden (b2 = Schritt je Takt, 4 = rund 1 s)
musikbefehl:
    cmp a,#$90
    beq musik_aus
    cmp a,#$91
    bne +
    mov mf,b2
    ret
+   call !musik_aus
    mov ml,b2
    mov a,b1
    and a,#$0f
    asl a
    mov y,a
    mov a,!LIEDER+y
    mov zl,a
    mov a,!LIEDER+1+y
    mov zh,a
    mov y,#0                    ; Kopf: Tempo, Stimmen, dann je Stimme ein Zeiger
    mov a,[zl]+y
    mov mtempo,a
    inc y
    mov a,[zl]+y
    mov anz,a
    inc y
    mov x,#0
-   mov a,[zl]+y
    mov cpl+x,a
    inc y
    mov a,[zl]+y
    mov cph+x,a
    inc y
    mov a,#1
    mov cw+x,a
    inc x
    mov a,x
    cmp a,anz
    bne -
    mov mt,#1
    mov mn,anz
    ret
musik_aus:
    mov x,mn
-   dec x
    bmi +
    mov a,vb+x
    bne -
    mov a,!bits+x
    or a,kof
    mov kof,a
    bra -
+   mov mn,#0
    mov mf,#0
    jmp !kofsenden

; ---------------------------------------------------------------- Tabellen
bits:   .db 1,2,4,8,16,32,64,128
; Seite 0 = links, 8 = Mitte, 15 = rechts; gleiche Leistung
links:  .db 127,126,124,121,117,111,105,98,90,81,71,61,49,37,25,13
rechts: .db 13,25,37,49,61,71,81,86,90,98,105,111,117,121,125,127
; Stufe 8 = unveraendert, je Schritt ein Halbton
stufen: .db 81,85,91,96,102,108,114,121,128,136,144,152,161,171,181,192
dspstart:
    .db $6c,$20                 ; Hall-Schreiben noch gesperrt
    .db $5c,$ff, $4c,$00, $5c,$00
    .db $0c,$7f, $1c,$7f, $2c,$24, $3c,$24   ; Gesamt, Hall
    .db $0d,$38                 ; Rueckfuehrung
    .db $2d,$00, $3d,$00, $4d,$00
    .db $5d,KLANGSEITE, $6d,HALLSEITE, $7d,HALLTAKT
    .db $0f,$38, $1f,$24, $2f,$14, $3f,$0a, $4f,$06, $5f,$00, $6f,$00, $7f,$00   ; Hallfilter: dumpf
    .db $ff
ende:
