#!/usr/bin/env python3
"""Heisse Schleifen des SNES-Kerns als 65816-Assembler: heiss.py AUS.s
Muss Bit fuer Bit dasselbe liefern wie die gleichnamigen C-Funktionen in statik_snes.c (geprueft mit pruefung/rom).
Lauf auf dem SA-1: Datenbank $41, Zwischenwerte im I-RAM ab dp $18. A, X, Y stehen im Ruhezustand auf 16 Bit."""
import sys
F = lambda n: 0x2000 + n * 0x1400
SCH = lambda n: 0x9800 + n * 0x200
BIT = lambda n: 0xB200 + n * 0x140
BF, HU, SS, LN, HG, WEG = (F(n) for n in range(6)); NEU = LN + 1
FK, MX, MZ = SCH(0), SCH(1), SCH(2); SM, SV, SN, CM, CV = ((SCH(3 + 2 * n), SCH(4 + 2 * n)) for n in range(5))
OCC, GLA, JX, JZ, JU, JW, FE, GE, FR, FN = (BIT(n) for n in range(10))
LI, KL, UE, TAB, STL = 0xBE80, 0xC4C0, 0xCBD0, 0xD200, 0xD8C0; UE_MAX = 256; AKT = UE + UE_MAX * 4; HI = TAB + 0x200; HGE = HI + 400; HK = HI + 800
T_MOM, T_SCHUB, T_ZUG, K_DRUCK, K_ZUG, K_SCHUB, K_MOM, T_ART, T_GEW = (TAB + v for v in (0, 16, 32, 48, 64, 80, 96, 128, 256))
S = 0x1E00; S_LI, S_KE, S_KN = S, S + 18, S + 34; S_VL, S_VLE, S_LOE, S_UEN, S_AKTN, S_MX = (S + v for v in range(86, 98, 2)); S_LOSE = S + 104; S_HAENGT, S_WUCHT, S_WX0, S_WX1, S_WZ0, S_WZ1 = (S + v for v in range(106, 112))
GROB = 2047
# Zwischenwerte im I-RAM
_dp = [0x18]
def D(n=1, b=2):
    v = _dp[0]; _dp[0] += b; return v
mi, mo, mu, mfl, mfh, na, nb, nc = (D() for _ in range(8))
v_, w_, x_, z_, h_, i_, k_, pe, pp, m_, b_, t_, y_ = (D() for _ in range(13))
RX, RZ, VX, VZ, EX, EZ, T0, T1, XXL, ZZL, XZL, DET, NA, NB = (D(b=4) for _ in range(14))
W, W1, G, GX, GZ, XX, ZZ, XZ, nh, risse, cx, cz, aq, bx, bz, kipp, dx, dz, runde = (D() for _ in range(19))
nx4, nz4, m4, nx1, nz1, m1, nn, ff, gel, lauf, start, oben, maske = (D() for _ in range(13))
assert _dp[0] <= 0xC0, hex(_dp[0])
o = []; nr = [0]
def E(t): o.extend(t.strip('\n').split('\n'))
def L():
    nr[0] += 1; return f'h{nr[0]}_'
def neg(): return 'eor ##0xffff\n inc a'
def absw(): l = L(); return f'bpl {l}\n {neg()}\n{l}:' if 0 else f' cmp ##0\n bpl {l}\n eor ##0xffff\n inc a\n{l}:'
def neg32(a): return f' sec\n lda ##0\n sbc dp:{a}\n sta dp:{a}\n lda ##0\n sbc dp:{a+2}\n sta dp:{a+2}'
def mul(b, laden=True):                       # A * b -> $2306
    return f' sta long:0x2251\n lda {b}\n sta long:0x2253\n nop'
def acc(z, vz='adc'):                         # Ergebnis auf 32 Bit z
    c = 'clc' if vz == 'adc' else 'sec'
    if vz == 'adc': return f' lda long:0x2306\n clc\n adc dp:{z}\n sta dp:{z}\n lda long:0x2308\n adc dp:{z+2}\n sta dp:{z+2}'
    return f' lda dp:{z}\n sec\n sbc long:0x2306\n sta dp:{z}\n lda dp:{z+2}\n sbc long:0x2308\n sta dp:{z+2}'
def add_s(z):                                 # A mit Vorzeichen auf 32 Bit z
    a, b = L(), L(); return f' cmp ##0\n bmi {a}\n clc\n adc dp:{z}\n sta dp:{z}\n bcc {b}\n inc dp:{z+2}\n bra {b}\n{a}: clc\n adc dp:{z}\n sta dp:{z}\n bcs {b}\n dec dp:{z+2}\n{b}:'
def viertel():                                # A / 4 zur Null
    a, b = L(), L(); return f' cmp ##0\n bmi {a}\n lsr a\n lsr a\n bra {b}\n{a}: eor ##0xffff\n inc a\n lsr a\n lsr a\n eor ##0xffff\n inc a\n{b}:'
def halb():
    a, b = L(), L(); return f' cmp ##0\n bmi {a}\n lsr a\n bra {b}\n{a}: eor ##0xffff\n inc a\n lsr a\n eor ##0xffff\n inc a\n{b}:'
def plus(b):                                  # A = plus(A, b)
    a, c = L(), L(); return f' clc\n adc {b}\n bvc {a}\n bmi {c}\n lda ##0x8001\n bra {a}\n{c}: lda ##0x7fff\n{a}:'
def minus(b):                                 # plus(A, -b); b nie -32768
    a, c = L(), L(); return f' sec\n sbc {b}\n bvc {a}\n bmi {c}\n lda ##0x8001\n bra {a}\n{c}: lda ##0x7fff\n{a}:'
E(''' .rtmodel version, "1"
 .rtmodel core, "*"
 .public lage_last, lage_fluss, lage_schnitte, scheiben_schnell, scheiben_oben, wege_a, breite, scheiben_finden, werte_a
 .extern _Dp
 .section farcode, text''')

# ---- Rechenhelfer (jsr) ----
E(f'''
; A = 128 * A / X, hoechstens GROB
anteil: cpx ##0
 bne an1
 cmp ##0
 beq an0
 lda ##{GROB}
an0: rts
an1: stx dp:{nb}
 cpx ##256
 bcc an3
an2: lsr a
 lsr dp:{nb}
 ldx dp:{nb}
 cpx ##256
 bcs an2
an3: cpx ##128
 bcs an4
 cmp ##16384
 bcs an4
 asl a
 asl dp:{nb}
 ldx dp:{nb}
 bra an3
an4: sta dp:{na}
 txa
 asl a
 sta dp:{nc}
 asl a
 asl a
 asl a
 cmp dp:{na}
 beq ang
 bcc ang
 lda ##1
 sta long:0x2250
 lda dp:{na}
 cmp dp:{nc}
 bcs an5
 asl a
 asl a
 asl a
 asl a
 asl a
 asl a
 sta long:0x2251
 txa
 sta long:0x2253
 lda ##0
 sta long:0x2250
 lda long:0x2306
 asl a
 rts
an5: asl a
 asl a
 asl a
 sta long:0x2251
 txa
 sta long:0x2253
 lda ##0
 sta long:0x2250
 lda long:0x2306
 asl a
 asl a
 asl a
 asl a
 rts
ang: lda ##{GROB}
 rts
; A = min(GROB, A * X >> 10), A ohne Vorzeichen
quot: cmp ##0x8000
 bcc qu1
 lda ##0x7fff
qu1: sta long:0x2251
 txa
 sta long:0x2253
 nop
 lda long:0x2308
 cmp ##32
 bcs ang
 lda long:0x2307
 lsr a
 lsr a
 rts
; A / X mit Vorzeichen in A, zur Null
sdiv: tay
 lda ##1
 sta long:0x2250
 tya
 bpl sd1
 {neg()}
sd1: sta long:0x2251
 txa
 sta long:0x2253
 lda ##0
 sta long:0x2250
 tya
 bmi sd2
 lda long:0x2306
 rts
sd2: lda ##0
 sec
 sbc long:0x2306
 rts
; A = beide(A, X)
beide:{absw()}
 sta dp:{na}
 txa
{absw()}
 cmp dp:{na}
 bcs be1
 lsr a
 lsr a
 sta dp:{nb}
 lsr a
 clc
 adc dp:{nb}
 clc
 adc dp:{na}
 rts
be1: sta dp:{nc}
 lda dp:{na}
 lsr a
 lsr a
 sta dp:{nb}
 lsr a
 clc
 adc dp:{nb}
 clc
 adc dp:{nc}
 rts
; Bruchmass: mi, mo Zellen (mo 0 = Boden), A = Auslastung, mfl/mfh Fuge
mass: sta dp:{mu}
 ldx dp:{mi}
 ldy dp:{mo}
 sep #0x20
 lda abs:{HU},x
 cmp abs:{HU},y
 bcs ma1
 lda abs:{HU},y
ma1: cmp #0
 bne mah
ma2: lda dp:{mu+1}
 beq ma3
 lda #255
 bra ma4
ma3: lda dp:{mu}
ma4: cmp abs:{NEU},x
 bcc ma5
 sta abs:{NEU},x
ma5: cmp abs:{NEU},y
 bcc ma6
 sta abs:{NEU},y
ma6: rep #0x20
 lda dp:{mu}
 cmp ##129
 bcc mar
 cmp ##{GROB+1}
 bcc ma7
 lda ##{GROB}
ma7: cmp abs:{S_MX}
 bcc ma8
 sta abs:{S_MX}
ma8: ldx abs:{S_UEN}
 cpx ##{UE_MAX}
 bcs mar
 inx
 stx abs:{S_UEN}
 dex
 ora dp:{mfh}
 tay
 txa
 asl a
 asl a
 tax
 tya
 sta abs:{UE+2},x
 lda dp:{mi}
 ora dp:{mfl}
 sta abs:{UE},x
mar: rts
mah: cmp #64
 bcc ma9
 lda #255
 bra maa
ma9: asl a
 asl a
maa: rep #0x20
 and ##255
 sta long:0x2251
 lda dp:{mu}
 sta long:0x2253
 nop
 lda long:0x2307
 lsr a
 lsr a
 clc
 adc dp:{mu}
 sta dp:{mu}
 sep #0x20
 bra ma2
''')

