/* Zu Fuss: was das Haus von innen lebendig macht: Lichtbahnen durch Fenster, Staubkoerner darin, Fensterkreuze, pendelnde Lampen, Rieseln ueber der Figur.
 * Dazu Hammer und Ladung in der Hand, die Figur selbst und die Deckung. Nur Anzeige. Oeffnungen und Lampen kommen aus raum.c. In den Haeusern des Hauptspiels tut hier nichts etwas */
#pragma once
#include "figur.h"
typedef struct { int werkzeug; float schwung, schlag; bool hand, figur_da; } innen_t;      /* schwung 0 bis 1 ausgeholt, schlag 1 bis 0 nach dem Treffer; hand: Werkzeug im Bild; figur_da: Figur zeichnen */
extern innen_t innen;
void innen_bauen(void); void innen_weg(void);      /* _weg: Puffer frei, wenn ein anderes Haus kommt */
void innen_ausblasen(float w, const float o[3]);      /* Schwerer Aufschlag im Haus: Staub faehrt aus Tueren und Fenstern vorn und rechts */
void innen_tick(int last_max);
int  innen_fest(T3DMat4FP *mat, int max, const float auge[3], const float v[3], const float r[3]);      /* undurchsichtig, nur Eckfarben. Rueckgabe: benutzte Matrizen */
void innen_hand(T3DMat4FP *mat, const float auge[3], const float v[3], const float r[3]);
extern bool strahl_wenig;                   /* nach dem Knall nur drei Scheiben je Oeffnung statt sechs: halbe Flaeche */
extern float strahl_kraft;                  /* 1 volle Lichtbahnen, 0 keine: im Einsturz schluckt sie der Staub */
void innen_strahlen(const float auge[3]);
void innen_koerner(int p);                    /* rechnen, Satz p */
void innen_koerner_malen(int p);
