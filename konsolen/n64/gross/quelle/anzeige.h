/* Schrift, Bildzeichen, Kaesten. Alles wird je Bild gesammelt und am Ende in einem Zug gezeichnet: Kaesten, Bilder, Schrift */
#pragma once
#include <libdragon.h>
#include "texte_daten.h"
enum { LINKS, MITTE, RECHTS };
enum { F_HELL = 0xFFF6DEFF, F_GELB = 0xFFD84CFF, F_ROT = 0xFF6A50FF, F_GRUEN = 0x9CE860FF, F_GRAU = 0xA8A4B0FF, F_DUNKEL = 0x6C6878FF };
extern int sprache;                                    /* 0 Deutsch, 1 Englisch */
const char *t(int text);                               /* T_... in der gewaehlten Sprache */
const char *tn(int text, int zahl);                    /* # wird zur Zahl; vier Puffer im Wechsel */
int  text_breite(const char *s, bool gross);
void text(int x, int y, int anker, uint32_t farbe, const char *s);
void text_gross(int x, int y, int anker, uint32_t farbe, const char *s);
void kasten(int x0, int y0, int x1, int y1, uint32_t farbe);      /* Deckung im letzten Byte */
void tafel(int x0, int y0, int x1, int y1);            /* dunkle Flaeche mit gelb-schwarzer Kante */
enum { BI_KNOPF, BI_STERN, BI_STERN_GROSS, BI_WERKZEUG, BI_KARTE, BI_STAHL };      /* KARTE: nr = Platz auf der Seite der Levelwahl (karten.c) */
void zeichenbild(int art, int nr, int x, int y, uint32_t farbe, float groesse);
void anzeige_leeren(void);                             /* am Anfang jedes Bildes */
void anzeige_zeichnen(void);                           /* in das angehaengte Bild */
