/* Stahlbau im Bild: Profile, Streben, Seil, Winde, Stuetzen, Brenner, Kran mit Birne; dazu, was das Zielkreuz davon trifft (stahl_bedien.c) */
#pragma once
#include "ziel.h"
enum { SZ_NICHTS, SZ_STAB, SZ_BLOCK, SZ_ZELLE };
typedef struct { int art, nr, r; u16 zelle; float t, ort[3]; } stahlziel_t;      /* t: Stelle auf dem Stab, 0 oben bis 1 unten; r: Seite */
extern stahlziel_t stahlziel;
extern int stahl_werkzeug;                   /* gewaehltes Werkzeug, 0 = keines von hier oder gerade kein Zielen */
void stahl_bild_neu(void); void stahl_bild_weg(void);                   /* nach alles_neu */
void stahl_bild_ereignis(const StEreignis *e);
void stahl_bewegen(int schritte);            /* je Bild */
void stahl_zeichnen(const float auge[3], int p);
int  stahl_schatten(float (*pk)[4], int n, int max);
int  stahl_verband(int nr);                   /* Fielen alle Streben an diesem Bein weg: so nahe kaeme es ans Knicken, in Prozent. 0 = der Stab haelt kein Bein */
void stahl_punkt(u16 zelle, const float ab[3], float o[3]);      /* Zelle, Abstand vom Mittelpunkt -> Ort in der Welt, auch in fallenden Stuecken */
void stahl_brennpunkt(float o[3]);           /* dort arbeitet die Flamme */
bool stahl_glut(void);                       /* brennt gerade etwas? */

/* stahl_bedien.c. Bedienung in einem Satz: zielen, A halten, loslassen */
int  level_text(int haus, int was);          /* was: 0 Name, 1 Satz, 2 Tipp */
int  level_naechster(int haus, int d);       /* der naechste, den es gibt, d = 1 oder -1, im Kreis */
int  stahl_naechstes(int werkzeug);          /* Taste B: naechstes Werkzeug, das es hier gibt, auch die drei alten */
void stahl_zielen(const kamera_t *k, float zx, float zy, const treffer_t *z, int werkzeug);      /* setzt stahlziel */
bool stahl_bedienen(int werkzeug, int tun, int getan, bool loesen, bool gesperrt);      /* tun: so lange wird A gehalten, getan: so lange war es gehalten. true = Eingriff begonnen */
int  stahl_hud(const kamera_t *k, float zx, float zy, int x, int werkzeug, int tun);      /* Werkzeugbilder ab x (x < 0: keine) und alles, was nur diese Werkzeuge zeigen; Rueckgabe: naechstes x */
int  stahl_hinweis(int werkzeug);            /* Text unten rechts: was A jetzt tut */
bool stahl_weiter(int werkzeug);             /* Vorrat leer, aber A tut hier noch etwas: ziehen, Stuetze wegnehmen, bezahlten Schnitt fortsetzen */
int  stahl_hilfe(int werkzeug, bool last);   /* eine Zeile, bis sie befolgt ist; -1 = keine */
extern int stahl_meldung, stahl_meldung_gut; /* Text fuer melden() oder 0; main.c holt sie ab */
