# Vertrag des Statikkerns

Stand 31.12.2026, Version 1 (`ST_VERTRAG`). Der Spielkern liegt in [kern2/kern/src](../kern2/kern/src/statik.c), die Schnittstelle steht in [statik.h](../kern2/kern/include/statik.h), die Stoffwerte in [stoffe.h](../kern2/kern/include/stoffe.h). Pfade wie `kern/test` gelten ab `kern2/`. Später dazugekommen sind Stahl, Stäbe, Seil und Stützen; sie stehen nur in der Kopfdatei.

Kennzeichen: **[G]** gemessen, **[R]** gerechnet, **[A]** angenommen. „Zählmodell“ ist ein Programm auf dem Mac, das MIPS-Befehle ausführt und Takte zählt. **Nichts lief bisher auf einer PS1.**

## 1. Aufgabe und Grenzen

Der Kern entscheidet, welche Blöcke stehen, reißen und fallen. Er entscheidet das aus Last und Festigkeit, nicht aus festen Schwellen wie „55 % des Erdgeschosses“.

- **Im Kern:** stehende Blöcke, Fugen, Last, Risse, Bruch, Abtrennen loser Teile.
- **Nicht im Kern:** Flug, Aufprall, Schutt, Staub, Ton, Zeichnen, Punkte.
- **Schutt** trägt nichts und verbindet nichts. Er wirkt nur als Last über `st_auflast`.

Regeln für den Quelltext:
1. C99, nur Ganzzahlen. Kein `float`, kein `malloc`, keine Bibliothek, kein 64-Bit-Typ. Nur `memcpy` und `memset` darf der Compiler einsetzen.
2. Keine Division in Schleifen. Produkte müssen in 32 Bit passen. Rechtsschieben nur mit Rundung.
3. Genau eine Instanz. Aller veränderlicher Speicher liegt an einem Stück (`st_zustand`), außer den Zählern.
4. Kein Zufall. Gleiche Aufrufe ergeben überall dasselbe Bit für Bit.
5. Die Suchreihenfolge darf das Ergebnis nicht bestimmen: gespiegeltes Haus, gespiegelter Einsturz.
6. Tabellen `const`, damit sie auf SNES und Game Boy im ROM liegen.
7. Gleiches Ergebnis mit 16-Bit- und 32-Bit-`int`. Vor einem Produkt oder einer Differenz mit Vorzeichen auf `s32` wandeln.
8. Unsinnige Argumente (Zelle außerhalb, Richtung über 5, Radius 255) dürfen nichts beschädigen und keinen Tick sprengen.

Ein Kern ist ein Ordner. Alle `.c`-Dateien direkt darin werden übersetzt, `stoffe.h` wird in genau einer davon eingebunden.

## 2. Raster und Profile

`x` nach rechts, `y` nach oben, `z` nach hinten (`z = 0` ist vorn). Lage `y = 0` steht auf dem Boden.
Index: `x + NX * (z + NZ * y)`. Eine waagerechte Lage liegt also am Stück.
Richtungen: 0 `-x`, 1 `+x`, 2 `-z`, 3 `+z`, 4 unten, 5 oben. Gegenrichtung = `r ^ 1`.

| Profil | Raster x·y·z | Zellen | Takte je Tick für `st_tick` | `ST_BUDGET` | RAM höchstens |
|---|---|---|---|---|---|
| GB | 8·8·8 | 512 | 14.080 M-Zyklen | 220 AE | 6.144 Byte, Ziel 3.072 |
| SNES | 10·8·10 | 800 | 41.600 | 650 AE | 8.192 Byte |
| PS1 | 16·12·12 | 2.304 | 428.800 | 6.700 AE | 64 KB |
| N64 | 24·16·24 | 9.216 | 1.024.000 | 16.000 AE | 256 KB |