# ---- Last sammeln ----
E(f'''
lage_last: asl a
 tay
 lda dp:_Dp
 asl a
 sta dp:{pe}
 lda dp:_Dp+2
 and ##255
 sta dp:{h_}
 lda abs:{S_WUCHT}
 and ##255
 sta dp:{w_}
 cpy dp:{pe}
 bcs ll9
ll1: ldx abs:{LI},y
 lda abs:{BF},x
 and ##7
 asl a
 stx dp:{i_}
 tax
 lda abs:{T_GEW},x
 ldx dp:{w_}
 bne llw
ll2: ldx dp:{h_}
 bne llh
ll3: sta dp:{t_}
 lda dp:{i_}
 and ##511
 tax
 lda dp:{t_}
 clc
 adc abs:{FK},x
 sta abs:{FK},x
 iny
 iny
 cpy dp:{pe}
 bcc ll1
ll9: rtl
llh: ldx dp:{i_}
 clc
 adc abs:{HG},x
 bra ll3
llw: sta dp:{t_}
 lda dp:{i_}
 and ##31
 sep #0x20
 cmp abs:{S_WX0}
 bcc llv
 cmp abs:{S_WX1}
 beq llx
 bcs llv
llx: rep #0x20
 lda dp:{i_}
 and ##511
 lsr a
 lsr a
 lsr a
 lsr a
 lsr a
 sep #0x20
 cmp abs:{S_WZ0}
 bcc llv
 cmp abs:{S_WZ1}
 beq llz
 bcs llv
llz: rep #0x20
 lda dp:{t_}
 sta long:0x2251
 lda dp:{w_}
 sta long:0x2253
 nop
 lda long:0x2306
 asl a
 xba
 and ##255
 clc
 adc dp:{t_}
 bra ll2
llv: rep #0x20
 lda dp:{t_}
 bra ll2
''')

# ---- seitlich zum Halt tragen ----
def ziel(r):
    q = r >> 1; s = 32 if q else 2; plusr = r & 1; g = 8 if q else 2; n = f'lz{r}'
    ku = 0 if plusr else -s; of = s if plusr else -s; b, a = (z_, x_) if q else (x_, z_); MB, MA = (MZ, MX) if q else (MX, MZ)
    c = L(); d = L(); e = L()
    return f'''
{n}: ldx dp:{i_}
 lda abs:{BF+ku},x
 and ##{g<<8}
 beq {c}
 ldx dp:{k_}
 inc dp:{t_}
 lda dp:{v_}
 sta abs:{SV[q]+ku},x
 lda dp:{b}
{(minus if plusr else plus)(f'dp:{v_}')}
{plus(f'abs:{MB},x')}
 sta abs:{MB},x
 lda dp:{a}
{plus(f'abs:{MA},x')}
 sta abs:{MA},x
 bra {d}
{c}: ldx dp:{k_}
 lda abs:{SN[q]+ku},x
 bne {e}
 lda ##0x8000
 sta abs:{SN[q]+ku},x
 stz abs:{SM[q]+ku},x
 stz abs:{SV[q]+ku},x
 stz abs:{CM[q]+ku},x
 stz abs:{CV[q]+ku},x
 lda abs:{S_AKTN}
 asl a
 tay
 txa
 clc
 adc ##{(ku | q) & 0xffff if ku == 0 else (ku + q) & 0xffff}
 sta abs:{AKT},y
 inc abs:{S_AKTN}
{e}: lda dp:{b}
{(minus if plusr else plus)(f'dp:{h_}')}
{plus(f'abs:{SM[q]+ku},x')}
 sta abs:{SM[q]+ku},x
 lda abs:{SV[q]+ku},x
 {'clc' if plusr else 'sec'}
 {'adc' if plusr else 'sbc'} dp:{v_}
 sta abs:{SV[q]+ku},x
 lda dp:{b}
{(minus if plusr else plus)(f'dp:{v_}')}
{plus(f'abs:{MB+of},x')}
 sta abs:{MB+of},x
 lda dp:{a}
 beq {d}
{plus(f'abs:{MA+of},x')}
 sta abs:{MA+of},x
{d}: lda abs:{FK+of},x
 clc
 adc dp:{v_}
 sta abs:{FK+of},x
 rts'''
def drei(z): return f' lda dp:{z}\n ldx ##3\n jsr .kbank sdiv\n sta dp:{z}'
E(f'''
lage_fluss: asl a
 sta dp:{pe}
 stz dp:{t_}
 lda abs:{S_HAENGT}
 and ##0xfffd
 sta abs:{S_HAENGT}
 lda dp:_Dp
 asl a
 tay
 bra lfn
lf1: dey
 dey
 ldx abs:{LI},y
 lda abs:{WEG},x
 and ##15
 beq lfn
 sty dp:{pp}
 sta dp:{w_}
 stx dp:{i_}
 asl a
 tay
 txa
 and ##511
 sta dp:{k_}
 tax
 lda abs:{FK},x
 sta dp:{v_}
 stz abs:{FK},x
 lda abs:{MX},x
 sta dp:{x_}
 lda abs:{MZ},x
 sta dp:{z_}
 stz abs:{MX},x
 stz abs:{MZ},x
 tyx
 lda long:zahl4,x
 beq lfe
 tax
 cpx ##4
 beq lf3
 bcs lf4
 lda dp:{v_}
{halb()}
 sta dp:{v_}
 lda dp:{x_}
{halb()}
 sta dp:{x_}
 lda dp:{z_}
{halb()}
 sta dp:{z_}
 bra lfe
lf3:
{drei(v_)}
{drei(x_)}
{drei(z_)}
 bra lfe
lf4: lda dp:{v_}
{viertel()}
 sta dp:{v_}
 lda dp:{x_}
{viertel()}
 sta dp:{x_}
 lda dp:{z_}
{viertel()}
 sta dp:{z_}
lfe: lda dp:{v_}
{halb()}
 sta dp:{h_}
 lsr dp:{w_}
 bcc lfa
 jsr .kbank lz0
lfa: lsr dp:{w_}
 bcc lfb
 jsr .kbank lz1
lfb: lsr dp:{w_}
 bcc lfc
 jsr .kbank lz2
lfc: lsr dp:{w_}
 bcc lfd
 jsr .kbank lz3
lfd: ldy dp:{pp}
lfn: cpy dp:{pe}
 beq lfg
 brl lf1
lfg: lda dp:{t_}
 beq lfh
 lda abs:{S_HAENGT}
 ora ##2
 sta abs:{S_HAENGT}
lfh: rtl
{''.join(ziel(r) for r in range(4))}
''')

