"""Musik von Bruchlast: Instrumente (gerechnet) und Noten. Eigene Stuecke.

Zeit: ein Takt der Tonsteuerung = 1/60 s. "tempo" = Takte je Zeile, eine Zeile = Sechzehntel.
Noten: "D4:6" = Note, sechs Zeilen lang. ".:4" = Ton aus. "-:4" = weiterklingen.
       "@glocke" Instrument, "v12" Lautstaerke 0-15.  Ein "|" trennt Takte (16 Zeilen, wird geprueft)."""
import re
import numpy as np
from klaenge import moden, STAHL, baue
from scipy import signal

HALB = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def midi(s):
    m = re.fullmatch(r'([A-G])([#b]?)(\d)', s)
    return 12 * (int(m[3]) + 1) + HALB[m[1]] + {'': 0, '#': 1, 'b': -1}[m[2]]


def hz(n): return 440 * 2 ** ((n - 69) / 12)


# ---------------------------------------------------------------- Instrumente
# q = Guete: 1 fuer das SNES, 2 fuer PS1 und N64 (doppelte Abtastrate, gleiche Dauer).
# Laengen sind Vielfache von 112 = kleinstes gemeinsames Vielfaches von 16 (BRR) und 28 (PS1).
def ton(note, je_welle, wellen_an, wellen_schleife, teile, q, einblenden=0):
    """teile: (Vielfaches, Staerke am Anfang, Staerke in der Schleife, Abklingzeit in s)"""
    n0 = midi(note); sr = hz(n0) * je_welle * q; a = wellen_an * je_welle * q; l = wellen_schleife * je_welle * q
    assert a % 112 == 0 and l % 112 == 0, (note, a, l)
    t = np.arange(a + l) / sr; x = np.zeros(a + l)
    for v, s0, s1, d in teile:
        if v * hz(n0) > sr * .46: continue
        r = 10 ** (-3 * t / d); e = 10 ** (-3 * a / sr / d)
        h = np.where(np.arange(a + l) < a, s1 + (s0 - s1) * (r - e) / (1 - e), s1)
        x += h * np.sin(2 * np.pi * v * hz(n0) * t + .3 * v * v)
    if einblenden: m = int(einblenden * sr); x[:m] *= np.linspace(0, 1, m)
    x[0] = 0
    return x / np.max(np.abs(x)) * .9, sr, n0, a


def bass(q):
    return ton('D2', 112, 10, 1, [(k, 1.25 / k ** .75, 1 / k ** 1.7, .16 + .1 / k) for k in range(1, 40)], q, .002)


def flaeche(q):
    """Zwei leicht verstimmte Streicher: Teiltoene auf benachbarten Linien der Schleife."""
    l = 2240 * q; w = 40; n0 = midi('A3'); sr = hz(n0) * l / w; z = np.random.default_rng(3); t = np.arange(l) / l; x = np.zeros(l)
    for k in range(1, 26 * q):
        s = 1 / k ** 1.25 / (1 + (k / 9) ** 2); u = max(1, round(k / 3))
        for v, a in ((0, 1), (u, .6), (-u, .5)): x += s * a * np.sin(2 * np.pi * ((w * k + v) * t + z.random()))
    return x / np.max(np.abs(x)) * .9, sr, n0, 0


def glocke(q):
    return ton('D5', 16, 105, 7, [(1, 1, .8, 2), (2, .55, .12, .22), (19 / 7, .6, 0, .2), (37 / 7, .35, 0, .1), (57 / 7, .2, 0, .05)], q, .001)


def zupf(q):
    return ton('A3', 56, 20, 2, [(1, 1, .8, .5), (2, .25, .1, .12), (4, .6, 0, .07), (7, .2, 0, .035), (10, .25, 0, .025)], q, .0008)


def blech(q):
    return ton('D4', 56, 12, 2, [(k, .6 / k ** 1.2, 1 / k ** .8 / (1 + (k / 7) ** 3), .04) for k in range(1, 26)], q, .004)


