# Total Kaputt auf dem SNES, große Fassung (SA-1)

Stand 1.1.2027. Das Spiel heißt „TOTAL KAPUTT“ (früher „Bruchlast“). Ordner, Bauziel `bruchlast.sfc`, C-Namen und die Kennung im Speicher heißen weiter wie vorher, damit alte Stände gelten. Ein ROM mit 4 MB: 14 Level mit eigenem Aussehen, Zu zweit, Schadensmodus mit zwei Karten, freies Spiel, Deutsch und Englisch, Batteriespeicher.

**Nur in Emulatoren geprüft (Mesen, bsnes), nicht auf Hardware.**

Statik und Physik rechnet der SA-1 (`kern/`, `spiel/`), die Haupt-CPU macht Bild, Ablauf und Ton (`haupt/`). Aussehen der Häuser: `werkzeug/stil/`, je Haus eine Datei.

## Spielen, bauen, prüfen

- **Spielen:** `fertig/snes-gross/spielen.sh`, zeigt alle Tasten.
- **Bauen:** `./bauen.sh` → `build/spiel/bruchlast.sfc`, rund 25 s. Braucht `../kette/`.
- **Prüfen:** `fertig/snes-gross/pruefen.sh`, stumm und ohne Fenster. In Teilen: `pruefung/gross.sh a1 a2 b1 b2 fallen neben arten speicher sprache einschalten nachbau`
- **Einzeln:** Partie nur mit dem Pad `pruefung/partien.sh "13A 14B"`; neue Spielarten `pruefung/arten.sh werk halle zweit1 zweit2 nschaden nzweit nfrei`; Speicher `pruefung/speicher.sh alt12`
- **Sekunden statt Minuten:** `python3 pruefung/nachbau/nb.py 13 14` spielt alle Lösungen auf dem Rechner. Das ist derselbe C-Code wie im ROM, die Ergebnisse stimmen bisher auf das Prozent. `schaden.py 15` probiert Ladungssätze, `zuzweit.py` lässt zwei Zufallsspieler gegeneinander antreten.

## Wie es funktioniert

**Durchblick (1.1.2027).** Solange die Lastansicht an ist (R) und nichts fällt, sieht und zielt man durch die Nachbarn hindurch (`strahlen_ohne()` in `spiel/welt.c`, `durchblick()` in `spiel/spiel.c`): Sie fehlen nur im Trefferpuffer, im Gitter bleiben sie stehen. Ihr Grundriss bleibt als Schatten am Boden. Fällt etwas, sind sie im selben Bild wieder da. Prüfung: `BL_DIREKT=6 pruefung/reise.sh durchblick:NR=6:LADUNGEN=4.4.4-6.0.2-7.0.5`.

**R tippen oder halten (1.1.2027).** Kurz getippt (unter 15 Bilder) bleibt die Lastansicht an, der nächste Druck schaltet sie aus. Länger gehalten gilt sie nur so lange (`tasten()` in `haupt/haupt.c`). Pause und Spielerwechsel ändern nichts, ein neu geladenes Haus beginnt ohne. Prüfung: `BL_DIREKT=6 pruefung/reise.sh umschalten:NR=6`, zu zweit in Haus 4 `pruefung/reise.sh umschalten:ZWEIT=1:NR=3`.

**Menü ohne Stocken (1.1.2027).** In der Hauswahl steht der Name sofort da, das Haus lädt erst nach 12 Bildern Ruhe. Gemessen mit `pruefung/reise.sh stocken`: acht Häuser schnell geblättert 0 verpasste Bilder, vorher 14 bis 17 je Haus. Das Laden selbst dauert weiter rund 15 Bilder. Tasten zählen auch, während ein Haus oder der Ton lädt. Ein zweiter Druck überspringt die Sprengung vor dem Menü (`pruefung/reise.sh frueh`).

**Name und Schriftzug.** Der Name steht im ROM-Kopf (`start/kopf.s`), im Menü (`werkzeug/texte.py` ersetzt dort `titel.name`, `texte.tsv` bleibt) und als Schriftzug (`werkzeug/bilder.py`, `logo()`). Elf Buchstaben passen nur mit eigenen, 17 Punkte breiten Zeichen in eine Zeile; für zwei Zeilen reichen die 128 Kacheln nicht. Ausgeliefert wird `fertig/snes-gross/total-kaputt.sfc`. Liegt dort noch ein Spielstand unter dem alten Namen, übernimmt ihn `spielen.sh` einmal.

**Sprachfrage** (`haupt/ablauf.c`, `frage`). Ohne gültigen Stand fragt das Spiel vor dem Titel nach DEUTSCH oder ENGLISH. Steuerkreuz wählt, B, A oder Start bestätigt, der Stand wird sofort geschrieben. Jeder gültige Stand, auch ein alter mit 8 oder 12 Häusern, gilt als beantwortet. Die Frage ist stumm: der Ton lädt erst im Titel.

