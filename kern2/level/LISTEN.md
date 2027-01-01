# Baulisten für kern2 (PS1 und N64)

Level 1 bis 8 Grundspiel, 9 bis 12 Brücke, Wasserturm, Kirche und Silo, 13 Schadenskarte, 14 bis 17 Stahlbauten (siehe `erweiterung/stahl/level/STAHL.md`). Das SNES hat eigene Listen in `konsolen/snes/gross/level`.

## Anhang: Baulisten und Lösungen

- `@Level Konsole Name [feuer] [ladung3]` beginnt ein Haus. `ladung3`: kleine Ladung, Radius 3 halbe Blöcke.
- `Z`, `H`, `B`, `G`, `.` mit `x y z` füllt einen Kasten mit Ziegel, Holz, Beton, Glas oder Luft. `1-8` ist ein Bereich. Spätere Zeilen überschreiben frühere. `W` davor: nur die vier Außenwände des Kastens.
- `N x y z`: Nachbar oder anderes, das heil bleiben soll. Darf außerhalb des Hausrasters liegen, auch negativ.
- Lösungen `A`, `B`, `C`; Fallen `X`, `Y`, `Z`, `W`; Proben `P`, `Q`, `V`. Eine Fallenzeile erkennt man am Doppelpunkt (`Z:`).
- `L x/y/z [Stufe]` Ladung, ohne Zahl Stufe 1. `H x/y/z [4x]` Hammerschläge je Block, ohne Zahl 2. `K x/y/z z+` Kanonenschüsse nach hinten. `ZUEND` zündet, `RUHE` wartet, bis nichts mehr passiert.
- `T hammer= kanone= ladung= ziel= sparsam= [zuendungen=1] [startx= starty= startz=]`: Werkzeug, Ziel in Prozent, Grenze für „Sparsam“, erstes Zielkreuz (ohne Angabe der erste Schritt von A). `SAND vorn|links|unten|seiten`: wo das Sandbett liegt.
- Stahl: `S` ist ein Stahlblock. `ZUG a b` (nur Zug) und `STREBE a b` (Zug und Druck, knickt aus) sind Stäbe zwischen zwei Zellen. `R x y z`: dieser Teil des Hauses soll stehen bleiben. `G` hinter `N x y z`: Nachbar aus Glas.
- Stahl-Schritte: `BRENNE x/y/z` Stahlblock (12 s), `SCHNEIDE a-b` Stab (2 s), `SEIL x/y/z x- 40` Winde mit Kraft in Blockgewichten, `STUETZE x/y/z` darunterstellen, `FORT x/y/z` wieder weg. Vorrat: `gas=` (Stab 2, Stahlblock 12), `seil=`, `stuetzen=`.
- `SAND ecke` und `SAND rechts`: Sandbett über Eck und rechts.
- Fallen dürfen mehr Werkzeug nutzen, als das Level gibt. Sie prüfen nur die Richtung.
- **Diese Listen sind die Quelle.** Nach jeder Änderung `node erzeuge.mjs`, `node pruefe.mjs --alle` und `node billig.mjs --level N`; die Tabellen `level_*.c` entstehen daraus.