- **1 AE = 64 CPU-Takte** des Zielgeräts. So bleibt das Budget unabhängig vom Verfahren: Jeder Kern rechnet selbst um, wie viele Blöcke hineinpassen.
- PS1: aus dem Bildbudget in `ps1.md` [R]. GB und SNES: 40 % der CPU über zwei Bilder [R]. N64: rund ein Drittel eines Bildes [A].
- RAM-Grenzen [A], abgeleitet aus den Rechercheplänen.
- Häuser dürfen kleiner sein als das Raster (`ox`, `oz` verschieben sie).

## 3. Maße und Zahlenformate

| Größe | Format |
|---|---|
| Länge | 1 Block = 0,5 m |
| Zeit | 1 Tick = 1/30 s auf allen Geräten (GB und SNES: alle zwei Bilder) |
| Gewicht, Kraft | 1/16 Blockgewicht. Ein Ziegelblock = 16, real rund 2,2 kN [A] |
| Moment | 1/16 Blockgewicht mal Blockkante |
| Ausnutzung | `u8`, 128 = Bruchgrenze, 255 = Deckel |
| Ort von Bruchstücken | `s16`, 1/256 Block. Die Mitte der Zelle (0,0,0) liegt bei 128,128,128 |
| Kipprichtung | zwei `s8`, zusammen Länge etwa 127 |
| Verformung | `s8`, 1/64 Block, nur Optik |

Welche Formate der Kern innen benutzt, ist seine Sache. `statik.md` empfiehlt Ziegel = `1<<14`.

## 4. Stoffe und Fugen

Werte in Blockgewichten (in der Tabelle im Code mal 16). Es sind **Spielwerte** [A], ausgehend von `statik.md`.

| Block | Gewicht | Bruchenergie |
|---|---|---|
| Ziegel | 1 | 60 |
| Holz | 0,25 | 40 |
| Beton/Stahl | 1,25 | 240 |
| Glas | 0,125 | 4 |

| Fuge | Druck | Zug | Schub | Moment | Steifigkeit E / G / I |
|---|---|---|---|---|---|
| Mauer (Ziegel, Beton auf Ziegel) | 40 | 6 | 10 | 1 | 256 / 100 / 21 |
| Holz | 75 | 50 | 20 | 8,5 | 64 / 24 / 5 |
| Beton | 320 | 60 | 60 | 50 | 1024 / 400 / 84 |
| Auflager (Holz an Mauerwerk oder Beton) | 40 | 1 | 5 | 0,4 | 64 / 24 / 0 |
| Glas an allem | 2 | 0,5 | 0,5 | 0,125 | 1 / 1 / 1 |
| Boden | 40 | 1 | 10 | 0,4 | 1024 / 400 / 84 |

Die Steifigkeit bestimmt, wohin die Last wandert. Nur das Verhältnis zählt; ein Kern darf sie vereinfachen. `I = 0` heißt Gelenk.

**Ausnutzung einer Fuge** ist das größte von:
- Zug: `N/Zug + M/Moment`. Bei Druck `N` stattdessen `M / (Moment + N/6)`, denn Auflast hilft.
- Druck: `(N + 6M) / Druck`
- Schub: `V / (Schub + N/2)`

Die Ausnutzung eines Blocks ist die seiner schlimmsten Fuge. Ein Kern ohne Momente braucht einen gleichwertigen Ersatz, sonst scheitert er an Kragarm und Kippen.

**Gerissene waagerechte Fugen** übertragen weiter Druck und Reibung, aber keinen Zug. Das gilt auch für die Lastverteilung: Ein Riss darf die Last nicht vom Auflager weglenken. Die Druckgrenze gilt unverändert weiter; eine gerissene Fuge, die sie überschreitet, versagt ganz. **Gerissene senkrechte Fugen** übertragen nichts mehr.

## 5. Ablauf je Tick