def einmal(x, sr, note):
    n = -(-len(x) // 112) * 112; x = np.r_[x, np.zeros(n - len(x))]; m = min(200, n // 4); x[-m:] *= np.linspace(1, 0, m)
    return x / np.max(np.abs(x)) * .9, sr, midi(note), None


def takt(q):
    sr = 11025 * q; n = int(.05 * 44100); x = moden(n, [(1180, 1, .035), (1930, .6, .025), (3300, .25, .01)])
    return einmal(signal.resample_poly(x, q, 4), sr, 'C5')


def amboss(q):
    sr = 9800 * q; n = int(.34 * 44100); x = moden(n, [(f, a, d * .42) for f, a, d in STAHL]) + .8 * moden(n, [(150, 1, .06)])
    return einmal(signal.resample_poly(x, 2 * q, 9), sr, 'C4')


def trommel(q):
    """Dieselben Daten wie das Geraeusch aufprall_mittel (auf SNES und PS1 nur einmal im Speicher)."""
    return einmal(signal.resample_poly(baue('aufprall_mittel'), q, 6), 44100 * q / 6, 'C4')


#  Name     Huellkurve: Anstieg s, Halt 0-1, Abfall dorthin s, danach -60 dB in s, Ausklang s ; Bauer ; Lautstaerke ; Hall
INSTRUMENTE = {
    'bass': (.002, .8, .15, 2.2, .06, bass, 1.0, 0), 'flaeche': (.35, 1, 0, 99, .5, flaeche, .62, 1),
    'glocke': (.001, 1, 0, 2.4, .4, glocke, .8, 1), 'zupf': (.001, 1, 0, .75, .08, zupf, .8, 1),
    'blech': (.018, .85, .2, 6, .09, blech, .85, 1), 'takt': (0, 1, 0, 99, .05, takt, .55, 1),
    'amboss': (0, 1, 0, 99, .1, amboss, .9, 1), 'trommel': (0, 1, 0, 99, .1, trommel, 1.0, 0)}
GELIEHEN = {'trommel': 'aufprall_mittel'}

# ---------------------------------------------------------------- Noten
_uhr = 'v9 C5:4 v5 C5:4 v7 G4:4 v5 C5:4 |'
PLANUNG = dict(name='planung', tempo=11, schleife=0, stimmen=[
    # Bass: Herzschlag, zwei Schlaege und Stille
    ('bass', 12, 0, '''D2:3 D2:7 .:6 | D2:3 D2:7 .:6 | Bb1:3 Bb1:7 .:6 | G1:3 G1:7 .:2 A1:4 | D2:3 D2:7 .:6 | D2:3 D2:7 .:6 | A1:3 A1:7 .:6 | A1:3 A1:5 .:2 C2:2 C#2:4 |
      G1:3 G1:7 .:6 | Bb1:3 Bb1:7 .:6 | F2:3 F2:7 .:2 E2:4 | D2:3 D2:7 .:6 | Eb2:3 Eb2:7 .:6 | C#2:3 C#2:7 .:6 | A1:3 A1:7 .:6 | A1:3 A1:3 A1:4 E2:3 C#2:3 |
      D2:3 D2:7 .:6 | D2:3 D2:7 .:6 | Bb1:3 Bb1:7 .:6 | G1:3 G1:7 .:2 A1:4 | D2:3 D2:7 .:6 | D2:3 D2:7 .:6 | A1:3 A1:7 .:2 C#2:4 | D2:12 .:4 |'''),
    ('flaeche', 6, -3, '''F4:16 | E4:16 | F4:16 | E4:16 | D4:16 | Eb4:16 | G4:16 | E4:16 | G4:16 | F4:16 | F4:16 | A4:16 | G4:16 | E4:16 | D4:16 | C#4:16 |
      F4:16 | E4:16 | F4:16 | E4:16 | D4:16 | Eb4:16 | E4:16 | D4:12 .:4 |'''),
    ('flaeche', 6, 3, '''A3:16 | A3:16 | Bb3:16 | Bb3:16 | A3:16 | G3:16 | C#4:16 | C#4:16 | Bb3:16 | D4:16 | A3:16 | D4:16 | Bb3:16 | Bb3:16 | A3:16 | G3:16 |
      A3:16 | A3:16 | Bb3:16 | Bb3:16 | A3:16 | G3:16 | C#4:16 | A3:12 .:4 |'''),
    # Zupfen in 3+3+2: laeuft wie ein Uhrwerk gegen den Schlag
    ('zupf', 9, -4, '''D3:3 A3:3 D4:2 .:3 C4:3 A3:2 | D3:3 A3:3 D4:2 .:3 E4:3 A3:2 | D3:3 Bb3:3 D4:2 .:3 C4:3 Bb3:2 | D3:3 Bb3:3 D4:2 .:3 E4:3 Bb3:2 | D3:3 A3:3 D4:2 .:3 C4:3 A3:2 | Eb3:3 G3:3 Eb4:2 .:3 D4:3 G3:2 | E3:3 A3:3 C#4:2 .:3 D4:3 C#4:2 | E3:3 A3:3 C#4:2 E4:3 G4:3 E4:2 |
      G3:3 Bb3:3 D4:2 .:3 Bb3:3 G3:2 | F3:3 Bb3:3 D4:2 .:3 Bb3:3 F3:2 | F3:3 A3:3 C4:2 .:3 A3:3 F3:2 | D3:3 A3:3 D4:2 .:3 F4:3 D4:2 | Eb3:3 G3:3 Bb3:2 .:3 Eb4:3 Bb3:2 | E3:3 G3:3 Bb3:2 .:3 C#4:3 E4:2 | D3:3 E3:3 A3:2 .:3 D4:3 E4:2 | C#3:2 E3:2 G3:2 A3:2 C#4:2 E4:2 G4:2 A4:2 |
      D3:3 A3:3 D4:2 .:3 C4:3 A3:2 | D3:3 A3:3 D4:2 .:3 E4:3 A3:2 | D3:3 Bb3:3 D4:2 .:3 C4:3 Bb3:2 | D3:3 Bb3:3 D4:2 .:3 E4:3 Bb3:2 | D3:3 A3:3 D4:2 .:3 C4:3 A3:2 | Eb3:3 G3:3 Eb4:2 .:3 D4:3 G3:2 | E3:3 A3:3 C#4:2 .:8 | D3:3 A3:3 D4:2 .:8 |'''),
    ('glocke', 9, 4, '''.:16 | .:16 | .:16 | .:8 v6 E5:8 | .:16 | .:16 | .:16 | .:8 v6 C#5:8 |
      v10 .:4 D5:6 Bb4:6 | A4:12 .:4 | .:4 F5:6 E5:6 | D5:16 | .:4 G4:4 Bb4:4 Eb5:4 | E5:8 C#5:8 | D5:10 E5:6 | C#5:16 |
      .:8 A4:8 | D5:16 | .:8 F5:4 E5:4 | D5:8 Bb4:8 | A4:16 | .:6 Eb5:10 | C#5:8 E5:8 | D5:16 |'''),
    ('takt', 9, 1, '@trommel v7 C3:4 @takt v5 C5:4 v7 G4:4 v5 C5:4 |' + _uhr * 3 + '@trommel v7 C3:4 @takt v5 C5:4 v7 G4:4 v5 C5:4 |' + _uhr * 2 + 'v9 C5:4 v5 C5:4 v7 G4:4 v5 C5:2 v6 C5:2 |'
     + ('@trommel v8 C3:4 @takt v5 C5:4 v7 G4:4 v5 C5:4 |' + _uhr) * 3 + '@trommel v8 C3:4 @takt v5 C5:4 v7 G4:4 v5 C5:4 | v9 C5:2 v4 C5:2 v5 C5:2 v5 C5:2 v7 G4:2 v6 C5:2 v7 C5:2 v8 C5:2 |'
     + '@trommel v7 C3:4 @takt v5 C5:4 v7 G4:4 v5 C5:4 |' + _uhr * 3 + '@trommel v7 C3:4 @takt v5 C5:4 v7 G4:4 v5 C5:4 |' + _uhr * 3)])

_t = '@trommel v13 C4:4 @amboss v7 C4:2 @trommel v9 C4:2 v13 C4:2 v9 G3:2 @amboss v9 C4:4 |'
_t2 = '@trommel v13 C4:4 @amboss v7 C4:2 @trommel v9 C4:2 v13 C4:2 @takt v8 C5:1 v6 C5:1 @amboss v10 C4:2 @trommel v11 G3:2 |'
_rd = 'D2:2 D2:2 .:2 D2:1 D2:1 F2:2 D2:2 C2:2 A1:2 |'
_rb = 'Bb1:2 Bb1:2 .:2 Bb1:1 Bb1:1 D2:2 Bb1:2 F2:2 D2:2 |'
_rc = 'C2:2 C2:2 .:2 C2:1 C2:1 E2:2 C2:2 G2:2 C#2:2 |'
_rg = 'G1:2 G1:2 .:2 G1:1 G1:1 Bb1:2 G1:2 D2:2 G1:2 |'
_ra = 'A1:2 A1:2 .:2 A1:1 A1:1 C#2:2 A1:2 E2:2 C#2:2 |'
_a = _rd * 2 + _rb + _rc + _rd * 2 + _rg + _ra
_zd = 'D4:2 A3:2 F4:2 A3:2 D4:2 A3:2 F4:2 A3:2 |'
_zb = 'D4:2 Bb3:2 F4:2 Bb3:2 D4:2 Bb3:2 F4:2 Bb3:2 |'
_zc = 'E4:2 C4:2 G4:2 C4:2 E4:2 C4:2 G4:2 C4:2 |'
_zg = 'D4:2 Bb3:2 G4:2 Bb3:2 D4:2 Bb3:2 G4:2 Bb3:2 |'
_za = 'C#4:2 A3:2 E4:2 A3:2 C#4:2 A3:2 G4:2 E4:2 |'
_z = _zd * 2 + _zb + _zc + _zd * 2 + _zg + _za
TITEL = dict(name='titel', tempo=8, schleife=4, stimmen=[
    ('bass', 14, 0, _rd * 4 + _a * 2 + 'Bb1:14 .:2 | F2:14 .:2 | G1:14 .:2 | D2:14 .:2 | Eb2:14 .:2 | Bb1:14 .:2 | A1:4 A1:4 A1:4 A1:4 | A1:2 A1:2 A1:2 A1:2 A1:2 A1:2 C#2:2 E2:2 |'
     'D2:4 C#2:4 C2:4 B1:4 | Bb1:4 A1:4 G#1:4 G1:4 | F#1:2 F1:2 E1:2 F1:2 E1:2 Eb1:2 D1:4 | D1:12 .:4 |'),
    # Melodie: steigt Stockwerk um Stockwerk, am Ende stuerzt sie chromatisch ab
    ('blech', 12, -2, '.:16 | .:16 | .:16 | .:8 A3:4 C4:4 |'
     'D4:4 F4:4 A4:6 G4:2 | A4:12 .:4 | Bb4:4 A4:4 G4:4 F4:4 | E4:6 F4:2 G4:8 | D4:4 F4:4 A4:4 D5:4 | C5:6 A4:2 F4:8 | G4:4 Bb4:4 D5:4 Bb4:4 | A4:6 G4:2 E4:4 C#4:4 |'
     'D4:4 F4:4 A4:6 G4:2 | A4:12 .:4 | Bb4:4 A4:4 G4:4 F4:4 | E4:6 F4:2 G4:8 | D4:4 F4:4 A4:4 D5:4 | F5:6 E5:2 D5:8 | D5:4 Bb4:4 G4:4 Bb4:4 | C#5:6 D5:2 E5:8 |'
     '@glocke v11 D5:6 F5:10 | C5:6 F5:10 | Bb4:6 D5:10 | A4:6 D5:10 | G4:4 Bb4:4 Eb5:8 | F5:6 D5:10 | @blech v11 C#4:4 E4:4 G4:4 A4:4 | v13 C#5:4 E5:4 G5:8 |'
     'D5:4 C#5:4 C5:4 B4:4 | Bb4:4 A4:4 G#4:4 G4:4 | F#4:2 F4:2 E4:2 F4:2 E4:2 Eb4:2 D4:4 | .:16 |'),
    ('blech', 9, 3, '.:16 | .:16 | .:16 | .:16 |' + '.:16 |' * 8 +
     'A3:4 D4:4 F4:6 E4:2 | F4:12 .:4 | D4:4 D4:4 Bb3:4 D4:4 | C4:6 D4:2 E4:8 | A3:4 D4:4 F4:4 A4:4 | A4:6 A4:2 F4:8 | Bb4:4 G4:4 D4:4 G4:4 | A4:6 A4:2 C#5:8 |'
     + '.:16 |' * 6 + 'A3:4 C#4:4 E4:4 E4:4 | A4:4 C#5:4 E5:8 | F4:4 E4:4 Eb4:4 D4:4 | C#4:4 C4:4 B3:4 Bb3:4 | A3:2 G#3:2 G3:2 G#3:2 G3:2 F#3:2 F3:4 | .:16 |'),
    ('flaeche', 9, 2, 'D4:16 | D4:16 | D4:16 | C4:16 |' + ('F4:16 | D4:16 | F4:16 | E4:16 | D4:16 | F4:16 | G4:16 | E4:16 |') * 2 +
     'D4:16 | C4:16 | Bb3:16 | F4:16 | Eb4:16 | F4:16 | E4:16 | G4:16 | A4:16 | G4:8 F4:8 | D4:16 | -:4 .:12 |'),
    ('zupf', 9, -4, '.:16 | .:16 |' + _zd * 2 + _z * 2 + _zb + 'C4:2 A3:2 F4:2 A3:2 C4:2 A3:2 F4:2 A3:2 |' + _zg + _zd + 'Eb4:2 Bb3:2 G4:2 Bb3:2 Eb4:2 Bb3:2 G4:2 Bb3:2 |' + _zb + _za * 2 + '.:16 |' * 4),
    ('trommel', 13, 0, '@trommel v13 C4:8 v9 C4:8 | v13 C4:8 v9 C4:6 v10 G3:2 |' + _t * 2 + (_t * 3 + _t2) * 4
     + '@trommel v11 C4:16 | -:16 | C4:16 | -:8 @takt v7 C5:4 v7 C5:4 | @trommel v11 C4:16 | @takt v7 C5:4 v7 C5:4 v7 C5:4 v7 C5:4 | @trommel v9 C4:4 v10 C4:4 v11 C4:4 v12 C4:4 | v10 C4:2 v10 C4:2 v11 C4:2 v11 C4:2 v12 C4:2 v13 C4:2 v14 C4:1 v14 C4:1 v14 C4:1 v14 C4:1 |'
     + '@amboss v12 C4:4 @trommel v13 C4:4 @amboss v12 A3:4 @trommel v13 C4:4 | @amboss v12 G3:4 @trommel v13 G3:4 @amboss v12 F3:4 @trommel v14 F3:4 | v14 C4:2 v13 G3:2 v14 A3:2 v13 F3:2 v14 G3:2 v13 D3:2 v15 C3:4 | -:16 |')])

GEWONNEN = dict(name='gewonnen', tempo=7, schleife=None, stimmen=[
    ('bass', 13, 0, 'D2:4 A1:4 B1:4 C#2:4 | D2:14 .:2 |'),
    ('blech', 13, -2, 'D4:3 D4:1 F#4:4 G4:3 A4:1 B4:4 | D5:14 .:2 |'),
    ('blech', 10, 3, 'A3:3 A3:1 D4:4 D4:3 F#4:1 G4:4 | A4:14 .:2 |'),
    ('glocke', 11, 4, '.:16 | F#5:2 A5:2 D5:12 |'),
    ('trommel', 13, 0, '@trommel v12 C4:4 @amboss v8 C4:4 @trommel v12 C4:4 v9 C4:2 v11 C4:2 | v15 C4:16 |')])
VERLOREN = dict(name='verloren', tempo=9, schleife=None, stimmen=[
    ('bass', 13, 0, 'D2:4 C#2:4 C2:4 B1:4 | Bb1:14 .:2 |'),
    ('blech', 11, -2, 'A4:4 G#4:4 G4:4 F#4:4 | F4:14 .:2 |'),
    ('blech', 9, 3, 'F4:4 E4:4 Eb4:4 D4:4 | C#4:14 .:2 |'),
    ('trommel', 13, 0, '@trommel v10 C4:4 v10 B3:4 v11 Bb3:4 v11 A3:4 | v15 E3:16 |')])
STUECKE = [TITEL, PLANUNG, GEWONNEN, VERLOREN]


def ereignisse(stueck):
    """Je Stimme eine Liste (Zeile, Art, Note, Instrument, Lautstaerke) und die Seite; prueft jeden Takt."""
    aus = []; laenge = None
    for instr, v, seite, text in stueck['stimmen']:
        z = 0; e = []; takte = [t for t in text.split('|') if t.strip()]
        for nr, tk in enumerate(takte):
            for w in tk.split():
                if w[0] == '@': instr = w[1:]; assert instr in INSTRUMENTE, w
                elif w[0] == 'v': v = int(w[1:])
                else:
                    n, l = w.split(':'); e.append((z, {'.': 'aus', '-': 'halt'}.get(n, 'an'), midi(n) if n not in '.-' else 0, instr, v, int(l))); z += int(l)
            assert z == 16 * (nr + 1), (stueck['name'], instr, 'Takt', nr + 1, z)
        assert laenge in (None, z), (stueck['name'], instr, z, laenge); laenge = z
        aus.append((e, seite))
    return aus, laenge


if __name__ == '__main__':
    for s in STUECKE:
        e, l = ereignisse(s); um = {}
        for st, _ in e:
            for z, art, n, i, v, d in st:
                if art == 'an': um.setdefault(i, []).append(n)
        print(s['name'], f"{l * s['tempo'] / 60:.1f} s", len(e), 'Stimmen', sum(len(x) for x, _ in e), 'Ereignisse', {i: (min(n), max(n)) for i, n in um.items()})
