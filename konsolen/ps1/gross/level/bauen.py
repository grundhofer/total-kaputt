#!/usr/bin/env python3
"""Level 1 bis 17 fuer die PS1 -> level_ps1.c. Quellen: 1-9 und 12 aus kern2/level/LISTEN.md, 10 und 11 (repariert) aus erweiterung/inhalt/level/haeuser.txt, 13-17 aus level/zusatz.txt.
Aufruf: python3 level/bauen.py    (braucht node; das Ergebnis liegt bei, zum Bauen des Spiels ist kein node noetig)"""
import os, re, subprocess, tempfile
from pathlib import Path
H = Path(__file__).resolve().parent; W = H.parents[3]
def liste(p): t = p.read_text(); return {(int(m[1]), m[2]): m[0] for m in re.finditer(r"^@(\d+) (\w+) .*\n(?:(?!@|```).*\n?)*", t, re.M)}
a, b = liste(W / "kern2/level/LISTEN.md"), liste(W / "erweiterung/inhalt/level/haeuser.txt")
# Level 6: Mauer hinter dem Haus nur einen Block dick, also drei statt zwei Bloecke Luft. Vorher streifte in einem von 24 Zuendmomenten ein Brocken ihre Oberkante und kostete den dritten Stern (test/momente.py)
alt, neu = "N 3-13 0-6 10-11", "N 3-13 0-6 11"; assert a[6, "PS1"].count(alt) == 1; a[6, "PS1"] = a[6, "PS1"].replace(alt, neu)
# Level 10: In zwei von 24 Zuendmomenten fielen nur 72 % oder traf ein Brocken den linken Nachbarn. Ziel 70 wie in Level 9, und der Nachbar ist schmaler und beginnt zwei Bloecke weiter hinten: Der Schutt beruehrt ihn in keinem Moment mehr
for alt, neu in (("ziel=75", "ziel=70"), ("N 0-3 0-6 7-11", "N 0-2 0-6 9-11")): assert b[10, "PS1"].count(alt) == 1; b[10, "PS1"] = b[10, "PS1"].replace(alt, neu)
z = liste(H / "zusatz.txt"); t = "\n".join((z if n > 12 else b if n in (10, 11) else a)[n, "PS1"] for n in range(1, 18))
with tempfile.TemporaryDirectory() as d:
    q = Path(d) / "liste.md"; q.write_text("## Anhang\n" + t); subprocess.run(["node", str(W / "kern2/level/erzeuge.mjs"), d], env=os.environ | {"LV_ENTWURF": str(q)}, check=True)
    c = (Path(d) / "level_ps1.c").read_text().replace("Erzeugt von erzeuge.mjs aus kern2/level/LISTEN.md.", "Erzeugt von level/bauen.py (kern2/level/LISTEN.md, 10 und 11 aus erweiterung/inhalt/level/haeuser.txt).")
    # Level 9: Die Wege aus kern2 gewinnen in diesem Spiel nicht verlaesslich (A nie, B dreimal von vier mit drei Sternen). Diese beiden 48 von 48, mac/mac.sh level 9 48 2/8/4 und 23/8/4
    for n, alt, neu in (("A", "1, 9, 4", "2, 8, 4"), ("B", "22, 9, 4", "23, 8, 4")):
        a = f"w9{n}[] = {{{{LV_LADUNG, {alt}, 3, 1}}"; assert c.count(a) == 1; c = c.replace(a, a.replace(alt, neu).replace(", 3, 1}", ", 2, 1}"))
    # Level 9: Die Mitte der Bruecke faellt nach vorn, das Sandbett lag nur genau darunter. In einem von 24 Zuendmomenten riss deshalb das Band (44 % draussen). Jetzt reicht es vier Bloecke nach vorn und einen nach hinten
    alt = "sand9[] = {{0, 23, 3, 7}}"; assert c.count(alt) == 1; c = c.replace(alt, "sand9[] = {{0, 23, -1, 8}}")
    # Level 3 und 6: Das Startkreuz lag hier auf dem Schuppen und auf der Mauer davor, der erste Druck kostete den Stern fuer den heilen Nachbarn. Hoeher liegt es auf dem Haus; in Level 6 auf Hoehe 4, weil eine einzelne Ladung auf 2 oder 3 schon gewinnt
    for n, alt, neu in ((3, "12, 1, 7", "12, 2, 7"), (6, "8, 1, 3", "8, 4, 3")):
        z = [s for s in c.splitlines() if s.startswith("  {") and "WEGE(" in s][n - 1]; assert z.count(alt) == 1, z; c = c.replace(z, z.replace(alt, neu))
    (H / "level_ps1.c").write_text(c)