# ---- offene Schnitte ----
E(f'''
lage_schnitte: and ##255
 sta dp:{y_}
 stz dp:{nh}
 stz dp:{pp}
 lda abs:{S_AKTN}
 bne lsa
 rtl
lsa: asl a
 sta dp:{pe}
 lda dp:{y_}
 inc a
 xba
 asl a
 sta dp:{t_}
ls1: ldy dp:{pp}
 lda abs:{AKT},y
 sta dp:{b_}
 lsr a
 bcc ls2
 brl lsz
''')
for q in (0, 1):
    s = 32 if q else 2; da = (4 if q else 1) << 8; ge = (8 if q else 2) << 8; a, b, c, d, e = (L() for _ in range(5))
    E(f'''
{'ls2' if q == 0 else 'lsz'}: lda dp:{b_}
 and ##0xfffe
 sta dp:{k_}
 ora dp:{t_}
 sta dp:{i_}
 tax
 lda abs:{BF},x
 and ##7
 asl a
 asl a
 asl a
 sta dp:{w_}
 lda abs:{BF+s},x
 and ##7
 ora dp:{w_}
 asl a
 tax
 lda abs:{T_ART},x
 asl a
 tay
 ldx dp:{k_}
 lda abs:{SN[q]},x
 and ##0x7fff
 inc a
 sta abs:{SN[q]},x
 lda abs:{CM[q]},x
 clc
 adc abs:{T_MOM},y
 sta abs:{CM[q]},x
 lda abs:{CV[q]},x
 clc
 adc abs:{T_SCHUB},y
 sta abs:{CV[q]},x
 lda dp:{y_}
 beq {a}
 ldx dp:{i_}
 lda abs:{BF},x
 and ##0x6000
 cmp ##0x2000
 bne {a}
 lda abs:{BF+s},x
 and ##0x6000
 cmp ##0x2000
 bne {a}
 lda abs:{BF-512},x
 and ##{da|ge}
 cmp ##{da}
 bne {a}
 ldy dp:{nh}
 lda dp:{b_}
 sta abs:{AKT},y
 iny
 iny
 sty dp:{nh}
 brl {d}
{a}: ldx dp:{k_}
 lda abs:{SN[q]},x
 stz abs:{SN[q]},x
 sta dp:{nn}
 tay
 lda ##0
{b}: clc
 adc abs:{CM[q]},x
 dey
 bne {b}
 sta dp:{w_}
 lda abs:{SM[q]},x
{absw()}
 ldx dp:{w_}
 jsr .kbank anteil
 sta dp:{m_}
 ldx dp:{k_}
 lda abs:{SV[q]},x
{absw()}
 ldy abs:{CV[q]},x
 tyx
 jsr .kbank anteil
 cmp dp:{m_}
 bcs {c}
 lda dp:{m_}
{c}: cmp ##8
 bcc {d}
 sta dp:{m_}
 lda ##{q}
 sta dp:{mfl}
 stz dp:{mfh}
 lda dp:{nn}
 dec a
 xba
 asl a
 clc
 adc dp:{i_}
 sta dp:{mi}
{e}: lda dp:{mi}
 clc
 adc ##{s}
 sta dp:{mo}
 lda dp:{m_}
 jsr .kbank mass
 lda dp:{m_}
 lsr a
 lsr a
 lsr a
 sta dp:{w_}
 lda dp:{m_}
 sec
 sbc dp:{w_}
 sta dp:{m_}
 lda dp:{mi}
 sec
 sbc ##512
 sta dp:{mi}
 dec dp:{nn}
 bne {e}
{d}:
''')
    E(' brl lsw' if q == 0 else 'lsw:')
E(f'''
 ldy dp:{pp}
 iny
 iny
 sty dp:{pp}
 cpy dp:{pe}
 beq lsy
 brl ls1
lsy: lda dp:{nh}
 lsr a
 sta abs:{S_AKTN}
 rtl
''')

# ---- Scheiben ----
def summe(z, tab, vz='adc'): return f' lda dp:{z}\n {"clc" if vz=="adc" else "sec"}\n {vz} long:{tab},x\n sta dp:{z}'
def dreh():                                     # t = ab8(bx*(16x-cx) + bz*(16z-cz)) + aq fuer Saeule X; zerstoert Y
    a, b, c, d = (L() for _ in range(4)); return f'''
 stz dp:{T0}
 stz dp:{T0+2}
 lda dp:{bx}
 beq {a}
 sta long:0x2251
 lda long:t_x16,x
 sec
 sbc dp:{cx}
 sta long:0x2253
 nop
 lda long:0x2306
 sta dp:{T0}
 lda long:0x2308
 sta dp:{T0+2}
{a}: lda dp:{bz}
 beq {b}
 sta long:0x2251
 lda long:t_z16,x
 sec
 sbc dp:{cz}
 sta long:0x2253
 nop
{acc(T0)}
{b}: lda dp:{T0+2}
 bpl {c}
{neg32(T0)}
 lda dp:{aq}
 sec
 sbc dp:{T0+1}
 bra {d}
{c}: lda dp:{T0+1}
 clc
 adc dp:{aq}
{d}:'''
def asr4(a):                                    # 32 Bit / 16 zur Null
    x, y = L(), L(); sh = f' lsr dp:{a+2}\n ror dp:{a}\n' * 4; return f' lda dp:{a+2}\n bmi {x}\n{sh} bra {y}\n{x}:\n{neg32(a)}\n{sh}{neg32(a)}\n{y}:'