**Prüfschalter.** Alle Prüfpläne laufen ohne die Frage, sonst stimmen ihre Knöpfe nicht. `pruefung/pruefrom.py` setzt dafür in der Kopie des ROMs `pruef_ohne_frage`; `pruefen.sh`, `probe.sh`, `gegenprobe.py` und `film.py` benutzen es. `BL_FRAGE=1` nimmt das ROM, wie es ausgeliefert wird: so laufen `pruefung/sprache.sh` und die Speicherfälle mit gültigem Stand.

**Zu zweit** (`spiel/zuzweit.c`, dieselben Regeln wie auf den anderen Konsolen). Ein Druck, eine Handlung: Hammerschlag, Schuss oder Ladung. Passen geht nicht; nach der Bedenkzeit fällt der Hammer von selbst. Wer 50 % der Masse zum Fallen bringt, gewinnt die Runde, zwei Runden die Partie. Fünf Häuser: 1, 2, 4, 6, 10. In 1 und 4 gibt es keine Ladung, sonst entschiede der erste Zug. Mit einem Pad gibt man weiter. Wer zwei hat, drückt auf dem zweiten X; dann wirkt nur das Pad dessen, der dran ist. Der Druck ist nötig, weil viele Emulatoren an Anschluss 2 immer ein Pad melden.

**Schadensmodus.** Karte 1 „Das Werk“ (Tag), Karte 2 „Die Halle“ (Nacht). Ladungen gehen nur an den Schornstein, gezündet wird einmal. Danach läuft das Geld bis zur Ruhe, dann kommt die Rechnung mit drei Marken und Bestwert.

- **Der zweite Sturz ist echt.** Alles, was mehr als ein Auto ist, steht im Statikkern. Der Schornstein trifft den Gastank, der geht hoch, davon verliert der Wasserturm seine Beine und fällt auf Laden oder Halle: bis zu drei große Körper nacheinander.
- **Grenzen, ehrlich:** Es bewegt sich immer nur *ein* großer Körper, der nächste wartet, bis der vorige liegt. Die ganze Karte passt in 10 × 10 × 8 Blöcke. Autos, Kiosk und Wohnhaus liegen außerhalb des Kerns und zählen nur Treffer. Die Explosion eines Tanks ist eine große Ladung mit festem Zünder, keine Gasrechnung.
- **Gleiche Ladungen, gleicher Betrag:** Gezündet wird nur aus der Ruhe, immer im selben Blick, mit denselben Zählern. Reihenfolge und Wartezeit ändern nichts.

**Werkzeuge.**

- **Stütze:** aufs Bauteil zielen, B stellt eine Säule bis zum nächsten Halt darunter. Eigener Werkstoff im Kern, Bruchgrenze wie Beton.
- **Seil mit Winde:** B hängt es an eine Wand. Es bricht nichts, es legt fest, wohin ein großes Stück kippt, wenn es seine Wand hält. Ohne Spannung, ohne Reißen.
- Level 13 „Das Hängedach“: Das Haus muss weg, das Vordach stehen bleiben. Ohne Stützen geht es mit unter.
- Level 14 „Der Pilz“: Der kopflastige Turm fiele auf Nachbarn. Das Seil zieht ihn ins freie Feld.
- Im freien Spiel gibt es das Seil in jedem Haus, Stützen nur in 13.
- Einen Schneidbrenner gibt es hier nicht.

**Speicher** (`haupt/ablauf.c`, ab `sichern`). Zwei Plätze im Wechsel, jeder mit Kennung, Zähler und Prüfsumme; die Summe wird zuletzt geschrieben. Fällt der Strom beim Speichern aus, gilt der andere Platz. Darin: Sterne und Punkte der 14 Level, Bestwerte der zwei Karten, Siege zu zweit, Optionen. Alte Stände mit 8 oder 12 Häusern werden übernommen, kaputte verworfen.

**Repariert unterwegs:** War der SA-1 genau zwischen Zeile 204 und 209 fertig, endete die Übertragung in Zeile 259. Das Bild kommt jetzt eins später (`haupt/bild.s`).

## Gemessen (Mesen, sofern nicht anders genannt)

