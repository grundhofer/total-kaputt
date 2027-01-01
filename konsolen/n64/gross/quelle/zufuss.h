/* Spielart "Zu Fuss": hineingehen, Last ansehen, schwaechen, Ladungen von Hand anbringen, hinaus, zuenden. main.c ruft nur diese wenigen Stellen;
 * ausserhalb des Zustands FUSS tun sie nichts */
#pragma once
#include "figur.h"
#include "pad.h"
typedef struct {
	pad_t *pad; int n; uint16_t h[32]; int8_t sx[32], sy[32];      /* Abtastungen seit dem letzten Bild, je VI eine: die Figur laeuft bei jeder Bildrate gleich schnell */
	int vis, bild, last_max, liegt; bool wackeln; int *zt, *blende; kamera_t *kam;
	kamera_t (*regie)(void); void (*frei)(kamera_t *k);      /* Kamera des Hauptspiels */
	int naechstes, kreuz; bool laeuft;      /* Antwort: Zielkreuz zeigen (Bildspalte oder -1), Spielkern weiterrechnen */
} zf_haupt_t;
void zf_beginnen(zf_haupt_t *u, int haus);          /* aus der gemeinsamen Levelwahl: das Haus steht schon */
bool zf_bild(zf_haupt_t *u, kamera_t *k);           /* je Bild; false = zurueck zur Levelwahl, naechstes: welches Haus dort gewaehlt ist */
bool zf_ich(void);                                  /* Blick aus den eigenen Augen: kein Halt, keine Kamerafahrt */
int  zf_preis(int preis);                           /* Zeitlupe */
void zf_tick(int last_max);                         /* nach jedem Spieltick */
void zf_einschlag(float staerke, const float ort[3]);
void zf_sicht(const float auge[3]);                 /* Sichtflut beginnt in der Zelle des Auges */
float zf_klar(float x, float y, float z);           /* Staub dicht vor den Augen malt der Schleier, nicht die Wolke: 0 bis 1 */
void zf_knall(float x, float y, float z);           /* aus rueckrufe.c */

/* zf_pilot.c, nur fuer das Pruefprogramm */
void zf_pilot(pad_t *a); extern volatile int zf_zustand;
