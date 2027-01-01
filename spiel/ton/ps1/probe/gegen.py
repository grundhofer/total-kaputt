"""Zweite Meinung zum Ton: laesst konsolen/ps1/kette/test/gegenprobe.py laufen und schreibt dabei den Ton mit (nichts wird abgespielt).
gegen.py ZIEL.raw programm.elf ablauf.json [--kern mednafen_psx|swanstation]   Ergebnis: s16, zwei Kanaele, 44.100 Hz"""
import ctypes, os, sys
pfad = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../../konsolen/ps1/kette/test/gegenprobe.py')
q = open(pfad).read(); alt = 'def ton2(d, n): return n'
assert alt in q, 'gegenprobe.py wurde geaendert'
q = q.replace(alt, 'def ton2(d, n): TON_DATEI.write(ctypes.string_at(d, 4 * n)); return n')
q = q.replace('def ton1(l, r): pass', 'def ton1(l, r): TON_DATEI.write(int(l & 65535).to_bytes(2, "little") + int(r & 65535).to_bytes(2, "little"))')
ziel = sys.argv.pop(1); __file__ = pfad; sys.argv[0] = pfad
exec(compile(q, pfad, 'exec'), dict(__file__=pfad, __name__='__main__', TON_DATEI=open(ziel, 'wb'), ctypes=ctypes))
