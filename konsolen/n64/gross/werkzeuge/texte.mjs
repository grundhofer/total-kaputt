// spiel/texte/texte.tsv -> quelle/texte_daten.h. Aufruf: node werkzeuge/texte.mjs
// Umlaute werden [ \ ], Tasten die Bytes 1 bis 8, Stern 9, {N} wird #.
import fs from 'node:fs'; import path from 'node:path'; import {fileURLToPath} from 'node:url'; import {zufuss} from './texte_zufuss.mjs'; import {STAHL} from './texte_stahl.mjs';
const H = path.dirname(fileURLToPath(import.meta.url)), z = fs.readFileSync(path.join(H, '../../../../spiel/texte/texte.tsv'), 'utf8').trim().split('\n').slice(1).map(l => l.split('\t'));
const T = {TUN: 1, ZUEND: 2, WERKZEUG: 3, STUFE: 4, LAST: 5, DREHEN: 6, ZURUECK: 7, START: 8, STERN: 9}, U = {Ä: '[', Ö: '\\\\', Ü: ']'};
const um = s => '"' + s.replace(/\{(\w+)\}/g, (_, k) => k === 'N' ? '#' : `\\0${(T[k] ?? (() => { throw Error(k); })()).toString(8).padStart(2, '0')}`).replace(/[ÄÖÜ]/g, c => U[c]) + '"';
for (const l of z) if (l.length !== 5) throw Error('Zeile ' + l);
// Eigene Zusaetze des N64, die in texte.tsv fehlen
const extra = [['n64.schuss', '{TUN} FEUER', '{TUN} FIRE'], ['n64.loslassen', 'LOSLASSEN BRICHT AB', 'LET GO TO CANCEL'], ['n64.blaettern', 'BL{A}TTERN', 'BROWSE'], ['n64.waehlen', 'W{A}HLEN', 'SELECT'], ['n64.nah', 'TASTE L: NAH UND FERN', 'BUTTON L: NEAR AND FAR'],
  ['n64.nichts', 'HIER IST NICHTS', 'NOTHING TO HIT HERE'], ['n64.liegt', 'NUR AM STEHENDEN HAUS', 'STANDING PARTS ONLY'], ['n64.kugel', 'DIE KUGEL FLIEGT NOCH', 'BALL IS STILL FLYING'], ['n64.keinzug', 'NICHTS ZUM ZUR{U}CKNEHMEN', 'NOTHING TO UNDO'],
  ['n64.satz6', 'GEGEN{U}BER LADEN ODER STAFFELN.', 'LOAD OPPOSITE SIDES OR STAGGER.'], ['n64.band', 'BAND GERISSEN', 'TAPE TORN'], ['n64.lehnt', 'LEHNT DORT', 'LEANS OVER'], ['n64.eine', 'NUR EINE Z{U}NDUNG', 'ONLY ONE BLAST'], ['n64.bandregel', 'SCHUTT IM ABSPERRBAND LASSEN', 'KEEP RUBBLE INSIDE THE TAPE'], ['n64.draussen', '{N} % SCHUTT DRAUSSEN, ERLAUBT 40', '{N} % RUBBLE OUTSIDE, LIMIT 40'], ['n64.vorsicht', 'DAS IST DER NACHBAR', 'THAT IS THE NEIGHBOR'], ['n64.trifft', 'TRIFFT DEN NACHBARN', 'WILL HIT THE NEIGHBOR'],
  ['n64.neigen', 'STEUERKREUZ: KAMERA NEIGEN', 'D-PAD: TILT THE CAMERA'], ['n64.kamera', 'KAMERA', 'CAMERA'],
  ['n64.k1', 'STEUERKREUZ AUF, AB', 'D-PAD UP, DOWN'], ['n64.f1', 'NEIGEN', 'TILT'], ['n64.k2', 'STEUERKREUZ SEITLICH', 'D-PAD LEFT, RIGHT'], ['n64.f2', 'ABSTAND', 'DISTANCE'], ['n64.k3', '{DREHEN} ODER STICK AM RAND', '{DREHEN} OR STICK AT EDGE'], ['n64.f3', 'DREHEN', 'TURN'], ['n64.k4', 'TASTE L', 'BUTTON L'], ['n64.f4', 'NAH, FERN', 'NEAR, FAR']].map(([k, d, e]) => [k, '', '', d.replace('{A}', 'Ä').replace('{U}', 'Ü'), e]);
