# Wird von bilder.py ausgefuehrt. Erzeugt sa1_heiss.s: alles, was auf dem SA-1 schnell sein muss.
FV, FF, FW, FL, LAND = 0x6000, 0x6200, 0x5C00, 0x5E00, 0x7800          # Fallspalten: Tempo, Rest, Wartezeit, Liste; Landungen
AB = 0x6400                                                          # je Dreieck: was statt des Bodens zu sehen ist. 0 Boden, 1 Schatten, 2 Brandfleck, sonst Karteneintrag (Schutt ausserhalb des Gitters)
BL = 0xD000                                                          # Blockliste des grossen Stuecks
D = {n: 0xC0 + 2 * i for i, n in enumerate('ZE ZE1 NW EVP QH QT YS IX N RR TIEF FI FO SPA GRAV ZL PX AD SICHT STB BP BE BX LA SCH VM'.split())}
T = 0xF4                                                             # Spalte beim Fallen, 10 Byte
D['TB'], D['SCH'], D['VM'] = D['SCH'], D['LA'], D['BE']                # TB: 24-Bit-Zeiger auf die Kacheltabelle des Levels, 3 Byte. SCH gilt nur in loeschen, VM nur in fallen: dort sind LA und BE frei
D['GZ'], D['GD'] = 0xBA, 0xBD                                        # 24-Bit-Zeiger auf den Boden dieses Levels und Blicks: hell, beschattet. Unter $BA rechnet der Kern
D['LV'] = 0xFE                                                       # Lastansicht an
LK = 0xE000                                                          # je Zelle Palette der Lastansicht << 2, 0 = keine
a = []; o = a.append
# ---- feste Datenbloecke, Lage im ROM; rom_bau.py legt sie dort ab
FEST = []
def packe(bank, namen):
    ad = bank << 16; r = {}
    for n in namen:
        r[n.split('/')[-1].split('.')[0].upper()] = ad; FEST.append((n, ad)); ad += (os.path.getsize(os.path.join(Z, n)) + 1) & ~1
    assert ad <= (bank + 1 << 16), 'Bank zu voll'
    return r
