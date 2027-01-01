# Total Kaputt 64: das ganze Spiel für das N64

Stand 1. Januar 2027. Physik aus `kern2`. **[G]** gemessen, **[R]** gerechnet, **[A]** angenommen.
Alle N64-Messungen stammen aus dem Emulator (`n64pruef`, ares mit Zeitmodell des RDP). Auf echter Hardware lief nichts.

## Spielen

`fertig/n64-gross/spielen.sh` öffnet ein Fenster mit Ton und zeigt die Tasten für jede Spielart. Schalter: `--stumm`, `--ram4` (wie ohne Expansion Pak), `--pruefen` (Haus 1 mit Tasten gewinnen und speichern, ohne Fenster und Ton), `--hilfe`. Sterne, Bestwerte und Optionen liegen in `spielstand.eeprom` daneben.

| Spielart | Was | Code |
|---|---|---|
| Aufträge | 17 Häuser: 1 bis 8 Grundspiel, 9 Brücke, 10 Wasserturm, 11 Kirche, 12 Silo, 13 bis 16 Stahl, 17 Turm mit Birne | `main.c`, `stahl*.c`, `wirkung.c` |
| Zu Fuß | sechs Häuser von innen: laden, hinauslaufen oder drinnen erleben, wie es kommt | `zufuss.c`, `figur.c`, `innen.c`, `raum.c` |
| Schadensmodus | Marktplatz und Hafen: drei Ladungen, eine Zündung, Kettenreaktion, Rechnung, Wiederholung | `schaden*.c` |
| Zu zweit | wer das Haus umwirft, gewinnt; zwei Pads oder eines reihum | `duell.c`, `level/zuzweit.c` |
| Freies Spiel | alle 17 Häuser, alle sieben Werkzeuge, kein Ziel | wie Aufträge |

Alle Spielarten hängen an einer Tabelle (`quelle/modus.h`): Menü, Levelwahl, Werkzeugleiste, Sterne und Speicherplätze sind für alle dieselben (`quelle/geruest.h`, `karten.c`, `speicher.c`). Eine Spielart ausblenden: ihre `platz_zahl` auf 0.

**Hausnummern:** 0 bis 16 Aufträge, 100 und 101 Schadenskarten (`SH_HAUS`), 200 bis 205 zu Fuß (`ZF_AB`). `haus_level(nr)` in `schaden.h` findet jedes. Das Kleid dazu heißt `daten/kleid/l<Nummer + 1>.bin`; fehlt es, gilt das neutrale `l00.bin`.
**Speicherplätze** im EEPROM nie umwidmen: 0 bis 23 Aufträge, 24 bis 31 zu Fuß, 32 bis 39 Schaden.

## Name und Sprachfrage

Das Spiel heißt auf dem N64 **TOTAL KAPUTT 64**. Der Name steht in `werkzeuge/texte.mjs` (überschreibt `titel.name` aus `texte.tsv`), im ROM-Kopf (`Makefile`) und in `fertig/n64-gross`. „Bruchlast“ ist nur noch der interne Name: Ordner, Docker-Abbild, Kennung `BL` im Spielstand und die Modulnamen der Musik. Die ROM heißt hier weiter `spiel.z64`, ausgeliefert `total-kaputt-64.z64`.

Ohne gültigen Spielstand fragt das Spiel vor dem Titel DEUTSCH / ENGLISH (`sprache_fragen` in `quelle/geruest.h`) und speichert die Wahl sofort. Vorhandene Spielstände gelten als beantwortet, auch nach dem Löschen der Sterne. Die Frage kommt wieder bei unlesbarem Stand, ohne EEPROM und bei einem Stand aus einer neueren Fassung, der nicht überschrieben wird.
**Prüfungen fragen nicht:** `pruefung/emu.sh` startet jedes Skript und hängt `0 setze pruef_ohne_frage 1` an. Alle Tastenskripte gelten so unverändert weiter. Wer das Prüfprogramm direkt aufruft, muss die Zeile selbst setzen (`spiel.skript` hat sie). Nur `pruefung/sprache/rom.sh` beantwortet die Frage wirklich.

## Bauen und prüfen

```
cd konsolen/n64/gross && ../kette/bauen.sh .          # ROM: spiel.z64
emulator/bauen.sh                                     # Prüfprogramm und Fenster mit EEPROM und zweitem Pad
pruefung/lauf.sh [--ram 4] level1A frei geruest ...   # beliebige Tastenskripte ZUGLEICH=2
pruefung/alles.sh [--ram 4] [level8A ...]             # alle Aufträge, danach dieselben Eingriffe auf dem Mac
pruefung/zufuss.sh [--ram 4] [h1 ...]                 # zu Fuß, ebenso mit Vergleich
pruefung/schaden/mac.sh [gleich 200 | suche 1 4000]   # Schadensmodus ohne Anzeige
[RAM=4] pruefung/duell.sh 1 A zwei                            # Partie zu zweit: Pilot, daraus Tasten, noch einmal
pruefung/speicher/rom.sh                              # Spielstand: leer, gelesen, kaputt, gelöscht, ohne EEPROM
pruefung/sprache/rom.sh                              # Sprachfrage: Englisch, Deutsch, Neustart, löschen, kaputt, ohne EEPROM
pruefung/spiel/mac.sh alle 100                        # jede Lösung 100-mal mit zufälligen Zeiten
pruefung/film.sh ZIEL.mp4 SKRIPT:VON:BIS ...          # Film mit Ton aus Tastenskripten
# So entstand fertig/n64-gross/bilder/total-kaputt-64.mp4 (1.1.2027, 66 s):
pruefung/film.sh ZIEL.mp4 level15A:24:440 level8A:1440:1960 level12A:1300:1680 zf_innen5:1090:1330 zf_innen5:2900:3620 duell_1A_zwei:2780:3180 duell_1A_zwei:3560:3680 schaden/hafen:1920:2900 schaden/hafen:3380:3540
pruefung/serie.sh SKRIPT:VON:BIS:SCHRITT ...          # Bilderbogen in Folge nach build/serie
node pruefung/spieler.mjs anf|wild ...                # Tastenskripte eines Anfängers und eines, der alles drückt
```

