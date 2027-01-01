"""Blockbilder des kippenden Stuecks als Programme: je Richtung (4) 16 Plaetze (siehe arten.py), 32 Winkel, 2 Verschiebungen. baue(ZIELORDNER, Adresse des Pixelfelds)
Gezeichnet wird mit den Vorgabefarben und auf 15 Sprite-Farben abgebildet; je Level bekommen dieselben Nummern andere Farben (tafeln.farben).
Rechnet lange (2 x 4.096 Bilder), deshalb liegt das Ergebnis mit Pruefzahl im Zielordner."""
import hashlib, math, os, struct, sys
from arten import *
from welt import PAL, OBEN, LINKS, misch, heller, dunkler, rnd
from stil import basis as b
# Die 15 Sprite-Farben (tafeln.farben fuellt sie je Level): 1 A Schatten dunkel, 2 bis 4 A Sonne, 5 B hell, 6 7 B, 8 B Schatten, 9 C Schatten, 10 A Schatten hell, 11 bis 13 C Sonne, 14 dunkel, 15 hell
SONNE_ZU = (0, 1,2,3,4,4, 6,6,7,5, 11,11,12,13, 14,15); SCHATTEN_ZU = (0, 1,1,10,10,10, 8,8,6,6, 14,1,9,9, 14,13)      # Farbnummer der Kachel -> Sprite-Farbe
def lichtstufe(n): l = -.41 * n[0] + .41 * n[1] + .82 * n[2]; return 3 if l > .86 else 2 if l > .30 else 1 if l > .02 else 0
FARBE = {(c, st): SONNE_ZU[heller(c)] if st == 3 else SONNE_ZU[c] if st == 2 else SCHATTEN_ZU[c] for c in range(1, 16) for st in range(4)}
def dreh(achse, phi):
    c, s = math.cos(phi), math.sin(phi); return [[c, 0, s], [0, 1, 0], [-s, 0, c]] if achse == 0 else [[1, 0, 0], [0, c, s], [0, -s, c]]     # kippt nach +x / +d
def proj(v): return 8 * (v[0] - v[1]), 4 * (v[0] + v[1]) - 8 * v[2]
def stoffbild(m, oben, u, v):
    """Farbnummer (Palette 1) auf einer Wuerfelseite"""
    if m == ST_ZIEGEL: return b.t(b.A, 2 - (rnd(u, v) < 50)) if oben else b.ziegel(b.A, u, v, 1)
    if m == ST_LATTE: return b.bretter(b.A, u, v, 0)
    if m == ST_BRETT: return b.bretter(b.B, u, v, 0)
    if m == ST_FENSTER: return 12 if oben else b.fenster(13, 14, 3, u, v, blink=11)
    if m == ST_BAHN: return (-14 if rnd(u, v, 7) < 110 else -11) if oben else 13 if v < 2 else b.beton(b.C, u, v)      # Fahrbahn: oben dunkel. Negativ = gleich die Sprite-Farbe
    if m == ST_STEIN: return b.beton(b.C, u, v)
    if m == ST_PUTZ: return b.putz(b.A, u, v, 0, 2)
    return b.pfannen(b.B, u / 8, v / 8)
def wuerfel(m, achse, phi, gr=1.0):
    R = dreh(achse, phi); aus = {}; ax = [(R[0][i], R[1][i], R[2][i]) for i in range(3)]
    for f in range(6):
        i = f // 2; sg = 1 - 2 * (f & 1)
        if sg * sum(ax[i]) <= 1e-6: continue
        n = tuple(sg * q for q in ax[i]); j, k = [q for q in range(3) if q != i]; pj, pk, pn = proj(ax[j]), proj(ax[k]), proj(n); det = pj[0] * pk[1] - pj[1] * pk[0]
        if abs(det) < 1: continue
        st = lichtstufe(n)
        for py in range(-16, 16):
            for px in range(-16, 16):
                X = (px + .5) / gr - pn[0] / 2; Y = (py + .5) / gr - pn[1] / 2; a = (X * pk[1] - Y * pk[0]) / det; e = (pj[0] * Y - pj[1] * X) / det
                if -.5 <= a < .5 and -.5 <= e < .5:
                    u, v = int((a + .5) * 8), int((e + .5) * 8); v = 7 - v if i != 2 else v; c = stoffbild(m, i == 2, u, v)
                    if (u in (0, 7) or v in (0, 7)) and m == ST_ZIEGEL and rnd(u, v, f) < 60: c = dunkler(c)
                    aus[px, py] = -c if c < 0 else FARBE[c, st]
    return aus
