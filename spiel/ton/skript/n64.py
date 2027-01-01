"""N64: Klaenge als WAV, Musik als XM (eigener Schreiber); audioconv64 aus der Kette macht daraus wav64 und xm64 in n64/dfs/ton/."""
import csv, os, struct, subprocess
import numpy as np
from satz import *
from werkzeug import *
from klaenge import baue, SR, saettigen
from pruefen import lautheit
from musik import INSTRUMENTE, STUECKE, ereignisse
from scipy import signal

PEGEL = .75
RATE = {n: 22050 for n, *_ in SATZ}
RATE |= dict.fromkeys(('knall_lang', 'staub', 'aechzen_1', 'aechzen_2', 'aechzen_3'), 11025)
ZWEI = ('hammer_', 'knarren_', 'aechzen_', 'knistern_', 'bruch_', 'aufprall_klein', 'aufprall_mittel')     # bekommen eine zweite Fassung


def hall(x, sr):
    """Kleiner Platz zwischen Haeusern, fest eingerechnet: der Mixer hat keinen Hall."""
    z = np.random.default_rng(5); n = int(.42 * sr); t = np.arange(n) / sr
    h = z.standard_normal(n) * 10 ** (-3 * t / .42) * (t > .011) * .014; h = signal.sosfilt(signal.butter(2, min(2600, sr * .4), fs=sr, output='sos'), h)
    for d, a in ((.019, .11), (.031, .08), (.047, -.06)): h[int(d * sr)] += a
    b = signal.sosfilt(signal.butter(2, 260, 'high', fs=sr, output='sos'), x)           # Bass bleibt trocken, sonst verschmiert der Schlag
    y = np.convolve(b, h); y[:len(x)] += x; m = int(.05 * sr); y[-m:] *= np.linspace(1, 0, m)
    e = np.flatnonzero(np.abs(y) > .002 * np.max(np.abs(y)))[-1] + 1; y = y[:e]; m = min(m, e); y[-m:] *= np.linspace(1, 0, m)
    return y


def huellkurve(an, halt, ab, sinken):
    """Punkte (Takt, 0-64) und Haltepunkt fuer das XM-Instrument."""
    p = [(0, 0 if an > .02 else 64)]; t = round(an * 60)
    if t: p.append((t, 64))
    if halt < 1: t += max(1, round(ab * 60)); p.append((t, round(64 * halt)))
    if sinken >= 60: return p if len(p) > 1 else p + [(t + 1, 64)], True
    for a in (.08, .17, .28, .42, .6, 1.0):
        p.append((t + max(1, round(a * sinken * 60)), round(64 * halt * 10 ** (-3 * a))))
    p = [q for i, q in enumerate(p) if i == 0 or q[0] > p[i - 1][0]]
    return p[:-1] + [(p[-1][0], 0)], False


def xm(stueck, proben):
    stimmen, zeilen = ereignisse(stueck); n = len(stimmen); namen = list(INSTRUMENTE); tab = [[None] * n for _ in range(zeilen)]
    for k, (e, seite) in enumerate(stimmen):
        for z, art, note, ins, v, _ in e:
            if art == 'an': tab[z][k] = bytes([note - 11, namen.index(ins) + 1, 0x10 + min(64, v * 4), 8, min(255, (8 + seite) * 16)])
            elif art == 'aus': tab[z][k] = bytes([97, 0, 0, 0, 0])
    np_ = zeilen // 16                                            # ein Muster je Takt, so passt jede Sprungstelle
    ziel = stueck['schleife'] or 0
    k = b'Extended Module: ' + ('Bruchlast ' + stueck['name'])[:20].encode().ljust(20) + b'\x1a' + b'eigenes Skript'.ljust(20) + struct.pack('<HI8H', 0x104, 276, np_, ziel, n, np_, len(namen), 1, stueck['tempo'], 150)
    k += bytes(range(np_)).ljust(256, b'\0'); assert len(k) == 336
    for m in range(np_):
        d = b''.join(c if c else b'\x80' for z in tab[m * 16:m * 16 + 16] for c in z); k += struct.pack('<IBHH', 9, 0, 16, len(d)) + d
    for name in namen:
        an, halt, ab, sink, aus, _, v, _ = INSTRUMENTE[name]; x, sr, g, schl = proben[name]
        rel = 12 * np.log2(sr / 8363) + 60 - g; r = int(np.floor(rel)); f = round((rel - r) * 128)
        if f == 128: r, f = r + 1, 0
        if f > 63: r, f = r + 1, f - 128
        p, halten = huellkurve(an, halt, ab, sink); assert len(p) <= 12
        env = b''.join(struct.pack('<HH', *q) for q in p).ljust(48, b'\0')
        k += struct.pack('<I22sBH', 263, name.encode(), 0, 1) + struct.pack('<I', 40) + bytes(96) + env + bytes(48)
        k += bytes([len(p), 0, len(p) - 1, 0, 0, 0, 0, 0, 1 | (2 if halten else 0), 0, 0, 0, 0, 0]) + struct.pack('<H', min(4095, round(32768 / (aus * 60)))) + bytes(22)
        q = np.clip(np.round(x * 32767), -32768, 32767).astype(np.int64); d = np.diff(np.r_[0, q]).astype(np.int16).astype('<i2').tobytes()
        a = 0 if schl is None else schl
        k += struct.pack('<IIIBbBBbB22s', len(d), 2 * a, 0 if schl is None else len(d) - 2 * a, round(64 * v), f, 0x10 | (schl is not None), 128, r, 0, name.encode()) + d
    return k