// Spielarten, Speichern, zu zweit
const extra_geruest = [
  ['n64.mo.auftrag', 'AUFTRÄGE', 'JOBS'], ['n64.ms.auftrag', 'MIT WENIG MITTELN ZUM EINSTURZ', 'BRING IT DOWN WITH VERY LITTLE'],
  ['n64.mo.zufuss', 'ZU FUSS', 'ON FOOT'], ['n64.ms.zufuss', 'HINEIN, LADUNG LEGEN, HINAUS', 'GO IN, SET CHARGES, GET OUT'],
  ['n64.mo.schaden', 'SCHADENSMODUS', 'DAMAGE MODE'], ['n64.ms.schaden', 'SO TEUER WIE MÖGLICH', 'MAKE IT AS EXPENSIVE AS YOU CAN'],
  ['n64.mo.zuzweit', 'ZU ZWEIT', 'TWO PLAYERS'], ['n64.ms.zuzweit', 'WER DAS HAUS UMWIRFT, GEWINNT', 'TOPPLE THE BUILDING TO WIN'],
  ['n64.mo.frei', 'FREIES SPIEL', 'FREE PLAY'], ['n64.ms.frei', 'OHNE ZIEL UND OHNE GRENZEN', 'NO GOAL AND NO LIMITS'],
  ['n64.seite', 'SEITE', 'PAGE'], ['n64.sterne', '{N} STERNE', '{N} STARS'],
  ['sp.kein', 'DIESES MODUL SPEICHERT NICHT', 'THIS CARTRIDGE CANNOT SAVE'], ['sp.kaputt', 'SPIELSTAND UNLESBAR, NEU BEGONNEN', 'SAVE UNREADABLE, STARTED FRESH'], ['sp.neuer', 'SPIELSTAND IST ZU NEU', 'SAVE IS FROM A NEWER VERSION'],
  ['sp.stand', 'SPIELSTAND', 'SAVED GAME'], ['sp.loeschen', 'LÖSCHEN', 'ERASE'], ['sp.halten', '{TUN} HALTEN', 'HOLD {TUN}'], ['sp.weg', 'GELÖSCHT', 'ERASED'], ['sp.fehlt', 'FEHLT', 'NONE'],
  ['zz.spieler', 'SPIELER {N}', 'PLAYER {N}'], ['zz.dran', 'SPIELER {N} IST DRAN', 'PLAYER {N}, YOUR TURN'], ['zz.geben', 'GIB DAS PAD WEITER', 'PASS THE CONTROLLER'], ['zz.bereit', '{TUN} BEREIT', '{TUN} READY'],
  ['zz.arbeitet', 'DAS HAUS ARBEITET ...', 'THE BUILDING IS SHIFTING ...'], ['zz.knarrt', 'LANGE HÄLT ES NICHT MEHR ...', 'IT WILL NOT HOLD LONG ...'], ['zz.haelt', 'ES HÄLT!', 'IT HOLDS!'], ['zz.faellt', 'ES FÄLLT!', 'DOWN IT COMES!'],
  ['zz.hoch', 'ZU HOCH FÜR DEN HAMMER', 'TOO HIGH FOR THE HAMMER'], ['zz.haus', 'NUR DAS HAUS ZÄHLT', 'ONLY THE BUILDING COUNTS'], ['zz.zeit', 'ZEIT UM! DER HAMMER SCHLÄGT ZU', 'TIME IS UP! THE HAMMER STRIKES'], ['zz.leer', 'DAVON HAST DU KEINE MEHR', 'YOU HAVE NONE LEFT'],
  ['zz.runde', 'RUNDE {N}', 'ROUND {N}'], ['zz.zug', 'ZUG {N}', 'TURN {N}'], ['zz.gewinnt', 'RUNDE FÜR SPIELER {N}', 'ROUND TO PLAYER {N}'], ['zz.sieger', 'SPIELER {N} GEWINNT!', 'PLAYER {N} WINS!'], ['zz.remis', 'UNENTSCHIEDEN', 'DRAW'], ['zz.remis2', 'DIESE RUNDE ZÄHLT NICHT', 'THIS ROUND DOES NOT COUNT'],
  ['zz.naechste', '{TUN} NÄCHSTE RUNDE', '{TUN} NEXT ROUND'], ['zz.revanche', '{TUN} REVANCHE', '{TUN} REMATCH'], ['zz.anderes', '{ZUEND} ANDERES HAUS', '{ZUEND} OTHER BUILDING'],
  ['zz.regel1', 'ABWECHSELND, JE EINE HANDLUNG.', 'TAKE TURNS: ONE ACTION EACH.'], ['zz.regel2', 'BEI WEM ES FÄLLT, DER GEWINNT.', 'IF IT FALLS ON YOUR TURN, YOU WIN.'], ['zz.regel3', 'ZWEI RUNDEN ZUM SIEG', 'FIRST TO TWO ROUNDS'],
  ['zz.zweipads', 'ZWEI CONTROLLER', 'TWO CONTROLLERS'], ['zz.einpad', 'EIN CONTROLLER, WEITERGEBEN', 'ONE CONTROLLER, PASS IT ON'], ['zz.zuege', 'NACH {N} ZÜGEN', 'AFTER {N} TURNS'], ['zz.marke', 'EINSTURZ AB {N} %', 'COLLAPSE AT {N} %'], ['zz.neustart', 'PARTIE NEU', 'RESTART MATCH'],
].map(([k, d, e]) => [k, '', '', d, e]); extra.push(...extra_geruest);
// Schadensmodus. Die beiden ersten nur, wenn sie fehlen
const extra_schaden = [
  ['n64.mo.schaden', 'SCHADENSMODUS', 'DAMAGE MODE'], ['n64.ms.schaden', 'SO TEUER WIE MÖGLICH', 'MAKE IT AS EXPENSIVE AS YOU CAN'],
  ['sh.k0', 'MARKTPLATZ', 'MARKET SQUARE'], ['sh.k0.satz', 'KIPP DEN TURM INS KAUFHAUS', 'DROP THE TOWER ON THE STORE'], ['sh.k1', 'HAFEN', 'HARBOR'], ['sh.k1.satz', 'EIN KRAN, VIER TANKS, EIN LEUCHTTURM', 'ONE CRANE, FOUR TANKS, ONE LIGHTHOUSE'],
  ['sh.ladungen', '{N} LADUNGEN, EINE ZÜNDUNG', '{N} CHARGES, ONE IGNITION'], ['sh.lege', 'LEGE LADUNGEN AN DAS SPRENGZIEL', 'PUT CHARGES ON THE TARGET'], ['sh.ziel', 'SPRENGZIEL', 'TARGET'], ['sh.nurdort', 'NUR AM SPRENGZIEL', 'ONLY ON THE TARGET'], ['sh.leer', 'ALLE LADUNGEN LIEGEN', 'ALL CHARGES ARE PLACED'],
  ['sh.weg', '{WERKZEUG} LETZTE WEG', '{WERKZEUG} UNDO LAST'], ['sh.vorn', '{ZURUECK} SEITE: VORN', '{ZURUECK} SIDE: FRONT'], ['sh.hinten', '{ZURUECK} SEITE: HINTEN', '{ZURUECK} SIDE: BACK'], ['sh.wert', 'ZU HOLEN', 'UP FOR GRABS'], ['sh.best', 'BESTWERT', 'BEST'], ['sh.neubest', 'NEUER BESTWERT!', 'NEW BEST!'],
  ['sh.kette', 'KETTE X{N}', 'CHAIN X{N}'], ['sh.total', 'TOTALSCHADEN', 'TOTAL LOSS'], ['sh.gas', 'GAS TRITT AUS ...', 'GAS IS LEAKING ...'], ['sh.knall', 'EXPLOSION!', 'EXPLOSION!'], ['sh.leck', 'DER TANK LÄUFT AUS!', 'THE TANK BURSTS!'],
  ['sh.g.truemmer', 'TRÜMMER', 'DEBRIS'], ['sh.g.feuer', 'FEUER', 'FIRE'], ['sh.g.knall', 'EXPLOSION', 'EXPLOSION'], ['sh.g.wasser', 'WASSER', 'WATER'],
  ['sh.rechnung', 'RECHNUNG', 'INVOICE'], ['sh.summe', 'GESAMT', 'TOTAL'], ['sh.nochmal', '{TUN} NOCHMAL', '{TUN} AGAIN'], ['sh.sofort', '{WERKZEUG} NOCHMAL', '{WERKZEUG} AGAIN'], ['sh.film', '{ZUEND} WIEDERHOLUNG', '{ZUEND} REPLAY'], ['sh.andere', '{WERKZEUG} KARTEN', '{WERKZEUG} MAPS'], ['sh.filmt', 'WIEDERHOLUNG', 'REPLAY'],
  ['sh.n.turm', 'ALTER TURM', 'OLD TOWER'], ['sh.n.kaufhaus', 'KAUFHAUS', 'DEPARTMENT STORE'], ['sh.n.schaufenster', 'SCHAUFENSTER', 'SHOP WINDOWS'], ['sh.n.gastank', 'GASTANK', 'GAS TANK'], ['sh.n.wassertank', 'WASSERTANK', 'WATER TANK'], ['sh.n.wasserturm', 'WASSERTURM', 'WATER TOWER'],
  ['sh.n.tankwagen', 'TANKWAGEN', 'FUEL TRUCK'], ['sh.n.sportwagen', 'SPORTWAGEN', 'SPORTS CAR'], ['sh.n.fenster', 'FENSTER', 'WINDOWS'], ['sh.n.wohnhaus', 'WOHNHAUS', 'TOWNHOUSE'], ['sh.n.tank', 'BENZINTANK', 'FUEL TANK'], ['sh.n.rohrleitung', 'GASLEITUNG', 'GAS PIPES'], ['sh.n.stapler', 'GABELSTAPLER', 'FORKLIFT'],
  ['sh.n.lagerhaus', 'SPEICHER', 'WAREHOUSE'], ['sh.n.kran', 'HAFENKRAN', 'HARBOR CRANE'], ['sh.n.ausleger', 'KRANAUSLEGER', 'CRANE BOOM'], ['sh.n.leuchtturm', 'LEUCHTTURM', 'LIGHTHOUSE'],
].map(([k, d, e]) => [k, '', '', d, e]); extra.push(...extra_schaden.filter(q => !extra.some(v => v[0] === q[0])));
// Level 9 bis 12, je Name, Satz, Tipp in dieser Reihenfolge (T_KLEID_L9_NAME + 3 * n)
extra.push(...[['kleid.l9.name', 'DIE BRÜCKE', 'THE BRIDGE'], ['kleid.l9.satz', 'DIE TÜRME HALTEN DAS GEWICHT.', 'THE TOWERS BALANCE THE WEIGHT.'], ['kleid.l9.tipp', 'EIN TORTURM GENÜGT.', 'ONE GATE TOWER IS ENOUGH.'],
  ['kleid.l10.name', 'DER WASSERTURM', 'THE WATER TOWER'], ['kleid.l10.satz', 'ER FÄLLT IMMER. ABER WOHIN?', 'IT ALWAYS FALLS. BUT WHERE?'], ['kleid.l10.tipp', 'ZWEI LADUNGEN AUF HALBER HÖHE.', 'TWO CHARGES AT HALF HEIGHT.'],
  ['kleid.l11.name', 'DIE KIRCHE', 'THE CHURCH'], ['kleid.l11.satz', 'DER TURM IST DEIN HAMMER.', 'THE TOWER IS YOUR HAMMER.'], ['kleid.l11.tipp', 'TURMFUSS ZUM SCHIFF HIN SPRENGEN.', 'BLAST THE TOWER ON THE NAVE SIDE.'],
  ['kleid.l12.name', 'DAS SILO', 'THE SILO'], ['kleid.l12.satz', 'NUR EINE ZELLE IST VOLL.', 'ONLY ONE CELL IS FULL.'], ['kleid.l12.tipp', 'BEINE UNTER DEM KORN SPRENGEN.', 'BLAST THE LEGS UNDER THE GRAIN.'],
  ['kleid.alle', '{N} VON 36 STERNEN', '{N} OF 36 STARS']].map(([k, d, e]) => [k, '', '', d, e]));