Ändern sich Kamera, Häuser, Körper oder Ablauf: `erzeuge.sh` (Aufträge), `duell.sh` (zu zweit) und `zufuss.sh vor`, `pilot`, `nach` (zu Fuß) machen die Tastenskripte neu.
Texturen, Texte, Kleider neu: in `werkzeuge/` nacheinander `python3 stoffe.py`, `node texte.mjs`, `node kleider.mjs`. Aufträge 9 bis 12: `level/neu_n64.txt`, dann `node werkzeuge/level_neu.mjs`. Schadenskarten: `level/schaden_karten.txt`, dann `node werkzeuge/karten.mjs`.
Nach ersetzten Quellen mit älterem Zeitstempel `build/*.o` und `build/*.d` löschen.

## Speicher: so passt alles in 4 MB

Ohne sichtbare Änderung gespart:

| Was | Vorher | Jetzt |
|---|---|---|
| Sicherungen des Statikkerns (Anfang, letzter Zug), `packen` in `abriss.c` | 278 KB | zusammen 40 bis 60 KB, Nullen gepackt **[G]** |
| Zwischenpuffer für Netze von Stücken, `stueck_netz` in `netz.c` | 83 KB | 0, die Ecken kommen gleich an ihren Platz |
| Licht, das Stücke mitnehmen, `mitgift` | 110 KB | 18 KB Verzeichnis und 12 Byte je Block des Hauses |
| Puffer einzelner Hausarten (`stahl_bild_weg`, `wi_weg`, `innen_weg`, `schaden_bild_weg`) | immer belegt | nur solange so ein Haus geladen ist |

Das Protokoll meldet `HALDE bis <Adresse>`, sobald der Speicher weiter wächst. Mit 4 MB muss sie unter 803F0000 bleiben.

## Besondere Regeln

- Schräg liegender Schutt zählt als gefallen, wenn zehn Sekunden nichts passiert und höchstens ein Zehntel des Hauses noch steht. Vorher hing ein Haus manchmal bei 89 %.
- Lehnt ein großes Stück ab vier Blöcken Höhe am Nachbarhaus, kostet das den dritten Stern (nur Aufträge, `ab_lehnt`).
- Beide Türme der Schadenskarten stehen auf einem Betonsockel. Vorher holte eine einzige Ladung alle drei Marken, jetzt höchstens zwei (alle 528 Stellen je Karte durchgerechnet) **[G]**.
- Zu Fuß werden nahe Splitter nicht mehr riesig.

## Messwerte der fertigen ROM

Alles mit 4 MB, außer wo es anders steht.

| Was | Wert |
|---|---|
| Größe der ROM | 3.031.040 Byte **[G]** |
| Aufträge, Bilder je Sekunde | im Mittel 24 bis 30, schwächste Sekunde 19 bis 21 **[G]** |
| Schadensmodus | im Mittel rund 28, schwächste Sekunde 20 **[G]** |
| Zu Fuß | im Mittel 25 bis 30, schwächste Sekunde 18 bis 20, in `hammer2` 15 in der Außenansicht nach dem Verschütten **[G]** |
| Ruhe | 30 **[G]** |
| Freier Speicher | Aufträge ab 304 KB, Schaden ab 260 KB (Dauerversuch mit 40 Bauten hintereinander: 152 KB), zu Fuß ab 212 KB **[G]** |
| Haus laden | längstes stehendes Bild 22 VI, rund 0,4 s **[G]** |
| Texturspeicher | Stoff mit Verkleinerungen und Ausschnitt der Lichtkarte je höchstens 2 KB, zusammen 4 KB **[R]** |
| Ton | lauteste Spitze −1,0 dBFS in 14 Skripten **[G]**, rund 5 dB leiser als vorher **[R]** |

Bildrate und Ton gelten für das Zeitmodell des Emulators, nicht für ein echtes Gerät. `frei` und `scheitern` fallen für eine Sekunde auf 13 und 16, weil darin ein Haus neu geladen wird.

## Bekannte Schwächen

- Zu Fuß fällt die Bildrate im Einsturz noch für etwa eine Sekunde auf 18 oder 19, in `hammer2` auf 15 (Außenansicht nach dem Verschütten, der Rest fällt noch). Ziel war 20.
- Das Ergebnis kommt erst, wenn nichts Großes mehr rutscht: 5 bis 13 s nach Beginn des Falls, Auftrag 11 rund 17 s **[G]**. Grenze in `quelle/abriss.c`, `ab_tick`.
- Auftrag 4: Das Absperrband reißt beim Treffer, im Bild ist es meist vom Haus verdeckt.
- Im Steuerhinweis zu Fuß bleibt „R HALTEN“ stehen, wenn man das Haus hinten verlässt. Dicht vor einer Wand füllt die Ladung das ganze Bild.
- Die Tastenskripte der Partien zu zweit hängen an der genauen Zeit und müssen nach jeder Änderung neu erzeugt werden (`pruefung/duell.sh`, `VERSATZ=n`).

