#!/usr/bin/env python3
"""ELF -> PS-X EXE (2048 Byte Kopf, Inhalt auf 2048 aufgefuellt). Aufruf: exe.py ein.elf aus.exe"""
import struct, sys

elf = open(sys.argv[1], "rb").read()
assert elf[:4] == b"\x7fELF" and elf[4] == 1 and elf[5] == 1, "kein ELF32 little endian"
eintritt, phoff = struct.unpack_from("<II", elf, 24)
phgroesse, phzahl = struct.unpack_from("<HH", elf, 42)
teile = []
for i in range(phzahl):
    typ, off, va, _, dateigr, *_ = struct.unpack_from("<8I", elf, phoff + i * phgroesse)
    if typ == 1 and dateigr:
        teile.append((va, elf[off:off + dateigr]))
anfang = min(v for v, _ in teile)
ende = max(v + len(d) for v, d in teile)
bild = bytearray((ende - anfang + 2047) // 2048 * 2048)
for v, d in teile:
    bild[v - anfang:v - anfang + len(d)] = d
kopf = bytearray(2048)
kopf[0:8] = b"PS-X EXE"
struct.pack_into("<4I", kopf, 0x10, eintritt, 0, anfang, len(bild))
struct.pack_into("<2I", kopf, 0x30, 0x801FFF00, 0)
open(sys.argv[2], "wb").write(kopf + bild)
print(f"{sys.argv[2]}: Start {eintritt:08x}, {len(bild)} Byte ab {anfang:08x}")