1. Eingriffe (`st_treffer`, `st_sprengung`, `st_trennen`, `st_entfernen`, `st_auflast`). Sie ändern Blöcke und Fugen sofort.
2. `st_tick(ST_BUDGET)`. Hält sich an das Budget und merkt sich, wo es weitergeht.
3. Alle Bruchstücke holen: `st_stueck`, danach `st_stueck_block`, bis 0 kommt. Dabei verlassen die Blöcke das Raster.
4. Alle Ereignisse holen.
5. Zeichnen mit `st_zelle`, `st_last`, `st_riss` oder nur den Zellen aus `st_aenderung`.

Laden: `st_laden`, dann `st_tick(65535)`, bis `st_ruht()` 1 liefert (höchstens 3.000 Ticks). In dieser Zeit darf nichts reißen. Später wird der eingeschwungene Zustand mitgeliefert, das ist noch nicht gebaut.

## 6. Eingriffe

- **`st_treffer(zelle, richtung, energie)`**: Energie sammelt sich im Block. Erreicht die Summe die Bruchenergie, ist er weg, und die Hälfte des Rests geht in den nächsten Block in dieser Richtung. Darunter bleibt er sichtbar beschädigt stehen (`st_riss` ≥ 1). Der Kern darf die Fugen eines beschädigten Blocks schwächen.
- **`st_sprengung(zelle, radius_halb, energie)`**: Radius in halben Blöcken. Energie nimmt geradlinig auf 0 am Rand ab. Außerhalb wird nichts zerstört.
- **`st_trennen(zelle, richtung)`**: sägt eine Fuge durch. Eine waagerechte trägt danach noch Druck.
- **`st_entfernen(zelle)`**: Block restlos weg, ohne Energie.
- **`st_auflast(zelle, gewicht, dauer)`**: Zusatzlast für `dauer` Ticks, 255 = bleibt. Die Dauer zählt je `st_tick`, nicht je Rechendurchgang. Rechnet der Kern über mehrere Ticks, darf die Last länger bleiben, bis sie einmal gewirkt hat (im Spielkern vier volle Durchgänge, beim Wohnhaus rund 20 Ticks [R]). Gleichzeitig mindestens `ST_AUFLASTEN` Stück; bei Überlauf entfällt die kleinste.

Aufprall von Trümmern als Auflast [R]: `gewicht = masse * v / (n * 0,0218)`, mit `v` in Block je Tick und `n` = Dauer in Ticks. Ein Ziegel mit 0,5 Block je Tick wirkt 3 Ticks lang wie 7,6 Ziegel. **Ungeprüft**, der Prüfstand testet nur ruhende Auflast.

## 7. Ereignisse

| Ereignis | wann | `zelle` | `wert` |
|---|---|---|---|
| `KNARREN` | Ausnutzung steigt über 75 % | Block | Ausnutzung |
| `RISS` | Rissstufe steigt | Block | Ausnutzung |
| `BRUCH` | Fuge bricht, `richtung` = welche | ein Block der Fuge | – |
| `ZERSTOERT` | Block ist zu Schutt geworden | Block | Stoff |
| `GELOEST` | Bruchstück bereit | ein Block davon | Nummer |
| `RUHE` | alles steht wieder still | – | – |

Ringspeicher. Bei Überlauf gehen die ältesten verloren. Das Raster ist die Wahrheit, Ereignisse sind nur für Ton und Staub.

Zeitgefühl: Zwischen sichtbarer Überlast und Haupteinsturz mindestens 10 Ticks, gewünscht 1 bis 3 s. Bricht mehreres, zuerst die schlimmste Fuge; danach verteilt sich die Last neu.

## 8. Bruchstücke

Ein Stück ist eine zusammenhängende Gruppe ohne tragende Verbindung zum Boden. Spätestens 20 Ticks nach dem Abtrennen muss es übergeben sein.

