# Total Kaputt auf der PS1: die große Fassung (liegt in `fertig/ps1-gross`)

Der Spieler sieht überall **TOTAL KAPUTT**. Innen heißt das Projekt weiter Bruchlast: Ordner, C-Namen, Bauziel `build/bruchlast.exe` und die Kennung des Spielstands `BESLES-00000BRUCHLA`, damit alte Stände gelten.

Zwölf Level mit eigenem Aussehen, dazu drei neue Spielarten: **Schaden**, **Zu zweit** und **Begehen**. Jeder Einsturz kommt aus dem Statikkern, keiner ist vorgegeben.

**Alle Zahlen stammen aus dem Emulator PCSX-Redux oder vom Mac-Modell, nicht von echter Hardware.** Takte dort auf etwa 5 % genau, halbdurchsichtige GPU-Flächen auf etwa 15 %.

    make -C konsolen/ps1/gross                   # build/bruchlast.exe
    ./uebergeben.sh                              # nur Mac: Bau nach fertig/ps1-gross legen, dann Selbsttest

| Prüfung (alle stumm, ohne Fenster) | Was |
|---|---|
| `python3 test/siege.py A 1 2 12` | Level vom Titel aus nur mit Tasten gewinnen; B = zweiter Weg |
| `python3 test/momente.py A 6` | ein Weg, der nur aus Ladungen besteht, in allen 24 Zündmomenten: Bleibt der Nachbar immer heil? `SEK=26` für Häuser, die lange knarren |
| `python3 test/schaden.py 1 12/3/3/2,9/7/5/3` | Plan auf Karte 0 (Marktplatz) oder 1 (Hafen) legen und zünden; das Geld muss auf den Euro dem Mac gleichen. `--nochmal`, `--dreh`, `--streu 3` |
| `python3 test/zuzweit.py 1 --partie` | drei Runden zu zweit; `--not` = niemand zieht |
| `test/rundgang.sh` | alle drei Häuser zu Fuß gewinnen, verlangt je drei Sterne |
| `python3 test/sprache.py` | die Sprachfrage: beide Sprachen wählen, neu starten, in den Optionen umstellen, ohne Karte, alte und beschädigte Stände, Name auf der Karte |
| `BL_SPRACHE=1` vor einem der Tests | derselbe Ablauf auf Englisch |
| `BL_FRAGE=1 python3 test/spielrunde.py test/englisch.txt` | Rundgang durch alle Bilder auf Englisch, zum Ansehen |
| `python3 test/spielstand.py KARTE.mcd` | alte Spielstände (Fassung 1, 2, 3) und eine beschädigte Karte |
| `python3 test/ablauf.py`, `pruefen.py --rechnen`, `affe.py`, `affe_menue.py` | Rahmen, Einzelfälle mit nachgerechnetem Kern, Zufallsspiel |
| `mac/mac.sh gleich 0 300 1`, `mac/reihe.sh 0 4000` | nur Mac: gleiche Ladungen = gleiches Geld; Suche über zufällige Pläne und jede Einzelladung |
| `mac/gleich.sh 1 12/3/3/2` | vergleicht alle Kernaufrufe von Spiel und Mac und nennt den ersten Unterschied |
| `python3 test/spieler.py NAME "START:3 w140 KREUZ:3 [30*10]"` | feste Tastenfolge vom Titel an, mit Bilderbogen; `--stapel` misst die Stapeltiefe. Die Folgen der drei Spielertypen stehen in `test/spieler.txt`, `test/spielrunde.py` spielt sie alle |
| `python3 test/klug.py zw 4 5/1/3`, `eine 6 8/2/3` | reicht ein einziger Zug oder eine einzige Ladung zum Sieg? |
| `python3 test/schuttkarte.py 12 A 0 1 2` | wo der Schutt liegt, drinnen und draußen |
| `python3 test/knarrt.py build/test/NAME` | Kosten der letzten 600 Bilder beim Begehen |
| `python3 test/stoppen.py 8B` | wohin die Zeit im teuersten Bild geht |
| `test/trailer.py`, `test/modusbilder.py` | Film und Bilder aus den Abläufen in `build/test` |

## Tasten

