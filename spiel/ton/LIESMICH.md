# Ton und Musik

30 Geräusche, zwei Musikstücke und zwei kurze Schlussstücke. Alles ist gerechnet (`skript/`), kein Klang stammt aus fremden Aufnahmen. Auf SNES, PS1 und N64 gelten dieselben Nummern und Aufrufe (`ton.h`).

Geprüft sind Zahlen und Spektrogramme, zweimal und unabhängig voneinander. Zum Anhören liegen Aufnahmen aus den Emulatoren in `hoerprobe/`. Am nächsten am Spiel ist `<Konsole>_partie`: Planung, Countdown, Sprengung und ein Einsturz, den der echte Statikkern gerechnet hat.

## Tabelle

Vorrang 0 bis 15, höher gewinnt. „Stimmen“ ist die Höchstzahl gleichzeitig, danach ersetzt ein neuer Klang den ältesten gleichen. „Laut“ ist das Ziel in LUFS für die lautesten 100 ms bei `laut` = 127. „Klein“ ist der Verlust in dB auf einem kleinen Lautsprecher, angenommen als steiler Abfall unter 200 Hz.

Dateien: PS1 `ps1/vag/<Klang>.vag`, N64 `n64/dfs/ton/<Klang>.wav64`, SNES `snes/brr/<Klang>.brr`. Ist bei SNES etwas anderes genannt, wird der Klang dort aus dieser Probe abgeleitet.

| Nr | Ereignis | Klang | SNES-Probe | Vorrang | Stimmen | Laut | Klein |
|---|---|---|---|---|---|---|---|
| 1 | Hammer trifft Ziegel | `hammer_ziegel` (b) | eigene | 9 | 2 | −15 | −1,9 |
| 2 | Hammer trifft Holz | `hammer_holz` (b) | eigene | 9 | 2 | −15 | −2,2 |
| 3 | Hammer trifft Beton | `hammer_beton` (b) | eigene | 9 | 2 | −15 | −2,3 |
| 4 | Kanone feuert | `kanone` | eigene | 11 | 2 | −9 | −3,8 |
| 5 | Ladung angebracht | `ladung` | eigene | 7 | 1 | −19 | −0,2 |
| 6 | Countdown; letzter Ton 5 Stufen höher | `piep` | `_piep` | 10 | 1 | −17 | 0,0 |
| 7 | Ladung zündet, Kamera nah | `knall_nah` | eigene | 14 | 2 | −7 | −2,2 |
| 8 | große Sprengung, langer tiefer Nachhall | `knall_lang` | `knall_nah` + `staub` | 13 | 1 | −8 | −5,9 |
| 9 | Holz ab 75 % Last oder mit Haarriss | `knarren_1` (b) | eigene | 8 | 2 | −18 | −0,1 |
| 10 | Riss im Holz | `knarren_2` (b) | eigene | 10 | 2 | −14 | −0,3 |
| 11 | Holz kurz vor dem Bruch | `knarren_3` (b) | eigene | 12 | 1 | −10 | −1,0 |
| 12 | Stahl im Beton ab 75 % Last oder mit Haarriss | `aechzen_1` (b) | `aechzen_2` | 8 | 1 | −18 | −0,4 |
| 13 | Riss im Beton, Stahl dehnt sich | `aechzen_2` (b) | eigene | 10 | 1 | −14 | −1,0 |
| 14 | Stahl kurz vor dem Bruch | `aechzen_3` (b) | eigene | 12 | 1 | −10 | −0,6 |
| 15 | Mauer ab 75 % Last oder mit Haarriss | `knistern_1` (b) | eigene | 7 | 2 | −23 | 0,0 |
| 16 | Mauer: Riss | `knistern_2` (b) | eigene | 9 | 2 | −18 | −0,5 |
| 17 | Mauer kurz vor dem Bruch | `knistern_3` (b) | eigene | 11 | 1 | −14 | −1,3 |
| 18 | Ziegel bricht | `bruch_ziegel` (b) | eigene | 6 | 3 | −13 | −0,7 |
| 19 | Balken bricht | `bruch_holz` (b) | eigene | 6 | 2 | −13 | −1,2 |
| 20 | Beton bricht | `bruch_beton` (b) | eigene | 7 | 2 | −12 | −1,2 |
| 21 | Scheibe bricht | `bruch_glas` (b) | eigene | 6 | 2 | −15 | 0,0 |
| 22 | Stück bis 3 Blöcke schlägt auf | `aufprall_klein` (b) | `aufprall_mittel` | 3 | 3 | −17 | −1,5 |
| 23 | Stück bis 20 Blöcke schlägt auf | `aufprall_mittel` (b) | eigene | 7 | 2 | −12 | −4,0 |
| 24 | großes Stück schlägt auf | `aufprall_gross` | `aufprall_mittel` | 12 | 2 | −8 | −3,4 |
| 25 | Schutt rieselt nach | `rieseln` | eigene | 2 | 2 | −20 | 0,0 |
| 26 | Staubwolke steht, Schleife | `staub` | eigene | 4 | 1 | −18 | −2,4 |
| 27 | Feuer brennt, Schleife | `feuer` | eigene | 3 | 1 | −23 | −0,4 |
| 28 | Auswahl bewegt | `menue_wahl` | `takt` | 5 | 1 | −22 | 0,0 |
| 29 | bestätigt | `menue_ok` | `zupf` | 6 | 1 | −18 | 0,0 |
| 30 | Stern erhalten | `stern` | `glocke` | 8 | 2 | −16 | 0,0 |

