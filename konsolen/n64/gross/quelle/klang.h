/* Klang: Ereignisse des Spielkerns -> spiel/ton. Alle Aufrufe sind auch bei abgeschaltetem Ton erlaubt */
#pragma once
#include "abriss.h"
#include "../../../../spiel/ton/ton.h"
extern u8 klang_an, musik_an;
extern bool klang_fuss;                                /* zu Fuss: Lautstaerke nach Abstand, Seite nach dem Winkel zum Ohr */
extern float klang_winkel, klang_mitte[3];             /* Kamera, fuer links und rechts */
void klang_start(void);
void klang_takt(unsigned vi);                          /* je Bild und beim Laden: vi = laufende VBlank-Nummer */
void klang_ereignis(const StEreignis *e);
void klang_tick(void);                                 /* nach jedem Spieltick */
void klang_knall(u16 zelle);
void klang_aufprall(const KoeEreignis *e);
void klang(int nr, int laut, const float ort[3]);      /* ort 0 = Mitte */
void klang_arbeitet(u8 stoff, int stufe, const float ort[3]);      /* Vorbote ohne Ereignis des Kerns: stufe 0 bis 2 nach der wirklichen Last */
void klang_hammer(u8 stoff, u8 stark, const float ort[3]);
void klang_schleifen(int wolken, int braende, bool im_spiel);
void musik(int stueck);                                /* -1 = ausblenden; dasselbe Stueck laeuft weiter */
void musik_neu(int stueck);                            /* von vorn */
void klang_aus(void);
