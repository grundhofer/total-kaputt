/* Bruecke zwischen Spiel (Datenbank $40) und Statikkern (Datenbank $41).
   Alle Zellen in diesem Satz stehen im Bildgitter: h << 8 | d << 4 | x, mit x = Kern-x + 1, d = 10 - Kern-z, h = Kern-y (Blick 0).
   Bei Blick v ist (x, d) v-mal nach (d, 16 - x) gedreht; die Tabellen dafuer stehen in blick.bin. Der Kern merkt davon nichts. */
#ifndef BRUECKE_H
#define BRUECKE_H
#include "statik_snes.h"
#define ER_MAX 32
#define AE_MAX 56            /* Aenderungen je Takt, der Rest folgt im naechsten */
#define KR_MAX 96
typedef struct { u8 art, richtung; u16 zelle, wert; } BrEreignis;
typedef struct { u16 zelle; u8 stoff, riss; } BrAenderung;
typedef struct {
  u16 er_n, ae_n, kr_n, bl_n, stand, ruht, boden, steht, haus, blick, masse, masse_voll, fiel;      /* stand: 0 kein Stueck, 1 Kern sucht, 2 Bloecke kommen, 3 vollstaendig: das Spiel setzt auf 0 zurueck. masse: was noch im Kern steht; fiel: ein Stueck ist gefallen */
  StStueck kopf;
  BrEreignis er[ER_MAX];
  BrAenderung ae[AE_MAX];
  u16 kr[KR_MAX];            /* Bloecke kleiner Stuecke: fallen einzeln */
  u16 voll_c, voll_l;        /* der am staerksten belastete Block und seine Ausnutzung, 128 = Bruchgrenze: dort knarrt es */
} Brief;
#define A_BRIEF 0xEC00       /* 1024 Byte */
#define A_BLOCK 0xF000       /* Bloecke des grossen Stuecks */
#define KLEIN   10           /* kleinere Stuecke fallen im Gitter */
/* Aufruf aus Bank $40; ruf.s stellt die Datenbank um. Nur u16: 8-Bit-Argumente laegen auf dem Stapel */
void k_laden(void);
void k_takt(u16 budget);
void k_treffer(u16 zelle, u16 richtung, u16 energie);
void k_sprengung(u16 zelle, u16 radius, u16 energie);
void k_auflast(u16 zelle, u16 gewicht, u16 dauer);
void k_lastbild(u16 h);      /* Lastklassen einer Lage nach $40:B_LK */
void k_lastbild_aus(u16 h);
void k_sichern(void);
void k_zurueck(void);
void k_ordnen(void);         /* laufende Nachzaehlungen auf Anfang: danach laeuft jeder Sturz gleich ab */
void k_setzen(u16 zelle, u16 stoff);      /* Stuetze: Block, der nur nach oben und unten traegt */
void k_entfernen(u16 zelle);
void k_seil(u16 zelle, u16 richtung);      /* 0xffff = kein Seil */
#endif