Spielen: Steuerkreuz oder linker Stick zielt. Kreuz: tun (Hammer schlägt beim Loslassen, halten = stark). Kreis 0,3 s halten: zünden. Quadrat: Werkzeug. Dreieck: Zündstufe. R1: Lastansicht. L1/L2: drehen, R2 + Steuerkreuz: neigen und Abstand. Select: Zug zurück. Start: Pause, 0,5 s halten = nochmal. Die neuen Spielarten stehen in ihrem Abschnitt, in der Pause und in `fertig/ps1-gross/spielen.sh --hilfe`.

## Sprachfrage und Name

- **Erster Start:** Ohne gültigen Spielstand fragt das Spiel vor dem Titel DEUTSCH / ENGLISH (`Z_FRAGE` in `ablauf.c`, `frage` in `bild.c`). Steuerkreuz wählt, Kreuz oder Start bestätigt, gesichert wird sofort. Jeder gültige Stand, auch Fassung 1 und 2, gilt als beantwortet. Ohne Memory Card kommt die Frage bei jedem Start. Wird die Karte erst während der Frage gesteckt, bleiben ihre Sterne erhalten. Ein „Punkte löschen“ gibt es auf der PS1 nicht.
- **Tests:** Alle starten über `test/lauf.py`. Es setzt `pruef_ohne_frage` im Speicher des unveränderten Programms, der Titel kommt dann sofort, und alle Tastenfolgen passen. `BL_FRAGE=1` lässt die Frage stehen.
- **Lage im Speicher:** Der Befehlscache hat 4 KB. Verrutschen die Module gegeneinander, kostet das beim Begehen bis zu 7 %: Mit der Sprachfrage stieg das Kontor von 98 auf 105 % und verpasste Bilder [gemessen]. Darum setzt `platte/ps1.ld` die gewachsenen Module auf ihre früheren Plätze, Seltenes (`KALT` in `welt.h`) liegt ganz hinten, und der Text der Frage steht außerhalb der Tabelle `TEXTE`. Jetzt wieder 98 % und kein verpasstes Bild. Wer den Code ändert, misst danach `test/rundgang.sh 16` und `test/affe_menue.py 3 1`.
- **Schriftzug:** zwei Zeilen, `schriftzug()` in `anzeige.py`. TOTAL steht noch, durch KAPUTT läuft der Riss.
- **Name sonst:** `titel.name` wird in `anzeige.py` überschrieben. Auf der Memory Card steht er in Shift-JIS (`karte.c`); ein alter Stand bekommt ihn beim nächsten Sichern. Die CD heißt `TOTAL_KAPUTT`, ihr Programm `TOTALKAP.EXE` (`platte/cd.py` ruft die gemeinsame Datei und tauscht nur den Namen).

## Schaden

Drei Ladungen, eine Zündung, kein Verlieren. Preisschilder zeigen, was zu holen ist; während des Laufs zählen Geld und Kette, eine Regiekamera folgt dem teuersten Ereignis. Danach kommt die Rechnung mit Ursachen und drei Marken. Kreuz legt oder nimmt eine Ladung, Dreieck stellt die Zündstufe, Quadrat zeigt die Rückseite, Kreis zündet. Select ist sofort „nochmal“, die Ladungen liegen schon. Der Bestwert liegt auf der Memory Card.

**Gleiche Ladungen, gleiches Geld:** Im Lauf gilt ein fester Takt (`TAKT = bild_nr - takt_ab`) mit festem Rechenbudget. Gemessene Zeit ändert nur das Bild, nie Statik, Physik oder Geld. Sechs Pläne, zum Teil mit gedrehter Kamera, zufälligen Pausen und Wiederholung, ergeben im Spiel auf den Euro dasselbe wie auf dem Mac [gemessen].

| Karte | Marken | beste einzelne Ladung, jede Zelle und jede Stufe [gerechnet] | drei Marken, zum Beispiel |
|---|---|---|---|
| 13 Marktplatz | 300.000 / 800.000 / 1.400.000 € | 1.130.400 € (11/2/6, Stufe 3): zwei Marken | 13/1/3 Stufe 1 + 11/0/6 Stufe 3: 1.698.600 € |
| 14 Hafen | 300.000 / 900.000 / 1.500.000 € | 1.330.200 € (9/5/6, Stufe 2): zwei Marken | 12/3/3 Stufe 2 + 9/7/5 Stufe 3: 1.627.200 € |