```
@1 PS1 Auf vier Beinen
T hammer=24 kanone=6 ladung=0 ziel=70 sparsam=14
SAND vorn
Z 5-6 0-3 2-4
Z 9-10 0-3 2-4
Z 5-6 0-3 7-9
Z 9-10 0-3 7-9
B 4-11 4 2-9
WH 4-11 5-8 2-9
H 4-11 9 2-9
G 6 6 2
G 9 6 2
G 4 6 5-6
G 11 6 5-6
G 6 6 9
G 9 6 9
WZ 4-11 5 2-9
N 14-20 0-6 2-9
A: H 5-6/0/2, H 9-10/0/2, H 5/0/3, H 10/0/3, H 6/0/3
B: K 5/0/2 z+, K 10/0/2 z+, H 6/0/2, H 9/0/2, H 6/0/3
X: H 9-10/1/2-4, H 9-10/1/7-9

@1 N64 Auf vier Beinen
T hammer=24 kanone=6 ladung=0 ziel=70 sparsam=14
SAND vorn
Z 4-5 0-4 2-4
Z 10-11 0-4 2-4
Z 4-5 0-4 7-9
Z 10-11 0-4 7-9
B 3-12 5 2-9
WH 3-12 6-9 2-9
H 3-12 10 2-9
H 3-12 11 3-8
H 3-12 12 5-6
N 15-21 0-7 2-10
A: H 4-5/1/2, H 10-11/1/2, H 4/1/3, H 11/1/3
B: K 4/1/2 z+, K 11/1/2 z+, H 5/1/2, H 10/1/2
X: H 10-11/1/2-4, H 11/1/7-9, H 10/1/7-9

@2 PS1 Laden
T hammer=28 kanone=0 ladung=2 ziel=70 sparsam=18 startx=7 starty=1 startz=2
SAND vorn
Z 2-3 0-3 2-11
WZ 2-11 0-3 2-11
. 5-6 0-3 2
. 8-9 0-3 2
G 5-6 0-2 2
G 8-9 0-2 2
B 2-11 4 2-11
WH 2-11 5-9 2-11
G 4-5 6 2
G 8-9 6 2
G 11 6 6-7
H 2-11 10 2-11
N 15-21 0-7 2-11
A: H 7/1/2, H 10-11/1/2, L 11/1/5, L 2/1/4, ZUEND
B: H 7/1/2, L 2/1/4, L 11/1/4, ZUEND
P: H 2-3/1/2, H 10-11/1/2, H 7/1/2
X: H 7/1/2, H 10-11/1/2, H 6-7/1/11, L 11/1/4, L 11/1/9, ZUEND

@2 N64 Laden
T hammer=28 kanone=0 ladung=2 ziel=70 sparsam=18 startx=7 starty=1 startz=2
SAND vorn
Z 2-3 0-3 2-11
WZ 2-11 0-3 2-11
. 5-6 0-3 2
. 8-9 0-3 2
G 5-6 0-2 2
G 8-9 0-2 2
B 2-11 4 2-11
WH 2-11 5-9 2-11
G 4-5 6 2
G 8-9 6 2
G 11 6 6-7
H 2-11 10 2-11
H 2-11 11 5-8
N 15-21 0-8 2-13
A: H 7/1/2, H 10-11/1/2, L 11/1/5, L 3/1/4, ZUEND
B: H 7/1/2, L 2/1/4, L 11/1/4, ZUEND
P: H 2-3/1/2, H 10-11/1/2, H 7/1/2
X: H 7/1/2, H 10-11/1/2, H 7/1/11, H 11/1/7, L 11/1/4, L 11/1/10, ZUEND

@3 PS1 Schornstein
T hammer=14 kanone=0 ladung=2 ziel=75 sparsam=9 startx=12 starty=1 startz=7
SAND links
WZ 9-12 0-11 7-10
N 14-20 0-6 4-11
N 8-14 0-3 0-1
A: L 9/1/9, ZUEND
B: H 9/0/7-10
X: L 12/1/7, L 12/1/10, ZUEND
Y: L 9/1/7, L 12/1/7, ZUEND

@3 N64 Schornstein
T hammer=20 kanone=0 ladung=2 ziel=75 sparsam=9 startx=14 starty=1 startz=11
SAND links
WZ 10-14 0-15 11-15
N 18-23 0-9 6-15
N 8-16 0-4 0-4
A: L 10/1/13, ZUEND
B: H 10/1/11, L 10/1/13, ZUEND
X: L 14/1/11, L 14/1/15, H 14/1/13, ZUEND
Y: L 10/1/11, L 14/1/11, H 12/1/11, ZUEND

@4 PS1 Luecke
T hammer=12 kanone=0 ladung=4 ziel=90 sparsam=24 startx=6 starty=1 startz=3
SAND unten
KAM neigung=230
Z 5-7 0-3 3-4
Z 10-12 0-3 3-4
Z 5-7 0-3 7-8
Z 10-12 0-3 7-8
H 5-12 4 3-8
WH 5-12 5-9 3-8
H 5-12 10 3-8
N 15-18 0-7 3-11
N 5-12 0-7 11-11
N 0-2 0-7 3-8
N 5-12 0-2 0-0
A: L 6/1/3, L 11/1/3, L 6/1/7, L 11/1/7, ZUEND
B: H 5-7/1/3, L 11/0/3, L 6/0/7, L 11/0/7, ZUEND
X: L 6/1/3, L 11/1/3, ZUEND
Y: L 6/1/3, L 11/1/7, ZUEND
Z: L 6/1/3, L 11/1/3, L 6/1/7 3, L 11/1/7 3, ZUEND

@4 N64 Luecke
T hammer=12 kanone=0 ladung=4 ziel=90 sparsam=24 startx=8 starty=1 startz=6
SAND unten
KAM neigung=230
Z 7-9 0-3 6-7
Z 12-14 0-3 6-7
Z 7-9 0-3 10-11
Z 12-14 0-3 10-11
B 7-14 4 6-11
WH 7-14 5-9 6-11
H 7-14 10 6-11
N 17-20 0-7 6-14
N 7-14 0-7 14-14
N 2-4 0-7 6-11
N 7-14 0-2 3-3
A: L 8/1/6, L 13/1/6, L 8/1/10, L 13/1/10, ZUEND
B: L 9/2/6, L 12/0/6, L 9/0/10, L 12/2/10, ZUEND
X: L 8/1/6, L 13/1/6, ZUEND
Y: L 8/1/6, L 13/1/10, ZUEND
Z: L 8/1/6, L 13/1/6, L 8/1/10 3, L 13/1/10 3, ZUEND

@5 PS1 Pfeiler
T hammer=36 kanone=0 ladung=2 ziel=70 sparsam=20 startx=2 starty=0 startz=1
SAND vorn
B 2-3 0-3 1-3
B 12-13 0-3 1-3
WB 2-13 0-3 7-10
B 2-13 4 1-10
WB 2-13 5-6 1-10
G 4-5 6 1
G 10-11 6 1
G 13 6 5-6
H 2-13 7 1-10
N 16-22 0-6 3-9
X: L 2/1/1, L 13/1/1, ZUEND
A: H 2-3/0/1, H 12-13/0/1, L 2/0/2, L 13/0/2, ZUEND
B: H 3/0/1, H 12/0/1, L 2/0/1, L 13/0/1, ZUEND

@5 N64 Pfeiler
T hammer=36 kanone=0 ladung=2 ziel=70 sparsam=20 startx=2 starty=0 startz=1
SAND vorn
B 2-3 0-3 1-3
B 12-13 0-3 1-3
WB 2-13 0-3 7-10
B 2-13 4 1-10
WB 2-13 5-6 1-10
G 4-5 6 1
G 10-11 6 1
G 13 6 5-6
H 2-13 7 1-10
H 2-13 8 5-6
N 17-23 0-8 2-11
X: L 2/1/1, L 13/1/1, ZUEND
A: H 2-3/0/1, H 12-13/0/1, L 2/0/2, L 13/0/2, ZUEND
B: H 3/0/1, H 12/0/1, L 2/0/1, L 13/0/1, ZUEND

@6 PS1 Falten
T hammer=0 kanone=0 ladung=4 ziel=70 sparsam=18 zuendungen=1 startx=8 starty=1 startz=3
SAND seiten
WZ 6-11 0-11 3-7
B 6-11 9-11 3-7
B 6 0-2 3
B 11 0-2 3
N 16-20 0-7 1-11
N 3-13 0-6 10-11
N 0-1 0-5 1-9
N 6-11 0-2 0-0
A: L 6/7/3 1, L 6/7/7 1, L 11/2/5 3, ZUEND
B: L 11/7/3 1, L 11/7/7 1, L 6/2/5 3, ZUEND
V: L 6/7/3 1, L 6/7/7 1, L 11/1/3 2, L 11/1/7 2, ZUEND
X: L 6/1/3, L 6/1/7, ZUEND
Y: L 6/7/3 1, L 6/7/7 1, L 11/1/3 1, L 11/1/7 1, ZUEND
Z: L 11/1/3 1, L 11/1/7 1, L 6/7/3 3, L 6/7/7 3, ZUEND
W: L 6/1/7, L 9/1/7, L 11/1/7, ZUEND

@6 N64 Falten
T hammer=0 kanone=0 ladung=4 ziel=70 sparsam=18 zuendungen=1 startx=11 starty=1 startz=9
SAND seiten
WZ 9-14 0-11 9-13
B 9-14 10-11 9-13
B 9 0-2 9
B 14 0-2 9
N 19-23 0-8 7-20
N 6-16 0-8 16-18
N 2-4 0-6 7-15
N 9-14 0-3 4-6
A: L 9/7/9 1, L 9/7/13 1, L 14/2/11 3, ZUEND
B: L 14/7/9 1, L 14/7/13 1, L 9/2/11 3, ZUEND
V: L 9/7/10 1, L 9/7/12 1, L 14/1/10 2, L 14/1/12 2, ZUEND
X: L 9/1/10, L 9/1/12, ZUEND
Y: L 9/7/10 1, L 9/7/12 1, L 14/1/10 1, L 14/1/12 1, ZUEND
Z: L 14/1/10 1, L 14/1/12 1, L 9/7/10 3, L 9/7/12 3, ZUEND
W: L 9/1/13, L 12/1/13, L 14/1/13, ZUEND

@7 PS1 Speicher feuer
T hammer=4 kanone=0 ladung=1 ziel=60 sparsam=9 startx=7 starty=5 startz=1
SAND vorn
WB 2-13 0-3 8-9
H 2-3 0-3 1-2
H 7-8 0-3 1
H 12-13 0-3 1-2
B 2-13 4 1-9
WB 2-13 5-6 1-9
H 2-13 7 1-9
N 16-22 0-6 3-9
A: L 2/1/1, ZUEND
B: H 12/0/1, L 2/2/1, ZUEND
C: H 7/1/1, L 2/1/1, ZUEND
X: H 2-3/1/1, H 12-13/1/1

@7 N64 Speicher feuer
T hammer=4 kanone=0 ladung=1 ziel=60 sparsam=9 startx=7 starty=5 startz=1
SAND vorn
WB 2-13 0-3 8-9
H 2-3 0-3 1-2
H 7-8 0-3 1
H 12-13 0-3 1-2
B 2-13 4 1-9
WB 2-13 5-6 1-9
H 2-13 7 1-9
H 2-13 8 4-6
N 18-23 0-7 3-12
A: L 2/1/1, ZUEND
B: H 12/0/1, L 2/2/1, ZUEND
C: H 7/1/1, L 2/1/1, ZUEND
D: L 13/1/1, ZUEND
X: H 2-3/1/1, H 12-13/1/1

@8 PS1 Hotel
T hammer=20 kanone=2 ladung=3 ziel=80 sparsam=26 startx=5 starty=5 startz=0
SAND vorn
Z 0-2 0-2 0-1
Z 7-9 0-2 0-1
Z 0-2 0-2 4-5
Z 7-9 0-2 4-5
WB 0-9 0-2 9-11
B 0-9 3 0-11
WH 0-9 4-6 0-11
H 0-9 7 0-11
WH 0-9 8-9 0-11
H 0-9 10 0-11
G 2-3 5 0
G 6-7 5 0
G 9 5 3-4
G 9 5 7-8
N 13-19 0-7 3-11
A: K 0/0/4 x+, K 0/0/5 x+, L 1/1/0, L 8/1/0, L 8/1/4, ZUEND
B: K 9/0/4 x-, K 9/0/5 x-, L 1/1/0, L 8/1/0, L 1/1/4, ZUEND
V: L 1/1/0, L 8/1/0, ZUEND

@8 N64 Hotel
T hammer=20 kanone=2 ladung=3 ziel=80 sparsam=26 startx=5 starty=5 startz=0
SAND vorn
Z 0-2 0-2 0-1
Z 7-9 0-2 0-1
Z 0-2 0-2 4-5
Z 7-9 0-2 4-5
WB 0-9 0-2 9-11
B 0-9 3 0-11
WH 0-9 4-6 0-11
H 0-9 7 0-11
WH 0-9 8-9 0-11
WH 0-9 10-11 0-11
H 0-9 12 0-11
G 2-3 5 0
G 6-7 5 0
G 9 5 3-4
G 9 5 7-8
N 14-20 0-9 2-14
A: K 0/0/4 x+, K 0/0/5 x+, L 1/1/0, L 8/1/0, L 8/1/4, ZUEND
B: K 9/0/4 x-, K 9/0/5 x-, L 1/1/0, L 8/1/0, L 1/1/4, ZUEND
C: H 0-2/1/0-1, L 8/1/0, L 1/1/4, L 8/1/4, ZUEND
V: L 1/1/0, L 8/1/0, ZUEND
X: L 8/1/0, L 8/1/4, L 9/1/9, ZUEND

@9 PS1 Bruecke
T hammer=20 kanone=2 ladung=2 ziel=70 sparsam=9 startx=11 starty=7 startz=4
SAND unten
Z 0-1 0-5 4-6
Z 22-23 0-5 4-6
H 0-1 6 4-6
H 22-23 6 4-6
B 3-4 0-6 3-7
B 19-20 0-6 3-7
B 0-9 7 4-6
B 14-23 7 4-6
H 10 7 4-6
H 13 7 4-6
B 11-12 7 4-6
B 5 6 4-6
B 18 6 4-6
H 3-20 8 4
H 3-20 8 6
Z 11-12 8-9 4-6
Z 0-2 8-11 4-6
Z 21-23 8-11 4-6
H 7-16 8 4
H 5 6 4-6
H 2 6 4-6
H 18 6 4-6
H 21 6 4-6
N 8-15 0-2 10-11
A: L 1/9/4, ZUEND
B: L 22/9/4, ZUEND
X: L 11/7/4, L 12/7/6, ZUEND
Y: L 4/1/4, L 19/1/4, ZUEND
Z: L 1/9/4, L 22/9/4, ZUEND

@10 PS1 Wasserturm
T hammer=20 kanone=2 ladung=2 ziel=75 sparsam=10 startx=9 starty=7 startz=4
SAND ecke
Z 9-10 0-5 4-5
Z 13-14 0-5 4-5
Z 9-10 0-5 8-9
Z 13-14 0-5 8-9
B 9-14 6 3-10
B 8-15 6 4-9
H 9-14 7-9 3-10
H 8-15 7-9 4-9
Z 10-13 7-8 5-8
H 9-14 10 4-9
H 10-13 11 5-8
N 19-23 0-7 4-11
N 0-3 0-6 7-11
N 16-22 0-2 0-0
A: L 9/1/4, H 9/1/8, H 13/1/4, ZUEND
B: H 9/1/8, H 13/1/4, K 9/1/4 z+
X: L 9/1/4, L 9/1/8, ZUEND
V: L 9/1/4, L 13/1/4, ZUEND
Y: L 9/1/4, ZUEND

@11 PS1 Kirche
T hammer=20 kanone=2 ladung=2 ziel=65 sparsam=12 startx=3 starty=1 startz=3
SAND unten
WZ 3-6 0-9 3-6
B 3-6 8-9 3-6
H 3-6 10 3-6
H 4-5 11 4-5
WZ 8-19 0-4 1-8
G 9-10 1-4 1
G 12-13 1-4 1
G 15-16 1-4 1
G 9-10 1-4 8
G 12-13 1-4 8
G 15-16 1-4 8
. 8 0-3 4-5
G 19 1-4 3-6
H 8-19 5 1-8
H 8-19 6 2-7
H 8-19 7 3-6
N 0-1 0-4 8-11
A: L 6/1/3, L 6/1/6, ZUEND
B: L 6/2/3, L 6/1/6, ZUEND
C: L 6/5/3, L 6/5/6, ZUEND
X: L 3/1/3, L 3/1/6, ZUEND
Y: L 9/1/1, L 17/1/1, ZUEND

@12 PS1 Silo
T hammer=20 kanone=0 ladung=2 ziel=75 sparsam=12 startx=12 starty=1 startz=4
SAND links
Z 7-8 0-2 4-5
Z 7-8 0-2 8-9
Z 12-13 0-2 4-5
Z 12-13 0-2 8-9
Z 17-18 0-2 4-5
Z 17-18 0-2 8-9
H 7-18 3 4-9
WH 7-10 4-10 4-9
WH 11-14 4-10 4-9
WH 15-18 4-10 4-9
Z 8-9 4-10 5-8
H 7-18 11 4-9
N 21-23 0-6 2-11
A: L 7/1/4, L 7/1/9, ZUEND
B: L 7/0/4, H 7/0/8-9, ZUEND
X: L 18/1/4, L 18/1/9, ZUEND
Y: L 12/1/4, L 12/1/9, ZUEND

@9 N64 Bruecke
T hammer=20 kanone=2 ladung=2 ziel=70 sparsam=9 startx=11 starty=9 startz=10
SAND unten
Z 0-1 0-7 10-12
Z 22-23 0-7 10-12
H 0-1 8 10-12
H 22-23 8 10-12
B 3-4 0-8 9-13
B 19-20 0-8 9-13
B 0-9 9 10-12
B 14-23 9 10-12
H 10 9 10-12
H 13 9 10-12
B 11-12 9 10-12
H 2 8 10-12
H 5 8 10-12
H 18 8 10-12
H 21 8 10-12
H 3-20 10 10
H 3-20 10 12
H 7-16 10 10
Z 11-12 10-11 10-12
Z 0-2 10-12 10-12
Z 21-23 10-12 10-12
N 8-15 0-2 17-20
A: L 1/11/10, ZUEND
B: L 22/11/10, ZUEND
X: L 11/9/10, L 12/9/12, ZUEND
Y: L 4/1/9, L 19/1/9, ZUEND
Z: L 1/11/10, L 22/11/10, ZUEND

@10 N64 Wasserturm
T hammer=20 kanone=2 ladung=2 ziel=75 sparsam=10 startx=10 starty=9 startz=8
SAND ecke
Z 9-10 0-7 9-10
Z 13-14 0-7 9-10
Z 9-10 0-7 13-14
Z 13-14 0-7 13-14
B 9-14 8 8-15
B 8-15 8 9-14
H 9-14 9-11 8-15
H 8-15 9-11 9-14
Z 10-13 9 10-13
H 9-14 12 9-14
H 10-13 13 10-13
H 11-12 14 11-12
N 19-23 0-9 9-18
N 0-4 0-8 14-20
N 12-20 0-4 2-4
A: L 9/1/9, H 9/1/13, H 13/1/9, ZUEND
B: H 9/1/13, H 13/1/9, K 9/1/9 z+
X: L 9/1/9, L 9/1/13, ZUEND
V: L 9/1/9, L 13/1/9, ZUEND
Y: L 9/1/9, ZUEND

@11 N64 Kirche
T hammer=20 kanone=2 ladung=2 ziel=70 sparsam=12 startx=2 starty=1 startz=8
SAND unten
WZ 2-5 0-11 8-11
B 2-5 10-11 8-11
H 2-5 12 8-11
H 3-4 13-15 9-10
WZ 7-20 0-4 6-13
G 8-9 1-4 6
G 11-12 1-4 6
G 14-15 1-4 6
G 17-18 1-4 6
G 8-9 1-4 13
G 11-12 1-4 13
G 14-15 1-4 13
G 17-18 1-4 13
. 7 0-3 9-10
G 20 1-4 8-11
H 7-20 5 6-13
H 7-20 6 7-12
H 7-20 7 8-11
H 7-20 8 9-10
N 0-1 0-5 15-20
A: L 5/1/8, L 5/1/11, ZUEND
B: L 5/2/8, L 5/2/11, ZUEND
C: L 5/5/8, L 5/5/11, ZUEND
X: L 2/1/8, L 2/1/11, ZUEND
Y: L 8/1/6, L 17/1/6, ZUEND

@12 N64 Silo
T hammer=20 kanone=0 ladung=2 ziel=75 sparsam=12 startx=12 starty=1 startz=9
SAND links
Z 5-6 0-2 9-10
Z 5-6 0-2 13-14
Z 11-12 0-2 9-10
Z 11-12 0-2 13-14
Z 17-18 0-2 9-10
Z 17-18 0-2 13-14
H 5-18 3 9-14
WH 5-8 4-11 9-14
WH 10-13 4-11 9-14
WH 15-18 4-11 9-14
H 9 4-11 10-13
H 14 4-11 10-13
Z 6-7 4-10 10-13
H 5-18 12 9-14
H 10-13 13-14 10-13
N 21-23 0-8 5-17
A: L 5/1/9, L 5/1/14, ZUEND
B: L 5/1/9, H 5/1/13-14, ZUEND
X: L 18/1/9, L 18/1/14, ZUEND
Y: L 11/1/9, L 11/1/14, ZUEND

@13 PS1 Marktplatz
T hammer=0 kanone=0 ladung=3 ziel=70 sparsam=18 startx=5 starty=1 startz=3
SAND unten
WZ 2-5 0-10 3-6
B 2-5 9-10 3-6
H 2-5 11 3-6
Z 7 0-2 1-8
Z 10 0-2 1
Z 13 0-2 1
Z 10 0-2 8
Z 13 0-2 8
Z 15 0-2 1-8
G 8-9 0-2 1
G 11-12 0-2 1
G 14 0-2 1
G 8-9 0-2 8
G 11-12 0-2 8
G 14 0-2 8
G 15 0-2 3-6
H 7-15 3 1-8
WZ 7-15 4-5 1-8
G 8-9 4 1
G 11-12 4 1
H 7-15 6 1-8
H 15 0-1 4-5
Z 17 0-3 2-3
Z 22 0-3 2-3
Z 17 0-3 6-7
Z 22 0-3 6-7
B 17-22 4 2-7
H 17-22 5-7 2-7
Z 19-20 5-6 4-5
H 18-21 8 3-6
H 19-20 9 4-5
H 8-9 0 10
H 11-12 0 0
H 19-20 0 4
H 0-1 0 5
A: L 5/1/3, L 5/1/6, ZUEND
B: L 5/1/3, L 5/1/6, L 5/8/4, ZUEND
C: L 5/2/3, L 5/2/6, ZUEND
X: L 2/1/3, L 2/1/6, ZUEND
Y: L 3/1/3, L 4/1/6, ZUEND
Z: L 3/1/3, L 5/1/3, ZUEND

@13 N64 Marktplatz
T hammer=0 kanone=0 ladung=3 ziel=70 sparsam=18 startx=5 starty=1 startz=9
SAND unten
WZ 2-5 0-13 9-12
B 2-5 12-13 9-12
H 2-5 14 9-12
Z 7 0-2 7-14
Z 10 0-2 7
Z 13 0-2 7
Z 10 0-2 14
Z 13 0-2 14
Z 15 0-2 7-14
G 8-9 0-2 7
G 11-12 0-2 7
G 14 0-2 7
G 8-9 0-2 14
G 11-12 0-2 14
G 14 0-2 14
G 15 0-2 9-12
H 7-15 3 7-14
WZ 7-15 4-6 7-14
G 8-9 5-6 7
G 11-12 5-6 7
G 8-9 5-6 14
G 11-12 5-6 14
H 7-15 7 7-14
H 7-15 8 8-13
H 15 0-1 10-11
Z 17 0-5 8-9
Z 22 0-5 8-9
Z 17 0-5 12-13
Z 22 0-5 12-13
B 17-22 6 8-13
H 17-22 7-9 8-13
Z 19-20 7-8 10-11
H 18-21 10 9-12
H 19-20 11 10-11
Z 1 0-2 14-20
Z 4 0-2 14
Z 6 0-2 14-20
Z 4 0-2 20
G 2-3 0-2 14
G 5 0-2 14
G 2-3 0-2 20
H 1-6 3 14-20
WZ 1-6 4-5 14-20
H 1-6 6 14-20
H 8-9 0 5
H 11-12 0 5
H 19-20 0 10
H 0-1 0 10
A: L 5/1/9, L 5/1/12, ZUEND
B: L 2/1/12, L 5/1/12, ZUEND
C: L 5/2/9, L 5/2/12, ZUEND
X: L 2/1/9, L 2/1/12, ZUEND
Y: L 3/1/9, L 4/1/12, ZUEND
Z: L 2/1/9, L 5/1/9, ZUEND

@14 PS1 Der Wasserturm
T hammer=0 kanone=0 ladung=0 ziel=70 sparsam=8 gas=8 seil=0 stuetzen=0
SAND links
S 7 0-7 5
S 12 0-7 5
S 7 0-7 10
S 12 0-7 10
B 6-13 8 4-11
WZ 6-13 9-10 4-11
H 6-13 11 4-11
STREBE 7/4/5 12/0/5
STREBE 12/4/5 7/0/5
STREBE 7/4/10 12/0/10
STREBE 12/4/10 7/0/10
STREBE 7/4/5 7/0/10
STREBE 7/4/10 7/0/5
STREBE 12/4/5 12/0/10
STREBE 12/4/10 12/0/5
STREBE 7/7/5 12/4/5
STREBE 12/7/5 7/4/5
STREBE 7/7/10 12/4/10
STREBE 12/7/10 7/4/10
STREBE 7/7/5 7/4/10
STREBE 7/7/10 7/4/5
STREBE 12/7/5 12/4/10
STREBE 12/7/10 12/4/5
N 17-21 0-7 4-11
N 0-13 0-2 0-2 G
A: SCHNEIDE 7/7/5-7/4/10, SCHNEIDE 7/7/10-7/4/5, SCHNEIDE 7/4/5-7/0/10, SCHNEIDE 7/4/10-7/0/5, RUHE
X: BRENNE 7/1/5, RUHE
Y: SCHNEIDE 7/4/5-7/0/10, SCHNEIDE 7/4/10-7/0/5, RUHE
Z: SCHNEIDE 7/7/5-12/4/5, SCHNEIDE 12/7/5-7/4/5, SCHNEIDE 7/4/5-12/0/5, SCHNEIDE 12/4/5-7/0/5, RUHE
W: SCHNEIDE 12/7/5-12/4/10, SCHNEIDE 12/7/10-12/4/5, SCHNEIDE 12/4/5-12/0/10, SCHNEIDE 12/4/10-12/0/5, RUHE

@15 PS1 Die Winde
T hammer=0 kanone=0 ladung=0 ziel=60 sparsam=12 gas=4 seil=1 stuetzen=0
SAND links
B 2-12 5 3-8
B 2-12 10 3-8
S 2 0-10 3
S 7 0-10 3
S 12 0-10 3
S 2 0-10 8
S 7 0-10 8
S 12 0-10 8
S 2-12 5 3
S 2-12 5 8
S 2-12 10 3
S 2-12 10 8
S 2 10 3-8
S 12 10 3-8
WZ 2-12 11 3-8
STREBE 2/5/3 7/0/3
STREBE 7/5/3 2/0/3
STREBE 2/5/8 7/0/8
STREBE 7/5/8 2/0/8
STREBE 2/10/3 7/5/3
STREBE 7/10/3 2/5/3
STREBE 2/10/8 7/5/8
STREBE 7/10/8 2/5/8
STREBE 2/5/3 2/0/8
STREBE 2/5/8 2/0/3
STREBE 12/5/3 12/0/8
STREBE 12/5/8 12/0/3
STREBE 2/10/3 2/5/8
STREBE 2/10/8 2/5/3
STREBE 12/10/3 12/5/8
STREBE 12/10/8 12/5/3
N 15-19 0-7 3-8
A: SCHNEIDE 7/5/3-2/0/3, SCHNEIDE 7/5/8-2/0/8, SEIL 2/10/5 x- 40, RUHE
B: SCHNEIDE 2/5/3-7/0/3, SCHNEIDE 2/5/8-7/0/8, SEIL 2/10/5 x- 40, RUHE
X: SEIL 2/10/5 x- 40, RUHE
Y: SCHNEIDE 7/10/3-2/5/3, SCHNEIDE 7/10/8-2/5/8, SEIL 2/10/5 x- 40, RUHE
Z: SCHNEIDE 7/5/3-2/0/3, SCHNEIDE 7/5/8-2/0/8, RUHE
W: SCHNEIDE 7/5/3-2/0/3, SCHNEIDE 7/5/8-2/0/8, SEIL 2/11/5 x- 40, RUHE
V: SCHNEIDE 7/5/3-2/0/3, SCHNEIDE 7/5/8-2/0/8, SEIL 12/10/5 x+ 40, RUHE

@16 PS1 Das Haengedach
T hammer=0 kanone=0 ladung=0 ziel=50 sparsam=22 gas=16 seil=0 stuetzen=2
SAND links
S 2 0-7 3
S 2 0-7 8
S 6 0-7 3
S 6 0-7 8
B 1-7 8 3-8
S 2-9 8 3
S 2-9 8 8
WZ 1-6 9-11 3-8
Z 14 0-4 3-8
B 8-14 5 3-8
STREBE 2/7/3 6/3/3
STREBE 6/7/3 2/3/3
STREBE 2/7/8 6/3/8
STREBE 6/7/8 2/3/8
STREBE 2/3/3 6/0/3
STREBE 6/3/3 2/0/3
STREBE 2/3/8 6/0/8
STREBE 6/3/8 2/0/8
STREBE 2/7/3 2/3/8
STREBE 2/7/8 2/3/3
STREBE 6/7/3 6/3/8
STREBE 6/7/8 6/3/3
STREBE 2/3/3 2/0/8
STREBE 2/3/8 2/0/3
STREBE 6/3/3 6/0/8
STREBE 6/3/8 6/0/3
ZUG 9/8/3 9/5/3
ZUG 9/8/8 9/5/8
R 8-14 5 3-8
A: STUETZE 9/5/3, STUETZE 9/5/8, BRENNE 2/1/3, RUHE
B: STUETZE 9/5/3, STUETZE 9/5/8, SCHNEIDE 9/8/3-9/5/3, SCHNEIDE 9/8/8-9/5/8, BRENNE 2/1/3, RUHE
X: BRENNE 2/1/3, RUHE
Y: STUETZE 9/5/3, BRENNE 2/1/3, RUHE
Z: SCHNEIDE 9/8/3-9/5/3, SCHNEIDE 9/8/8-9/5/8, BRENNE 2/1/3, RUHE
W: STUETZE 9/5/3, STUETZE 9/5/8, BRENNE 2/1/3, RUHE, FORT 9/5/3, FORT 9/5/8, RUHE
V: SCHNEIDE 9/8/3-9/5/3, RUHE

@17 PS1 Die haengende Halle
T hammer=0 kanone=0 ladung=0 ziel=60 sparsam=2 gas=4 seil=0 stuetzen=0
SAND links
S 2 0-8 2
S 7 0-8 2
S 12 0-8 2
S 2 0-8 9
S 7 0-8 9
S 12 0-8 9
S 2-12 9 2
S 2-12 9 9
S 4 9 3-8
S 7 9 3-8
S 10 9 3-8
B 4-10 4 4-7
WZ 4-10 5-6 4-7
STREBE 2/8/2 2/4/9
STREBE 2/4/2 2/0/9
STREBE 2/8/9 2/4/2
STREBE 2/4/9 2/0/2
STREBE 12/8/2 12/4/9
STREBE 12/4/2 12/0/9
STREBE 12/8/9 12/4/2
STREBE 12/4/9 12/0/2
STREBE 2/8/2 7/4/2
STREBE 2/4/2 7/0/2
STREBE 7/8/2 2/4/2
STREBE 7/4/2 2/0/2
STREBE 2/8/9 7/4/9
STREBE 2/4/9 7/0/9
STREBE 7/8/9 2/4/9
STREBE 7/4/9 2/0/9
ZUG 4/9/4 4/4/4
ZUG 4/9/7 4/4/7
ZUG 7/9/4 7/4/4
ZUG 7/9/7 7/4/7
ZUG 10/9/4 10/4/4
ZUG 10/9/7 10/4/7
N 14-18 0-3 3-8
A: SCHNEIDE 4/9/4-4/4/4, RUHE
B: SCHNEIDE 10/9/7-10/4/7, RUHE
X: SCHNEIDE 7/9/4-7/4/4, SCHNEIDE 7/9/7-7/4/7, RUHE
Y: SCHNEIDE 2/8/2-2/4/9, SCHNEIDE 2/8/9-2/4/2, RUHE

@14 N64 Der Wasserturm
T hammer=0 kanone=0 ladung=0 ziel=70 sparsam=8 gas=8 seil=0 stuetzen=0
SAND links
S 9 0-7 11
S 14 0-7 11
S 9 0-7 16
S 14 0-7 16
B 8-15 8 10-17
WZ 8-15 9-10 10-17
H 8-15 11 10-17
STREBE 9/4/11 14/0/11
STREBE 14/4/11 9/0/11
STREBE 9/4/16 14/0/16
STREBE 14/4/16 9/0/16
STREBE 9/4/11 9/0/16
STREBE 9/4/16 9/0/11
STREBE 14/4/11 14/0/16
STREBE 14/4/16 14/0/11
STREBE 9/7/11 14/4/11
STREBE 14/7/11 9/4/11
STREBE 9/7/16 14/4/16
STREBE 14/7/16 9/4/16
STREBE 9/7/11 9/4/16
STREBE 9/7/16 9/4/11
STREBE 14/7/11 14/4/16
STREBE 14/7/16 14/4/11
N 19-23 0-7 10-17
N 2-15 0-2 3-5 G
A: SCHNEIDE 9/7/11-9/4/16, SCHNEIDE 9/7/16-9/4/11, SCHNEIDE 9/4/11-9/0/16, SCHNEIDE 9/4/16-9/0/11, RUHE
X: BRENNE 9/1/11, RUHE
Y: SCHNEIDE 9/4/11-9/0/16, SCHNEIDE 9/4/16-9/0/11, RUHE
Z: SCHNEIDE 9/7/11-14/4/11, SCHNEIDE 14/7/11-9/4/11, SCHNEIDE 9/4/11-14/0/11, SCHNEIDE 14/4/11-9/0/11, RUHE
W: SCHNEIDE 14/7/11-14/4/16, SCHNEIDE 14/7/16-14/4/11, SCHNEIDE 14/4/11-14/0/16, SCHNEIDE 14/4/16-14/0/11, RUHE

@15 N64 Die Winde
T hammer=0 kanone=0 ladung=0 ziel=60 sparsam=12 gas=4 seil=1 stuetzen=0
SAND links
B 6-16 5 9-14
B 6-16 10 9-14
S 6 0-10 9
S 11 0-10 9
S 16 0-10 9
S 6 0-10 14
S 11 0-10 14
S 16 0-10 14
S 6-16 5 9
S 6-16 5 14
S 6-16 10 9
S 6-16 10 14
S 6 10 9-14
S 16 10 9-14
WZ 6-16 11 9-14
STREBE 6/5/9 11/0/9
STREBE 11/5/9 6/0/9
STREBE 6/5/14 11/0/14
STREBE 11/5/14 6/0/14
STREBE 6/10/9 11/5/9
STREBE 11/10/9 6/5/9
STREBE 6/10/14 11/5/14
STREBE 11/10/14 6/5/14
STREBE 6/5/9 6/0/14
STREBE 6/5/14 6/0/9
STREBE 16/5/9 16/0/14
STREBE 16/5/14 16/0/9
STREBE 6/10/9 6/5/14
STREBE 6/10/14 6/5/9
STREBE 16/10/9 16/5/14
STREBE 16/10/14 16/5/9
N 19-23 0-7 9-14
A: SCHNEIDE 11/5/9-6/0/9, SCHNEIDE 11/5/14-6/0/14, SEIL 6/10/11 x- 40, RUHE
B: SCHNEIDE 6/5/9-11/0/9, SCHNEIDE 6/5/14-11/0/14, SEIL 6/10/11 x- 40, RUHE
X: SEIL 6/10/11 x- 40, RUHE
Y: SCHNEIDE 11/10/9-6/5/9, SCHNEIDE 11/10/14-6/5/14, SEIL 6/10/11 x- 40, RUHE
Z: SCHNEIDE 11/5/9-6/0/9, SCHNEIDE 11/5/14-6/0/14, RUHE
W: SCHNEIDE 11/5/9-6/0/9, SCHNEIDE 11/5/14-6/0/14, SEIL 6/11/11 x- 40, RUHE
V: SCHNEIDE 11/5/9-6/0/9, SCHNEIDE 11/5/14-6/0/14, SEIL 16/10/11 x+ 40, RUHE

@16 N64 Das Haengedach
T hammer=0 kanone=0 ladung=0 ziel=50 sparsam=22 gas=16 seil=0 stuetzen=2
SAND links
S 7 0-7 9
S 7 0-7 14
S 11 0-7 9
S 11 0-7 14
B 6-12 8 9-14
S 7-14 8 9
S 7-14 8 14
WZ 6-11 9-11 9-14
Z 19 0-4 9-14
B 13-19 5 9-14
STREBE 7/7/9 11/3/9
STREBE 11/7/9 7/3/9
STREBE 7/7/14 11/3/14
STREBE 11/7/14 7/3/14
STREBE 7/3/9 11/0/9
STREBE 11/3/9 7/0/9
STREBE 7/3/14 11/0/14
STREBE 11/3/14 7/0/14
STREBE 7/7/9 7/3/14
STREBE 7/7/14 7/3/9
STREBE 11/7/9 11/3/14
STREBE 11/7/14 11/3/9
STREBE 7/3/9 7/0/14
STREBE 7/3/14 7/0/9
STREBE 11/3/9 11/0/14
STREBE 11/3/14 11/0/9
ZUG 14/8/9 14/5/9
ZUG 14/8/14 14/5/14
R 13-19 5 9-14
A: STUETZE 14/5/9, STUETZE 14/5/14, BRENNE 7/1/9, RUHE
B: STUETZE 14/5/9, STUETZE 14/5/14, SCHNEIDE 14/8/9-14/5/9, SCHNEIDE 14/8/14-14/5/14, BRENNE 7/1/9, RUHE
X: BRENNE 7/1/9, RUHE
Y: STUETZE 14/5/9, BRENNE 7/1/9, RUHE
Z: SCHNEIDE 14/8/9-14/5/9, SCHNEIDE 14/8/14-14/5/14, BRENNE 7/1/9, RUHE
W: STUETZE 14/5/9, STUETZE 14/5/14, BRENNE 7/1/9, RUHE, FORT 14/5/9, FORT 14/5/14, RUHE
V: SCHNEIDE 14/8/9-14/5/9, RUHE

@17 N64 Die haengende Halle
T hammer=0 kanone=0 ladung=0 ziel=60 sparsam=2 gas=4 seil=0 stuetzen=0
SAND links
S 6 0-8 8
S 11 0-8 8
S 16 0-8 8
S 6 0-8 15
S 11 0-8 15
S 16 0-8 15
S 6-16 9 8
S 6-16 9 15
S 8 9 9-14
S 11 9 9-14
S 14 9 9-14
B 8-14 4 10-13
WZ 8-14 5-6 10-13
STREBE 6/8/8 6/4/15
STREBE 6/4/8 6/0/15
STREBE 6/8/15 6/4/8
STREBE 6/4/15 6/0/8
STREBE 16/8/8 16/4/15
STREBE 16/4/8 16/0/15
STREBE 16/8/15 16/4/8
STREBE 16/4/15 16/0/8
STREBE 6/8/8 11/4/8
STREBE 6/4/8 11/0/8
STREBE 11/8/8 6/4/8
STREBE 11/4/8 6/0/8
STREBE 6/8/15 11/4/15
STREBE 6/4/15 11/0/15
STREBE 11/8/15 6/4/15
STREBE 11/4/15 6/0/15
ZUG 8/9/10 8/4/10
ZUG 8/9/13 8/4/13
ZUG 11/9/10 11/4/10
ZUG 11/9/13 11/4/13
ZUG 14/9/10 14/4/10
ZUG 14/9/13 14/4/13
N 18-22 0-3 9-14
A: SCHNEIDE 8/9/10-8/4/10, RUHE
B: SCHNEIDE 14/9/13-14/4/13, RUHE
X: SCHNEIDE 11/9/10-11/4/10, SCHNEIDE 11/9/13-11/4/13, RUHE
Y: SCHNEIDE 6/8/8-6/4/15, SCHNEIDE 6/8/15-6/4/8, RUHE
```
