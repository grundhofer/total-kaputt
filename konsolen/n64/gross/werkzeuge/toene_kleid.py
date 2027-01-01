#!/usr/bin/env python3
"""Drei eigene Klaenge fuer die Level 10 bis 12, gerechnet, keine fremden Aufnahmen: Glocke, Wasserschwall, rieselndes Korn.
Aufruf: toene_kleid.py    schreibt daten/ton/*.wav. Danach im Container (kette/bauen.sh macht das nicht): siehe toene_kleid.sh"""
import math, random, struct, wave, os
HZ = 22050; ZIEL = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../daten/ton'); random.seed(9); os.makedirs(ZIEL, exist_ok=True)
def schreiben(name, s, pegel=.8):
    m = max(abs(v) for v in s) or 1
    with wave.open(os.path.join(ZIEL, name + '.wav'), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(HZ); w.writeframes(b''.join(struct.pack('<h', int(v / m * pegel * 32767)) for v in s))
# Glocke: Teiltoene einer Kirchenglocke (Unterton, Prime, Terz, Quinte, Oktave ...), jeder klingt anders schnell aus und schwebt leicht
f0 = 392; T = [(.5, .55, 2.4), (1, .8, 1.6), (1.19, .7, 1.2), (1.5, .3, .8), (2, 1, 1.0), (2.51, .35, .5), (3.01, .35, .45), (4.17, .3, .25), (5.43, .2, .16), (6.8, .15, .1)]
n = int(2.6 * HZ); g = [0.] * n
for r, a, t in T:
    p = random.random() * 6.28
    for i in range(n):
        s = i / HZ; g[i] += a * math.exp(-s / t) * (math.sin(6.2832 * f0 * r * s + p) + .5 * math.sin(6.2832 * (f0 * r + 1.1) * s))
for i in range(n): g[i] = g[i] * min(1, i / 30) * min(1, (n - i) / 4000) + (random.uniform(-1, 1) * math.exp(-i / 120) * 1.2)
schreiben('glocke', g)
# Rauschen mit Tief- und Hochpass
def rauschen(sek, tief, hoch, huelle):
    n = int(sek * HZ); a = b = c = 0.; o = []
    for i in range(n): r = random.uniform(-1, 1); a += (r - a) * tief; b += (a - b) * tief; c += (b - c) * hoch; o.append((b - c) * huelle(i / HZ))
    return o
bl = [(random.uniform(0, 3), random.uniform(300, 900), random.uniform(.03, .09)) for _ in range(90)]
w = rauschen(3.2, .42, .02, lambda s: min(1, s * 14) * (math.exp(-max(0, s - .5) * 1.0)) * (1 + .35 * math.sin(s * 23) * math.sin(s * 7.3)) * min(1, (3.2 - s) * 3))
for t, f, d in bl:      # Glucksen
    for i in range(int(d * HZ)):
        k = int(t * HZ) + i
        if k < len(w): s = i / HZ; w[k] += .10 * math.sin(6.2832 * (f + 2500 * s) * s) * math.sin(math.pi * s / d) * math.exp(-t * .7)
schreiben('wasser', w, .85)
schreiben('korn', [v * (1 if random.random() < .5 else .45) for v in rauschen(2.4, .85, .35, lambda s: min(1, s * 8) * min(1, (2.4 - s) * 1.6) * (1 + .2 * math.sin(s * 31)))], .7)
