# Zusätzliche Häuser der großen SNES-Fassung

Aufbau wie `LISTEN.md`, dazu Zeilen, die nur hier vorkommen (gelesen von `pruefung/level.py`):

- `START x y z` erstes Zielkreuz, `DREH n` erster Blick, `BETT x0 x1 z0 z1` Sandbett.
- `SCHUTZ x y z` bleibt stehen, höchstens zwei Kästen. Zählt wie das Nachbarhaus.
- `D Art x y z Preis Zuschlag Name` Ding der Schadenskarte. Preis je Block und Zuschlag beim Totalschaden (70 % weg) in 100 Euro.
  `ZIEL` nimmt Ladungen an, `TANK` explodiert, sobald ein Block fehlt, `SACHE` ist mit dem ersten Block ganz hin, `WAGEN` beides.
- `MARKEN a b c` drei Marken in 100 Euro.
- `P x/y/z` Stütze unter diesen Block, `S x/y/z z-` Seil an diesen Block, gezogen wird gegen die genannte Richtung.

## Anhang

```
@ 13 SNES HAENGEDACH
T hammer=4 kanone=0 ladung=2 stuetzen=2 ziel=55 sparsam=15
START 7 3 2
DREH 0
BETT -5 -2 0 8
WZ 0-3 0-2 1-7
WZ 0-2 3 1-7
B 3-8 3 2-6
WZ 0-3 4-6 1-7
H 0-3 7 1-7
SCHUTZ 5-8 3 2-6
A: P 7/3/4, L 0/0/1 1, L 0/0/7 1, ZUEND
B: P 8/3/2, L 0/0/1 1, L 0/0/7 2, ZUEND
C: P 6/3/2, P 6/3/6, L 0/0/1 1, L 0/0/7 1, ZUEND
X: L 0/0/1 1, L 0/0/7 1, ZUEND
Y: P 7/3/4, L 3/0/1 1, L 3/0/7 1, ZUEND
Z: L 3/0/1 1, L 3/0/7 1, ZUEND

@ 14 SNES PILZ ladung3
T hammer=2 kanone=0 ladung=1 seile=1 ziel=50 sparsam=9
START 4 6 1
DREH 0
BETT 1 8 -7 0
WZ 3-6 0-5 1-4
B 3-6 6 1-6
WZ 3-6 7 1-6
H 4-5 7 2-5
N 2-7 0-2 8-9
N 9-10 0-1 1-4
N 0-1 0-1 1-4
A: S 4/6/1 z+, L 6/0/3 1, ZUEND
B: S 6/6/1 z+, L 4/0/4 1, ZUEND
X: L 6/0/3 1, ZUEND
Y: S 6/6/3 x-, L 6/0/3 1, ZUEND

@ 15 SNES WERK ladung3
T hammer=0 kanone=0 ladung=3 ziel=50 sparsam=1 zuendungen=1
START 1 4 3
DREH 0
WZ 0-2 0-7 3-5
G 5-7 0-1 3-4
WZ 4-7 0-1 5-8
H 4-7 2 5-8
Z 6 0-2 0
Z 9 0-2 0
Z 6 0-2 2
Z 9 0-2 2
B 6-9 3 0-2
Z 6-9 4-5 0-2
WZ 0-2 0-1 7-9
H 0-2 2 7-9
N 11-13 0-3 0-5
N 0-2 0-1 -2--1
N 4-5 0 -4
N 7-8 0 -3
N 0-1 0 -4
D ZIEL 0-2 0-7 3-5 2 40 SCHORNSTEIN
D TANK 5-7 0-1 3-4 5 150 GASTANK
D BAU 6-9 0-5 0-2 4 250 WASSERTURM
D BAU 4-7 0-2 5-8 5 200 LADEN
D BAU 0-2 0-2 7-9 5 150 LAGER
D BAU 11-13 0-3 0-5 6 400 HAUS
D BAU 0-2 0-1 -2--1 10 150 KIOSK
D SACHE 4-5 0 -4 0 180 AUTO
D WAGEN 7-8 0 -3 0 350 TANKWAGEN
D SACHE 0-1 0 -4 0 220 AUTO
MARKEN 200 1200 1700

@ 16 SNES HALLE ladung3
T hammer=0 kanone=0 ladung=3 ziel=50 sparsam=1 zuendungen=1
START 8 4 6
DREH 0
WZ 7-9 0-7 6-8
G 4-5 0-1 6-7
Z 0 0-2 6
Z 3 0-2 6
Z 0 0-2 9
Z 3 0-2 9
B 0-3 3 6-9
Z 0-3 4-5 6-9
Z 0-1 0-3 0-1
Z 5-6 0-3 0-1
Z 0-1 0-3 3-4
Z 5-6 0-3 3-4
B 0-6 4 0-4
G 8-9 0-1 2
N 11-13 0-3 4-8
N 1-2 0 -3
N 11-12 0 1
N 8-9 0 -4
D ZIEL 7-9 0-7 6-8 2 40 SCHORNSTEIN
D TANK 4-5 0-1 6-7 10 150 GASTANK
D BAU 0-3 0-5 6-9 4 250 WASSERTURM
D BAU 0-6 0-4 0-4 5 300 HALLE
D TANK 8-9 0-1 2 10 150 GASTANK
D BAU 11-13 0-3 4-8 6 400 HAUS
D SACHE 1-2 0 -3 0 180 AUTO
D WAGEN 11-12 0 1 0 350 TANKWAGEN
D SACHE 8-9 0 -4 0 220 AUTO
MARKEN 200 1000 1500
```
