"""PS1: ADPCM packen -> ps1/ton.vb (Klaenge fuer das SPU-RAM ab $1010) und ps1/ton_tab.h (Tabellen, Noten); dazu je Klang eine .vag."""
import csv, os
import numpy as np
from satz import *
from werkzeug import *
from klaenge import baue, SR
from pruefen import lautheit
from musik import INSTRUMENTE, GELIEHEN

ANFANG = 0x1010
PEGEL = .78
RATE = {n: 22050 for n, *_ in SATZ}
RATE |= dict.fromkeys(('knall_lang', 'staub', 'aechzen_1', 'aechzen_2', 'aechzen_3'), 11025)
RATE |= dict.fromkeys(('aufprall_gross', 'aufprall_mittel', 'kanone', 'menue_wahl', 'menue_ok', 'piep', 'feuer'), 14700)


def abkling(s, t):
    """Sekunden bis -60 dB bei Schiebewert s und Schritt 8 - t."""
    return 6.908 / ((8 - t) * 2 ** max(0, 11 - s) / 32768 / 2 ** max(0, s - 11)) / 44100


def adsr(an=0, halt=1, ab=0, sinken=99, aus=.05):
    paare = [(s, t) for s in range(31) for t in range(4)]
    a, at = min(paare, key=lambda p: abs(32767 / ((7 - p[1]) * 2 ** max(0, 11 - p[0])) * 2 ** max(0, p[0] - 11) / 44100 - an))
    sl = max(0, min(15, round(halt * 16) - 1))
    d = min(range(16), key=lambda s: abs(np.log(abkling(s, 0) * -np.log(halt) / 6.908 / max(ab, .01)))) if halt < 1 else 15      # 15: sonst halbiert der erste Abfallschritt den Pegel
    if sinken >= 60: e = 0x1fc0                          # halten
    else: s, t = min(paare, key=lambda p: abs(np.log(abkling(*p) / sinken))); e = 0xC000 | s << 8 | t << 6
    r = min(range(4, 26), key=lambda s: abs(np.log(abkling(s, 0) / aus)))
    return a << 10 | at << 8 | d << 4 | sl, e | 0x20 | r


def vag(name, d, sr):
    k = b'VAGp' + (4).to_bytes(4, 'big') + bytes(4) + (len(d) + 16).to_bytes(4, 'big') + int(sr).to_bytes(4, 'big') + bytes(12) + name[:15].encode().ljust(16, b'\0')
    open(f'{TON}/ps1/vag/{name}.vag', 'wb').write(k + bytes(16) + d)


def main():
    os.makedirs(TON + '/ps1/vag', exist_ok=True)
    bank = b''; klang = {}; bericht = []

    def lege(name, x, sr, schl=None, note=None):
        nonlocal bank
        x = hoehen(x, ring=schl == 0); x = x * .93 / np.max(np.abs(x)); d, y, snr = packe('vag', x, schl)
        if schl is None:                                 # stiller Block im Kreis: so endet ein Klang auf jeder SPU sauber
            d = bytearray(d); d[-15] = 0; d = bytes(d) + bytes([0, 7]) + bytes(14)
        klang[name] = (ANFANG + len(bank), sr, y, note, schl); bank += d; vag(name, d, sr)
        wav(f'{TMP}/ps1_wav/{name}__ps1.wav', y, sr); bericht.append((name, round(sr), round(len(y) / sr, 3), len(d), round(snr, 1)))

    for n, *_ in SATZ:
        x = baue(n); sr = RATE[n]
        if n in SCHLEIFEN: w = round(len(x) * sr / SR / 28) * 28; lege(n, umtasten(x, SR, w, ring=True), w * SR / len(x), 0)
        else: lege(n, umtasten(x, SR, sr), sr)
    for n, i in INSTRUMENTE.items():
        if n in GELIEHEN: klang[n] = klang[GELIEHEN[n]][:3] + (60, None); continue
        x, sr, note, schl = i[5](2); lege(n, x, sr, schl, note)

    bank += bytes(-len(bank) % 64)
    ber = bereich(); inr = {n: i for i, n in enumerate(INSTRUMENTE)}
    z = ['/* erzeugt von skript/ps1.py */', f'#define TON_VB_BYTES {len(bank)}', f'#define TON_VB_ADRESSE 0x{ANFANG:x}', '',
         'typedef struct { u16 start, hoehe, laut, adsr1, adsr2; u8 vorrang, grenze, hall, schleife; } TonEff;', 'static const TonEff ton_eff[TON_ANZAHL] = {', '    {0, 0, 0, 0, 0, 0, 0, 0, 0},']
    for n, prio, grenze, ziel, hall, _ in SATZ:
        a, sr, y, _, schl = klang[n]; l = lautheit(chip(y, sr, 44100, schl), 44100); v = 10 ** ((ziel - l) / 20) * PEGEL
        if v > 1: print(f'  {n}: zu leise um {20 * np.log10(v):.1f} dB')
        p, q = adsr(an=.06 if schl == 0 else 0, aus=.25)
        z.append(f'    {{0x{a >> 3:x}, {round(sr / 44100 * 4096)}, {round(0x3fff * min(1, v))}, 0x{p:x}, 0x{q:x}, {prio}, {grenze}, {hall}, {int(schl == 0)}}},  /* {n} */')
    z += ['};', '', 'typedef struct { u16 start, adsr1, adsr2, laut, hall, tief, anfang; } TonIns;', 'static const TonIns ton_ins[] = {']; h = []
    for n, (an, halt, ab, sink, aus, _, v, hall) in INSTRUMENTE.items():
        a, sr, y, g, _ = klang[n]; u, o = ber[n]; p, q = adsr(an, halt, ab, sink, max(aus, .03))
        z.append(f'    {{0x{a >> 3:x}, 0x{p:x}, 0x{q:x}, {round(0x3fff * v * PEGEL)}, {hall}, {u - 24}, {len(h)}}},  /* {n} */')
        h += [round(sr * 2 ** ((m - g) / 12) / 44100 * 4096) for m in range(u, o + 1)]
    z += ['};', 'static const u16 ton_hoehen[] = {' + ', '.join(map(str, h)) + '};', '']
    b = b''; anf = []
    for s in musik.STUECKE: anf.append(len(b)); b += noten_bytes(s, inr, len(b))
    z += ['static const u16 ton_lied[] = {' + ', '.join(map(str, anf)) + '};', f'static const u8 ton_noten[{len(b)}] = {{']
    z += ['    ' + ','.join(map(str, b[i:i + 32])) + ',' for i in range(0, len(b), 32)] + ['};', '']
    open(TON + '/ps1/ton_tab.h', 'w').write('\n'.join(z)); open(TON + '/ps1/ton.vb', 'wb').write(bank)
    with open(TON + '/ps1/klaenge.csv', 'w', newline='') as o: w = csv.writer(o); w.writerow(('klang', 'rate_hz', 'dauer_s', 'bytes', 'stoerabstand_db')); w.writerows(bericht)
    print(f'PS1: {len(bank)} B Klaenge ({len(bank) / 1024:.0f} KB), Noten {len(b)} B, Ende im SPU-RAM 0x{ANFANG + len(bank):x} von 0x80000')
    for r in bericht: print('  %-16s %6d Hz %6.3f s %6d B  %5.1f dB' % r)


if __name__ == '__main__': main()
