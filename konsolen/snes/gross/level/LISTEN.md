Baulisten der SNES-Level 1 bis 12. Der Bau liest sie mit `pruefung/level.py`.

## Anhang: Baulisten und Lösungen

```
@1 SNES Auf vier Beinen
T hammer=24 kanone=6 ladung=0 ziel=70 sparsam=14
SAND vorn
Z 2-3 0-2 2-3
Z 6-7 0-2 2-3
Z 2-3 0-2 6-7
Z 6-7 0-2 6-7
B 2-7 3 2-7
WZ 2-7 4-6 2-7
H 2-7 7 2-7
N 11-14 0-4 3-7
A: H 2-3/1/2-3, H 6-7/1/2, H 7/1/3
B: K 2-3/1/2 z+, H 6-7/1/2, H 7/1/3
X: H 6-7/1/2-3, H 6-7/1/6-7

@2 SNES Laden
T hammer=28 kanone=0 ladung=2 ziel=70 sparsam=18 startx=4 starty=1 startz=2
SAND vorn
WZ 1-8 0-2 2-9
. 2-3 0-2 2
. 6-7 0-2 2
G 2-3 0-2 2
G 6-7 0-2 2
H 1-8 3 2-9
WH 1-8 4-6 2-9
G 2-3 5 2
G 6-7 5 2
G 8 5 5-6
H 1-8 7 2-9
N 11-14 0-4 4-8
A: L 1/1/4, L 8/1/4, H 4-5/1/2, ZUEND
B: H 4-5/1/2, H 1/1/2, L 1/1/5, L 8/1/4, ZUEND
P: H 1/1/2, H 8/1/2, H 4-5/1/2
X: L 8/1/4, L 8/1/8, L 7/1/9, ZUEND
Q: L 1/1/3, L 8/1/3, ZUEND

@3 SNES Schornstein
T hammer=14 kanone=0 ladung=2 ziel=75 sparsam=9 startx=9 starty=1 startz=3
SAND links
WZ 6-9 0-7 3-6
N 11-13 0-4 2-7
N 4-9 0-1 -2--1
A: L 6/1/4, ZUEND
B: H 6/1/3, L 6/1/5, ZUEND
X: L 9/1/3, L 9/1/6, ZUEND
Y: L 6/1/3, L 9/1/3, ZUEND

@4 SNES Luecke
T hammer=20 kanone=0 ladung=4 ziel=90 sparsam=18 startx=3 starty=1 startz=2
SAND unten
Z 3-4 0-2 2-3
Z 8-9 0-2 2-3
Z 5-7 0-2 5-6
H 3-9 3 1-6
WH 3-9 4-6 1-6
H 3-9 7 1-6
N 12-14 0-4 1-7
N 3-9 0-2 9-9
N 0-0 0-2 1-6
N 3-9 0-1 -2--2
A: L 3/1/2, L 9/1/2, L 6/1/6, ZUEND
B: L 4/0/2, L 7/1/5, ZUEND
X: L 3/1/2, L 9/1/2, ZUEND
W: L 6/1/6, ZUEND
Y: L 3/1/2, L 6/1/6, ZUEND
V: L 3/1/2 1, L 9/1/2 1, L 6/1/6 3, ZUEND

@5 SNES Pfeiler
T hammer=36 kanone=0 ladung=2 ziel=70 sparsam=20 startx=1 starty=0 startz=2
SAND vorn
B 1-2 0-2 2-3
B 7-8 0-2 2-3
WB 1-8 0-2 7-9
B 1-8 3 2-9
WB 1-8 4-5 2-9
G 2-3 5 2
G 6-7 5 2
G 8 5 5-6
H 1-8 6 2-9
N 11-14 0-4 4-8
X: L 1/1/2, L 8/1/2, ZUEND
A: H 2/0/2, H 1/0/3, H 7/0/2, H 8/0/3, L 1/0/2, L 8/0/2, ZUEND
B: H 2/0/2, H 7/0/2, L 1/0/2, L 8/0/2, ZUEND

@6 SNES Falten ladung3
T hammer=0 kanone=0 ladung=4 ziel=80 sparsam=18 zuendungen=1 startx=5 starty=1 startz=2
SAND seiten
WZ 4-7 0-7 2-5
B 4-7 6-7 2-5
N 11-14 0-4 3-9
N 2-9 0-4 8-9
N 0-1 0-2 1-6
N 4-7 0-1 -2--1
A: L 4/4/4 1, L 6/0/2 3, L 7/0/5 3, ZUEND
B: L 5/3/5 1, L 4/1/2 3, L 7/1/3 3, ZUEND
V: L 4/5/3 1, L 4/5/4 1, L 7/1/3 2, L 7/1/4 2, ZUEND
X: L 4/1/3, L 4/1/4, ZUEND
Y: L 4/5/3 1, L 4/5/4 1, L 7/1/3 1, L 7/1/4 1, ZUEND
Z: L 7/1/3 1, L 7/1/4 1, L 4/5/3 3, L 4/5/4 3, ZUEND
W: L 4/1/5, L 7/1/5, ZUEND

@7 SNES Speicher feuer
T hammer=4 kanone=0 ladung=1 ziel=60 sparsam=9 startx=4 starty=5 startz=2
SAND vorn
WB 1-8 0-2 8-9
H 1-2 0-2 2
H 4-5 0-2 2
H 7-8 0-2 2
B 1-8 3 2-9
WB 1-8 4-5 2-9
H 1-8 6 2-9
N 11-14 0-4 4-8
A: L 4/1/2, ZUEND
B: H 1/1/2, L 5/1/2, ZUEND
C: L 2/1/2, ZUEND
X: H 1-2/1/2, H 7-8/1/2

@8 SNES Hotel
T hammer=20 kanone=1 ladung=3 ziel=80 sparsam=24 startx=4 starty=1 startz=0
SAND vorn
Z 0-1 0-2 0-1
Z 4-5 0-2 0
Z 8-9 0-2 0-1
Z 0-1 0-2 4-5
Z 8-9 0-2 4-5
WB 0-9 0-2 8-9
B 0-9 3 0-9
WH 0-9 4-5 0-9
H 0-9 6 0-9
G 1-2 5 0
G 4-5 5 0
G 7-8 5 0
G 9 5 2-3
N 11-13 0-4 6-9
A: K 0/0/4 z+, H 1/0/4, L 2/3/0, L 7/3/0, L 9/1/4, ZUEND
B: K 9/0/4 z+, H 8/0/4, L 2/3/0, L 7/3/0, L 0/1/4, ZUEND
V: L 0/1/0, L 5/1/0, L 9/1/0, ZUEND
X: L 9/1/0, L 9/1/4, L 9/1/8, ZUEND

@9 SNES Bruecke
T hammer=20 kanone=2 ladung=1 ziel=70 sparsam=6 startx=5 starty=4 startz=3
SAND rechts
B 2-3 0-3 2-6
B 0-8 4 3-5
Z 0-1 5-7 3-5
Z 7-8 5 3-5
N 1-3 0 1
N 1-3 0 7
N 1 0 2-6
N 4-9 0-1 9-9
A: L 0/6/3, ZUEND
B: L 1/5/4, ZUEND
X: L 7/4/3, ZUEND
Y: L 2/1/3, ZUEND

@10 SNES Wasserturm
T hammer=4 kanone=0 ladung=2 ziel=75 sparsam=10 startx=4 starty=4 startz=2
SAND ecke
Z 2-3 0-2 2
Z 6-7 0-2 2
Z 2-3 0-2 7
Z 6-7 0-2 7
B 2-7 3 2-7
H 2-7 4-6 2-7
Z 4-5 4-5 4-5
H 3-6 7 3-6
N 11-13 0-4 4-8
A: L 2/1/2, H 2/1/7, H 6/1/2, ZUEND
B: H 2/2/2, L 3/0/7, ZUEND
X: L 2/1/2, L 2/1/7, ZUEND
Y: L 2/1/2, ZUEND

@11 SNES Kirche
T hammer=4 kanone=0 ladung=2 ziel=59 sparsam=12 startx=0 starty=1 startz=3
SAND unten
WZ 0-3 0-6 3-6
B 0-3 5-6 3-6
H 0-3 7 3-6
WZ 5-9 0-2 2-7
G 6 0-2 2
G 8 0-2 2
G 6 0-2 7
G 8 0-2 7
H 5-9 3 2-7
B 5-9 4 3-6
N 0-3 0-2 9-9
A: L 3/1/3, H 3/1/6, H 2/1/6, ZUEND
B: L 3/1/3, L 3/1/6, ZUEND
X: L 0/1/3, L 0/1/6, ZUEND
Y: L 5/1/2, L 9/1/2, ZUEND

@12 SNES Silo
T hammer=20 kanone=1 ladung=1 ziel=70 sparsam=6 startx=5 starty=1 startz=3
SAND links
Z 1-2 0-1 3-6
Z 7-8 0-1 3-6
Z 5 0-1 3-6
H 1-8 2 3-6
WH 1-4 3-6 3-6
WH 5-8 3-6 3-6
Z 2 3-6 4-5
H 1-8 7 3-6
N 11-13 0-4 2-7
A: L 1/1/4, ZUEND
B: L 1/0/5, ZUEND
X: L 8/1/3, ZUEND
Y: L 5/1/3, ZUEND
```