Von 4.000 zufälligen Plänen schaffen 31 (Markt) und 21 (Hafen) drei Marken, alle mit mindestens zwei Ladungen [gerechnet, `mac/reihe.sh`].

## Zu zweit

Abwechselnd genau eine Handlung, Passen gibt es nicht. Wer das Haus umwirft, **gewinnt** die Runde; zwei gewonnene Runden gewinnen die Partie. Nach 30 s ohne Zug schlägt der Hammer selbst zu. Level 1, 2 und 4. Ein Pad weitergeben oder zwei Pads.

## Begehen

Kiosk (15), Kontor (16) und Aussichtsturm (17). Hoch/runter geht, links/rechts dreht, L1/L2 seitwärts, R2 + Steuerkreuz Blick. Kreuz bringt eine Ladung an, Quadrat wechselt zum Hammer, Kreis halten zündet die Lunte. Dann hinaus und hinter die Sandsäcke. Sterne: gefallen, in Deckung, sparsam. Knarrt das Haus über einem, ist das die Warnung; wer bleibt oder getroffen wird, ist verschüttet.

Gegen verzerrte Texturen und aufgerissene Wände: Nahe Flächen werden je nach Tiefe in 2, 4 oder 8 Streifen geteilt (`teilen` in `innen.c`), die Figur hält Abstand zu Wänden, Flächen hinter dem Auge fallen ganz weg. Lampen und Möbel sind nur Bild, die Statik kennt sie nicht. Außenaufnahmen zeigen Kiosk und Kontor aufgeschnitten.

Erprobte Wege: 15 A, 16 (10/1/7 und 5/1/7), 17 A, siehe `test/rundgang.sh`. Alle Lösungen stehen in `level/zusatz.txt`.

## Ablauf eines Einsturzes

1. **Vorboten:** Wo der Kern Überlast meldet, hängt das Haus durch und zittert, Fugen rieseln, es knarrt.
2. **Kurzer Halt:** Das Stück ist ab und hängt noch, während sein Bild umgebaut wird. Es ächzt und bebt.
3. **Fall:** Zeitlupe und Regiekamera, sobald es wirklich fällt. Die Vorboten schweigen.
4. **Aufschlag:** Beim ersten schweren Stoß endet die Zeitlupe. Druckwelle, Staubwalze am Boden, Stoß im Bild, tiefer langer Knall.
5. **Ausklang:** Dunst, einzelne nachrieselnde Brocken, Stille.

Alles davon wird vom Kern und von der Körperphysik ausgelöst. Keine Stelle kennt das Level.

## Module

Die wichtigsten Dateien:

| Datei | Aufgabe |
|---|---|
| `modi.h` | gemeinsame Schalter der Spielarten |
| `schaden.c`, `schaden_spiel.c`, `schaden_karten.c` | Geld, Kette und Explosionen; Planung, Regie, Rechnung; Preise der beiden Karten |
| `zuzweit_spiel.c` | Züge, Runden, Sieger |
| `innen.c` | Figur, Lunte, Deckung, Möbel, Lampen, Flächenteilung |
| `gitter.c` | Lampenlicht, Haus von innen, Schnittansicht; **Fehler behoben:** die Luftsuche lief unter dem Boden aus dem Gitter und überschrieb fremden Speicher |
| `bruecke.c`, `spiel.c` | fester Takt; kleinere Portionen beim Umbau sehr großer Stücke (vorher 102 % CPU in Level 8 B) |
| `umgebung.c` | kein Regen im Haus; Zeichenversatz mit 11 Bit (Flackern beim Wackeln) |
| `karte.c` | Spielstand Fassung 3; Fassung 1 und 2 werden übernommen, eine beschädigte Karte beginnt leer |
| `level/bauen.py`, `level/zusatz.txt` | Level 1 bis 12 aus `kern2` und `erweiterung`, 13 bis 17 aus `zusatz.txt` |
| `mac/` | Rechenteil des Spiels auf dem Mac, gleiche Quellen |