| Was | Wert | Grenze |
|---|---|---|
| ROM | 3.985.937 Bytes belegt (95,0 %), 208.367 frei | 4.194.304 |
| Kacheln der neuen Szenen | höchstens 960 | 1.024 |
| Ende der Übertragung, 77 Läufe | spätestens Zeile 258 | 258 von 261 |
| Schwarze Bilder im Spiel | 0 | 0 |
| Verpasste Takte im Spiel | 1A 32, 3A 16, 5A 41, 8A 58, 13A 15, 14A 9 | |
| Kamera drehen | 5 Bilder | |
| Schadensmodus, Musterladungen | 175.000 € und 166.900 €, in bsnes und im Nachbau gleich | |
| Gleiche Ladungen in anderer Folge (Nachbau) | je Karte 60 von 60 gleich | |
| Zu zweit, Zufallsspieler (Nachbau) | wer beginnt, gewinnt 43 bis 51 %; kein erster Zug gewinnt | |

## Film

`fertig/snes-gross/film.mp4` (1.1.2027, 45 s) besteht aus neun Teilen, je einer mit `python3 fertig/snes-gross/emulator/film.py build/lauf-NAME/pad.txt VON BIS TEIL.mp4`, danach mit `ffmpeg -f concat -c copy` aneinandergehängt. Die Mitschriften entstehen mit `BL_RAM=AllZeros` durch `pruefung/partien.sh "11A 12A 13A 14A"`, `pruefung/arten.sh werk zweit2` und `BL_DIREKT=6 pruefung/reise.sh durchblick:NR=6:LADUNGEN=...`:

partie-12A 395 750 (Titel), partie-11A 2215 2400, r-durchblick 95 262 mit `DIREKT=6`, partie-13A 3200 3390, partie-14A 2940 3200, zweit2 1840 2260 und 2340 2440, werk 1060 1900 und 2290 2450. `zweit1` geht nicht: `film.py` bedient nur ein Pad.

## Offen und schwach

- Nur ein großer Körper bewegt sich zur Zeit, auch in der Kette. Mehr gibt der SA-1 hier nicht her.
- Das Seil zeigt keine Spannung und reißt nicht. Gezeichnet ist es als kurze Linie am Haken.
- Die Kirche: Lösung 11B schafft 74 %, die Fallen höchstens 46 %, das Ziel ist 59.
- Das Silo: Lösung 12B schafft 72 % bei Ziel 70. Das sieht knapp aus, ist aber fest: 60 gestörte Läufe im Nachbau (andere Streuung, Rechenbudget 80, 100 und 120 %) ergaben immer 72 %, mit 12A immer 81 %. Es steht dann nur noch der Sockel. Das Ziel bleibt.
- Billigere Wege zu drei Sternen als „sparsam“ (Nachbau, `billig.py`): 2 mit 12 statt 18, 3 mit 6 statt 9, 4 mit 12 statt 18, 6 mit 12 statt 18, 7 mit 6 statt 9, 10 mit 8 statt 10, 11 mit 6 statt 12. In 7 genügt fast jede Ladung. Die Punkte belohnen den billigeren Weg, die Grenzen sind unverändert.
- Schadensmodus: Das Wohnhaus trägt das höchste (Karte 1) oder zweithöchste Preisschild (Karte 2), verliert aber höchstens 12 von 72 Blöcken (Karte 1) und 18 von 60 (Karte 2). Ein bis zwei Autos traf keiner von 5.000 Zufallsplänen je Karte (Nachbau).
- In 14 nimmt ein zweites B das Seil wieder ab. Wer blind drückt, steht ohne Seil da.
- Die Zahl an der Ladung scheint in der Pause durch den Text.
- In 1, 5, 8, 9, 12 und 13 fand dieselbe Suche nichts Billigeres als „sparsam“, in 14 nur mit getroffenem Nachbarn (8 statt 9). Ausschließen kann sie es nicht.

## Wo was steht

| Datei | Inhalt |
|---|---|
| `level/ZUSATZ.md` | Bauteile der Szenen 13 bis 16, mit Dingen, Preisen, Marken, Lösungen |
| `spiel/spielarten.c` | SA-1: Schadensmodus, Zu zweit, Stütze, Seil |
| `haupt/neben.h` | Haupt-CPU: Abläufe und Anzeigen von Zu zweit und Schadensmodus |
| `werkzeug/stil/l13.py` bis `l16.py` | Aussehen der neuen Szenen; 16 benutzt die Kacheln von 15 |
| `pruefung/nachbau/` | Nachbau des SA-1-Teils auf dem Rechner |
| `pruefung/reise.sh`, `plaene/reise.lua`, `pruefung/reisen/` | Freies Spielen vom Titel aus nur mit dem Pad: `anfaenger`, `karte`, `zweit`, `falsch`, `preise`, `menues` |
| `pruefung/bogen.sh`, `gross_bild.sh` | Kontaktbogen und große Ansicht aus den Bildern eines Laufs |
| `pruefung/nachbau/billig.py` | sucht den billigsten Weg zu drei Sternen |
| `plaene/schaden.lua`, `zweit.lua`, `neben.lua`, `speicher.lua` | Pläne für das Pad |

