"""Vergleicht zwei Abzuege der Kernbank: abzug.py rechner.bin bank41.bin  (Zellen als x,y,z)"""
import sys
a, b = (open(f, 'rb').read() for f in sys.argv[1:3]); F = [(0x2000 + n * 0x1400, 0x1400, t) for n, t in enumerate(('B/F', 'HB/SU', 'SCHX/Z', 'LAST/NEU', 'HG', 'WEG'))] + [(0x9800 + n * 512, 512, t) for n, t in enumerate(('FK', 'MX', 'MZ', 'SM0', 'SM1', 'SV0', 'SV1', 'SN0', 'SN1', 'CM0', 'CM1', 'CV0', 'CV1'))] + [(0xb200 + n * 320, 320, 'Reihe ' + t) for n, t in enumerate('OCC GLA JX JZ JU JW FE GE FR FN'.split())] + [(0xbe80, 0x640, 'LI'), (0xc4c0, 0x640, 'KL'), (0xcbd0, 0x600, 'UE'), (0xd200, 0x180, 'TAB'), (0x1e00, 120, 'S'), (0xebc0, 64, 'Stueck')]
for o, n, t in F:
    d = [i for i in range(n) if a[o + i] != b[o + i]]
    if d: print(f'{t:10} {len(d):5} anders:', ' '.join(f'+{i:x}' + (f'({i%32//2-1},{i//512-1},{i//32%16-1})' if n in (0x1400,) else '') + f' {a[o+i]:02x}/{b[o+i]:02x}' for i in d[:8]))
