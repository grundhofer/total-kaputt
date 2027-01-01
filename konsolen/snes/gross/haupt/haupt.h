/* Gemeinsames der Haupt-CPU. Alles laeuft aus dem WRAM (Abschnitt wcode), die Datenbank ist $80 */
#ifndef HAUPT_H
#define HAUPT_H
#include "snes.h"
#include "austausch.h"
#include "texte.h"
#include "ton.h"
#define T_JOY_B 0x8000
#define T_JOY_Y 0x4000
#define T_JOY_SEL 0x2000
#define T_JOY_START 0x1000
#define T_JOY_HOCH 0x0800
#define T_JOY_RUNTER 0x0400
#define T_JOY_LINKS 0x0200
#define T_JOY_RECHTS 0x0100
#define T_JOY_A 0x0080
#define T_JOY_X 0x0040
#define T_JOY_L 0x0020
#define T_JOY_R 0x0010
#define KEIN 0xffff
/* text.c */
#define WEISS 0x2c00
#define GELB  0x2800
#define GRAU  0x2400
#define MITTE 255
extern volatile uint16_t text_neu; extern uint16_t sprache; extern __far uint16_t text_karte[];
void text_start(void), text(uint16_t z, uint16_t s, uint16_t nr, uint16_t zahl, uint16_t farbe), kachel(uint16_t z, uint16_t s, uint16_t t), zeile_leer(uint16_t z), zeilen_aus(uint16_t von, uint16_t bis), text_fertig(void), welle(void);
uint16_t text_breite(uint16_t nr, uint16_t zahl);
extern uint16_t band;                                   /* 1 = Zeilen mit Schrift dunkler unterlegen */
/* kleid.c */
#define FARBEN_R 0x7e6000UL                              /* Farben des Levels: hell, Last, Last blinkend, dunkel, je 512 Byte */
#define HIMMEL   0x7e7000UL
#define HIMMEL_D 0x7e7b00UL
#define HIMMEL_LANG 1046
uint16_t kleid_laden(uint16_t nr);
/* haupt.c */
extern uint8_t helligkeit;
extern volatile uint16_t bild_zaehler, halt, farb_quelle, auf_n, auf_ziel; extern uint32_t volatile auf_quelle;
extern uint16_t ton_tasten;
extern uint16_t taste, neu_t, steuern, zusatz, dunkel, zeig, o_musik, o_ton, o_blitze, o_wackeln, wackel, blitz, ring_lese, staub_an;
extern uint16_t meldung;
extern uint16_t zwei; uint16_t zwei_pads(void); void sprites_klein(void);      /* zwei: im Zweikampf, das Pad dessen, der dran ist */
void bild(void), sprite(uint16_t n, uint16_t x, uint16_t y, uint16_t t), weg(uint16_t n), alles_weg(void), requisiten(void); uint16_t staub_dicht(void);
/* ablauf.c */
void ablauf(void);
#endif
