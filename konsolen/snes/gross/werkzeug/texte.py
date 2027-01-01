"""Texte aus spiel/texte/texte.tsv -> Zeichenfolgen fuer BG3 und Namen fuer das C-Programm.
Aufbau von texte.bin: je Sprache eine Tabelle aus Worten (Platz ab Anfang), dann die Texte: Byte = Kachel - ERSTE + 2, 0 Ende, 1 Leerzeichen, 255 Zahl."""
import csv, os, re, struct
import schrift
hier = os.path.dirname(os.path.abspath(__file__))
def lies():
    with open(os.path.join(hier, '../../../../spiel/texte/texte.tsv'), encoding='utf8') as f: z = list(csv.DictReader(f, delimiter='\t'))
    # Diese Texte gelten schon fuer die neuen Level aus level/LISTEN.md; sie sollen spaeter in texte.tsv (dort steht auch die zweite Zeile zu l6.satz noch nicht)
    neu = {'l6.satz': ('NIE NUR EINE SEITE: GEGENÜBER', 'NEVER LOAD ONLY ONE SIDE: LOAD'), 'l8.tipp': ('ERST HINTEN EINE ECKE WEG.', 'TAKE OUT ONE BACK CORNER FIRST')}
    for t in z:
        if t['schluessel'] in neu: t['DE'], t['EN'] = neu[t['schluessel']]
    # Level 9 bis 12 gehoeren direkt hinter l8.tipp: das Programm rechnet mit drei Texten je Level. Nach und nach in texte.tsv zu uebernehmen
    dazu = [('l9.name', 'DIE BRÜCKE', 'THE BRIDGE'), ('l9.satz', 'DIE TÜRME HALTEN SIE IM LOT.', 'THE TOWERS KEEP IT BALANCED.'), ('l9.tipp', 'NIMM EINEN GANZEN TURM WEG.', 'TAKE AWAY ONE WHOLE TOWER.'),
        ('l10.name', 'DER WASSERTURM', 'THE WATER TOWER'), ('l10.satz', 'ER FÄLLT IMMER. ABER WOHIN?', 'IT ALWAYS FALLS. BUT WHERE?'), ('l10.tipp', 'NUR ÜBER ECK IST PLATZ.', 'ONLY THE CORNER IS CLEAR.'),
        ('l11.name', 'DIE KIRCHE', 'THE CHURCH'), ('l11.satz', 'DER TURM IST DEIN HAMMER.', 'THE TOWER IS YOUR HAMMER.'), ('l11.tipp', 'TURMFUSS ZUM SCHIFF HIN WEG.', 'BLAST ITS FOOT BY THE NAVE.'),
        ('l12.name', 'DAS SILO', 'THE SILO'), ('l12.satz', 'NUR EINE ZELLE IST VOLL.', 'ONLY ONE CELL IS FULL.'), ('l12.tipp', 'SPRENG UNTER DER VOLLEN.', 'BLAST UNDER THE FULL ONE.'),
        ('l13.name', 'DAS HÄNGEDACH', 'THE CANOPY'), ('l13.satz', 'DAS DACH MUSS STEHEN BLEIBEN.', 'THE CANOPY MUST KEEP STANDING.'), ('l13.tipp', 'ERST STÜTZEN, DANN HINTEN WEG.', 'PROP IT, THEN BLAST THE BACK.'),
        ('l14.name', 'DER PILZ', 'THE MUSHROOM'), ('l14.satz', 'KOPFLASTIG. ZIEH IHN HERUM.', 'TOP-HEAVY. PULL IT AROUND.'), ('l14.tipp', 'SEIL OBEN VORN, LADUNG HINTEN', 'ROPE TOP FRONT. BLAST THE BACK'),
        ('l15.name', 'DAS WERK', 'THE WORKS'), ('l15.satz', 'LADUNGEN NUR AM SCHORNSTEIN.', 'CHARGES ON THE CHIMNEY ONLY.'), ('l15.tipp', 'WAS FÄLLT WORAUF?', 'WHAT FALLS ON WHAT?'),
        ('l16.name', 'DIE HALLE', 'THE HALL'), ('l16.satz', 'LADUNGEN NUR AM SCHORNSTEIN.', 'CHARGES ON THE CHIMNEY ONLY.'), ('l16.tipp', 'WAS FÄLLT WORAUF?', 'WHAT FALLS ON WHAT?')]
    da = {t['schluessel'] for t in z}; i = next(i for i, t in enumerate(z) if t['schluessel'] == 'l8.tipp') + 1
    z[i:i] = [dict(zip(('schluessel', 'DE', 'EN'), t)) for t in dazu if t[0] not in da]
    for t in z:
        if t['schluessel'] == 'titel.name': t['DE'] = t['EN'] = 'TOTAL KAPUTT'      # Name des Spiels, in texte.tsv steht noch der alte
        if t['schluessel'] == 'erg.alle': t['DE'], t['EN'] = '{N} VON 42 STERNEN', '{N} OF 42 STARS'
    # Bildschirmworte, die nur das SNES braucht
    z += [dict(zip(('schluessel', 'DE', 'EN'), t)) for t in (
        ('snes.waehlen', '{TUN} WÄHLEN', '{TUN} SELECT'), ('snes.zurueck', '{WERKZEUG} ZURÜCK', '{WERKZEUG} BACK'),
        ('snes.fertig', '{TUN} FERTIG', '{TUN} DONE'), ('snes.von', '/{N}', '/{N}'), ('snes.nachbar', 'DAS BLEIBT HEIL', 'KEEP THIS SAFE'), ('snes.weg', 'DAS HAUS MUSS FALLEN', 'BRING THIS ONE DOWN'),
        ('snes.warten', 'DAS FEUER FRISST WEITER', 'LET THE FIRE DO THE WORK'), ('snes.nichts', 'DA IST NICHTS', 'NOTHING THERE'), ('snes.nureiner', 'NUR EIN ZUG GEHT ZURÜCK', 'ONLY ONE STEP BACK'), ('snes.nichthier', 'HIER GEHT DAS NICHT', 'THAT DOES NOT WORK HERE'), ('snes.zielen', 'STEUERKREUZ: ZIELEN', 'CONTROL PAD: AIM'),
        ('snes.satz6', 'LADEN ODER VERSETZT ZÜNDEN.', 'OPPOSITE SIDES OR STAGGER THEM'), ('snes.band', 'ZU VIEL SCHUTT DRAUSSEN!', 'TOO MUCH RUBBLE OUTSIDE!'), ('snes.bandweg', '{STERN} SCHUTT DRAUSSEN', '{STERN} RUBBLE OUTSIDE'), ('snes.bandregel', 'DER SCHUTT BLEIBT IM BAND', 'RUBBLE STAYS INSIDE THE TAPE'),
        ('snes.haelt', 'DAS HAUS HÄLT', 'THE HOUSE IS HOLDING'), ('snes.knapp', 'ES HÄLT GERADE NOCH', 'IT IS ONLY JUST HOLDING'), ('snes.zuwenig', 'NOCH NICHT GENUG GEFALLEN', 'NOT ENOUGH HAS FALLEN YET'),
        ('snes.andersrum', 'LINKS+{DREHEN} DREHT ZURÜCK', 'LEFT+{DREHEN} TURNS BACK'), ('snes.links', '{PFEIL_L}+{DREHEN} ANDERSRUM', '{PFEIL_L}+{DREHEN} OTHER WAY'),
        ('snes.kamera', '{DREHEN} KAMERA', '{DREHEN} CAMERA'), ('snes.drehen', '{DREHEN} KAMERA DREHEN', '{DREHEN} TURN THE CAMERA'),
        ('snes.zweit', 'ZU ZWEIT', 'TWO PLAYERS'), ('snes.schaden', 'SCHADENSMODUS', 'DAMAGE MODE'),
        ('snes.stuetze', 'STÜTZE', 'PROP'), ('snes.seil', 'SEIL', 'ROPE'), ('snes.hstuetze', '{TUN} STÜTZE UNTERSTELLEN', '{TUN} PLACE A PROP'), ('snes.hseil', '{TUN} SEIL ANBINDEN', '{TUN} TIE THE ROPE'),
        ('snes.zuhoch', 'ZU HOCH FÜR DEN HAMMER', 'TOO HIGH FOR THE HAMMER'), ('snes.zwang', 'ZEIT UM: DER HAMMER FÄLLT', 'TIME UP: THE HAMMER FALLS'), ('snes.keinplatz', 'DARUNTER IST KEIN PLATZ', 'NO ROOM UNDERNEATH'),
        ('snes.wand', 'DAS SEIL BRAUCHT EINE WAND', 'THE ROPE NEEDS A WALL'), ('snes.nurziel', 'NUR AM SCHORNSTEIN', 'ONLY ON THE CHIMNEY'), ('snes.schutz', 'DAS VORDACH IST HIN!', 'THE CANOPY IS LOST!'), ('snes.dachheil', '{STERN} DACH HEIL', '{STERN} CANOPY OK'),
        ('zwei.dran', 'SPIELER {N} IST DRAN', 'PLAYER {N} TO MOVE'), ('zwei.last', 'LAST IM HAUS', 'LOAD INSIDE'), ('zwei.zeit', 'NOCH {N} S', '{N} S LEFT'), ('zwei.tun', '{TUN} LOS', '{TUN} GO'),
        ('zwei.runde', 'RUNDE {N}', 'ROUND {N}'), ('zwei.beginnt', 'SPIELER {N} BEGINNT', 'PLAYER {N} GOES FIRST'), ('zwei.regel', 'WER ES UMWIRFT, GEWINNT.', 'WHOEVER TOPPLES IT WINS.'),
        ('zwei.pads', 'JEDER HAT SEIN PAD', 'ONE PAD EACH'), ('zwei.einpad', 'EIN PAD: WEITERGEBEN', 'ONE PAD: PASS IT ON'), ('zwei.knopf', 'ZWEI PADS: 2 DRÜCKT X', 'TWO PADS: 2 PRESSES X'), ('zwei.los', '{TUN} LOS', '{TUN} GO'),
        ('zwei.niemand', 'NIEMAND: RUNDE NOCHMAL', 'NOBODY: REPLAY THE ROUND'), ('zwei.siegt', 'SPIELER {N} GEWINNT!', 'PLAYER {N} WINS!'), ('zwei.holt', 'SPIELER {N} HOLT DIE RUNDE', 'PLAYER {N} TAKES THE ROUND'),
        ('zwei.zuege', '{N} ZÜGE', '{N} TURNS'), ('zwei.siege', 'SIEGE BISHER', 'WINS SO FAR'), ('zwei.spieler', 'SPIELER {N}', 'PLAYER {N}'), ('zwei.zahl', '{N}', '{N}'), ('zwei.weiter', '{TUN} WEITER', '{TUN} NEXT'),
        ('sch.tausend', '{N}T€', '{N}K€'), ('sch.schaden', 'SCHADEN', 'DAMAGE'), ('sch.rechnung', 'DIE RECHNUNG', 'THE BILL'), ('sch.summe', 'SUMME', 'TOTAL'), ('sch.rekord', 'NEUER BESTWERT!', 'NEW BEST!'), ('sch.beste', 'BESTWERT', 'BEST'), ('sch.dritte', 'DRITTER STERN', 'THIRD STAR'),
        # Reihenfolge wie DINGTEXT in pruefung/level.py
        ('d.schornstein', 'SCHORNSTEIN', 'CHIMNEY'), ('d.laden', 'LADEN', 'SHOP'), ('d.gastank', 'GASTANK', 'GAS TANK'), ('d.wasserturm', 'WASSERTURM', 'WATER TOWER'), ('d.kiosk', 'KIOSK', 'KIOSK'), ('d.auto', 'AUTO', 'CAR'),
        ('d.tankwagen', 'TANKWAGEN', 'TANK TRUCK'), ('d.haus', 'WOHNHAUS', 'APARTMENTS'), ('d.halle', 'HALLE', 'HALL'), ('d.lager', 'LAGER', 'STORE'), ('d.bus', 'BUS', 'BUS'), ('d.kessel', 'KESSEL', 'BOILER'), ('snes.frage', 'SPRACHE / LANGUAGE', 'SPRACHE / LANGUAGE'))]
    return z