- `kippt = 1`: Es liegt noch auf und dreht um die Kante. `d` ist ein Punkt auf der Kippkante; sie liegt waagerecht, quer zu `k`. `k` zeigt vom Halt zum Schwerpunkt.
- `kippt = 0`: fällt frei. `k` darf trotzdem gesetzt sein, etwa wenn ein Arm an der Wurzel abreißt.
- `masse` und `s` müssen zu den gelieferten Blöcken passen.
- Der Kern sollte wenige große Stücke liefern. Die PS1 verträgt etwa 12 bewegte Körper (`truemmer.md`).

Zerdrückte Blöcke darf der Kern selbst als `ZERSTOERT` entfernen, höchstens 5 % des Hauses.

## 9. Zähler und Kosten

Mit `-DST_ZAEHLEN` zählt der Kern über `ST_Z(feld, n)`: `besuche` (Block bearbeitet), `bindungen` (Nachbar gelesen), `leer` (leere Zelle übersprungen), `mult`, `div`.

**PS1-Takte = 40·besuche + 25·bindungen + 17·leer + 12·mult + 40·div**

- Geeicht an einem Beispielkern mit einem Wert je Block: Formel und Zählmodell liegen im Mittel 1 : 1 [G]. Für Kerne mit mehreren Werten je Block oder viel Speicherzugriff liegt die Formel vermutlich zu niedrig [A].
- Die Zähler führt der Kern selbst, sie sind also nur eine Selbstauskunft. **Maßgeblich ist das Zählmodell**, das den übersetzten Code ausführt. Der Bericht zeigt das Verhältnis beider Werte.
- Grenze im Zählmodell: `st_tick` höchstens 428.800 Takte (+10 %). Mit Eingriffen, Ereignissen und Übergabe höchstens 560.000 [A].
- Übersetzt wird mit clang. GCC war in `ps1.md` rund 20 % schneller.

## 10. Prüfstand

```
node kern/test/pruefe.mjs <kernordner>            alles bauen und prüfen
node werkzeuge/bild.mjs <kernordner> [szene ...]  Bilderbogen, mit --film auch MP4
node kern/test/selbsttest.mjs                     prüft den Prüfstand selbst
node werkzeuge/haus.mjs                           Haustexte nach C und JSON
node kern/test/zufall.mjs <kernordner>            Zufallsbauten: ASan, UBSan und wasm (--profil, --anzahl)
node kern/test/zufall.mjs <kernordner> --takte    dieselben Bauten im Zählmodell (--gcc)
node kern/test/vergleich.mjs <kernordner>         Zahlen gegen das Prüfmaß (--zufall=200 --einzeln)
node kern/test/empfindlich.mjs <kernordner>       Eingriff verschoben oder ein Stein weniger
node kern/test/bilder.mjs <kernordner> <ziel> szene ...   Bilderbogen auch für die Prüfhäuser
```

`--ohne-mips` überspringt das Zählmodell und meldet es als nicht geprüft. Mit `GBDK=<Ordner>` übersetzt der Prüfstand zusätzlich mit SDCC. Ergebnisse liegen in `kern/test/bau/<kern>/PS1/` (`bericht.json`, `lauf/`, `bilder/`).

Jeder Kern wird viermal gebaut: nativ, nativ mit Prüfung auf undefiniertes Verhalten, wasm und MIPS I. Alle vier müssen in allen 55 Szenen dieselbe Prüfsumme liefern.

### Was die Physik verlangt [R]