def artx(zeiger='x'): return ''
E(f'''
; dieselbe Rechnung fuer Haengendes: Halt ist die Zelle darueber
scheiben_oben: ldx ##32
 bra sxo
scheiben_schnell: ldx ##16
sxo: stx dp:{maske}
 asl a
 sta dp:{pp}
 txa
 and ##32
 sta dp:{oben}
 lda dp:{pp}
 sta dp:{start}
 lda abs:{S_HAENGT}
 and ##2
 sta dp:{gel}
 stz dp:{lauf}
 lda dp:_Dp
 asl a
 sta dp:{pe}
 stz dp:{mfl}
 lda ##0x8000
 sta dp:{mfh}
ss0: ldx dp:{pp}
 cpx dp:{pe}
 bcc sx1
 lda dp:{gel}
 beq sx0
 lda dp:{lauf}
 bne sx0
 inc dp:{lauf}
 lda dp:{start}
 sta dp:{pp}
 bra ss0
sx0: rtl
; Gelenke in der Lage: erst die Scheiben ohne eigenen Halt nach unten (lauf 0), dann die uebrigen
sx1: lda dp:{gel}
 beq ss1
 lda dp:{oben}
 bne ss1
 stz dp:{w_}
sx2: ldy abs:{KL},x
 inx
 inx
 tya
 lsr a
 asl a
 tay
 lda abs:{WEG},y
 and ##16
 tsb dp:{w_}
 lda abs:{KL-2},x
 lsr a
 bcc sx2
 lda dp:{w_}
 beq sx3
 lda ##1
sx3: cmp dp:{lauf}
 beq ss1
 stx dp:{pp}
 bra ss0
ss1: stz dp:{nh}
 stz dp:{W}
 stz dp:{W1}
 stz dp:{risse}
 stz dp:{G}
 stz dp:{GX}
 stz dp:{GZ}
 stz dp:{XX}
 stz dp:{ZZ}
 stz dp:{XZ}
 stz dp:{RX}
 stz dp:{RX+2}
 stz dp:{RZ}
 stz dp:{RZ+2}
 stz dp:{VX}
 stz dp:{VX+2}
 stz dp:{VZ}
 stz dp:{VZ+2}
ss2: ldx dp:{pp}
 lda abs:{KL},x
 inx
 inx
 stx dp:{pp}
 sta dp:{b_}
 and ##0xfffe
 tax
 lda abs:{WEG},x
 bit dp:{maske}
 bne ss3
 ldy dp:{gel}
 bne sy
 brl ss9
sy: sta dp:{w_}
 and ##15
 bne sya
 brl ss9
sya: stx dp:{i_}
 txa
 and ##511
 sta dp:{k_}
 ldy dp:{nh}
 lda dp:{w_}
 and ##1
 beq sy0
 ldx dp:{i_}
 lda abs:{BF+-2},x
 and ##512
 beq sy0
 txa
 clc
 adc ##32766
 sta abs:{HI},y
 lda dp:{k_}
 clc
 adc ##65534
 sta abs:{HK},y
 tax
{summe(GX,'t_x')}
{summe(GZ,'t_z')}
{summe(XX,'t_xx')}
{summe(ZZ,'t_zz')}
{summe(XZ,'t_xz')}
 lda ##1
 sta abs:{HGE},y
 inc dp:{G}
 iny
 iny
sy0:
 lda dp:{w_}
 and ##2
 beq sy1
 ldx dp:{i_}
 lda abs:{BF+0},x
 and ##512
 beq sy1
 txa
 clc
 adc ##32768
 sta abs:{HI},y
 lda dp:{k_}
 clc
 adc ##2
 sta abs:{HK},y
 tax
{summe(GX,'t_x')}
{summe(GZ,'t_z')}
{summe(XX,'t_xx')}
{summe(ZZ,'t_zz')}
{summe(XZ,'t_xz')}
 lda ##1
 sta abs:{HGE},y
 inc dp:{G}
 iny
 iny
sy1:
 lda dp:{w_}
 and ##4
 beq sy2
 ldx dp:{i_}
 lda abs:{BF+-32},x
 and ##2048
 beq sy2
 txa
 clc
 adc ##32737
 sta abs:{HI},y
 lda dp:{k_}
 clc
 adc ##65504
 sta abs:{HK},y
 tax
{summe(GX,'t_x')}
{summe(GZ,'t_z')}
{summe(XX,'t_xx')}
{summe(ZZ,'t_zz')}
{summe(XZ,'t_xz')}
 lda ##1
 sta abs:{HGE},y
 inc dp:{G}
 iny
 iny
sy2:
 lda dp:{w_}
 and ##8
 beq sy3
 ldx dp:{i_}
 lda abs:{BF+0},x
 and ##2048
 beq sy3
 txa
 clc
 adc ##32769
 sta abs:{HI},y
 lda dp:{k_}
 clc
 adc ##32
 sta abs:{HK},y
 tax
{summe(GX,'t_x')}
{summe(GZ,'t_z')}
{summe(XX,'t_xx')}
{summe(ZZ,'t_zz')}
{summe(XZ,'t_xz')}
 lda ##1
 sta abs:{HGE},y
 inc dp:{G}
 iny
 iny
sy3:
 cpy dp:{nh}
 bne syb
 brl ss9
syb: sty dp:{nh}
 ldx dp:{k_}
 lda abs:{MX},x
{add_s(RX)}
 lda abs:{MZ},x
{add_s(RZ)}
 stz abs:{MX},x
 stz abs:{MZ},x
 brl ss9
ss3: sta dp:{w_}
 lda abs:{BF},x
 and ##0x2000
 ora dp:{oben}
 bne ss4
 inc dp:{risse}
ss4: ldy dp:{nh}
 txa
 sta abs:{HI},y
 and ##511
 sta abs:{HK},y
 tax
 lda abs:{FK},x
 sta dp:{ff}
 clc
 adc dp:{W}
 sta dp:{W}
 lda dp:{ff}
{viertel()}
 sta dp:{v_}
 beq ss5
 clc
 adc dp:{W1}
 sta dp:{W1}
 lda dp:{ff}
 sec
 sbc dp:{v_}
 sta abs:{FK},x
 lda dp:{v_}
 sta long:0x2251
 lda long:t_x,x
 sta long:0x2253
 nop
{acc(VX)}
 lda dp:{v_}
 sta long:0x2251
 lda long:t_z,x
 sta long:0x2253
 nop
{acc(VZ)}
ss5: lda abs:{MX},x
 beq ss6
{add_s(RX)}
ss6: lda abs:{MZ},x
 beq ss7
{add_s(RZ)}
ss7: lda dp:{w_}
 and ##64
 beq ss8
{summe(GX,'t_gx4')}
{summe(GZ,'t_gz4')}
{summe(XX,'t_xx4')}
{summe(ZZ,'t_zz4')}
{summe(XZ,'t_xz4')}
 lda ##4
 bra ssg
ss8:
{summe(GX,'t_x')}
{summe(GZ,'t_z')}
{summe(XX,'t_xx')}
{summe(ZZ,'t_zz')}
{summe(XZ,'t_xz')}
 lda ##1
ssg: sta abs:{HGE},y
 clc
 adc dp:{G}
 sta dp:{G}
 iny
 iny
 sty dp:{nh}
ss9: lda dp:{b_}
 lsr a
 bcs ssf
 brl ss2
ssf: lda dp:{nh}
 bne ssh
 brl ss0
ssh: cmp ##2
 bne ssv
 lda abs:{HI}
 bmi ssv
 ldx dp:{oben}
 bne ssv
; ein einziger Halt: traegt alles selbst
 stz dp:{kipp}
 sta dp:{mi}
 and ##511
 tax
 lda dp:{W}
 sta abs:{FK},x
 sta dp:{ff}
 lda abs:{MZ},x
 tay
 lda abs:{MX},x
 tyx
 jsr .kbank beide
 sta dp:{m_}
 jsr .kbank lagerfuge
 brl ss0
; mehrere Halte
ssv: asl dp:{RX}
 rol dp:{RX+2}
 asl dp:{RZ}
 rol dp:{RZ+2}
 lda dp:{RX}
 clc
 adc dp:{VX}
 sta dp:{EX}
 lda dp:{RX+2}
 adc dp:{VX+2}
 sta dp:{EX+2}
 lda dp:{RZ}
 clc
 adc dp:{VZ}
 sta dp:{EZ}
 lda dp:{RZ+2}
 adc dp:{VZ+2}
 sta dp:{EZ+2}
 stz dp:{runde}
 stz dp:{bx}
 stz dp:{bz}
 stz dp:{kipp}
 stz dp:{aq}
sr0: lda dp:{G}
 bne sr1
 brl srz
sr1: lda dp:{GX}
 jsr .kbank mitte
 sta dp:{cx}
 lda dp:{GZ}
 jsr .kbank mitte
 sta dp:{cz}
 lda dp:{W1}
 asl a
 ldx dp:{G}
 jsr .kbank sdiv
 asl a
 sta dp:{aq}
 lda dp:{runde}
 bne sr2
 lda dp:{lauf}
 eor ##1
 and dp:{gel}
 ora dp:{oben}
 bne sr2
 jsr .kbank kippt
 sta dp:{kipp}
sr2: jsr .kbank loese
 lda dp:{risse}
 beq srz
 lda dp:{runde}
 cmp ##5
 beq srz
; gerissene Fugen, die Zug bekaemen, fallen aus
 stz dp:{nn}
 ldy ##0
sq1: lda abs:{HGE},y
 beq sq8
 ldx abs:{HI},y
 bmi sq8
 lda abs:{BF},x
 and ##0x2000
 bne sq8
 ldx abs:{HK},y
{dreh()}
 sta dp:{v_}
 lda abs:{HGE},y
 cmp ##1
 bne sq2
 lda dp:{v_}
{viertel()}
 sta dp:{v_}
sq2: lda abs:{FK},x
 sta dp:{ff}
 clc
 adc dp:{v_}
 bmi sq3
sq8: iny
 iny
 cpy dp:{nh}
 bcc sq1
 lda dp:{nn}
 beq srz
 inc dp:{runde}
 brl sr0
sq3: stz abs:{FK},x
 inc dp:{nn}
 lda dp:{ff}
 clc
 adc dp:{W1}
 sta dp:{W1}
 lda dp:{ff}
 sta long:0x2251
 lda long:t_x,x
 sta long:0x2253
 nop
{acc(EX)}
 lda dp:{ff}
 sta long:0x2251
 lda long:t_z,x
 sta long:0x2253
 nop
{acc(EZ)}
 lda abs:{HGE},y
 cmp ##1
 beq sq4
{summe(GX,'t_gx4','sbc')}
{summe(GZ,'t_gz4','sbc')}
{summe(XX,'t_xx4','sbc')}
{summe(ZZ,'t_zz4','sbc')}
{summe(XZ,'t_xz4','sbc')}
 lda dp:{G}
 sec
 sbc ##4
 bra sq5
sq4:
{summe(GX,'t_x','sbc')}
{summe(GZ,'t_z','sbc')}
{summe(XX,'t_xx','sbc')}
{summe(ZZ,'t_zz','sbc')}
{summe(XZ,'t_xz','sbc')}
 lda dp:{G}
 dec a
sq5: sta dp:{G}
 lda ##0
 sta abs:{HGE},y
 brl sq8
srz: lda dp:{bx}
 jsr .kbank teil
 sta dp:{nx4}
{viertel()}
 sta dp:{nx1}
 lda dp:{bz}
 jsr .kbank teil
 sta dp:{nz4}
{viertel()}
 sta dp:{nz1}
 tax
 lda dp:{nx1}
 jsr .kbank beide
 sta dp:{m1}
 ldx dp:{nz4}
 lda dp:{nx4}
 jsr .kbank beide
 sta dp:{m4}
 stz dp:{runde}
; Endlasten und Pruefung der Fugen
su1: ldy dp:{runde}
 ldx abs:{HK},y
 lda abs:{HI},y
 sta dp:{mi}
 bpl su0
 brl sg1
su0:
 lda abs:{HGE},y
 bne su2
 stz abs:{MX},x
 stz abs:{MZ},x
 stz dp:{m_}
 lda ##0
 bra su5
su2: cmp ##1
 beq su3
 lda dp:{nx4}
 sta abs:{MX},x
 lda dp:{nz4}
 sta abs:{MZ},x
 lda dp:{m4}
 sta dp:{m_}
{dreh()}
 bra su5
su3: lda dp:{nx1}
 sta abs:{MX},x
 lda dp:{nz1}
 sta abs:{MZ},x
 lda dp:{m1}
 sta dp:{m_}
{dreh()}
{viertel()}
su5: clc
 adc abs:{FK},x
 ldy dp:{oben}
 bne so1
 cmp ##0
 bpl su6
 ldy dp:{mi}
 sta dp:{ff}
 lda abs:{BF},y
 and ##0x2000
 beq su7
 lda dp:{ff}
 bra su6
su7: lda ##0
su6: sta abs:{FK},x
 sta dp:{ff}
 jsr .kbank lagerfuge
 ldy dp:{runde}
 iny
 iny
 sty dp:{runde}
 cpy dp:{nh}
 bcs su9
 brl su1
su9: brl ss0
; Haengendes: Zug pruefen, Last an die Zelle darueber
so1: sta dp:{v_}
 stz abs:{FK},x
 stz abs:{MX},x
 stz abs:{MZ},x
 ldx dp:{mi}
 stx dp:{mo}
 lda abs:{BF},x
 and ##7
 asl a
 asl a
 asl a
 sta dp:{t_}
 lda abs:{BF+512},x
 and ##7
 ora dp:{t_}
 asl a
 tay
 lda abs:{T_ART},y
 asl a
 sta dp:{t_}
 tay
 txa
 clc
 adc ##512
 sta dp:{mi}
 tax
 lda dp:{v_}
 clc
 adc abs:{HG},x
 sta abs:{HG},x
 lda dp:{v_}
{absw()}
 ldx abs:{K_ZUG},y
 jsr .kbank quot
 sta dp:{h_}
 ldy dp:{t_}
 ldx abs:{K_MOM},y
 lda dp:{m_}
 jsr .kbank quot
 clc
 adc dp:{h_}
 jsr .kbank mass
 ldy dp:{runde}
 iny
 iny
 sty dp:{runde}
 cpy dp:{nh}
 bcs so2
 brl su1
so2: brl ss0
; Gelenk zur Seite: Querkraft pruefen, Ausgleich an den Nachbarn
sg1:
{dreh()}
{viertel()}
 sta dp:{v_}
 clc
 adc abs:{FK},x
 sta abs:{FK},x
 lda dp:{mi}
 and ##1
 sta dp:{mfl}
 stz dp:{mfh}
 bne sg2
 lda dp:{mi}
 and ##0x7ffe
 sta dp:{mi}
 inc a
 inc a
 sta dp:{mo}
 lda dp:{mi}
 and ##511
 tax
 lda abs:{SV[0]},x
 bra sg3
sg2: lda dp:{mi}
 and ##0x7ffe
 sta dp:{mi}
 clc
 adc ##32
 sta dp:{mo}
 lda dp:{mi}
 and ##511
 tax
 lda abs:{SV[1]},x
sg3: clc
 adc dp:{v_}
{absw()}
 sta dp:{v_}
 ldx dp:{mi}
 lda abs:{BF},x
 and ##7
 asl a
 asl a
 asl a
 sta dp:{t_}
 ldx dp:{mo}
 lda abs:{BF},x
 and ##7
 ora dp:{t_}
 asl a
 tax
 lda abs:{T_ART},x
 asl a
 tay
 ldx abs:{K_SCHUB},y
 lda dp:{v_}
 jsr .kbank quot
 jsr .kbank mass
 stz dp:{mfl}
 lda ##0x8000
 sta dp:{mfh}
 ldy dp:{runde}
 iny
 iny
 sty dp:{runde}
 cpy dp:{nh}
 bcs sg4
 brl su1
sg4: brl ss0

mitte: tay
{absw()}
 cmp ##2048
 bcs mt1
 tya
 asl a
 asl a
 asl a
 asl a
 ldx dp:{G}
 jmp .kbank sdiv
mt1: tya
 asl a
 asl a
 asl a
 ldx dp:{G}
 jsr .kbank sdiv
 asl a
 rts
teil: tay
{absw()}
 sta long:0x2251
 lda ##684
 sta long:0x2253
 cpy ##0
 bmi te1
 lda long:0x2308
 rts
te1: lda ##0
 sec
 sbc long:0x2308
 rts

; Fuge unter mi pruefen: ff Normalkraft, m_ Moment, kipp
lagerfuge: ldx dp:{mi}
 lda abs:{BF},x
 sta dp:{w_}
 cpx ##1024
 bcc la1
 and ##7
 asl a
 asl a
 asl a
 sta dp:{t_}
 lda abs:{BF-512},x
 and ##7
 ora dp:{t_}
 asl a
 tay
 txa
 sec
 sbc ##512
 sta dp:{mo}
 lda abs:{T_ART},y
 asl a
 bra la2
la1: stz dp:{mo}
 lda ##12
la2: sta dp:{t_}
 tay
 lda dp:{ff}
 bmi laz
 lda dp:{m_}
 beq la4
 cmp ##5461
 bcs la3
 asl a
 sta dp:{h_}
 asl a
 clc
 adc dp:{h_}
 clc
 adc dp:{ff}
 bpl la5
la3: lda ##0x7fff
 bra la5
la4: ldx abs:{K_DRUCK},y
 lda dp:{ff}
 jsr .kbank quot
 bra la9
la5: ldx abs:{K_DRUCK},y
 jsr .kbank quot
 sta dp:{h_}
 lda dp:{ff}
 lsr a
 pha
 lda dp:{w_}
 and ##0x2000
 beq la6
 pla
 lsr a
 lsr a
 sta dp:{nn}
 lsr a
 lsr a
 clc
 adc dp:{nn}
 ldy dp:{t_}
 clc
 adc abs:{T_MOM},y
 bra la7
la6: pla
 clc
 adc ##8
la7: tax
 lda dp:{m_}
 jsr .kbank anteil
 cmp dp:{h_}
 bcs la9
 lda dp:{h_}
la9: cmp dp:{kipp}
 bcs laa
 lda dp:{kipp}
laa: jmp .kbank mass
laz: lda dp:{w_}
 and ##0x2000
 bne lab
 lda ##0
 bra la9
lab: lda ##0
 sec
 sbc dp:{ff}
 ldx abs:{K_ZUG},y
 jsr .kbank quot
 sta dp:{h_}
 lda dp:{m_}
 beq lac
 ldy dp:{t_}
 ldx abs:{K_MOM},y
 jsr .kbank quot
 clc
 adc dp:{h_}
 bra la9
lac: lda dp:{h_}
 bra la9
''')
def skal(ziel, feld):                           # dp ziel = x*dx + z*dz der Saeule X (kleine Zahlen, 16 Bit)
    return f''' lda dp:{dx}
 sta long:0x2251
 lda long:t_x,x
 sta long:0x2253
 nop
 lda long:0x2306
 sta dp:{ziel}
 lda dp:{dz}
 sta long:0x2251
 lda long:t_z,x
 sta long:0x2253
 nop
 lda long:0x2306
 clc
 adc dp:{ziel}'''