## Abweichungen

1. **Kernraster 24 statt 16 breit**, damit der Nachbar mitrechnet. Der Vertrag (`docs/VERTRAG.md`) nennt 16.
2. **Trefferschwelle der Körper 2 g statt 7 g je Kontakt** (eine Zeile in `fremd/koerper.c`).
3. **Kippende Stücke bis 450 Blöcke behalten ihre Füße**, schwerere zerdrücken sie wie im Original (`UE_KIPP_MAX`, gesetzt [A]). `-DUE_WIE_ORIGINAL` schaltet ab.
4. **Der Kern wartet, bis ein gelöstes Stück fällt.** Der Umbau seines Bildes dauert 4 bis 23 Bilder, so lange hängt es. Lief der Kern weiter, endete derselbe Eingriff verschieden: Level 7, Weg A, 10 Läufe: 36 bis 96 %, jetzt 87 bis 89 %.
5. **Zeitlupe:** Die Physik rechnet jedes zweite Bild einen ganzen Schritt, dazwischen steht die Mitte zweier Lagen. Halbe Schritte ließen Stücke zu früh einschlafen.
6. **Schutthaufen wachsen verzögert** (nur in `fremd/koerper.c`): Sind alle Plätze für fliegende Blöcke belegt, kommen höchstens 12 Blöcke je Tick auf den Haufen, gerechnet bis 0,4 s später. Vorher kostete das bis zu 30 % eines Bildes auf einen Schlag.
7. **Im Gedränge (über 6 bewegte Stücke)** rechnet der Kern ein Viertel statt ein Drittel je Bild. Meldet die Physik einen teuren Tick (nach Zahl der Kontakte, nicht nach Zeit), setzt er höchstens zwei Bilder aus. Ein Bruch wird in einem eigenen Tick vollzogen, also 1/30 s später als im Original (`fremd/koerper.c`).
8. **Wird die Zeit knapp (`knapp`), fällt nur Zierrat weg:** Bewehrung an Stücken, ein Teil des Staubs, Neuberechnung ruhender Trümmer für ein Bild. Gemessene Zeit entscheidet nie über den Einsturz.
9. **Gewertet wird**, wenn das Ziel erreicht ist und 1,7 s nichts mehr fällt, auch wenn es im Schutt noch knackt. Rutscht Schutt nicht aus, gibt es eine Höchstzeit (siehe 12).
10. Hinweise verschwinden, sobald man die Taste einmal benutzt hat. Sieben Texte gibt es nur hier, sie stehen in `anzeige.py` (loses Haus, Neigen, nichts zurückzunehmen, Memory Card).
11. **Werkzeuge treffen auch gelöste Stücke** (`koerper_ps1.c`): Ein Haus kann abgerissen sein und trotzdem auf seinen Füßen stehen. Hammer, Kanone und Ladung richten dort denselben Schaden an wie im Kern (gleiche Bruchenergie, gleicher Abfall mit der Entfernung). Danach rechnet `uebergabe_ps1.c` neu, ob die übrigen Füße tragen; angeschlagene tragen weniger. In der Lastansicht ist die Farbe solcher Stücke nur ein Hinweis (unten rot, oben gelb), keine Rechnung.
12. **Gefallen zählt erst, was liegt**, und die Anzeige läuft nie rückwärts. Bewegt sich noch ein Stück, wartet die Wertung bis zu 30 s, sonst höchstens 10 s über dem Ziel. Fällt nach der Wertung noch etwas, gilt der neue Stand.
13. **Ein frisches Stück wird schon vermessen, während sein Bild umgebaut wird** (`fremd/koerper.c`). Die Portionen des Umbaus sind größer, solange wenig fällt.
14. **Absperrband (dritter Stern):** Es läuft genau um die Fläche, in der Schutt liegen darf (`lv_baustelle`, Haus und Sandbett). Der dritte Stern verlangt: Nachbar heil und höchstens 40 % des Schutts draußen. Reißt das Band im Bild, ist der Stern sicher weg. Während des Falls reißt es erst, wenn viermal hintereinander mehr als 40 % der größeren Menge aus Schutt und ganzem Haus draußen liegen; am Ende gilt die genaue Regel. Schutt darf das Band verdecken, ohne dass es reißt.
15. **Ein aussichtsloser Versuch endet:** Wirkt nach dem Zünden oder dem ersten Bruch 20 s lang nichts mehr, drückt niemand eine Taste und fehlt das Ziel, kommt das Ergebnis, auch wenn noch Werkzeug da ist. Kreis heißt dort „Weiterspielen“ und macht am selben Haus weiter.
16. **Baulisten:** Level 6 hat wie auf dem N64 zwei Betonecken im Erdgeschoss, damit eine Ladung vorn in der Mitte nicht reicht. Level 1 hat Fenster und eine Ziegelreihe, damit der Holzkasten beim Aufschlag bricht. Quelle: `kern2/level/LISTEN.md`.
    Die Mauer hinter Haus 6 ist hier nur einen Block dick (`level/bauen.py`), so bleiben drei statt zwei Blöcke Luft. Mit der alten streifte in einem von 24 Zündmomenten ein Brocken ihre Oberkante und kostete den dritten Stern. Eine Lage niedriger, kürzer oder nur vier hoch verschob den Treffer bloß auf einen anderen Moment.