AD = {}
AD.update(packe(0xC6, ['obj.bin', 'staub.bin', 'staubmuster.bin', 'welle.bin', 'vektoren.bin', 'logo.bin', 'texte.bin']))
AD.update(packe(0xC7, ['blick.bin', 'slotkarte.bin', 'eslot.bin', 'tiefe.bin', 'stempeltab.bin', 'himmel.bin']))
# Je Szene zwei Baenke: Kacheltabelle; Boden, Haus, Farben, Requisiten. In der Tabelle sind je 2 KB die letzten 512 Byte unbenutzt (Dreiecksarten 6 und 7): dort liegt die erste Haelfte der Kacheln,
# die zweite (16 KB) steht in k2. Szenen, die sich Boden und Kacheln teilen (tafeln.TEILT), brauchen nur eigene Satzdaten.
lese = lambda n: open(os.path.join(Z, n), 'rb').read()
ORT = []; himmel_ab = AD['HIMMEL']; frei_ab = {}                         # frei_ab: naechste freie Stelle in der Bank des Bodens
BANKPAAR = [(0xE0 + 2 * i, 0xE1 + 2 * i, 0xF80000 + i * 0x4000) for i in range(12)] + [(0xFC, 0xFD, 0xCC0000), (0xFE, 0xFF, 0xCC4000), (0xDF, 0xFB, None)]
for i, n in enumerate(LEVEL):
    q = f'saetze/{n:02d}_'; von = tafeln.TEILT.get(n)
    if von: m = ORT[LEVEL.index(von)]; tab, bank, grund_ab, k2 = m[0], m[1], m[2], m[8]
    else:
        tab, bank, k2 = BANKPAAR[i]; grund_ab = 0; t = bytearray(lese(q + 'tabelle.bin')); k = lese(q + 'kacheln.bin')
        for j in range(32): assert not any(t[j * 2048 + 1536:j * 2048 + 2048]); t[j * 2048 + 1536:j * 2048 + 2048] = k[j * 512:j * 512 + 512]
        schreib(q + 'tabk.bin', t); schreib(q + 'k2.bin', k[16384:]); FEST.append((q + 'tabk.bin', tab << 16)); FEST.append((q + 'grund.bin', bank << 16)); frei_ab[bank] = len(lese(q + 'grund.bin'))
    stelle = {}
    for w in ('satz', 'farben', 'baum', 'requisiten'):
        ad = bank << 16 | frei_ab[bank]; frei_ab[bank] += len(lese(q + w + '.bin')) + 1 & ~1; assert frei_ab[bank] <= 65536, (n, w); FEST.append((q + w + '.bin', ad)); stelle[w] = ad
    if k2 is None: k2 = bank << 16 | frei_ab[bank]; frei_ab[bank] += 16384; assert frei_ab[bank] <= 65536, n
    if not von: FEST.append((q + 'k2.bin', k2))
    ORT.append((tab, bank, grund_ab, stelle['satz'], stelle['farben'], stelle['baum'], stelle['requisiten'], himmel_ab + i * 2092, k2, len(lese(f'saetze/{von or n:02d}_grund.bin')) // 6912))
open(os.path.join(Z, 'ort.c'), 'w').write('/* erzeugt von code.py: wo jede Szene im ROM liegt */\n#include "plan.h"\n#ifdef __CALYPSI__\n#pragma clang section text="farcode"\n#endif\nconst __far Ort ORT[] = {\n' + ''.join('  {0x%02x, 0x%02x, 0x%04x, 0x%06xUL, 0x%06xUL, 0x%06xUL, 0x%06xUL, 0x%06xUL, 0x%06xUL, %d, 0},\n' % o_ for o_ in ORT) + '};\n')
for i in range(STZAHL): FEST.append((f'stempel{i}.bin', STBANK[i] << 16))
FEST.append((os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../../spiel/ton/snes/ton.bin')), 0xC30000)); AD['TON'] = 0xC30000
open(os.path.join(Z, 'fest.txt'), 'w').write(''.join(f'{n} {ad:06x}\n' for n, ad in FEST))

o('''              .rtmodel version, "1"
              .rtmodel core, "*"
              .public strahlen, ereignisse, warteschlange, nachschlagen, fallen, stempeln, loeschen, alles_neu
              .extern ev_n, fl_n, land_n, xt, yt, lagen, offen
              .section farcode, text''')
from arten import LEER, KEIL_KL
# ---- Strahlkette: X = Startwert, Y = Platz im Trefferpuffer, A 8 Bit, Ende mit RTS
def ab(L, j): return 0 if j == 0 else (1 if L else 16) if j == 1 else 17
def art(L, j): return (0, 4, 3)[j] if L else (1, 2, 5)[j]
for L in (True, False):
    n = 'el' if L else 'er'
    for h in range(HH - 1, -1, -1):
        for j in range(3): o(f'{n}{h}_{j}: lda abs:{W - BIAS + h * 273 - ab(L, j)},x\n bne t{n}{h}_{j}')
        o(f'{n}{h}_3: bra w{n}{h}')
        for j in range(3):
            leer = [a for a in LEER if art(L, j) in LEER[a]]            # Dachschraegen, die vom Betrachter weg fallen: durch dieses Dreieck sieht man hindurch
            if leer:
                o(f't{n}{h}_{j}: and #0x1f\n cmp #{min(KEIL_KL, *leer)}\n bcc u{n}{h}_{j}')
                if len(leer) == 6: o(f' cmp #31\n bne {n}{h}_{j + 1}')
                else: o('\n'.join(f' cmp #{a}\n beq {n}{h}_{j + 1}' for a in leer))
                o(f'u{n}{h}_{j}: rep #0x20\n txa\n clc\n adc ##{(h * 273 - BIAS - ab(L, j) + (art(L, j) << 12)) & 65535}\n jmp .kbank efertig')
            else: o(f't{n}{h}_{j}: rep #0x20\n txa\n clc\n adc ##{(h * 273 - BIAS - ab(L, j) + (art(L, j) << 12)) & 65535}\n jmp .kbank efertig')
        o(f'w{n}{h}:')
    o(f' rep #0x20\n txa\n clc\n adc ##{(-BIAS - 17 + (6 << 12)) & 65535}\n jmp .kbank efertig')
# Sperrwand getroffen -> Art 7 (fester Hintergrund)
o(f'''efertig: sta abs:{BUF},y
 and ##0x0fff
 tax
 lda abs:{W - 1},x
 cmp ##0xff00
 bcc ef1
 lda abs:{BUF},y
 cmp ##0x6000
 bcs ef1
 ora ##0x7000
 sta abs:{BUF},y
ef1: rts''')
liste = []
for s in range(S0, S0 + SN):
    for c in range(-16, 16):
        L = (c + s) % 2 != 0; k = c + 1 if L else c; x0 = (s + 2 + k) // 2; d0 = (s + 2 - k) // 2; ein = None
        for h in range(HH - 1, -1, -1):
            f = [(x0+h, d0+h), (x0+h-1, d0+h) if L else (x0+h, d0+h-1), (x0+h-1, d0+h-1)]
            for j, (p, q) in enumerate(f):
                if ein is None and 0 <= p < 16 and 0 <= q < 16: ein = (h, j)
        if ein: liste.append((d0 * 16 + x0 + BIAS, ('el' if L else 'er') + f'{ein[0]}_{ein[1]}', 2 * ((s - S0) * 32 + c + 16)))
print('Strahlen', len(liste))
o(f'''strahlen: ldx ##{SN * 64 - 2}
 lda ##0xffff
st0: sta abs:{BUF},x
 dex
 dex
 bpl st0
 ldx ##0
st1: stx dp:{D["BP"]}
 lda long:stliste+4,x
 tay
 pea #.word0(st2-1)
 lda long:stliste+2,x
 pha
 lda long:stliste,x
 tax
 sep #0x20
 rts
st2: lda dp:{D["BP"]}
 clc
 adc ##6
 tax
 cpx ##{6 * len(liste)}
 bcc st1
 rtl''')
# ---- Ereignisse
ART = [(-2, True, 0), (0, False, 0), (62, False, 1), (126, True, 2), (64, True, 1), (128, False, 2)]    # Platz, Kette, Stelle; Index = Art
eig = {v[0] for v in ART}
def pl(dx, dd, dh, k): return 2 * ((dx + dd - 2 * dh) * 32 + dx - dd) + ART[k][0]
nach = {pl(*t) for t in ((1,0,-1,0), (0,1,-1,1), (0,-1,0,0), (0,-1,0,5), (-1,0,0,1), (-1,0,0,3), (0,0,-1,2), (0,0,-1,4), (1,0,0,2), (0,1,0,4), (0,-1,1,3), (-1,0,1,5))}
marken = sorted(eig | nach); print('Marken je Ereignis', len(marken))
o(f'''ereignisse: ldx ##0
ev0: cpx abs:ev_n
 bcc ev1
 stz abs:ev_n
 rtl
ev1: lda abs:{EV},x
 sta dp:{D["ZE"]}
 lda abs:{EV + 2},x
 sta dp:{D["NW"]}
 inx
 inx
 inx
 inx
 stx dp:{D["EVP"]}
 jsr .kbank setze
 ldx dp:{D["EVP"]}
 bra ev0
setze: lda dp:{D["ZE"]}
 inc a
 sta dp:{D["ZE1"]}
 dec a
 asl a
 tax
 lda long:{AD["ESLOT"]},x
 tay
 ldx dp:{D["ZE"]}
 sep #0x20
 lda abs:{W},x
 beq se1
 lda dp:{D["NW"]}
 sta abs:{W},x
 beq se2
 rep #0x20
 jmp .kbank marken
se1: lda dp:{D["NW"]}
 bne se3
 rep #0x20
 rts
se3: sta abs:{W},x
 rep #0x20
 jmp .kbank evneu
se2: rep #0x20
 jmp .kbank evleer
evneu:''')
for k, (of, _, _) in enumerate(ART):
    o(f' lda abs:{BUF + of},y\n and ##0x0fff\n cmp dp:{D["ZE1"]}\n bcs en{k}\n lda dp:{D["ZE"]}' + (f'\n ora ##{k << 12}' if k else '') + f'\n sta abs:{BUF + of},y\nen{k}:')
o(' jmp .kbank marken\nevleer:')
for k, (of, L, j) in enumerate(ART):
    o(f' lda abs:{BUF + of},y' + (f'\n eor ##{k << 12}' if k else '') + f'''
 cmp dp:{D["ZE"]}
 bne ez{k}
 phy
 tya
 clc
 adc ##{of & 65535}
 tay
 pea #.word0(eh{k}-1)
 lda dp:{D["ZE"] + 1}
 and ##0x000f
 asl a
 tax
 lda long:weiter{k},x
 pha
 lda dp:{D["ZE"]}
 clc
 adc long:basis{k},x
 tax
 sep #0x20
 rts
eh{k}: ply
ez{k}:''')
o(f'marken: ldx dp:{D["QH"]}')
for i, of in enumerate(marken):
    o(f' lda abs:{DIRTY + of},y\n bne ma{i}\n tya' + (f'\n clc\n adc ##{of & 65535}' if of else '') + f'\n sta abs:{Q},x\n lda ##1\n sta abs:{DIRTY + of},y\n txa\n inc a\n inc a\n and ##0x0fff\n tax\nma{i}:')
o(f' stx dp:{D["QH"]}\n rts')
for k, (of, L, j) in enumerate(ART):
    o(f'weiter{k}:\n' + '\n'.join(f' .word .word0(e{"l" if L else "r"}{h}_{j + 1}-1)' for h in range(HH)))
    o(f'basis{k}:\n' + '\n'.join(f' .word {(-h * 273 + ab(L, j) + BIAS) & 65535}' for h in range(HH)))
o('stliste:\n' + '\n'.join(f' .word {x}, .word0({e}-1), {y}' for x, e, y in liste))
o(f'''warteschlange: tay
 lda abs:{DIRTY},y
 bne ws1
 ldx dp:{D["QH"]}
 tya
 sta abs:{Q},x
 lda ##1
 sta abs:{DIRTY},y
 txa
 inc a
 inc a
 and ##0x0fff
 sta dp:{D["QH"]}
ws1: rtl''')
o(f'''alles_neu: ldx ##0
 stx dp:{D["QT"]}
an1: txa
 sta abs:{Q},x
 lda ##1
 sta abs:{DIRTY},x
 inx
 inx
 cpx ##{SN * 64}
 bcc an1
 stx dp:{D["QH"]}
 stz dp:{D["RR"]}
 rtl''')

# ---- Nachschlagen: A = hoechstens so viele Dreiecke. Erst die Warteschlange, dann reihum (Schatten)
o(f'''              .section farcode, text
nachschlagen: sta dp:{D["N"]}
na0: ldx dp:{D["QT"]}
 cpx dp:{D["QH"]}
 beq na2
 ldy abs:{Q},x
 txa
 inc a
 inc a
 and ##0x0fff
 sta dp:{D["QT"]}
 lda ##0
 sta abs:{DIRTY},y
na1: sty dp:{D["YS"]}
 jsr .kbank eins
 dec dp:{D["N"]}
 bne na0
na9: rtl
na2: ldy dp:{D["RR"]}
na3: iny
 iny
 cpy ##{SN * 64}
 bcc na4
 ldy ##0
na4: lda abs:{BUF},y
 cmp ##0x7000
 bcc na5
 dec dp:{D["N"]}
 bne na3
 sty dp:{D["RR"]}
 rtl
na5: sty dp:{D["RR"]}
 bra na1
eins: lda abs:{BUF},y
 cmp ##0x7000
 bcs fest
 tax
 and ##0x0fff
 sta dp:{D["ZE"]}
 txa
 xba
 lsr a
 lsr a
 lsr a
 and ##0x000e
 ldx dp:{D["ZE"]}
 phx
 tax
 lda long:arten,x
 plx
 pha
 rts
fest: tyx
 lda abs:{AB},y
 bne fe1
 lda [dp:{D["GZ"]}],y
 bra raus
fe1: cmp ##3
 bcs raus
 lda [dp:{D["GD"]}],y
 bra raus
arten: .word ''' + ', '.join(f'.word0(n{k}-1)' for k in range(7)) + f'''
gfin: rep #0x20
 lda dp:{D["IX"]}
 asl a
 tay
 lda [dp:{D["TB"]}],y
 tay
 ldx dp:{D["ZE"]}
 lda dp:{D["LV"]}
 beq gl0
 lda abs:{LK},x
 and ##0x00ff
 beq gl0
 xba
 sta dp:{D["PX"]}
 tya
 and ##0xe3ff
 ora dp:{D["PX"]}
 tay
gl0: lda long:{AD["TIEFE"]},x
 and ##0x00ff
 cmp dp:{D["TIEF"]}
 tya
 bcc gf1
 ora ##0x2000
gf1: ldx dp:{D["YS"]}
raus: tay
 lda long:{AD["SLOTKARTE"]},x
 tax
 tya
 sta abs:0,x
 rts''')
def sonne(name, start, hs, licht, dunkel):
    """Sonnenstrahl ab Zelle X+start, je Hoehe eine eigene Kette"""
    if len(hs) > 1:
        o(f' rep #0x20\n lda dp:{D["ZE"] + 1}\n and ##0x000f\n asl a\n phx\n tax\n lda long:{name}t,x\n plx\n pha\n sep #0x20\n rts\n{name}t: .word ' + ', '.join(f'.word0({name}{h}-1)' for h in hs))
    for h in hs:
        o(f'{name}{h}:'); of, hh, k = start, h + (start == 256), 0
        while True:
            of += (256, -1, 256, 16)[k]; hh += k & 1 == 0; k = (k + 1) & 3
            if hh >= HH: break
            o(f' lda abs:{W + of},x\n bne {name}h{h}')
        o(f' jmp .kbank {licht}\n{name}h{h}: cmp #0xff\n bne {name}g{h}\n jmp .kbank {licht}\n{name}g{h}: jmp .kbank {dunkel}')
ix = D['IX']
for k in range(6):
    o(f'n{k}: sep #0x20\n lda #{k >> 1}\n sta dp:{ix + 1}')
    if k < 2: o(f' lda abs:{W + (255, 240)[k]},x\n inc a\n cmp #2\n bcc n{k}a\n lda #4\n tsb dp:{ix + 1}\nn{k}a:')
    elif k in (2, 4): o(f' lda abs:{W + 256},x\n bne n{k}a\n lda #4\n tsb dp:{ix + 1}\nn{k}a:')
    else: o(f' lda abs:{W + (-240 if k == 3 else -255)},x\n beq n{k}a\n lda #4\n tsb dp:{ix + 1}\nn{k}a:')
    o(f' lda abs:{W + (16, 1, -1, 1, -16, 16)[k]},x\n bne n{k}b\n lda #8\n tsb dp:{ix + 1}\nn{k}b: lda abs:{RAUM + (256, 256, 16, 16, 1, 1)[k]},x\n beq n{k}c\n tsb dp:{ix + 1}\n' + f'n{k}c:')
    if k > 3: o(f' jmp .kbank n{k}d')          # rechte Seiten liegen immer im Schatten
    if k < 4: sonne(f's{k}_', (256, 256, 16, 16, 1, 1)[k], range(HH), f'n{k}l', f'n{k}d')
    o(f'n{k}l: lda #0x40\n tsb dp:{ix + 1}\nn{k}d: lda abs:{W},x\n and #0x7f\n' + (' ora #0x80\n' if k & 1 else '') + f' sta dp:{ix}\n jmp .kbank gfin')
o(f'n6: ldy dp:{D["YS"]}\n lda abs:{AB},y\n bne n6d\n sep #0x20'); sonne('s6_', 0, [0], 'n6l', 'n6d')
o(f'n6l: rep #0x20\n ldy dp:{D["YS"]}\n tyx\n lda [dp:{D["GZ"]}],y\n jmp .kbank raus\nn6d: rep #0x20\n ldy dp:{D["YS"]}\n tyx\n lda abs:{AB},y\n cmp ##3\n bcs n6r\n lda [dp:{D["GD"]}],y\nn6r: jmp .kbank raus')

# ---- Gittersturz
o(f'''              .section farcode, text
fallen: stz dp:{D["FI"]}
 stz dp:{D["FO"]}
 stz abs:land_n
fa0: ldx dp:{D["FI"]}
 cpx abs:fl_n
 bcc fa1
 lda dp:{D["FO"]}
 sta abs:fl_n
 rtl
fa1: lda abs:{FL},x
 sta dp:{D["SPA"]}
 inx
 inx
 stx dp:{D["FI"]}
 asl a
 tax
 lda abs:{FW},x
 beq fa2
 dec a
 sta abs:{FW},x
 bra fa4
fa2: lda abs:{FV},x
 clc
 adc dp:{D["GRAV"]}
 cmp ##250
 bcc fa3
 lda ##250
fa3: sta abs:{FV},x
 ldy dp:{D["ZL"]}
 beq fa5
 lsr a
fa5: clc
 adc abs:{FF},x
 sta abs:{FF},x
 cmp ##256
 bcc fa4
 and ##0x00ff
 sta abs:{FF},x
 lda abs:{FV},x
 sta dp:{D["VM"]}
 jsr .kbank spalte
 beq fa0
fa4: ldx dp:{D["FO"]}
 lda dp:{D["SPA"]}
 sta abs:{FL},x
 inx
 inx
 stx dp:{D["FO"]}
 bra fa0
spalte: ldx dp:{D["SPA"]}
 sep #0x20''')
for h in range(HH): o(f' lda abs:{W + 256 * h},x\n sta dp:{T + h}')
o(f' lda dp:{T}\n bpl sp0\n ldy ##0\n jsr .kbank landung\nsp0:')
for h in range(1, HH):
    o(f' lda dp:{T + h}\n bpl sp{h}\n lda dp:{T + h - 1}\n bne sb{h}\n lda dp:{T + h}\n sta dp:{T + h - 1}\n stz dp:{T + h}\n bra sp{h}\nsb{h}: bmi sp{h}\n ldy ##{h * 256}\n jsr .kbank landung\nsp{h}:')
for h in range(HH):
    o(f''' ldx dp:{D["SPA"]}
 lda dp:{T + h}
 cmp abs:{W + 256 * h},x
 beq sd{h}
 rep #0x20
 and ##0x00ff
 sta dp:{D["NW"]}
 txa
 clc
 adc ##{h * 256}
 sta dp:{D["ZE"]}
 jsr .kbank setze
 sep #0x20
sd{h}:''')
o(' lda #0\n' + '\n'.join(f' ora dp:{T + h}' for h in range(HH)) + f'''
 rep #0x20
 and ##0x0080
 rts
landung: rep #0x20
 tya
 clc
 adc dp:{D["SPA"]}
 ldy abs:land_n
 cpy ##512
 bcs la9
 sta abs:{LAND},y
 lda dp:{D["VM"]}
 sta abs:{LAND + 2},y
 iny
 iny
 iny
 iny
 sty abs:land_n
la9: sep #0x20
 rts''')

# ---- Grosses Stueck. BL-Satz: 2x, 2d, 2h, freie Seiten, Stoff*256 (10 Byte). lagen[h] = Anfang der Lage
o(f'''              .section farcode, text
stempeln: lda dp:{D["SICHT"]}
 and ##0x0020
 beq sm0
 lda abs:offen
 dec a
 dec a
 tax
 bra sm1
sm0: ldx ##0
sm1: stx dp:{D["LA"]}
 lda abs:lagen+2,x
 sta dp:{D["BE"]}
 lda abs:lagen,x
 tax
sm2: cpx dp:{D["BE"]}
 bcc sm3
 jmp .kbank sm8
sm3: stx dp:{D["BP"]}
 lda abs:{BL + 6},x
 and dp:{D["SICHT"]}
 bne sm4
 jmp .kbank sm7
sm4: ldy abs:{BL},x
 lda abs:xt,y
 ldy abs:{BL + 2},x
 clc
 adc abs:xt+16,y
 ldy abs:{BL + 4},x
 clc
 adc abs:xt+32,y
 cmp ##0x6100
 bcs sm7
 sta dp:{D["PX"]}
 lda abs:yt+32,y
 ldy abs:{BL + 2},x
 clc
 adc abs:yt+16,y
 ldy abs:{BL},x
 clc
 adc abs:yt,y
 cmp ##0x5100
 bcs sm7
 and ##0xff00
 lsr a
 lsr a
 sta dp:{D["AD"]}
 lda dp:{D["PX"]}
 xba
 and ##0x00ff
 lsr a
 php
 clc
 adc dp:{D["AD"]}
 adc dp:{D["BX"]}
 sta dp:{D["AD"]}
 lda ##0
 plp
 bcc sm5
 lda ##4
sm5: clc
 adc abs:{BL + 8},x
 adc dp:{D["STB"]}
 tax
 phk
 pea #.word0(sm7-1)
 sep #0x20
 lda long:{AD["STEMPELTAB"] + 2},x
 pha
 rep #0x20
 lda long:{AD["STEMPELTAB"]},x
 pha
 ldx dp:{D["AD"]}
 rtl
sm7: lda dp:{D["BP"]}
 clc
 adc ##10
 tax
 jmp .kbank sm2
sm8: lda dp:{D["SICHT"]}
 and ##0x0020
 bne sm9
 ldx dp:{D["LA"]}
 inx
 inx
 cpx abs:offen
 bcs sma
 jmp .kbank sm1
sm9: ldx dp:{D["LA"]}
 dex
 dex
 bmi sma
 jmp .kbank sm1
sma: rtl
loeschen: sep #0x20
 lda dp:{D["BX"] + 1}
 lsr a
 lsr a
 lsr a
 lsr a
 lsr a
 clc
 adc #1
 inc a
 sta long:0x002225
 rep #0x20
 tsx
 stx dp:{D["SCH"]}
 ldx ##0x7bff
 txs
 lda ##0
 ldy ##56
lo1:''' + '\n pha' * 64 + f'''
 dey
 beq lo2
 jmp .kbank lo1
lo2: ldx dp:{D["SCH"]}
 txs
 rtl
''')
open(os.path.join(Z, 'bild_heiss.s'), 'w').write('\n'.join(a) + '\n')
h = '/* erzeugt von bilder.py */\n' + ''.join(f'#define A_{k} 0x{v:06x}UL\n' for k, v in AD.items())
h += ''.join(f'#define {n} 0x{v:04x}\n' for n, v in dict(B_WELT=W, B_RAUM=RAUM, B_BMP=BMP, B_BUF=BUF, B_KARTE=KARTE, B_DIRTY=DIRTY, B_Q=Q, B_EV=EV, B_FV=FV, B_FF=FF, B_FW=FW, B_FL=FL, B_LAND=LAND, B_BL=BL, B_LK=LK, B_AB=AB).items())
h += f'#define TB_ADR 0x{D["TB"]:x}\n'
h += '#include <stdint.h>\n#ifndef __CALYPSI__\n#define __far\n#endif\ntypedef struct { uint8_t tab, grund; uint16_t grund_ab; uint32_t satz, farben, baum, req, himmel, k2; uint16_t boeden, leer; } Ort;      /* 32 Byte. boeden: 8 = vier Blicke mit heilem, vier mit gerissenem Band; 4 = ohne Band */\nextern const __far Ort ORT[];\n'
h += f'#define LEVEL_ZAHL {sum(n < 15 for n in LEVEL)}\n#define SZENEN {len(LEVEL)}\n#define ST_KEIL {stempel.ST_KEIL}\n'
h += ''.join(f'#define D_{n} (*(volatile __far uint16_t *)0x{v:06x}UL)\n' for n, v in D.items())
h += ''.join(f'#define {n} {i}\n' for i, n in enumerate(tafeln.NAMEN))
open(os.path.join(Z, 'plan.h'), 'w').write(h)