def eab(z, quelle, c):                          # z = quelle - W1 * c / 16
    return f''' lda dp:{W1}
 sta long:0x2251
 lda dp:{c}
 sta long:0x2253
 nop
 lda long:0x2306
 sta dp:{T1}
 lda long:0x2308
 sta dp:{T1+2}
{asr4(T1)}
 lda dp:{quelle}
 sec
 sbc dp:{T1}
 sta dp:{z}
 lda dp:{quelle+2}
 sbc dp:{T1+2}
 sta dp:{z+2}'''
def viertel32(z, a, plus_):                     # z = a / 4 (zur Null) + plus_
    x, y = L(), L(); sh = f' lsr dp:{z+2}\n ror dp:{z}\n' * 2
    return f''' lda dp:{a}
 sta dp:{z}
 lda dp:{a+2}
 sta dp:{z+2}
 bmi {x}
{sh} bra {y}
{x}:
{neg32(z)}
{sh}{neg32(z)}
{y}: lda dp:{z}
 clc
 adc dp:{plus_}
 sta dp:{z}
 lda dp:{z+2}
 adc dp:{plus_+2}
 sta dp:{z+2}'''
def richt(z, e):                                # z = e gerundet >> l (l in x_, Rundung b in T0), Betrag in NA/NB
    a, b = L(), L()
    return f''' lda dp:{NA if e == XXL else NB}
 clc
 adc dp:{T0}
 sta dp:{T1}
 lda dp:{(NA if e == XXL else NB)+2}
 adc dp:{T0+2}
 sta dp:{T1+2}
 ldy dp:{x_}
 beq {b}
{a}: lsr dp:{T1+2}
 ror dp:{T1}
 dey
 bne {a}
{b}: lda dp:{T1}
 ldy dp:{e+2}
 bpl {b}x
 {neg()}
{b}x: sta dp:{z}'''
E(f'''
kippt: lda dp:{W1}
 beq kn0
 bpl kp0
kn0: lda ##0
 rts
kp0:
{viertel32(DET, RX, VX)}
{viertel32(XZL, RZ, VZ)}
{eab(XXL, DET, cx)}
{eab(ZZL, XZL, cz)}
 lda dp:{XXL}
 sta dp:{NA}
 lda dp:{XXL+2}
 sta dp:{NA+2}
 bpl kp1
{neg32(NA)}
kp1: lda dp:{ZZL}
 sta dp:{NB}
 lda dp:{ZZL+2}
 sta dp:{NB+2}
 bpl kp2
{neg32(NB)}
kp2: lda dp:{W1}
 lsr a
 lsr a
 lsr a
 sta dp:{T0}
 lda dp:{W1}
 sec
 sbc dp:{T0}
 sta dp:{T0}
 lda dp:{NA}
 clc
 adc dp:{NB}
 tax
 lda dp:{NA+2}
 adc dp:{NB+2}
 bne kp3
 cpx dp:{T0}
 beq kn0
 bcc kn0
kp3: lda dp:{NA}
 cmp dp:{NB}
 lda dp:{NA+2}
 sbc dp:{NB+2}
 bcs kp4
 lda dp:{NB}
 sta dp:{T1}
 lda dp:{NB+2}
 bra kp5
kp4: lda dp:{NA}
 sta dp:{T1}
 lda dp:{NA+2}
kp5: sta dp:{T1+2}
 stz dp:{x_}
 stz dp:{T0}
 stz dp:{T0+2}
kp6: lda dp:{T1+2}
 bne kp7
 lda dp:{T1}
 cmp ##32
 bcc kp8
kp7: lsr dp:{T1+2}
 ror dp:{T1}
 inc dp:{x_}
 lda dp:{T0}
 ora dp:{T0+2}
 bne kpa
 inc dp:{T0}
 bra kp6
kpa: asl dp:{T0}
 rol dp:{T0+2}
 bra kp6
kp8:
{richt(dx, XXL)}
{richt(dz, ZZL)}
 lda ##{(-32000) & 0xffff}
 sta dp:{h_}
 ldy ##0
kq1: ldx abs:{HK},y
{skal(v_, 0)}
 sec
 sbc dp:{h_}
 bmi kq2
 clc
 adc dp:{h_}
 sta dp:{h_}
kq2: iny
 iny
 cpy dp:{nh}
 bcc kq1
 lda dp:{dx}
{absw()}
 sta dp:{v_}
 lda dp:{dz}
{absw()}
 cmp dp:{v_}
 bcs kq3
 lda dp:{v_}
kq3: sta dp:{v_}
 lsr a
 lsr a
 lsr a
 sta dp:{z_}
 lda dp:{v_}
 sec
 sbc dp:{z_}
 clc
 adc dp:{h_}
 sta dp:{h_}
{asr4(DET)}
{asr4(XZL)}
 lda dp:{W1}
 sta long:0x2251
 lda dp:{h_}
 sta long:0x2253
 nop
 lda long:0x2306
 sta dp:{T1}
 lda long:0x2308
 sta dp:{T1+2}
{asr4(T1)}
 lda dp:{DET}
 sta long:0x2251
 lda dp:{dx}
 sta long:0x2253
 nop
 lda long:0x2306
 sta dp:{T0}
 lda long:0x2308
 sta dp:{T0+2}
 lda dp:{XZL}
 sta long:0x2251
 lda dp:{dz}
 sta long:0x2253
 nop
{acc(T0)}
 lda dp:{T0}
 sec
 sbc dp:{T1}
 sta dp:{T0}
 lda dp:{T0+2}
 sbc dp:{T1+2}
 sta dp:{T0+2}
 bmi kq0
 ora dp:{T0}
 bne kq4
kq0: lda ##0
 rts
kq4: lsr dp:{T0+2}
 ror dp:{T0}
 stz dp:{z_}
 ldy ##0
kq5: ldx abs:{HI},y
 bmi kqf
 lda abs:{BF},x
 bit ##0x2000
 bne kq6
kqf: brl kq9
kq6: cpx ##1024
 bcc kq7
 and ##7
 asl a
 asl a
 asl a
 sta dp:{t_}
 lda abs:{BF-512},x
 and ##7
 ora dp:{t_}
 asl a
 stx dp:{t_}
 tax
 lda abs:{T_ART},x
 asl a
 ldx dp:{t_}
 bra kq8
kq7: lda ##12
kq8: sta dp:{t_}
 ldx abs:{HK},y
{skal(v_, 0)}
 sta dp:{v_}
 lda dp:{h_}
 sec
 sbc dp:{v_}
 sta long:0x2251
 ldx dp:{t_}
 lda abs:{T_ZUG},x
 lsr a
 lsr a
 lsr a
 sta long:0x2253
 nop
 lda long:0x2308
 sta dp:{T1+2}
 lda long:0x2306
 lsr dp:{T1+2}
 ror a
 lsr dp:{T1+2}
 ror a
 lsr dp:{T1+2}
 ror a
 lsr dp:{T1+2}
 ror a
 clc
 adc dp:{z_}
 bcc kqa
 lda ##0xffff
kqa: sta dp:{z_}
kq9: iny
 iny
 cpy dp:{nh}
 bcs kqb
 brl kq5
kqb: ldx dp:{z_}
 inx
 bne kqc
 dex
kqc: lda dp:{T0+2}
 beq kqd
 lda ##0xffff
 bra kqe
kqd: lda dp:{T0}
kqe: jmp .kbank anteil
''')
def mm(z, a, b, vz=None):                       # z (32) = a*b oder +=, -=
    s = f' lda dp:{a}\n sta long:0x2251\n lda dp:{b}\n sta long:0x2253\n nop\n'
    if vz: return s + acc(z, vz)
    return s + f' lda long:0x2306\n sta dp:{z}\n lda long:0x2308\n sta dp:{z+2}'
