/* Bruchlast: Nummern aller Klaenge und gemeinsame Aufrufe. Erzeugt von skript/satz.py, nicht von Hand aendern. */
#ifndef BRUCHLAST_TON_H
#define BRUCHLAST_TON_H
#include <stdint.h>

enum {
    TON_KEIN,
    TON_HAMMER_ZIEGEL,     /* Hammer trifft Ziegel */
    TON_HAMMER_HOLZ,       /* Hammer trifft Holz */
    TON_HAMMER_BETON,      /* Hammer trifft Beton */
    TON_KANONE,            /* Kanone feuert */
    TON_LADUNG,            /* Ladung angebracht */
    TON_PIEP,              /* Countdown; letzter Ton 5 Stufen hoeher */
    TON_KNALL_NAH,         /* Ladung zuendet, Kamera nah */
    TON_KNALL_LANG,        /* grosse Sprengung, langer tiefer Nachhall */
    TON_KNARREN_1,         /* Holz ab 75 % Last oder mit Haarriss */
    TON_KNARREN_2,         /* Riss im Holz */
    TON_KNARREN_3,         /* Holz kurz vor dem Bruch */
    TON_AECHZEN_1,         /* Stahl im Beton ab 75 % Last oder mit Haarriss */
    TON_AECHZEN_2,         /* Riss im Beton, Stahl dehnt sich */
    TON_AECHZEN_3,         /* Stahl kurz vor dem Bruch */
    TON_KNISTERN_1,        /* Mauer ab 75 % Last oder mit Haarriss */
    TON_KNISTERN_2,        /* Mauer: Riss */
    TON_KNISTERN_3,        /* Mauer kurz vor dem Bruch */
    TON_BRUCH_ZIEGEL,      /* Ziegel bricht */
    TON_BRUCH_HOLZ,        /* Balken bricht */
    TON_BRUCH_BETON,       /* Beton bricht */
    TON_BRUCH_GLAS,        /* Scheibe bricht */
    TON_AUFPRALL_KLEIN,    /* Stueck bis 3 Bloecke schlaegt auf */
    TON_AUFPRALL_MITTEL,   /* Stueck bis 20 Bloecke schlaegt auf */
    TON_AUFPRALL_GROSS,    /* grosses Stueck schlaegt auf */
    TON_RIESELN,           /* Schutt rieselt nach */
    TON_STAUB,             /* Staubwolke steht, Schleife */
    TON_FEUER,             /* Feuer brennt, Schleife */
    TON_MENUE_WAHL,        /* Auswahl bewegt */
    TON_MENUE_OK,          /* bestaetigt */
    TON_STERN,             /* Stern erhalten */
    TON_ANZAHL
};
enum { MUSIK_TITEL, MUSIK_PLANUNG, MUSIK_GEWONNEN, MUSIK_VERLOREN, MUSIK_ANZAHL };

/* Auf SNES, PS1 und N64 gleich. ton_takt einmal je VBlank (60 je Sekunde) aufrufen. */
void ton_start(void);
void ton_takt(void);
/* laut 0-127 (127 = Vorgabe des Satzes), seite 0 links, 8 Mitte, 15 rechts, stufe -8 bis +7 Halbtoene */
void ton_spiele(uint8_t nr, uint8_t laut, uint8_t seite, int8_t stufe);
/* Schleife TON_STAUB, TON_FEUER: laut > 0 startet oder stellt nach, 0 laesst ausklingen */
void ton_schleife(uint8_t nr, uint8_t laut);
void ton_alles_aus(void);              /* alle Geraeusche, Musik laeuft weiter */
void ton_musik(uint8_t stueck, uint8_t laut);   /* laut 1-255 */
void ton_musik_aus(uint8_t schritt);   /* 0 = sofort, sonst Absenkung je Takt; 4 = rund 1 s */

#endif
