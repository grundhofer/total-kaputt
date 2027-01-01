"""Der gemeinsame Satz: Nummern, Vorrang, Stimmen, Ziel-Lautheit. Gilt fuer alle drei Konsolen."""
# Name, Vorrang 0-15, hoechstens gleichzeitig, Ziel in LUFS (lauteste 100 ms, Mitte), Hall, Anlass
SATZ = [
    ('hammer_ziegel', 9, 2, -15, 1, 'Hammer trifft Ziegel'),
    ('hammer_holz', 9, 2, -15, 1, 'Hammer trifft Holz'),
    ('hammer_beton', 9, 2, -15, 1, 'Hammer trifft Beton'),
    ('kanone', 11, 2, -9, 1, 'Kanone feuert'),
    ('ladung', 7, 1, -19, 0, 'Ladung angebracht'),
    ('piep', 10, 1, -17, 0, 'Countdown; letzter Ton 5 Stufen höher'),
    ('knall_nah', 14, 2, -7, 1, 'Ladung zündet, Kamera nah'),
    ('knall_lang', 13, 1, -8, 1, 'große Sprengung, langer tiefer Nachhall'),
    ('knarren_1', 8, 2, -18, 1, 'Holz ab 75 % Last oder mit Haarriss'),
    ('knarren_2', 10, 2, -14, 1, 'Riss im Holz'),
    ('knarren_3', 12, 1, -10, 1, 'Holz kurz vor dem Bruch'),
    ('aechzen_1', 8, 1, -18, 1, 'Stahl im Beton ab 75 % Last oder mit Haarriss'),
    ('aechzen_2', 10, 1, -14, 1, 'Riss im Beton, Stahl dehnt sich'),
    ('aechzen_3', 12, 1, -10, 1, 'Stahl kurz vor dem Bruch'),
    ('knistern_1', 7, 2, -23, 1, 'Mauer ab 75 % Last oder mit Haarriss'),
    ('knistern_2', 9, 2, -18, 1, 'Mauer: Riss'),
    ('knistern_3', 11, 1, -14, 1, 'Mauer kurz vor dem Bruch'),
    ('bruch_ziegel', 6, 3, -13, 1, 'Ziegel bricht'),
    ('bruch_holz', 6, 2, -13, 1, 'Balken bricht'),
    ('bruch_beton', 7, 2, -12, 1, 'Beton bricht'),
    ('bruch_glas', 6, 2, -15, 1, 'Scheibe bricht'),
    ('aufprall_klein', 3, 3, -17, 0, 'Stück bis 3 Blöcke schlägt auf'),
    ('aufprall_mittel', 7, 2, -12, 1, 'Stück bis 20 Blöcke schlägt auf'),
    ('aufprall_gross', 12, 2, -8, 1, 'großes Stück schlägt auf'),
    ('rieseln', 2, 2, -20, 0, 'Schutt rieselt nach'),
    ('staub', 4, 1, -18, 0, 'Staubwolke steht, Schleife'),
    ('feuer', 3, 1, -23, 0, 'Feuer brennt, Schleife'),
    ('menue_wahl', 5, 1, -22, 0, 'Auswahl bewegt'),
    ('menue_ok', 6, 1, -18, 0, 'bestätigt'),
    ('stern', 8, 2, -16, 1, 'Stern erhalten'),
]
NUMMER = {s[0]: i + 1 for i, s in enumerate(SATZ)}
SCHLEIFEN = ('staub', 'feuer')
MUSIK = ['titel', 'planung', 'gewonnen', 'verloren']


def kopf():
    z = ['/* Bruchlast: Nummern aller Klaenge und gemeinsame Aufrufe. Erzeugt von skript/satz.py, nicht von Hand aendern. */',
         '#ifndef BRUCHLAST_TON_H', '#define BRUCHLAST_TON_H', '#include <stdint.h>', '', 'enum {', '    TON_KEIN,']
    z += [f'    TON_{n.upper()},{" " * (18 - len(n))}/* {a.replace("ß", "ss").replace("ä", "ae").replace("ö", "oe").replace("ü", "ue")} */' for n, _, _, _, _, a in SATZ] + ['    TON_ANZAHL', '};']
    z += ['enum { ' + ', '.join(f'MUSIK_{m.upper()}' for m in MUSIK) + ', MUSIK_ANZAHL };', '',
          '/* Auf SNES, PS1 und N64 gleich. ton_takt einmal je VBlank (60 je Sekunde) aufrufen. */',
          'void ton_start(void);',
          'void ton_takt(void);',
          '/* laut 0-127 (127 = Vorgabe des Satzes), seite 0 links, 8 Mitte, 15 rechts, stufe -8 bis +7 Halbtoene */',
          'void ton_spiele(uint8_t nr, uint8_t laut, uint8_t seite, int8_t stufe);',
          '/* Schleife TON_STAUB, TON_FEUER: laut > 0 startet oder stellt nach, 0 laesst ausklingen */',
          'void ton_schleife(uint8_t nr, uint8_t laut);',
          'void ton_alles_aus(void);              /* alle Geraeusche, Musik laeuft weiter */',
          'void ton_musik(uint8_t stueck, uint8_t laut);   /* laut 1-255 */',
          'void ton_musik_aus(uint8_t schritt);   /* 0 = sofort, sonst Absenkung je Takt; 4 = rund 1 s */', '', '#endif', '']
    return '\n'.join(z)