| Szene | Rechnung | Erwartung |
|---|---|---|
| Kragarm 6 Blöcke | Moment an der Wurzel = Gewicht · 6²/2. Ziegel 18 gegen 1, Glas 2,25 gegen 0,125, Holz 4,5 gegen 8,5, Beton 22,5 gegen 50 | Ziegel und Glas fallen, Holz und Beton halten |
| Kragarm + 2 Ziegel an der Spitze | plus 2 · 5,5 = 11. Holz 15,5 gegen 8,5, Beton 33,5 gegen 50 | Holz bricht, Beton hält |
| Sturz weg | 3 Lagen über 8 Blöcken: Moment 16 (eingespannt) bis 24 gegen 3²/6 · 6 = 9 | Ziegel darüber fallen, Pfeiler bleiben |
| Rahmen, ein Pfeiler weg | je Balken 4/2 · 7 + 6 = 20 gegen 8,5 | Ecke fällt; am Nachbarturm 24 · 1 Gegenmoment, er bleibt |
| Schornstein mit Kerbe | Schwerpunkt rund 1 Block vor der letzten Stützreihe, 4 Fugen mit Moment 1 | kippt zur Kerbe |
| Wohnhaus, eine Seite weg | Schwerpunkt liegt außerhalb der restlichen Stützen | fällt dorthin, mindestens 60 % |

Dazu: heile Häuser ruhen 600 Ticks, einzelne fehlende Steine sind egal, nichts schwebt länger als 20 Ticks, Blöcke bleiben erhalten, Vorwarnung ist sichtbar, Nachbarhaus bleibt unberührt, Speichergrenzen, kleine Häuser in allen Profilen. Alle Erwartungen stehen in [erwartungen.mjs](../kern2/kern/test/erwartungen.mjs).

### Szenen aus der Prüfung der Entwürfe

Die Häuser liegen in `kern/test/haeuser/`, damit sie nicht im Spiel landen.

| Prüfung | Was sie fängt |
|---|---|
| `saeule_dauer` | Säule trägt 62 bei Druckgrenze 40 und muss fallen. Fängt: Druckgrenze fehlt nach dem ersten Riss |
| `saeule_stoss` | 45 Ziegel für 5 Ticks. Fängt: befristete Last endet nie |
| `skelett_folge`, `grundlos` | vier Stützen weg heißt Einsturz; Schäden, die von jeder Stütze etwas übrig lassen, heißen keiner |
| `schief_nah`, `zwei_waende`, `ordnung`, `mitte` | großer Schaden muss große Wirkung haben, unabhängig von der Reihenfolge |
| `haelt` | Schaden abseits der tragenden Teile bleibt folgenlos |
| `dauer`, `ruhe_last` | nach 600 Ticks ist Schluss; in Ruhe zeigt kein Block mehr als 135 von 128 |

Die Prozentgrenzen stammen aus dem Prüfbericht und sind gesetzt [A]. Für neue Häuser zuerst die dünnste Säule von Hand rechnen: Gewicht darüber geteilt durch Zahl der Bodenfugen, höchstens 40.

### Zufallsprobe

Startzahl ergibt Bauwerk und Eingriffe. Harte Regeln: kein undefiniertes Verhalten, wasm und nativ gleich, Ruhe, Erhaltung, Stückdaten, auf PS1 und N64 nichts länger als 20 Ticks in der Luft. Für SNES und GB meldet sie das Schweben nur als Hinweis, denn dort ist der Kern noch zu langsam. Die Startzahlen, an denen die Entwürfe scheiterten, laufen immer mit.

### Wer prüft den Prüfstand? [G]

- **Attrappe, die nichts rechnet:** fällt bei 36 von 62 Prüfungen durch, genau bei den erwarteten.
- **Attrappe, die alles fallen lässt:** 29 von 62, ebenfalls wie erwartet.
- **Prüfmaß** (`kern/test/referenz`): 6 Werte je Block, Gleitkomma, voll gelöst. Es besteht alle Physikprüfungen und fällt nur bei Regeln, Laufzeit und Speicher durch, dazu bei `dauer`: In `halbe_wand` bricht es noch nach 721 Ticks. Die 600 Ticks sind ein Spielwert, keine Physik. Damit ist gezeigt, dass die Physikprüfungen zusammen erfüllbar sind. Es ist kein Spielkern.
- **Rechenprobe:** Beispielkern mit Multiplikation und Division, gleiche Prüfsumme in allen Fassungen.