def quad(z, a, b, rund):                        # z (16) = (a*b + 8) >> 4 bzw. / 16 zur Null, Ergebnis unter 32768
    s = f' lda dp:{a}\n sta long:0x2251\n lda dp:{b}\n sta long:0x2253\n nop\n lda long:0x2306\n'
    if rund: return s + f' clc\n adc ##8\n lsr a\n lsr a\n lsr a\n lsr a\n sta dp:{z}'
    x, y = L(), L(); return s + f' bmi {x}\n lsr a\n lsr a\n lsr a\n lsr a\n bra {y}\n{x}: {neg()}\n lsr a\n lsr a\n lsr a\n lsr a\n {neg()}\n{y}: sta dp:{z}'
def mal16(z, a, vorz):                          # z (32) = a * 16
    x = L(); s = f' stz dp:{z+2}\n lda dp:{a}\n sta dp:{z}\n' + (f' bpl {x}\n dec dp:{z+2}\n{x}:' if vorz else '')
    return s + f' asl dp:{z}\n rol dp:{z+2}\n' * 4
def gleich5(z): return f' lda dp:{G}\n asl a\n asl a\n clc\n adc dp:{G}\n clc\n adc dp:{z}\n sta dp:{z}\n lda dp:{z+2}\n adc ##0\n sta dp:{z+2}'
def runden(z, vorz):                            # z >>= k (k in y_, Rundung in T0); vorz: Betrag
    a, b, c = L(), L(), L(); r = f' lda dp:{z}\n clc\n adc dp:{T0}\n sta dp:{z}\n lda dp:{z+2}\n adc dp:{T0+2}\n sta dp:{z+2}\n ldy dp:{y_}\n{a}: lsr dp:{z+2}\n ror dp:{z}\n dey\n bne {a}\n'
    if not vorz: return r
    return f' stz dp:{nn}\n lda dp:{z+2}\n bpl {b}\n inc dp:{nn}\n{neg32(z)}\n{b}:\n{r} lda dp:{nn}\n beq {c}\n{neg32(z)}\n{c}:'