// Vom Lead beschlossen, in texte.tsv noch nicht eingetragen: dort nachtragen, dann hier streichen
const neu = {'mel.knarrt': ['ES KNARRT ...', 'CREAKING ...'], 'l6.satz': ['NIE NUR EINE SEITE LADEN.', 'NEVER LOAD ONLY ONE SIDE.']}; for (const l of z) if (neu[l[0]]) [l[3], l[4]] = neu[l[0]];
// Name des Spiels auf dem N64. In texte.tsv steht weiter der gemeinsame Arbeitsname
for (const l of z) if (l[0] === 'titel.name') l[3] = l[4] = 'TOTAL KAPUTT 64';
const alle = [...z, ...extra, ...zufuss, ...STAHL], n = k => 'T_' + k.replaceAll('.', '_').toUpperCase();
fs.writeFileSync(path.join(H, '../quelle/texte_daten.h'), `/* Erzeugt von werkzeuge/texte.mjs aus spiel/texte/texte.tsv. Nicht von Hand aendern. */\n#pragma once\nenum { ${alle.map(l => n(l[0])).join(', ')}, TEXTE };\nstatic const char *const TEXT[2][TEXTE] = {\n{${alle.map(l => um(l[3])).join(',\n ')}},\n{${alle.map(l => um(l[4])).join(',\n ')}}};\n`);
console.log(alle.length + ' Texte');
