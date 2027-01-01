#!/usr/bin/env python3
"""Macht aus der ELF-Datei des Linkers ein SNES-ROM und eine Symboltabelle.

rom_bau.py EIN.elf AUS.sfc AUS_symbole.lua GROESSE_KB ORDNER_MIT_FEST_TXT
Wie kette/werkzeug/rom_fertig.py, dazu: WRAM-Code nach Bank $CC, feste Datenbloecke aus fest.txt.
"""
import struct
import sys

elf, aus, sym, kb = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
sa1 = True; ordner = sys.argv[5]
e = open(elf, 'rb').read()
if e[:5] != b'\x7fELF\x01':
    sys.exit('FEHLER: kein ELF32: ' + elf)

rom = bytearray(b'\xff' * (kb * 1024))
belegt = 0
phoff, shoff = struct.unpack_from('<II', e, 0x1c)
phent, phnum, shent, shnum = struct.unpack_from('<4H', e, 0x2a)
for i in range(phnum):
    typ, off, adr, _, laenge = struct.unpack_from('<5I', e, phoff + i * phent)
    if typ != 1 or not laenge:
        continue
    bank = adr >> 16
    if bank == 0x7e and adr & 0x8000:
        adr = 0xcc0000 | adr & 0xffff; bank = 0xcc
    if not (bank >= 0xc0 or adr >= 0x8000 and bank == 0):
        sys.exit(f'FEHLER: Daten an ${adr:06X}, dort ist kein ROM')
    ziel = adr - 0x8000 if sa1 and bank == 0 else adr & 0x3fffff
    if ziel + laenge > len(rom):
        sys.exit(f'FEHLER: ${adr:06X}+{laenge} passt nicht in {kb} KB')
    rom[ziel:ziel + laenge] = e[off:off + laenge]
    belegt += laenge if bank else sum(b != 0 for b in e[off:off + laenge])

for zeile in open(ordner + '/fest.txt'):
    n, adr = zeile.split(); b = open(n if n[0] == '/' else ordner + '/' + n, 'rb').read(); ziel = int(adr, 16) & 0x3fffff
    if any(v != 255 for v in rom[ziel:ziel + len(b)]):
        sys.exit('FEHLER: Platz belegt: ' + n)
    rom[ziel:ziel + len(b)] = b; belegt += len(b)

p = 0x7fdc if sa1 else 0xffdc               # Pruefsumme im Kopf
rom[p:p + 4] = b'\xff\xff\x00\x00'
s = sum(rom) & 0xffff
rom[p:p + 4] = struct.pack('<HH', s ^ 0xffff, s)
open(aus, 'wb').write(rom)

z = {}
sh = [struct.unpack_from('<10I', e, shoff + i * shent) for i in range(shnum)]
for h in sh:
    if h[1] != 2:
        continue
    text = sh[h[6]][4]
    for o in range(h[4], h[4] + h[5], 16):
        n, wert, groesse = struct.unpack_from('<III', e, o)
        name = e[text + n:e.index(b'\0', text + n)].decode()
        if name and name.replace('_', 'a').isalnum():
            z.setdefault(name, (wert, groesse))
with open(sym, 'w') as f:
    f.write('return {\n')
    for n, (w, g) in sorted(z.items()):
        f.write(f'  ["{n}"]={{0x{w:06x},{g}}},\n')
    f.write('}\n')
print(f'{aus}: rund {belegt} Bytes belegt von {kb * 1024}, Pruefsumme {s:04X}, {len(z)} Symbole')
