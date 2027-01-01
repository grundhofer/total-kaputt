#!/usr/bin/env python3
# Vergleicht Zeiten aus dem Emulator (rdram.bin) mit denen einer echten Konsole (CSV aus playtendo).
# Aufruf: vergleich.py rdram.bin Konsolenordner Teil[,Teil]     Teile: rdp mem cpu rsp
import re, statistics, sys

ram = open(sys.argv[1], 'rb').read()
SPALTE = {'rdp': 2, 'mem': 2, 'cpu': 2, 'rsp': 1}   # jeweils der kleinste gemessene Wert


def tabelle(teil, text):
    d = {}
    for z in text.splitlines():
        f = z.split(',')
        if len(f) <= SPALTE[teil] or z[0] == '#' or f[0] == 'test':
            continue
        try:
            d[f[0] + ('/' + f[1] if teil == 'mem' else '')] = float(f[SPALTE[teil]])
        except ValueError:
            pass
    return d


fehlt = False
for teil in sys.argv[3].split(','):
    m = re.search(rb'@@PTHW ' + teil.encode() + rb'@@\n(.*?)@@END@@', ram, re.S)
    if not m:
        print(f'FEHLER: Teil {teil} fehlt im Speicherabzug')
        fehlt = True
        continue
    hier = tabelle(teil, m[1].decode('latin1'))
    konsole = tabelle(teil, open(f'{sys.argv[2]}/run3_{teil}.csv').read())
    ab = []
    print('==', teil)
    for k, soll in konsole.items():
        if soll > 0 and k in hier:
            x = 100 * (hier[k] / soll - 1)
            ab.append(abs(x))
            print(f'{k:32s} Konsole {soll:9.0f}  hier {hier[k]:9.0f}  {x:+6.1f} %')
    print(f'-- {teil}: {len(ab)} Werte, Abweichung im Mittel {statistics.mean(ab):.1f} %, '
          f'Median {statistics.median(ab):.1f} %, groesste {max(ab):.1f} %')
sys.exit(fehlt)