(b) = auf dem N64 zwei Fassungen, die zufällig wechseln.

| Musik | Dauer | Stimmen | Schleife | `laut` |
|---|---|---|---|---|
| `titel` | 68,3 s | 6 | ja | 200 |
| `planung`, ruhig und angespannt | 70,4 s | 6 | ja | 200 |
| `gewonnen` | 3,7 s | 5 | nein | 200 |
| `verloren` | 4,8 s | 4 | nein | 200 |

Die Noten stehen in `skript/musik.py`. SNES und PS1 spielen denselben Bytestrom, das N64 bekommt XM. Instrumente: Bass, Fläche, Glocke, Zupfton, Blech, Amboss, Takt und Trommel.

## Einbauen

```c
ton_start();                                   /* einmal */
ton_takt();                                    /* je VBlank, 60 je Sekunde */
ton_spiele(TON_KNARREN_2, 127, 8, 0);          /* laut 0-127, Seite 0-15, Stufe -8 bis +7 Halbtöne */
ton_schleife(TON_STAUB, 100);                  /* 0 lässt ausklingen */
ton_musik(MUSIK_PLANUNG, 200);  ton_musik_aus(4);
```

`ton_regeln.h` macht aus den Ereignissen der Statik (`kern/include/statik.h`) Klänge und bremst sie, damit der Einsturz nicht zu Rauschen wird. Sprengung, Aufprall und Staub meldet das Spiel selbst. Reihenfolge je Tick:

```c
ton_sprengung(gross, seite);                   /* je Ladung einmal; gross = 1 mit langem Nachhall */
st_tick(ST_BUDGET);
while (st_ereignis(&e)) ton_ereignis(&e, seite);
ton_aufprall(bloecke, tempo, seite);           /* je gelandetem Stück */
ton_regeln_takt();                             /* immer zuletzt: hier erklingen die Vorboten */
ton_staubwolke(dichte);                        /* etwa alle 8 Bilder */
```

- Vorboten: Stufe 1 bei `ST_E_KNARREN` und Haarriss, Stufe 2 bei Riss, Stufe 3 kurz vor dem Bruch. Maß ist `st_riss`, nicht die Ausnutzung, denn die springt oft sofort über 100 %. Je Stoff und Tick erklingt nur der stärkste. In der Pause danach bricht nur ein noch stärkerer durch.
- Nach einer Sprengung (15 Ticks) und nach einem großen Aufprall (20 Ticks) spielen Vorboten, Brüche und andere Aufpralle leiser, sonst übersteuert es.

Regeln für das Spiel:

- Planungsmusik beim ersten Schuss mit `ton_musik_aus(4)` ausblenden. Die Vorboten Knarren, Ächzen und Knistern brauchen die Stille.
- Knalle nur über `ton_sprengung` starten. Zwei gleiche Knalle im selben Augenblick addieren sich genau und übersteuern.
- Der letzte Ton des Countdowns ist `piep` mit Stufe +5.

### SNES

- Dateien: `snes/ton.bin`, `ton_groesse.h`, `ton_snes.c`. `ton.bin` muss unter dem Namen `ton_daten` in einer einzigen 64-KB-Bank liegen.
- **Ladeplan: alles einmal nach dem Einschalten, danach wird nichts mehr nachgeladen.** Dauer 137 Bilder, rund 2,3 s (gemessen in bsnes). NMI währenddessen aus.
- `ton_verloren` zählt Befehle, für die kein Platz in der Schlange war.
- 8 Stimmen. Geräusche ab Vorrang 5 dürfen der Musik Stimmen wegnehmen.