def main():
    roh = TON + '/n64/roh'; os.makedirs(roh, exist_ok=True); os.makedirs(TON + '/n64/dfs/ton', exist_ok=True)
    z = ['/* erzeugt von skript/n64.py */', 'typedef struct { const char *datei[2]; float laut; uint16_t rate; uint8_t vorrang, grenze, schleife; } ton_eff_t;',
         'static const ton_eff_t ton_eff[TON_ANZAHL] = {', '\t{{0, 0}, 0, 0, 0, 0, 0},']; bericht = []
    for n, prio, grenze, ziel, h, _ in SATZ:
        sr = RATE[n]; dateien = []; fassungen = []
        for f in range(2 if n.startswith(ZWEI) else 1):
            x = baue(n, f)
            if n in SCHLEIFEN: w = round(len(x) * sr / SR / 32) * 32; x = umtasten(x, SR, w, ring=True)
            else: x = umtasten(x, SR, sr); x = hall(x, sr) if h else x
            x *= .94 / np.max(np.abs(x)); k = 1.0
            while lautheit(x * 1.0, sr) < ziel - 2.4 and k < 4: k += .1; x = saettigen(x / np.max(np.abs(x)), 1 + .1 * k) * .94     # weich begrenzen, bis die Lautheit reicht
            fassungen.append((x, lautheit(x, sr)))
        leise = min(l for _, l in fassungen); v = 10 ** ((ziel - leise) / 20) * PEGEL
        for f, (x, l) in enumerate(fassungen):                                     # beide Fassungen gleich laut: die leisere gibt das Mass
            d = n + '_b' * f; dateien.append(d); wav(f'{roh}/{d}.wav', x * 10 ** ((leise - l) / 20), sr); bericht.append((d, sr, round(len(x) / sr, 3)))
        if v > 1: print(f'  {n}: zu leise um {20 * np.log10(v):.1f} dB')
        z.append('\t{{' + ', '.join([f'"rom:/ton/{d}.wav64"' for d in dateien] + ['0'] * (2 - len(dateien))) + f'}}, {min(1, v):.3f}f, {sr}, {prio}, {grenze}, {int(n in SCHLEIFEN)}}},')
    z += ['};', 'static const char *const ton_lied[MUSIK_ANZAHL] = {' + ', '.join(f'"rom:/ton/{s["name"]}.xm64"' for s in STUECKE) + '};', '']
    open(TON + '/n64/ton_tab.h', 'w').write('\n'.join(z))
    proben = {n: i[5](2) for n, i in INSTRUMENTE.items()}
    for s in STUECKE: open(f'{roh}/{s["name"]}.xm', 'wb').write(xm(s, proben))
    o = lambda *a: subprocess.run(['docker', 'run', '--rm', '--network', 'none', '-u', f'{os.getuid()}:{os.getgid()}', '-v', TON + '/n64:/ton', '-w', '/ton/roh', 'bruchlast-n64:1', 'sh', '-c', *a], check=True)
    schl = ' '.join(f'{n}.wav' for n in SCHLEIFEN); rest = ' '.join(f'{b[0]}.wav' for b in bericht if b[0] not in SCHLEIFEN); lied = ' '.join(f'{s["name"]}.xm' for s in STUECKE)
    o(f'audioconv64 --wav-compress 1 --wav-loop true -o ../dfs/ton {schl} && audioconv64 --wav-compress 1 --wav-loop false -o ../dfs/ton {rest} && audioconv64 --xm-compress 1 -o ../dfs/ton {lied}')
    gr = lambda n: os.path.getsize(f'{TON}/n64/dfs/ton/{n}'); s = 0
    with open(TON + '/n64/klaenge.csv', 'w', newline='') as f:
        w = csv.writer(f); w.writerow(('klang', 'rate_hz', 'dauer_s', 'bytes'))
        for b in bericht: g = gr(b[0] + '.wav64'); s += g; w.writerow(b + (g,)); print('  %-18s %6d Hz %6.3f s %6d B' % (*b, g))
    m = [(x['name'], gr(x['name'] + '.xm64')) for x in STUECKE]; print(f'N64: Klaenge {s} B in {len(bericht)} Dateien, Musik {m}, zusammen {s + sum(b for _, b in m)} B')


if __name__ == '__main__': main()
