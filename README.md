# Total Kaputt

**Bring leere Häuser mit möglichst wenig Mitteln zum Einsturz.** Ein Abrissspiel für N64, PS1 und SNES. Jedes Haus hat eine echte Statik: Das Spiel rechnet aus, welche Wand wie viel trägt. Nimmst du die richtige weg, knarrt es, und der Rest kippt von selbst. Kein Einsturz ist vorgegeben.

<p align="center"><img src="docs/readme/n64-hotel.gif" width="640" alt="N64: Ein Strandhotel kippt nach der Sprengung zur Seite und zerbricht"></p>

## Filme

| N64 | PS1 | SNES |
|:---:|:---:|:---:|
| <img src="docs/readme/n64-hafen.gif" width="270" alt="N64: Kettenreaktion im Hafen"> | <img src="docs/readme/ps1-zu-zweit.gif" width="270" alt="PS1: Ein Strandhaus fällt im Spiel zu zweit"> | <img src="docs/readme/snes-zu-zweit.gif" width="270" alt="SNES: Ein Haus sackt im Spiel zu zweit zusammen"> |
| [**Ganzer Film**](fertig/n64-gross/bilder/total-kaputt-64.mp4) (66 s, mit Ton) | [**Ganzer Film**](fertig/ps1-gross/bilder/film.mp4) (57 s, mit Ton) | [**Ganzer Film**](fertig/snes-gross/film.mp4) (45 s, mit Ton) |

Spielt GitHub einen Film nicht ab, hilft dort der Knopf zum Herunterladen.

## So geht's

1. **Ansehen, was trägt.** Die Lastansicht färbt das Haus ein: Grün trägt wenig, Gelb viel, Rot bricht gleich.
2. **Hammer, Kanone und Sprengladungen einsetzen.** Alles kostet, also so wenig wie möglich. In einigen Häusern kommen auf N64 und SNES Stützen und ein Seil dazu, auf dem N64 auch Schneidbrenner und Abrissbirne.
3. **Zünden und zuschauen.** Drei Sterne gibt es, wenn genug gefallen ist, du sparsam warst und der Nachbar heil bleibt.

| | | |
|:---:|:---:|:---:|
| <img src="fertig/n64-gross/bilder/07-lastansicht-stahl.png" width="270" alt="Lastansicht eines Stahlgerüsts"> | <img src="fertig/n64-gross/bilder/05-auftrag9-bruecke.png" width="270" alt="Eine Brücke bricht in der Mitte"> | <img src="fertig/n64-gross/bilder/19-ergebnis.png" width="270" alt="Ergebnis mit drei Sternen"> |
| Lastansicht (hier auf Englisch) | Die Brücke gibt nach | Drei Sterne |

## Spielarten

| | N64 | PS1 | SNES |
|---|:---:|:---:|:---:|
| **Aufträge:** Häuser mit Ziel und drei Sternen | 17 | 12 | 14 |
| **Schadensmodus:** drei Ladungen, eine Zündung, möglichst teure Kettenreaktion | 2 Karten | 2 Karten | 2 Karten |
| **Zu zweit:** abwechselnd ein Zug, wer das Haus umwirft, gewinnt | ja | ja | ja |
| **Zu Fuß:** ins Haus gehen, Ladung anbringen, rechtzeitig hinauslaufen | 6 Häuser | 3 Häuser | – |
| **Freies Spiel:** ohne Ziel | ja | ja | ja |

Alle drei Fassungen gibt es auf Deutsch und Englisch, mit Musik und gespeicherten Bestwerten.

| | | |
|:---:|:---:|:---:|
| <img src="fertig/n64-gross/bilder/09-zufuss-ladung.png" width="270" alt="Zu Fuß: Eine Ladung klebt an der Wand"> | <img src="fertig/n64-gross/bilder/12-zufuss-hohlraum.png" width="270" alt="Zu Fuß: Das Haus stürzt um den Spieler herum ein"> | <img src="docs/readme/ps1-hafen.gif" width="270" alt="PS1: Kettenreaktion im Hafen bei Nacht"> |
| Zu Fuß: Ladung ankleben (N64) | Zu Fuß: zu lange geblieben (N64) | Schadensmodus: der Hafen (PS1) |

<p align="center"><img src="fertig/snes-gross/bilder/vierzehn-level.png" width="820" alt="Alle vierzehn Häuser der SNES-Fassung"><br>Alle 14 Häuser auf dem SNES</p>

## Spielen

Auf einem Mac mit Apple Silicon:

```sh
fertig/n64-gross/spielen.sh
fertig/ps1-gross/spielen.sh
fertig/snes-gross/spielen.sh
```

Jedes Skript öffnet das Spiel in einem Fenster und zeigt im Terminal alle Tasten. Gamepads gehen auch. `--hilfe` zeigt nur die Tasten, `--pruefen` startet einen Selbsttest ohne Fenster.

**Nach einem frischen Klon** fehlen die Emulatoren und Compiler (zusammen rund 5 GB in `ketten/`). Einmal je Konsole einrichten. Gemessen in einem frischen Klon: SNES 2,5 Minuten, N64 5, PS1 20 (baut den Compiler selbst):

| Konsole | Befehl | Vorher nötig |
|---|---|---|
| N64 | `konsolen/n64/kette/einrichten.sh` | Docker, git, curl, cmake, ninja, Xcode-Werkzeuge |
| PS1 | `konsolen/ps1/kette/einrichten.sh` | Xcode-Werkzeuge |
| SNES | `konsolen/snes/kette/einrichten.sh` | `gh` (angemeldet), git, Xcode-Werkzeuge, python3, SDL2, Rosetta 2 |

Die Skripte laden alles von den Seiten der Projekte. Vier Downloads für N64 und PS1 können dort verschwinden oder durch neuere ersetzt werden; dann meldet das Skript eine falsche Prüfsumme (oder, bei zwei Emulatoren nur für die Gegenprobe, einen anderen Stand).

Die fertigen Spiele für andere Emulatoren: [`total-kaputt-64.z64`](fertig/n64-gross/total-kaputt-64.z64), [`total-kaputt.cue`](fertig/ps1-gross/total-kaputt.cue) mit [`total-kaputt.bin`](fertig/ps1-gross/total-kaputt.bin), [`total-kaputt.sfc`](fertig/snes-gross/total-kaputt.sfc) (SNES mit SA-1).

## Stand

Stand vom 1. Januar 2027: Geprüft ist alles nur in Emulatoren, **auf echten Konsolen lief noch nichts**. Zu Fuß sinkt die Bildrate auf dem N64 in Einstürzen kurz auf 15 bis 18 Bilder/s. Weitere offene Punkte stehen in der Anleitung der jeweiligen Konsole.

## Ordner

Der Arbeitstitel war „Bruchlast“, so heißen noch manche Dateien.

| Ordner | Inhalt |
|---|---|
| `fertig` | die spielbaren Fassungen mit Bildern und Filmen |
| `konsolen/<konsole>/gross` | Quelltext der Spiele, mit Anleitung zum Bauen und Prüfen: [N64](konsolen/n64/gross/LIESMICH.md), [PS1](konsolen/ps1/gross/LIESMICH.md), [SNES](konsolen/snes/gross/LIESMICH.md) |
| `konsolen/<konsole>/kette` | Compiler und Emulatoren einrichten: [N64](konsolen/n64/kette/LIESMICH.md), [PS1](konsolen/ps1/kette/LIESMICH.md), [SNES](konsolen/snes/kette/LIESMICH.md) |
| `kern2` | [Physik](kern2/LIESMICH.md) für N64 und PS1, dazu die Level. `kern/include` braucht nur noch das SNES |
| `spiel` | Texte und [Ton](spiel/ton/LIESMICH.md) für alle drei Konsolen. Jeder Klang ist berechnet, keiner aufgenommen |
| `erweiterung`, `haeuser` | Regeln zu zweit, Baulisten und Texturen, aus denen die Spiele gebaut werden |
| `docs` | [Schnittstelle des Statikkerns](docs/VERTRAG.md), Bilder dieser Seite |

## Rechtliches

Ein Hobbyprojekt ohne Verbindung zu Nintendo oder Sony. Es enthält keine Dateien aus deren Konsolen oder Entwicklerpaketen.

**Keine kommerzielle Nutzung.** Das Projekt steht unter der [PolyForm Noncommercial License 1.0.0](LICENSE): Privat, zum Lernen und für andere nicht kommerzielle Zwecke darfst du es spielen, ändern und weitergeben, wenn Lizenz und Urheberhinweis dabeibleiben. Verkaufen oder anderweitig kommerziell nutzen darfst du es nicht. Das gilt für Quelltext, fertige Spiele, Grafik, Musik und Klänge. Einige Teile stammen von anderen und behalten ihre eigene Lizenz, siehe [Fremde Teile](FREMDE-LIZENZEN.md).