| Tonspeicher | Bytes |
|---|---|
| Tonprogramm `treiber.spc` (Platz: 1.280) | 1.239 |
| Tabellen | 678 |
| Noten | 2.223 |
| Klänge, 30 Stücke | 56.250 |
| frei | 206 |
| Hallpuffer ab `$F000` | 4.096 |

Jeder neue Klang verdrängt also einen alten.

Befehle, falls das Spiel sie selbst schickt: `$2141` Befehl, `$2142` und `$2143` Werte, dann `$2140` um eins erhöhen und warten, bis der Wert zurückkommt.

| Befehl | Bedeutung |
|---|---|
| `$01`–`$1E` | Geräusch; Wert 1 laut, Wert 2 = (Stufe + 8) × 16 + Seite |
| `$40` | alle Geräusche aus |
| `$41`, `$42` | Schleife aus, Schleife an oder nachstellen; Wert 1 Nummer, Wert 2 laut |
| `$80`–`$83` | Musik; Wert 1 laut |
| `$90`, `$91` | Musik aus, Musik ausblenden mit Schritt in Wert 1 |

### PS1

- Dateien: `ps1/ton_ps1.c`, `ton_tab.h`, `ton.vb` (im Hauptspeicher als `ton_vb`, nach `ton_start` frei).
- 293.760 B Klänge, Ende bei `0x48B90` von `0x80000`, Hall 16 KB ab `0x7C000`. Der Plan hatte 180 KB angenommen, Platz ist trotzdem genug.
- 6 Stimmen Musik, 18 Geräusche. `ton_start` rund 0,2 s, `ton_takt` höchstens rund 3.100 Takte (gemessen in PCSX-Redux).

### N64

- Dateien: `n64/ton_n64.c`, `ton_tab.h`, Ordner `n64/dfs/ton` ins ROM-Dateisystem. Das Makefile braucht `LIBDRAGON_PREVIEW = 2`.
- 510.535 B im ROM, davon Musik 69.574 B. Im RAM rund 261 KB.
- 22.050 Hz, 6 Kanäle Musik, 12 Geräusche. Kein Hall im Mixer, er ist in die Klänge eingerechnet.
- Rechenzeit in ares: `ton_takt` im Einsturz im Mittel 1,1 ms und höchstens 6,2 ms, die RSP ist mit 1,7 % belegt. Bei Musik sind es im Mittel 0,6 bis 0,8 ms und 3,7 %.

## Prüfung

Gemessen mit `skript/pruefen.py` an den Klängen und mit `skript/aufnahme.py` an Aufnahmen aus bsnes, PCSX-Redux und ares. Alle Zahlen: `pruefung/`, alle Spektrogramme: `bilder/`.

| Aufnahme | SNES | PS1 | N64 |
|---|---|---|---|
| Geräusche, Abstand zum Ziel in dB | −2,2 bis −0,9 | −2,4 bis −1,5 | −2,6 bis −2,4 |
| Partie mit Statikkern, Lautheit in LUFS | −18,8 | −18,4 | −18,7 |
| Partie, Werte am Anschlag | 3 | 0 | 0 |
| Einsturz von Hand, ohne Regeln, in LUFS | −16,9 | −16,7 | −16,8 |
| Einsturz von Hand, Werte am Anschlag | 12 | 2 | 2 |
| Titelmusik in LUFS | −17,0 | −16,0 | −17,1 |
| Planung in LUFS | −22,7 | −22,2 | −21,7 |
| Schlussstücke in LUFS | −19,4 | −19,0 | −20,2 |

Alle anderen Aufnahmen haben 0 Werte am Anschlag.