17. **Level 9:** Weg A und B haben hier andere Ladungsorte als in `kern2` (2/8/4 und 23/8/4), weil die Brücke am Rechenbudget hängt und die alten Wege im Spiel nicht sicher gewinnen. Je 48 von 48 auf dem Mac, beide im Spiel mit drei Sternen. Das Sandbett reicht hier vier Blöcke nach vorn und einen nach hinten, weil die Mitte der Brücke nach vorn fällt: höchstens 32 statt 44 % Schutt draußen.
    **Level 10:** Ziel 70 statt 75 % (ein Zündmoment kam nur auf 72), und der linke Nachbar ist schmaler und beginnt zwei Blöcke weiter hinten. Nur schmaler reichte nicht, ein Brocken traf weiter seine Ecke.
18. **Begehen rechnet den Kern mit halbem Budget,** weil nahe Wände teuer sind. Kostet das Bild gerade zu viel, wartet die Portion bis zu fünf Bilder, und bis zu zwölf, wenn sonst sicher ein Bild fehlt. Sie wird nur verschoben, nie geändert. Es knarrt dort länger, bis etwas fällt.
19. Stücke über 300 Blöcke hängen höchstens zwei Bilder länger, bevor sie fallen (nicht im Schadensmodus).
20. **Begehen mit leerem Werkzeug:** Ruht das Haus 1,5 s oder knarrt es noch 20 s weiter, wechselt der Blick nach draußen, und es gibt ein Ergebnis. Wer dann noch im fallenden Haus steht, ist verschüttet.
21. **Ein Maß für den Schutt (dritter Stern):** Ein ganzer Block in einem liegenden Brocken zählt so viel wie ein zerbröselter (`FUELLT` in `bruecke.c`, gleich `HOCH` in `koerper.c`). Vorher zählte er 16 statt 2 bis 11. Die Marke bleibt 40 %.

## Gemessen (Emulator, 1.1.2027, Endstand mit Name und Sprachfrage)

Endstand `435bc2d0994a3c076906dce21c5a9a230d2e9b33`, aus leerem Ordner gebaut. Budget: 1.128.960 Takte je Bild bei 30 Bildern/s. Prozente sind die teuersten Einzelbilder.

