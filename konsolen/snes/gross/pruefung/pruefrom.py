"""Pruef-ROM: das gebaute ROM, nur ohne die Sprachfrage vor dem Titel. pruefrom.py EIN.sfc SYMBOLE.lua AUS.sfc [HAUS]   HAUS 1..14: auch ohne Titel gleich dorthin
Geaendert werden nur die zwei Schalter pruef_ohne_frage und LEVEL_START (bauen.sh legt sie mit 0 an), alles andere bleibt Byte fuer Byte gleich."""
import re, sys
def mach(ein, symbole, aus, haus=0):
    b = bytearray(open(ein, 'rb').read()); t = open(symbole).read()
    for n, w in (('pruef_ohne_frage', 1), ('LEVEL_START', haus)):
        a = int(re.search(r'"%s"\]=\{(0x\w+)' % n, t)[1], 16) & 0x3fffff; assert b[a:a + 2] == b'\0\0', n; b[a] = w
    open(aus, 'wb').write(b)
if __name__ == '__main__': mach(*sys.argv[1:4], int((sys.argv[4:] or [0])[0]))