W2 = 2 ** -.5
SCHRAEGE = {0: (0, W2, W2), 2: (W2, 0, W2), 4: (0, -W2, W2), 6: (-W2, 0, W2)}      # Normale der Dachflaeche; Ecken haben zwei
def keil(lage, achse, phi):
    """halber Wuerfel unter der Dachflaeche; Ecke: unter beiden Flaechen"""
    R = dreh(achse, phi); aus = {}; fl = [(SCHRAEGE[lage & 6], 0.)] + ([(SCHRAEGE[(lage + 1) & 6], 0.)] if lage & 1 else [])
    fl += [((1, 0, 0), .5), ((-1, 0, 0), .5), ((0, 1, 0), .5), ((0, -1, 0), .5), ((0, 0, -1), .5)]
    welt = [tuple(sum(R[r][k] * n[k] for k in range(3)) for r in range(3)) for n, _ in fl]
    for py in range(-16, 16):
        for px in range(-16, 16):
            p = (((px + .5) / 8 + (py + .5) / 4) / 2, ((py + .5) / 4 - (px + .5) / 8) / 2, 0.); hi, lo, wo = 9., -9., -1
            for i, n in enumerate(welt):
                s = sum(n); e = fl[i][1] - n[0] * p[0] - n[1] * p[1]
                if s > 1e-6:
                    if e / s < hi: hi, wo = e / s, i
                elif s < -1e-6: lo = max(lo, e / s)
                elif e < 0: hi = -9.
            if hi <= lo or wo < 0: continue
            q = [p[0] + hi, p[1] + hi, hi]; k = [sum(R[r][i] * q[r] for r in range(3)) for i in range(3)]; n = fl[wo][0]
            if fl[wo][1] == 0: a, g = (k[0], .5 - k[2]) if n[0] == 0 else (k[1], .5 - k[2]); c = b.pfannen(b.B, (a + .5) % 1, min(.999, max(0, g)))
            else: c = 7
            aus[px, py] = FARBE[c, lichtstufe(welt[wo])]
    return aus
def uebersetze(sp, sch, bmp):
    zeil = {}
    for (px, py), c in sp.items(): q = px + 16 + sch; zeil.setdefault(py + 16, {}).setdefault(q >> 1, [0, 0])[q & 1] = c
    o = bytearray(); alt = None
    for r in sorted(zeil):
        z = zeil[r]; i = min(z)
        while i <= max(z):
            q = z.get(i, [0, 0]) + z.get(i + 1, [0, 0]); wert = sum(v << 4 * n for n, v in enumerate(q)); mask = sum(15 << 4 * n for n, v in enumerate(q) if not v); ad = struct.pack('<H', bmp - 2048 + r * 64 + i)
            if mask == 0:
                if wert != alt: o += b'\xa9' + struct.pack('<H', wert)
                o += b'\x9d' + ad; alt = wert
            elif mask != 65535: o += b'\xbd' + ad + b'\x29' + struct.pack('<H', mask) + b'\x09' + struct.pack('<H', wert) + b'\x9d' + ad; alt = None
            i += 2
    return bytes(o) + b'\x6b'
# 1.06: etwas groesser als der Platz, sonst blitzen in den Fugen des kippenden Stuecks helle Oberseiten durch
RICHTUNGEN = ((0, 1), (1, 1), (0, -1), (1, -1))
def satz(a):
    ri, m, bmp = a; achse, vz = RICHTUNGEN[ri]; aus = []
    for wi in range(32):
        phi = vz * wi * math.pi / 64; sp = wuerfel(m, achse, phi, 1.06) if m < ST_KEIL else keil(m - ST_KEIL, achse, phi); aus += [uebersetze(sp, s, bmp) for s in (0, 1)]
    return aus
def baue(ziel, bmp, baenke):
    """-> Zahl der Baenke. Schreibt stempel0.bin ... und stempeltab.bin"""
    hier = os.path.dirname(os.path.abspath(__file__)); pz = hashlib.sha256(repr((bmp, baenke)).encode() + b''.join(open(os.path.join(hier, n), 'rb').read() for n in ('stempel.py', 'arten.py', 'welt.py', 'stil/basis.py'))).hexdigest(); mark = os.path.join(ziel, 'stempel_pruefzahl.txt')
    if os.path.exists(mark) and open(mark).read().split()[0] == pz: return int(open(mark).read().split()[1])
    from multiprocessing import Pool
    with Pool(int(os.environ.get('BL_KERNE', 4))) as p: alle = p.map(satz, [(r, m, bmp) for r in range(4) for m in range(16)], 1)
    code, tab, da = [bytearray(1)], [], {}                      # Byte 0 bleibt frei: RTL zaehlt nur 16 Bit hoch
    for c in (c for s in alle for c in s):
        if c not in da:
            if len(code[-1]) + len(c) > 65536: code.append(bytearray(1))
            da[c] = baenke[len(code) - 1] << 16 | len(code[-1]); code[-1] += c
        tab.append(da[c] - 1)
    for i, c in enumerate(code): open(os.path.join(ziel, f'stempel{i}.bin'), 'wb').write(c)
    open(os.path.join(ziel, 'stempeltab.bin'), 'wb').write(struct.pack(f'<{len(tab)}I', *tab)); s = sum(map(len, code)); open(mark, 'w').write(f'{pz} {len(code)}')
    print(f'Stempel: {len(tab)} Fassungen, {len(da)} verschieden, {s} Byte, im Mittel {s / len(da):.0f}, {len(code)} von {len(baenke)} Baenken'); return len(code)
if __name__ == '__main__': baue(sys.argv[1], int(sys.argv[2]), tuple(int(b) for b in sys.argv[3:]))
