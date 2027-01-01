"""Zellarten: welche Nummer was bedeutet. Das Bild zu jeder Nummer legt der Stil des Levels fest (stil/l01.py ... l12.py).
Zellbyte wie bisher: Art (1..30) | Riss (0..3) << 5 | lose << 7.
WALM: Dachschraege. Vorn, rechts und die Ecke dazwischen teilen sich eine Art, die Nachbarn sagen, welche Flaeche zu sehen ist (tafeln.py).
Seiten, die vom Betrachter weg fallen (links, hinten), sind genau auf Kante zu sehen: dort sind ganze Dreiecke leer, der Sichtstrahl geht weiter.
Diese sechs Arten liegen am Ende (ab 25), damit der Assembler sie mit einem Vergleich findet."""
NAMEN = ('LUFT WAND WAND2 WAND3 F_OL F_OR F_UL F_UR WALM_K BETON SIMS HOLZ HOLZ2 DACH WALM_Z DECK_Z '
         'SCHUTT SCHUTT2 SCHUTT3 PUTZ PUTZ2 P_FO P_FU P_DACH P_SIMS KEIL_KL KEIL_KH KEIL_KB KEIL_ZL KEIL_ZH KEIL_ZB').split()
globals().update({n: i for i, n in enumerate(NAMEN)})
ZUBEHOER = {WALM_Z, DECK_Z, KEIL_ZL, KEIL_ZH, KEIL_ZB}            # liegt ausserhalb des Kerns, faellt mit dem Block darunter
NACHBAR = {PUTZ, PUTZ2, P_FO, P_FU, P_DACH, P_SIMS}
INNEN = 31                                                      # nur im Bild: Tapete auf der Innenseite
KEILE = {WALM_K, WALM_Z, KEIL_KL, KEIL_KH, KEIL_KB, KEIL_ZL, KEIL_ZH, KEIL_ZB}
LEER = {KEIL_KL: {0, 1, 2}, KEIL_KH: {0, 1, 2, 4}, KEIL_KB: {0, 1, 4}}; LEER.update({KEIL_ZL: LEER[KEIL_KL], KEIL_ZH: LEER[KEIL_KH], KEIL_ZB: LEER[KEIL_KB]})
# Lage der Schraege in 45-Grad-Schritten, Blick 0: 0 vorn (+d), 1 Ecke vorn rechts, 2 rechts (+x), 3, 4 hinten, 5 Ecke hinten links, 6 links, 7. Je Vierteldrehung + 2
KERN_KEIL = [WALM_K, WALM_K, WALM_K, KEIL_KB, KEIL_KB, KEIL_KH, KEIL_KL, KEIL_KL]
ZUB_KEIL = [WALM_Z, WALM_Z, WALM_Z, KEIL_ZB, KEIL_ZB, KEIL_ZH, KEIL_ZL, KEIL_ZL]
# Blockbilder des grossen Stuecks (Platz in der Stempeltafel), Farben aus Verlauf A (Ziegel, Latte, Fenster, Kante, Putz), B (Brett, Farbe_B, Keile), C (Stein). 8 bis 15: Keile, Platz = 8 + Lage
ST_ZIEGEL, ST_LATTE, ST_BRETT, ST_FENSTER, ST_BAHN, ST_STEIN, ST_PUTZ, ST_FARBE_B = range(8); ST_KEIL = 8
# Aussehen von Schutt und Splittern: 0 Mauer (Verlauf A), 1 Stein (C), 2 Holz (B)
S_MAUER, S_STEIN, S_HOLZ = 0, 1, 2