| Prüfung | Ergebnis |
|---|---|
| Level 1 bis 12, Weg A und B, mit Tasten vom Titel | **24 von 24 mit drei Sternen**; kein Bild verpasst |
| Alle 24 Zündmomente (`momente.py`): 3 A, 4 A, 6 A und B, 7 A, 9 A und B, 10 A und B, 11 A und B, 12 A | überall 24 von 24 mit heilem Nachbarn, Ziel und Band; vor der Änderung 6 A 23, 9 A 23, 10 A 22 |
| Level 12 A, neun Läufe mit gestreuten Pausen | neunmal drei Sterne, 7 bis 31 % Schutt draußen (Marke 40 %) |
| Schaden, 3 Pläne auf Markt und Hafen | Geld im Spiel = Mac, auf den Euro. Hafen ohne verpasstes Bild; Markt 10/1/3 und 13/1/3: **ein Bild verpasst, Spitze 103 %** (vorher zwei, 106 %) |
| Schaden, Mac-Modell | je Karte 40 zufällige Pläne doppelt gespielt: 0 verschieden |
| Zu zweit, ganze Partie und „niemand zieht“ | bestanden; CPU bis 79 %, kein Bild verpasst |
| Begehen, alle drei Häuser mit Tasten | je drei Sterne, kein Bild verpasst (Kontor vorher 11, Spitze jetzt 98 %) |
| Begehen, Knarren mit der Figur im Haus (Kiosk, Kontor, leeres Werkzeug) | je 600 Bilder, 0 verpasst |
| Zufallstasten ab Titel (`affe_menue.py 1 18`) | 18 von 18 gut, kein Hänger, kein Bild verpasst |
| Zufallsspiel im freien Spiel (`affe.py 1 4 0`) | vier von vier gut |
| `ablauf.py`, Spielstände Fassung 1, 2, 3 und beschädigt | sechs von sechs, vier von vier |
| Sprachfrage (`sprache.py`) | 15 von 15 Läufen gut |
| Alle Bilder auf Englisch angesehen | nichts abgeschnitten, nichts überlappt, nichts mehr deutsch außer den Ladenschildern |
| `pruefen.py --rechnen` | **8 von 10.** Alle nachgerechneten Kernaufrufe gleich. `kipp_rechts`: Das Skript trifft nur 4 von 8 Zielen. `ganz`: erwartet unter 20 % gefallen, das ganze Haus sackt aber eine Lage tief, und das zählt nach Regel 12 als gefallen. |

ROM 1,58 MB. Vom Scratchpad-Stapel des Kerns sind 872 von 990 Byte belegt. **Arbeitsspeicher:** Hinter dem Programm liegen 16,8 KB bis zum oberen Ende des Stapels (vor Name und Sprachfrage 18,1 KB, sie kosten 1.400 Byte). Der Stapel braucht höchstens 1,7 KB (gemessen in Level 8, Schaden, Zu zweit und Begehen). 16 KB davon hält der Linker frei; neuer Code darf nur noch 1.040 Byte wachsen.

## Offen

- **Keine Hardware.** Alles lief nur im Emulator.
- **Zündmomente:** Wege mit Hammer oder Kanone sind nicht in allen Momenten geprüft.
- **Kontor:** Das Knarren dauert nach dem Knall rund 24 statt 15 s, weil der Kern auf teure Bilder Rücksicht nimmt.
- **Schaden:** Teilt sich ein großes Stück, können ein bis zwei Bilder fehlen (Plan oben). Nicht geändert, weil jede Verschiebung dort das Geld ändert.
- **Zweites Pad:** Die Partie ist mit Pad 1 für beide Spieler geprüft, ein echtes zweites Pad nicht.
- Rütteln und Stick sind nicht geprüft.
- Level 6 lässt sich weiter mit einer einzigen Ladung gewinnen.
- Memory Card nur in Schacht 1, nur im Emulator geprüft. Es läuft immer mit 60 Hz (NTSC).

Bilder und Film (57 s, alle Spielarten) liegen in `fertig/ps1-gross/bilder`. Die Bilder `02` bis `17` sind von vor der Umbenennung. Den Film (1.1.2027) macht `test/trailer.py` aus den Abläufen in `build/test`, die `siege.py A 11`, `zuzweit.py 1`, `rundgang.sh 17` und `schaden.py 1 9/1/4/3,10/3/6/2` dort ablegen:

    T=build/test; python3 test/trailer.py ZIEL.mp4 $T/sieg11A.json:150:590 $T/sieg11A.json:1660:2140 $T/zuzweit1.json:2790:3330 $T/weg17.json:1440:1680 $T/weg17.json:2360:2880 $T/weg17.json:3070:3190 $T/schaden1_9-1-4-3_10-3-6-2.json:1200:1900 $T/schaden1_9-1-4-3_10-3-6-2.json:3180:3360 $T/schaden1_9-1-4-3_10-3-6-2.json:3800:3980
