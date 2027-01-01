# Physik: Statik und Starrkörper

Das rechnet hinter jedem Einsturz auf N64 und PS1. C99, nur Ganzzahlen, kein `malloc`. Das SNES hat wegen seiner kleinen CPU einen eigenen Kern (`konsolen/snes/gross/kern`) mit derselben Schnittstelle.

1. **Statik:** Das Haus ist ein Raster aus Blöcken. Der Kern leitet das Gewicht jedes Blocks nach unten ab und vergleicht es mit dem, was der Baustoff trägt. Zu viel Last heißt: knarren, reißen, brechen. Dann nehmen die Nachbarn mehr auf, und die Kette läuft weiter.
2. **Übergabe:** Was keine Verbindung zum Boden mehr hat, wird ein Stück. Aus Füßen und Schwerpunkt ergibt sich, ob es fällt oder kippt.
3. **Starrkörper:** Das Stück fällt, schlägt auf, zerbricht und trifft Nachbarhäuser.

Die Schnittstelle des Kerns beschreibt `docs/VERTRAG.md`.

| Ordner | Inhalt |
|---|---|
| `kern/` | Statikkern: `src/statik.c`, `src/lage.h` (Lastfluss und Wegsuche, einmal ohne und einmal mit Stahl übersetzt), `src/stahl.h`; Prüfstand in `test/` |
| `n64/` | dieselbe Quelle für das N64, innerhalb eines Ticks teilbar |
| `koerper/` | Starrkörper |
| `level/` | Level 1 bis 17 für beide Konsolen. Quelle ist `LISTEN.md`, daraus macht `node erzeuge.mjs` die Tabellen. Dazu Werkzeuge, die Lösungen suchen und prüfen |
| `schaden/` | Geld und Kettenreaktion im Schadensmodus |
| `pruefung/` | Prüfungen für Stahlbauten, Gebäude und schwebende Teile |
| `haeuser/`, `werkzeuge/` | Prüfhäuser und Bildwerkzeuge |

Level: 1 bis 8 Grundspiel, 9 Brücke, 10 Wasserturm, 11 Kirche, 12 Silo, 13 Schadenskarte, 14 Wasserturm aus Stahl, 15 Winde, 16 Hängedach, 17 hängende Halle. `-DLV_ANZAHL=8` oder `13` lässt den Rest weg, `-DST_STAHLBAU=0` den Stahl.

## Prüfen

Aus diesem Ordner. Braucht Node, LLVM aus Homebrew und für die Takte die Kette der PS1.

    node kern/test/pruefe.mjs kern/src              # Prüfstand mit Zählmodell
    node kern/test/zufall.mjs kern/src --profil=PS1 # Zufallsbauten mit ASan und UBSan; --takte --gcc zählt Takte
    node pruefung/stahl.mjs --profil N64 --kern n64 --anzahl 600
    node level/pruefe.mjs                           # alle Wege; --konsole N64 --kern n64 für die teilbare Fassung
    node level/reihe.mjs --n 24                     # Stahl-Level
    node pruefung/gebaeude.mjs 24 PS1,N64           # Gebäude 9 bis 13
    node level/schwebt.mjs PS1,N64 1-17 48          # schwebt irgendwo etwas?

Bekannt und nicht behoben:

- Der Prüfstand besteht 61 von 62 Szenen, `schief_nah` fällt durch.
- `level/pruefe.mjs` meldet 13 Lösungen als nicht ganz sicher: In wenigen von 52 Läufen mit zufälligen Zeiten trifft ein Brocken den Nachbarn, oder es fällt zu wenig. Die Spiele haben für solche Level eigene Anpassungen und prüfen ihre Lösungen selbst.