Höchste Ausnutzung der heilen Bauten im Prüfmaß [G]: Wohnhaus 75 %, Sturz 60 %, Nachbarn 50 %, die übrigen höchstens 30 %. Ein ungenauer Kern hat dort Spielraum bis 100 %.

### Grenzen

- Das Prüfmaß ist selbst ein lineares Blockmodell, kein echtes Haus. Rissfolge und Zeitverlauf darin sind gesetzt, nicht gemessen.
- Es steht dem Verfahren „Relaxation mit 3 Werten“ näher als einem Lastfluss. Deshalb prüft kein Test gegen seine Zahlen, nur gegen die Handrechnung oben mit weiten Grenzen.
- Prozentgrenzen, 20 Ticks, 10 Ticks und die Winkel sind gesetzt [A].
- Zeiten im Zählmodell enthalten keine Grafik-DMA, Interrupts und Speicherauffrischung.
- Das GB-RAM wird aus der MIPS-Übersetzung gelesen. Ob ein Kern auf dem Game Boy schnell genug ist, prüft niemand.
- Der Bilderbogen benutzt ein einfaches Bewegungsmodell. Bruchstücke stoßen darin nicht miteinander zusammen, belasten die Statik nicht und zerfallen beim ersten Kontakt. Liegender Schutt fällt nicht nach, wenn sein Halt verschwindet, und Schutt aus dem Haus kann auf dem Dach landen. Das ist ein Fehler des Bildwerkzeugs, nicht des Kerns.

## 11. Häuser

Textdateien in `haeuser/`, je Lage ein Block Zeilen, vorn (`z = 0`) zuerst. `Z` Ziegel, `H` Holz, `B` Beton, `G` Glas, `.` leer.

| Datei | Blöcke | Zweck |
|---|---|---|
| wohnhaus | 810 | zwei Geschosse, Holzdecke, Stufendach, Innenwand |
| tisch | 180 | Rahmen auf vier Pfeilern |
| kragarme | 360 | vier Stoffe nebeneinander, mit Gerüst |
| sturz | 172 | Wand mit Öffnung und Betonsturz |
| schornstein | 144 | in beiden Achsen spiegelgleich |
| innenwand | 298 | Innenwand trägt nicht |
| nachbarn | 628 | zwei Häuser, zwei Blöcke Abstand |
| klein | 236 | passt in jedes Profil |

## 12. Änderungen

Neue Funktionen oder andere Bedeutung: `ST_VERTRAG` erhöhen und hier eintragen. Stoffwerte dürfen sich beim Abstimmen ändern; danach `selbsttest.mjs` laufen lassen, denn die Handrechnungen hängen daran.

**31.12.2026, nach der Prüfung der drei Entwürfe.** Schnittstelle und `ST_VERTRAG` bleiben bei 1.

| Stelle | vorher | jetzt | Grund |
|---|---|---|---|
| 1 | – | Regeln 7 und 8 | Zwei Entwürfe rechneten auf dem 65816 falsch; einer las bei Richtung 6 hinter der Tabelle |
| 4 | Druck nach dem Riss nur allgemein erwähnt | Druckgrenze gilt weiter, Last wird nicht umgelenkt | Entwurf B ließ gerissene Fugen unbegrenzt tragen, Entwurf A lenkte Last von ihnen weg |
| 6 | „für `dauer` Ticks“ | zählt je Tick, darf bis zur ersten Wirkung länger bleiben | In Entwurf A endete die Last auf kleinen Bauten nie |
| 10 | 28 Szenen, 51 Prüfungen | 55 Szenen, 62 Prüfungen, Zufallsprobe | Alle drei Entwürfe bestanden 51 von 51 und hatten trotzdem Fehler |
| 10 | Zählmodell nur mit festen Szenen | auch mit Zufallsbauten | Die Szenen zeigten die teuersten Ticks nicht |

Keine alte Prüfung wurde gelockert oder entfernt.