- Die Geräusche liegen absichtlich unter dem Ziel (SNES 1,4 dB, PS1 2,2 dB, N64 2,5 dB), damit der Einsturz Luft hat.
- Kein einzelner Klang übersteuert. Keiner knackt am Anfang oder Ende: Einzelklänge laufen auf null aus, die Schleifen `staub` und `feuer` werden ein- und ausgeblendet. Der Sprung an ihrer Naht ist kleiner als die üblichen Sprünge im Klang.
- Umwandlung: BRR und PS1-ADPCM ergeben mit einem unabhängig geschriebenen Decoder bitgenau dieselben Werte wie `wandler.c`. Die N64-Klänge wurden mit der Ausgabe `-d` von audioconv64 verglichen. Störabstand 20 bis 38 dB (SNES), 20 bis 44 dB (PS1), 20 bis 41 dB (N64); am schlechtesten sind die hellen, rauschigen Klänge wie Glas und Knistern. Alle Schleifen auf SNES und PS1 laufen beim zweiten Durchgang bitgenau gleich.
- Musik: Gehaltene Töne liegen im Median höchstens 2 Cent neben der Note, die Einsätze sitzen im Raster. Ein Durchlauf dauert je nach Konsole bis zu 0,4 % kürzer oder länger, weil die Uhren verschieden sind.
- Vorboten: Von Stufe zu Stufe 3,3 bis 5,0 dB lauter, länger und tiefer im Klang (Knarren N64: 0,9 / 1,1 / 1,7 s, Schwerpunkt 435 / 393 / 340 Hz).
- Bass: `knall_lang` verliert auf kleinen Lautsprechern am meisten (5,9 dB), danach `aufprall_mittel` (4,0 dB) und `kanone` (3,8 dB). Alle anderen verlieren weniger. Auf dem SNES klingt `aufprall_gross` anders zusammengesetzt und verliert dort 5,1 dB, `knall_lang` nur 3,5 dB.
- Auf dem SNES stehen `hammer_ziegel` und `rieseln` auf voller Lautstärke und liegen je 0,6 bis 0,7 dB unter dem gewollten Pegel. Lauter geht nur mit einer anderen Probe.
- Zweite Meinung PS1: swanstation misst alle 30 Klänge gleich laut wie PCSX-Redux, mednafen alle um 2,5 dB leiser. Kein Klang weicht einzeln ab.

Berechnet: Speicher und Lautstärken in den Tabellen. Angenommen: 200 Hz als Grenze kleiner Lautsprecher, Pegelziele und Vorrang.

Nicht geprüft:

- echte Konsolen
- SNES im SA-1-Betrieb und in Mesen (die Hörprobe ist ein HiROM ohne SA-1)
- `ton_regeln.h` auf einer Konsole: Es läuft mit dem Kern auf dem Mac und lässt sich für SNES und PS1 übersetzen. Der Kern war dabei noch in Arbeit
- ob starke Vorboten ermüden: Ein langsamer Einsturz wiederholt Stufe 3 bis zu 15 s lang

## Neu bauen

`./bauen.sh` rechnet alles neu (rund 1 min), `./bauen.sh aufnahme` nimmt danach auch auf allen drei Emulatoren auf (zusammen rund 12 min, stumm). Nötig sind `uv`, `cc`, die Ketten in `ketten/`, Docker mit `bruchlast-n64:1` und `ffmpeg`.

| Datei | Inhalt |
|---|---|
| `skript/satz.py` | Tabelle oben: Vorrang, Stimmen, Pegel |
| `skript/klaenge.py`, `musik.py` | Klänge, Instrumente, Noten |
| `skript/snes.py`, `ps1.py`, `n64.py` | Umwandlung je Konsole |
| `skript/wandler.c` | BRR- und PS1-Packer |
| `snes/treiber.spc` | Tonprogramm des SNES |
| `probe/plan.h` | Ablauf der Hörproben |
| `probe/partie.sh`, `partie.c` | rechnet die kurze Partie mit dem Statikkern neu, Ergebnis `partie.h` |
| `master/` | Klänge in 44,1 kHz vor der Umwandlung |

Von Hand nicht ändern: `ton.h`, alle `ton_tab.h`, `ton_adr.inc`, `ton_groesse.h`.

## Fallen

- **Calypsi 5.19 übersetzt `a % b == 0` mit `--target=snes` falsch**, der Rest wird nicht geprüft. Umweg: Rest erst in eine `volatile`-Variable legen, siehe `teilt()` in `probe/plan.h`. Das betrifft auch Spielcode.
- `spu_laden` aus `konsolen/ps1/kette` hat die große Klangbank in PCSX-Redux durcheinandergebracht. In mednafen und swanstation war es mit `knall_nah` als Stichprobe unauffällig. `ton_ps1.c` lädt die Bank deshalb mit eigenem DMA.
- Eine Schleife, die gerade ausklingt, muss wiederkommen können. Auf dem SNES hebt `$42` sie über GAIN wieder an, auf PS1 und N64 übernimmt eine neue Stimme.
- SNES: Das Tonprogramm liest Anschluss 0 zweimal. Auf echter Hardware kann mitten im Schreiben ein Mischwert erscheinen, und der löste einen Klang doppelt aus (nach Dokumentation, hier nicht nachgestellt).
- PS1: Wird der Hall eingeschaltet, bevor er am neuen Ort liest, knackt es. `hall_start` wartet deshalb zweimal zwei Bilder.
- PS1: PCSX-Redux spielt nach einem Endblock ohne Schleife weiter. Jeder Einzelklang endet deshalb mit einem stummen Block in Schleife.
- N64: `mixer_ch_set_vol` zieht die Lautstärke über 128 Werte nach und verdirbt kurze Anschläge. `ton_n64.c` setzt sie mit Dauer 0.