def folge(t):
    aus = []
    for m in re.finditer(r'\{(\w+)\}|(.)', t):
        if m[1] == 'N': aus.append(255)
        elif m[1]: k = '{' + m[1] + '}'; k = k if k in schrift.NR else m[1]; n = schrift.NR[k] - schrift.ERSTE + 2; aus += range(n, n + schrift.BREITE[k])
        elif m[2] == ' ': aus.append(1)
        else: aus.append(schrift.NR[m[2]] - schrift.ERSTE + 2)
    return bytes(aus) + b'\0'
def baue():
    z = lies(); n = len(z); tab, dat = [], b''; basis = 4 * n
    for s in ('DE', 'EN'):
        for t in z: tab.append(basis + len(dat)); dat += folge(t[s])
    b = struct.pack(f'<{len(tab)}H', *tab) + dat
    h = f'#define T_ANZAHL {n}\n' + ''.join(f"#define T_{t['schluessel'].upper().replace('.', '_')} {i}\n" for i, t in enumerate(z))
    h += ''.join(f"#define Z_{k.strip('{}')} {v}\n" for k, v in schrift.NR.items() if len(k) > 1) + f"#define Z_ZIFFER0 {schrift.NR['0']}\n#define Z_ERSTE {schrift.ERSTE}\n#define Z_PROZENT {schrift.NR['%']}\n#define Z_EURO {schrift.NR['€']}\n#define Z_PUNKT {schrift.NR['.']}\n#define Z_KOMMA {schrift.NR[',']}\n#define Z_DOPPELT {schrift.NR[':']}\n"
    return b, h
