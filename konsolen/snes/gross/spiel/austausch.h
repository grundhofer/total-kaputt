/* Austausch zwischen den Prozessoren. Liegt im I-RAM: SA-1 sieht es ab $0700, die Haupt-CPU ab $3700. */
#ifndef AUSTAUSCH_H
#define AUSTAUSCH_H
#include <stdint.h>
#include "plan.h"
#define SATZ_ADR(l) (ORT[l].satz)
#define FERN16(a) (*(volatile __far uint16_t *)(a))
#define FERN8(a)  (*(volatile __far uint8_t *)(a))
#ifdef SA1_SEITE
#define X_(n) FERN16(0x000700UL + (n))
#else
#define X_(n) (*(volatile uint16_t *)(0x3700 + (n)))
#endif
#define X_GO      X_(0)      /* Haupt-CPU zaehlt hoch: neuer Takt darf beginnen */
#define X_FERTIG  X_(2)      /* SA-1 zieht nach: Takt fertig */
#define X_KARTEN  X_(4)      /* Haupt-CPU: Karten dieses Takts sind uebertragen */
#define X_TASTE   X_(6)
#define X_NEU     X_(8)      /* gedrueckt seit dem letzten Takt */
#define X_MX      X_(10)     /* Zielmarke in Bildpunkten */
#define X_MY      X_(12)
#define X_FELD    X_(14)     /* 0 = kein grosses Stueck, sonst Adresse des Pixelfelds */
#define X_FX      X_(16)     /* linke obere Ecke im Bild */
#define X_FY      X_(18)
#define X_RING    X_(20)     /* Schreibstelle im Ereignisring */
#define X_ZEITLUPE X_(22)
#define X_STEHT   X_(24)     /* Bloecke, die noch im Kern stehen */
#define X_VOLL    X_(26)     /* Bloecke am Anfang */
#define X_BEREIT  X_(28)     /* 4711, wenn der SA-1 fertig aufgebaut hat */
#define X_ANSICHT X_(30)     /* 1 = Lastansicht: Haupt-CPU nimmt die Farben dazu */
#define X_WERKZEUG X_(32)    /* 0 Hammer, 1 Kanone, 2 Ladung */
#define X_ZUEND   X_(34)     /* Zuendknopf gehalten, Takte */
#define X_LAD_N   X_(36)     /* gelegte Ladungen; Orte ab LAD_ADR: x, y, Stufe, Zelle */
#define X_LEVEL   X_(38)     /* Nummer 1..8; der SA-1 wartet beim Start darauf */
#define X_PRUEF   X_(40)     /* nur Pruefstand: Bit 15 | Art << 12 | Zelle des Bildgitters; Art 1 Hammer 60, 2 Kanone, 3 Ladung, 4 Hammer 30, 5 Ladung legen (Richtung = Stufe), 6 zuenden, 7 Seil (Richtung) oder Stuetze (4) */
#define X_PRUEF_R X_(42)     /* nur Pruefstand: Richtung wie im Kern */
#define X_BODEN   X_(44)     /* Bodenlast des Kerns, 1/16 Blockgewicht */
#define X_RUHT    X_(46)
#define X_BEFEHL  X_(48)     /* Haupt-CPU -> SA-1, wird am Anfang eines Takts ausgefuehrt und auf 0 gesetzt */
#define X_MODUS   X_(50)     /* 0 Level mit Wertung, 1 freies Spiel, 2 Schau (Titel, Levelwahl): keine Werkzeuge */
#define X_HAMMER  X_(52)     /* Vorrat; 999 = ohne Grenze */
#define X_KANONE  X_(54)
#define X_LADUNG  X_(56)
#define X_KOSTEN  X_(58)
#define X_GEFALLEN X_(60)    /* Prozent der Masse */
#define X_NB_WEG  X_(62)     /* zerstoerte Bloecke des Nachbarn */
#define X_NB_VOLL X_(64)
#define X_ERGEBNIS X_(66)    /* 0 laeuft, 1 geschafft, 2 steht noch, 3 Nachbar zerstoert */
#define X_STUFE   X_(68)
#define X_BLICK   X_(70)     /* 0 vorn+rechts, 1 links+vorn, 2 hinten+links, 3 rechts+hinten */
#define X_BRAND_N X_(72)
#define X_ZUENDUNGEN X_(74)  /* so oft gezuendet */
#define X_ZUEND_MAX  X_(76)  /* 0 = beliebig oft */
#define X_STURZ   X_(78)     /* 1 = der grosse Einsturz hat begonnen */
#define X_ZIEL    X_(80)     /* Ziel in Prozent */
#define X_SPARSAM X_(82)
#define X_STARTZ  X_(84)     /* Zelle des ersten Zielkreuzes */
#define X_ZIELT   X_(86)     /* Zelle unter dem Kreuz, 0xffff keine */
#define X_BAHN    X_(88)     /* Kanone wird gehalten: Flugbahn zeigen */
#define X_DREHBAR X_(90)     /* 1 = Ansicht darf jetzt gedreht werden */
#define X_ZURUECK X_(92)     /* 1 = es gibt einen Zug zum Zuruecknehmen */
#define X_KLEIN   X_(94)     /* 1 = kleine Ladung */
#define X_EINGRIFFE X_(96)   /* zaehlt jeden Schlag, Schuss, jede Ladung: fuer Hilfen und Musik */
#define X_STARKE  X_(98)     /* davon starke Schlaege */
#define X_BEISEITE X_(100)   /* Masse, die noch steht, fuer den Pruefstand */
#define X_GEWERTET X_(102)   /* Haupt-CPU: die Wertung steht im Bild, das Ergebnis gilt */
#define X_BAND    X_(104)     /* 1 = das Absperrband ist gerissen: zu viel Schutt ausserhalb oder Nachbar zerstoert. Der dritte Stern ist weg */
#define X_FEHLT   X_(106)     /* 1 = es liegt, das Ziel ist verfehlt, aber es ist noch Werkzeug da: die Haupt-CPU zeigt den Weg zum Neustart */
/* Spielarten, siehe spielarten.h */
#define X_DRAN    X_(108)     /* zu zweit: 0 oder 1 ist am Zug */
#define X_PHASE   X_(110)     /* 0 waehlt, 1 der Zug wirkt, 2 Ende */
#define X_SIEGER  X_(112)     /* 0, 1 oder 2 = niemand */
#define X_ZUG     X_(114)
#define X_BEDENK  X_(116)     /* Takte, bis der Hammer von selbst zuschlaegt */
#define X_BEGINNT X_(118)     /* Haupt-CPU: wer die Runde beginnt */
#define X_ZITTER  X_(120)     /* groesste Ausnutzung im Haus, 128 = Bruch */
#define X_STUETZE X_(122)     /* Vorrat Stuetzen, Seile */
#define X_SEIL    X_(124)
#define X_SEILX   X_(126)     /* Haken im Bild, 0 = kein Seil */
#define X_SEILY   X_(128)
#define X_WINDEX  X_(130)     /* Winde am Boden, kann ausserhalb des Bilds liegen */
#define X_WINDEY  X_(132)
#define X_GELD    X_(134)     /* Schaden in 100 Euro */
#define X_DINGE   X_(136)     /* Saetze ab DING_ADR */
#define X_DING    X_(138)     /* zuletzt ganz zerstoertes Ding + 1 */
#define X_DBLICK  X_(140)     /* Blick, fuer den die Orte ab DING_ADR gelten: kommt erst nach ihnen */
enum { MO_LEVEL, MO_FREI, MO_SCHAU, MO_ZWEIT, MO_SCHADEN };      /* X_MODUS */
#define DING_ADR  0x407c80UL  /* je Ding 8 Worte: x, y, verloren, voller Preis, Text, Art */
enum { B_NICHTS, B_LADEN, B_DREHEN, B_ZURUECKNEHMEN, B_KNALL, B_AUFTAKT1, B_AUFTAKT2, B_AUFTAKT0 };
/* Ereignisring im BW-RAM: 64 Saetze zu 4 Worten: Art, x, y, Boden-y */
#define RING_ADR  0x407a00UL
#define LAD_ADR   0x407c00UL
#define BRAND_ADR 0x407c40UL /* je Brand x, y */
#define MERK_ADR  0x40ff00UL /* Sterne und Optionen; bleibt mit Batterie erhalten */
#define LADUNGEN  8
#define BRAENDE   8
#define E_SPLITTER 0         /* + Stoff 0..2 */
#define E_BLOCK    4         /* + Stoff 0..2: ganzer Block fliegt */
#define E_STAUB    8         /* Boden-y = Menge bis 63, dazu << 6 Achtelsekunden, die es nachquillt */
#define E_WACKEL   9         /* x = Staerke */
#define E_BLITZ    10
#define E_KUGEL    11
#define E_HAMMER   12
#define E_TON      13        /* x = Klang | laut << 8, y = Seite, Boden-y = Stufe */
#define E_MELDUNG  14        /* x = M_... */
#define E_RIESEL   15        /* ein paar Koerner, fallen gerade */
#define E_FUNKE    16
#define E_WELLE    17        /* Druckwelle am Boden, Boden-y = Kraft 1 oder 2 */
enum { M_LEER = 1, M_ZUWEIT, M_SCHONMAL, M_KEINZURUECK, M_NACHBAR, M_KNARRT, M_BRENNT, M_WARTEN, M_NICHTS, M_NUREINER, M_NICHTHIER, M_BAND, M_HAELT, M_KNAPP, M_ZUWENIG, M_ZUHOCH, M_ZWANG, M_KEINPLATZ, M_WAND, M_NURZIEL, M_SCHUTZ };      /* ab M_NACHBAR bis M_WARTEN gelb, ab M_BAND auch */
#endif
