#!/usr/bin/env python3
"""Werkzeugbilder der Stahlwerkzeuge (Brenner, Seil, Stuetze, Birne), selbst gezeichnet, 24x24. Schreibt quelle/stahl_daten.h. Aufruf: python3 stahl_icons.py"""
import math
from pathlib import Path
import schrift as S
def dicht(x, y, ax, ay, bx, by):      # Abstand zur Strecke, Anteil
    dx, dy = bx - ax, by - ay; t = max(0, min(1, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy))); return math.hypot(x - ax - t * dx, y - ay - t * dy), t
def brenner(x, y):
    d, t = dicht(x, y, 3, 20, 7.5, 15.5)                                   # Flamme unten links
    if d < 3.4 - t * 1.6: return (255, 250, 220) if d < 1.1 else (120, 196, 255) if t > .45 else (255, 176, 48)
    d, t = dicht(x, y, 8, 15, 15, 8)
    if d < 1.5: return (226, 184, 92) if y < 23 - x else (170, 120, 50)
    d, t = dicht(x, y, 15, 8, 20, 6)
    if d < 2.6: return (150, 154, 170) if y < 7 else (92, 96, 112)
    d, t = dicht(x, y, 20, 7, 21, 21)
    if d < 1.1: return (206, 52, 40)
    d, t = dicht(x, y, 17, 9, 16.5, 21)
    if d < 1.1: return (60, 120, 214)
def seil(x, y):
    if (x - 7) ** 2 + (y - 16) ** 2 < 36: r = math.hypot(x - 7, y - 16); return (44, 42, 52) if r < 1.6 else (232, 206, 150) if int(r * 1.1) % 2 else (176, 140, 88)
    d, t = dicht(x, y, 9, 11, 19, 4)
    if d < 1.2: return (232, 206, 150)
    r = math.hypot(x - 19, y - 9)                                          # Haken
    if 2.4 < r < 5 and not (x < 18 and y < 9): return (206, 210, 222) if x < 20 else (140, 144, 160)
    if y > 20.5 and x < 15: return (240, 190, 40)
def stuetze(x, y):
    if 2 < y < 5.4 and 4 < x < 20: return (240, 190, 40) if y < 4 else (184, 130, 20)
    if 19.4 < y < 22.6 and 6 < x < 18: return (160, 164, 178) if y < 21 else (100, 104, 120)
    if 5 < y < 20 and abs(x - 12) < 2.6: return (40, 36, 40) if 11 < y < 13.4 else (255, 214, 80) if x < 12 else (206, 150, 24)
    if 11 < y < 13.4 and 12 < x < 18: return (150, 154, 170)
def birne(x, y):
    if abs(x - 12 - (12 - y) * .28) < .9 and y < 9: return (214, 208, 190)
    r = math.hypot(x - 11.4, y - 15.4)
    if r < 6.9: h = math.hypot(x - 9.4, y - 13); return (196, 200, 214) if h < 1.8 else (128, 132, 148) if h < 4.4 else (84, 88, 102) if h < 7 else (54, 56, 68)
    if 7.4 < y < 9.4 and abs(x - 12.4) < 2: return (150, 154, 170)
B = [S.bild(24, 24, S.icon_rand(f)) for f in (brenner, seil, stuetze, birne)]
(Path(__file__).parent / '../quelle/stahl_daten.h').write_text('/* Erzeugt von werkzeuge/stahl_icons.py. Nicht von Hand aendern. */\n#pragma once\n#include <stdint.h>\nstatic const uint16_t b_stahl[4][24][24] __attribute__((aligned(16))) = {' + ','.join('{' + ','.join('{' + ','.join(map(hex, q[y * 24:(y + 1) * 24])) + '}' for y in range(24)) + '}' for q in B) + '};\n')