E(f'''
; Gleichung der Scheibe: T0.. Kraftmoment um die Mitte, Steifigkeit in 1/16
loese:
{mal16(XXL, XX, False)}{mm(T1, GX, cx)}
 asl dp:{T1}
 rol dp:{T1+2}
 lda dp:{XXL}
 sec
 sbc dp:{T1}
 sta dp:{XXL}
 lda dp:{XXL+2}
 sbc dp:{T1+2}
 sta dp:{XXL+2}
{quad(h_, cx, cx, True)}
{mm(XXL, G, h_, 'adc')}
{gleich5(XXL)}
{mal16(ZZL, ZZ, False)}{mm(T1, GZ, cz)}
 asl dp:{T1}
 rol dp:{T1+2}
 lda dp:{ZZL}
 sec
 sbc dp:{T1}
 sta dp:{ZZL}
 lda dp:{ZZL+2}
 sbc dp:{T1+2}
 sta dp:{ZZL+2}
{quad(h_, cz, cz, True)}
{mm(ZZL, G, h_, 'adc')}
{gleich5(ZZL)}
{mal16(XZL, XZ, True)}{mm(XZL, GX, cz, 'sbc')}
{mm(XZL, GZ, cx, 'sbc')}
{quad(h_, cx, cz, False)}
{mm(XZL, G, h_, 'adc')}
{eab(NA, EX, cx)}
{eab(NB, EZ, cz)}
 lda dp:{XZL+2}
 beq lo1
 inc a
 bne lo3
 lda dp:{XZL}
 cmp ##{(-15) & 0xffff}
 bcs lo2
 bra lo3
lo1: lda dp:{XZL}
 cmp ##16
 bcs lo3
lo2: lda dp:{NB}
 pha
 lda dp:{NB+2}
 pha
 lda dp:{XXL}
 sta dp:{NB}
 lda dp:{XXL+2}
 sta dp:{NB+2}
 jsr .kbank quot64
 sta dp:{bx}
 pla
 sta dp:{NA+2}
 pla
 sta dp:{NA}
 lda dp:{ZZL}
 sta dp:{NB}
 lda dp:{ZZL+2}
 sta dp:{NB+2}
 jsr .kbank quot64
 sta dp:{bz}
 rts
lo3: brl lo4
; 1024 * NA / NB, hoechstens 12000 -> A
quot64: stz dp:{nn}
 lda dp:{NA+2}
 bpl qa1
 inc dp:{nn}
{neg32(NA)}
qa1: lda dp:{NA}
 ora dp:{NA+2}
 bne qa2
 rts
qa2: ldx ##10
qa3: lda dp:{NB+2}
 bne qa4
 lda dp:{NB}
 cmp ##256
 bcc qa5
qa4: lsr dp:{NB+2}
 ror dp:{NB}
 dex
 bra qa3
qa5: cmp ##128
 bcs qa6
 asl a
 inx
 bra qa5
qa6: sta dp:{NB}
qa7: lda dp:{NA+2}
 bne qa8
 lda dp:{NA}
 bpl qa9
qa8: lsr dp:{NA+2}
 ror dp:{NA}
 inx
 bra qa7
qa9: cmp ##16384
 bcs qaa
 asl a
 dex
 bra qa9
qaa: tay
 lda ##1
 sta long:0x2250
 tya
 sta long:0x2251
 lda dp:{NB}
 sta long:0x2253
 lda ##0
 sta long:0x2250
 lda long:0x2306
 cpx ##0x8000
 bcs qac
 cpx ##7
 bcs qag
 cpx ##0
 beq qae
qab: asl a
 dex
 bne qab
qae: cmp ##12001
 bcc qad
qag: lda ##12000
 bra qad
qac: cpx ##{(-15) & 0xffff}
 bcs qah
 lda ##0
 rts
qah: inx
 beq qaj
qai: lsr a
 inx
 bne qai
qaj: inc a
 lsr a
qad: ldy dp:{nn}
 beq qaf
 {neg()}
qaf: rts
; mit Kopplung: Zahlen auf 8 und 15 Bit bringen
lo4: stz dp:{y_}
 stz dp:{T0}
 stz dp:{T0+2}
 lda dp:{XXL}
 cmp dp:{ZZL}
 lda dp:{XXL+2}
 sbc dp:{ZZL+2}
 bcs lp1
 lda dp:{ZZL}
 sta dp:{T1}
 lda dp:{ZZL+2}
 bra lp2
lp1: lda dp:{XXL}
 sta dp:{T1}
 lda dp:{XXL+2}
lp2: sta dp:{T1+2}
lp3: lda dp:{T1+2}
 bne lp4
 lda dp:{T1}
 cmp ##256
 bcc lp6
lp4: lsr dp:{T1+2}
 ror dp:{T1}
 inc dp:{y_}
 lda dp:{T0}
 ora dp:{T0+2}
 bne lp5
 inc dp:{T0}
 bra lp3
lp5: asl dp:{T0}
 rol dp:{T0+2}
 bra lp3
lp6: lda dp:{y_}
 bne lp7
 brl lp8
lp7:
{runden(XXL, False)}
{runden(ZZL, False)}
{runden(XZL, True)}
lp8: lda dp:{XXL}
 bne lp9
 inc dp:{XXL}
lp9: lda dp:{ZZL}
 bne lpa
 inc dp:{ZZL}
lpa: stz dp:{v_}
 stz dp:{w_}
 lda dp:{NA+2}
 bpl lpb
 inc dp:{v_}
{neg32(NA)}
lpb: lda dp:{NB+2}
 bpl lpc
 inc dp:{w_}
{neg32(NB)}
lpc: ldx dp:{y_}
lpd: lda dp:{NA+2}
 ora dp:{NB+2}
 bne lpe
 lda dp:{NA}
 ora dp:{NB}
 bpl lpf
lpe: lsr dp:{NA+2}
 ror dp:{NA}
 lsr dp:{NB+2}
 ror dp:{NB}
 dex
 bra lpd
lpf: stx dp:{y_}
 lda dp:{v_}
 beq lpg
 lda ##0
 sec
 sbc dp:{NA}
 sta dp:{NA}
lpg: lda dp:{w_}
 beq lph
 lda ##0
 sec
 sbc dp:{NB}
 sta dp:{NB}
; y_ = k - l; Determinante
lph:
{mm(DET, XXL, ZZL)}
{mm(DET, XZL, XZL, 'sbc')}
 lda dp:{XXL}
 cmp dp:{ZZL}
 bcs lpi
 lda dp:{ZZL}
lpi: ldx dp:{DET+2}
 bmi lpj
 bne lpk
 cmp dp:{DET}
 bcc lpk
 beq lpk
lpj: sta dp:{DET}
 stz dp:{DET+2}
lpk:
{mm(T0, NA, ZZL)}
{mm(T0, NB, XZL, 'sbc')}
{mm(T1, NB, XXL)}
{mm(T1, NA, XZL, 'sbc')}
 ldx dp:{y_}
 beq lpn
 bmi lpm
lpl: asl dp:{DET}
 rol dp:{DET+2}
 dex
 bne lpl
 bra lpn
lpm: asl dp:{T0}
 rol dp:{T0+2}
 asl dp:{T1}
 rol dp:{T1+2}
 inx
 bne lpm
lpn: lda dp:{T0}
 sta dp:{NA}
 lda dp:{T0+2}
 sta dp:{NA+2}
 lda dp:{DET}
 sta dp:{NB}
 lda dp:{DET+2}
 sta dp:{NB+2}
 jsr .kbank quot64
 sta dp:{bx}
 lda dp:{T1}
 sta dp:{NA}
 lda dp:{T1+2}
 sta dp:{NA+2}
 lda dp:{DET}
 sta dp:{NB}
 lda dp:{DET+2}
 sta dp:{NB+2}
 jsr .kbank quot64
 sta dp:{bz}
 rts
''')

# ---- Wege in Bitreihen ----
# np: Schreibstelle in LI (Bytes), X = Reihe * 2
np, rm, rxm, rxp, rzm, rzp, rx, rw, mehr, e_, seit, ro, offen, bb = (v_, w_, x_, z_, h_, i_, k_, m_, b_, t_, y_, nn, runde, ff)
E(f'''
; Zellen der Reihe rx (Index*2) aus A mit festem Weg rw anhaengen
anh1: sta dp:{rm}
 lda dp:{rx}
 asl a
 asl a
 asl a
 asl a
 tax
 ldy dp:{np}
 lda dp:{rm}
 lsr a
 inx
 inx
aa1: lsr a
 bcc aa2
 sta dp:{rm}
 txa
 sta abs:{LI},y
 iny
 iny
 lda dp:{rw}
 sep #0x20
 sta abs:{WEG},x
 rep #0x20
 lda dp:{rm}
 beq aa3
aa2: inx
 inx
 bra aa1
aa3: sty dp:{np}
 rts
; ... mit Weg je nach Nachbarreihen
anh4: sta dp:{rm}
 lda dp:{rx}
 asl a
 asl a
 asl a
 asl a
 tax
 ldy dp:{np}
 lda ##2
 sta dp:{bb}
 lda dp:{rm}
 lsr a
 inx
 inx
ab1: lsr a
 bcc ab2
 sta dp:{rm}
 txa
 sta abs:{LI},y
 iny
 iny
 stz dp:{rw}
 lda dp:{bb}
 bit dp:{rxm}
 beq ab3
 inc dp:{rw}
ab3: bit dp:{rxp}
 beq ab4
 inc dp:{rw}
 inc dp:{rw}
ab4: bit dp:{rzm}
 beq ab5
 lda ##4
 tsb dp:{rw}
 lda dp:{bb}
ab5: bit dp:{rzp}
 beq ab6
 lda ##8
 tsb dp:{rw}
ab6: lda dp:{rw}
 sep #0x20
 sta abs:{WEG},x
 rep #0x20
 lda dp:{rm}
 beq ab7
ab2: inx
 inx
 asl dp:{bb}
 bra ab1
ab7: sty dp:{np}
 rts

; Front ausbreiten: ro Reihe z = 0 (*2), seit, np
br_a: stz dp:{e_}
; steht ueberhaupt noch etwas offen?
 ldx dp:{ro}
''')
for z in range(10): E(f' lda abs:{GE+2*z},x\n eor abs:{OCC+2*z},x\n bne bra')
E(f'''
 rts
bra: stz dp:{mehr}
 lda dp:{e_}
 cmp dp:{seit}
 bne brb
 ldx dp:{ro}
 ldy ##10
 lda ##16
 sta dp:{rw}
 ldx ##0                             ; Glas darunter traegt erst, wenn sonst nichts mehr geht (seit 254)
 lda dp:{seit}
 cmp ##254
 bne brk
 dex
brk: stx dp:{rxp}
 ldx dp:{ro}
brc: lda abs:{GE},x
 eor ##0xffff
 and abs:{OCC},x
 and abs:{JU},x
 and abs:{GE-32},x
 beq brd
 sta dp:{rzm}
 lda abs:{GLA-32},x
 eor ##0xffff
 ora dp:{rxp}
 and dp:{rzm}
 beq brd
 sta dp:{rzm}
 ora abs:{GE},x
 sta abs:{GE},x
 lda abs:{GLA},x
 eor ##0xffff
 and dp:{rzm}
 ora abs:{FR},x
 sta abs:{FR},x
 stx dp:{rx}
 phy
 lda dp:{rzm}
 jsr .kbank anh1
 ply
 ldx dp:{rx}
 inc dp:{mehr}
brd: inx
 inx
 dey
 bne brc
 lda dp:{rxp}
 and ##1
 clc
 adc ##254
 sta dp:{seit}
brb: ldx dp:{ro}
 lda ##10
 sta dp:{mi}
bre: stz abs:{FN},x
 lda abs:{GE},x
 eor ##0xffff
 and abs:{OCC},x
 beq brh
 sta dp:{mo}
 lda abs:{FR},x
 and abs:{JX},x
 asl a
 and dp:{mo}
 sta dp:{rxm}
 lda abs:{FR},x
 lsr a
 and abs:{JX},x
 and dp:{mo}
 sta dp:{rxp}
 lda abs:{FR-2},x
 and abs:{JZ-2},x
 and dp:{mo}
 sta dp:{rzm}
 lda abs:{FR+2},x
 and abs:{JZ},x
 and dp:{mo}
 sta dp:{rzp}
 ora dp:{rzm}
 ora dp:{rxm}
 ora dp:{rxp}
 beq brh
 sta abs:{FN},x
 stx dp:{rx}
 jsr .kbank anh4
 ldx dp:{rx}
 inc dp:{mehr}
brh: inx
 inx
 dec dp:{mi}
 bne bre
 ldx dp:{ro}
''')
for z in range(10):
    E(f' lda abs:{FN+2*z},x\n ora abs:{GE+2*z},x\n sta abs:{GE+2*z},x\n lda abs:{GLA+2*z},x\n eor ##0xffff\n and abs:{FN+2*z},x\n sta abs:{FR+2*z},x')
