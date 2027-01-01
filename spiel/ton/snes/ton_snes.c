/* Bruchlast: Ton auf dem SNES, Seite der Haupt-CPU. Gehoert zu ton.bin (Tonprogramm, Klaenge, Noten).
   Calypsi C. ton_daten muss als .incbin "ton.bin" in EINER 64-KB-Bank liegen; TON_BYTES steht in ton_groesse.h.
   Das Spiel darf die Befehle auch selbst schicken (siehe LIESMICH.md, Anschluesse $2140 bis $2143). */
#include "../ton.h"
#include "ton_groesse.h"

#define P8(a)  (*(volatile uint8_t *)(a))
#define P16(a) (*(volatile uint16_t *)(a))
extern const __far uint8_t ton_daten[];

static uint8_t schlange[16][3];         /* Befehle, die noch nicht abgeholt sind */
static uint8_t vorn, hinten, zaehler;
uint8_t ton_verloren;                   /* Befehle, fuer die kein Platz war */

/* Laedt alles ueber das eingebaute Ladeprogramm des SPC700. Einmal nach dem Einschalten, NMI aus. */
void ton_start(void)
{
    uint16_t i;
    while (P16(0x2140) != 0xBBAA)
        ;
    P8(0x2141) = 1;
    P16(0x2142) = 0x0200;
    P8(0x2140) = 0xCC;
    while (P8(0x2140) != 0xCC)
        ;
    for (i = 0; i < TON_BYTES; i++) {
        P8(0x2141) = ton_daten[i];
        P8(0x2140) = (uint8_t)i;
        while (P8(0x2140) != (uint8_t)i)
            ;
#ifdef TON_ZWISCHEN                     /* fuer das Spiel: waehrend des Ladens die Tasten ansehen */
        if (!(i & 63)) TON_ZWISCHEN();
#endif
    }
    P8(0x2141) = 0;
    P16(0x2142) = 0x0200;
    zaehler = (uint8_t)((i + 2) | 1);
    P8(0x2140) = zaehler;
    while (P8(0x2140) != zaehler)
        ;
    while (P8(0x2141) != 0xAA)          /* Tonprogramm hat den Hallpuffer geleert und hoert zu */
        ;
    vorn = hinten = 0;
}

static void schicke(uint8_t befehl, uint8_t a, uint8_t b)
{
    uint8_t n = (vorn + 1) & 15;
    if (n == hinten) { ton_verloren++; return; }
    schlange[vorn][0] = befehl; schlange[vorn][1] = a; schlange[vorn][2] = b;
    vorn = n;
}

/* Schickt so viele Befehle, wie das Tonprogramm gerade annimmt; wartet hoechstens kurz. */
void ton_takt(void)
{
    uint8_t warten = 60;
    while (hinten != vorn) {
        if (P8(0x2140) != zaehler) {            /* letzter noch nicht quittiert */
            if (--warten == 0) return;
            continue;
        }
        P8(0x2141) = schlange[hinten][0];
        P8(0x2142) = schlange[hinten][1];
        P8(0x2143) = schlange[hinten][2];
        zaehler++;
        P8(0x2140) = zaehler;
        hinten = (hinten + 1) & 15;
    }
}

void ton_spiele(uint8_t nr, uint8_t laut, uint8_t seite, int8_t stufe)
{
    if (stufe < -8) stufe = -8;
    if (stufe > 7) stufe = 7;
    schicke(nr, laut & 127, (uint8_t)((uint8_t)(stufe + 8) << 4 | (seite & 15)));
}
void ton_schleife(uint8_t nr, uint8_t laut) { schicke(laut ? 0x42 : 0x41, nr, laut & 127); }
void ton_alles_aus(void) { schicke(0x40, 0, 0); }
void ton_musik(uint8_t stueck, uint8_t laut) { schicke((uint8_t)(0x80 + stueck), laut, 0); }
void ton_musik_aus(uint8_t schritt) { schicke(schritt ? 0x91 : 0x90, schritt, 0); }