E(f'''
 inc dp:{e_}
 lda dp:{mehr}
 beq bri
 brl bra
bri: lda dp:{seit}
 cmp ##255
 beq brj
 sta dp:{e_}
 brl bra
brj: rts

; u16 breite(u16 n, u8 y, u8 seit)
breite: asl a
 sta dp:{np}
 lda dp:_Dp+2
 and ##255
 sta dp:{seit}
 lda dp:_Dp
 and ##255
 inc a
 asl a
 asl a
 asl a
 asl a
 inc a
 asl a
 sta dp:{ro}
 jsr .kbank br_a
 lda dp:{np}
 lsr a
 rtl

; u16 wege_a(void): alles, was von unten her steht; Rueckgabe: bleibt etwas uebrig?
wege_a: stz dp:{np}
 stz dp:{offen}
 lda ##34
 sta dp:{ro}
wa1: lda dp:{ro}
 sec
 sbc ##34
 lsr a
 lsr a
 lsr a
 lsr a
 tay
 lda dp:{np}
 lsr a
 sta abs:{S_LI},y
 lda ##0x50
 sta dp:{rw}
 ldx dp:{ro}
 lda ##10
 sta dp:{mi}
wa2: lda abs:{OCC},x
 and abs:{JU},x
 beq wa4
 cpx ##64
 bcc wa3
 sta dp:{mo}
 lda abs:{GLA-32},x
 eor ##0xffff
 ora abs:{GLA},x
 and abs:{FE-32},x
 and dp:{mo}
wa3: cmp ##0
wa4: sta abs:{FE},x
 sta abs:{GE},x
 beq wa5
 sta dp:{mo}
 lda abs:{GLA},x
 eor ##0xffff
 and dp:{mo}
 sta abs:{FR},x
 stx dp:{rx}
 lda dp:{mo}
 jsr .kbank anh1
 ldx dp:{rx}
 bra wa6
wa5: stz abs:{FR},x
wa6: inx
 inx
 dec dp:{mi}
 bne wa2
 lda ##3
 sta dp:{seit}
 jsr .kbank br_a
 ldx dp:{ro}
''')
for z in range(10): E(f' lda abs:{GE+2*z},x\n eor abs:{OCC+2*z},x\n tsb dp:{offen}')
E(f'''
 lda dp:{ro}
 clc
 adc ##32
 sta dp:{ro}
 cmp ##290
 bcs wa7
 brl wa1
wa7: lda dp:{np}
 lsr a
 sta abs:{S_LI+16}
 lda dp:{offen}
 rtl
''')

# ---- Scheiben suchen ----
def rein(bed, ofs, da, ge):
    a = L(); f = f' lda abs:{BF+bed},x\n and ##{(da|ge)<<8}\n cmp ##{da<<8}\n bne {a}'
    return f'''{f}
 lda abs:{WEG+ofs},x
 bit ##128
 bne {a}
 ora ##128
 sta abs:{WEG+ofs},x
 txa
 clc
 adc ##{ofs & 0xffff}
 sta abs:{KL},y
 iny
 iny
{a}:'''
E(f'''
scheiben_finden: and ##255
 asl a
 sta dp:{ro}
 tax
 lda abs:{S_LI},x
 asl a
 sta dp:{pp}
 lda abs:{S_LI+2},x
 asl a
 sta dp:{pe}
 sec
 sbc dp:{pp}
 lsr a
 sta abs:{S_KN},x
 lda long:mal200,x
 sta dp:{np}
 ldy dp:{pp}
 cpy dp:{pe}
 bcs sf3
sf1: ldx abs:{LI},y
 lda abs:{WEG},x
 and ##0xff7f
 sta abs:{WEG},x
 iny
 iny
 cpy dp:{pe}
 bcc sf1
sf2: ldy dp:{pp}
 cpy dp:{pe}
 bcc sf4
sf3: ldx dp:{ro}
 lda dp:{np}
 lsr a
 sta abs:{S_KE},x
 rtl
sf4: ldx abs:{LI},y
 iny
 iny
 sty dp:{pp}
 lda abs:{WEG},x
 bit ##128
 bne sf2
 ora ##128
 sta abs:{WEG},x
 ldy dp:{np}
 sty dp:{rx}
 txa
 sta abs:{KL},y
 iny
 iny
sf5: sty dp:{np}
 ldy dp:{rx}
 ldx abs:{KL},y
 iny
 iny
 sty dp:{rx}
 ldy dp:{np}
{rein(0, 2, 1, 2)}
{rein(-2, -2, 1, 2)}
{rein(0, 32, 4, 8)}
{rein(-32, -32, 4, 8)}
 cpy dp:{rx}
 beq sf6
 brl sf5
sf6: sty dp:{np}
 lda abs:{KL-2},y
 inc a
 sta abs:{KL-2},y
 brl sf2

; u16 werte_a(u16 n): LAST = NEU, NEU = 0; Zellen, die 96 ueberschreiten, stehen danach in STL; Rueckgabe Anzahl
werte_a: asl a
 sta dp:{pe}
 stz dp:{np}
 ldy ##0
 bra wea
we1: ldx abs:{LI},y
 lda abs:{LN},x
 xba
 and ##255
 cmp ##96
 bcs we3
we2: sta abs:{LN},x
 iny
 iny
wea: cpy dp:{pe}
 bcc we1
 lda dp:{np}
 lsr a
 rtl
we3: sta dp:{rx}
 lda abs:{LN},x
 and ##255
 cmp ##96
 lda dp:{rx}
 bcs we2
 phx
 txa
 ldx dp:{np}
 sta abs:{STL},x
 inx
 inx
 stx dp:{np}
 plx
 lda dp:{rx}
 bra we2
''')
# ---- Tabellen je Saeule ----
def tab(n, f): E(f'{n}: .word ' + ','.join(str(f(k) & 0xffff) for k in range(256) ))
E(' .section cfar, rodata')
X = lambda k: (k * 2 % 32) - 11 if 1 <= k * 2 % 32 // 2 <= 10 else 0
Z = lambda k: (k * 2 // 32 * 2) - 11
for n, f in dict(t_x=X, t_z=Z, t_x16=lambda k: 16 * X(k), t_z16=lambda k: 16 * Z(k), t_gx4=lambda k: 4 * X(k), t_gz4=lambda k: 4 * Z(k), t_xx=lambda k: X(k) ** 2, t_zz=lambda k: Z(k) ** 2, t_xz=lambda k: X(k) * Z(k), t_xx4=lambda k: 4 * X(k) ** 2, t_zz4=lambda k: 4 * Z(k) ** 2, t_xz4=lambda k: 4 * X(k) * Z(k)).items(): tab(n, f)
E('zahl4: .word ' + ','.join(str({0: 0, 1: 0, 2: 2, 3: 4, 4: 6}[bin(k).count('1')]) for k in range(16)))
E('mal200: .word ' + ','.join(str(k * 200) for k in range(8)))

# Weite Spruenge: Assembler probieren lassen, zu kurze Verzweigungen umkehren und mit brl springen
import re, subprocess
aus = sys.argv[1]; AS = sys.argv[2:]; z = [l for l in o if l.strip()]; UM = dict(beq='bne', bne='beq', bcc='bcs', bcs='bcc', bmi='bpl', bpl='bmi', bvc='bvs', bvs='bvc')
while True:
    open(aus, 'w').write('\n'.join(z) + '\n')
    if not AS: break
    r = subprocess.run(AS + [aus], capture_output=True, text=True); f = [int(m) for m in re.findall(r':(\d+): value -?\d+ is out of range', r.stdout + r.stderr)]
    if not f:
        if r.returncode: sys.exit(r.stdout + r.stderr)
        break
    for n in sorted(set(f), reverse=True):
        m = re.match(r'(\w+:)?\s*(b\w\w)\s+(\S+)$', z[n - 1]); marke, b, ziel_ = m.groups(); marke = marke or ''
        if b == 'bra': z[n - 1] = f'{marke} brl {ziel_}'
        else: l = L(); z[n - 1:n] = [f'{marke} {UM[b]} {l}', f' brl {ziel_}', f'{l}:']
