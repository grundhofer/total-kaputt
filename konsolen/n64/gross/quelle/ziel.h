/* Zielen: Strahl vom Zielkreuz in die Szene, und umgekehrt vom Ort zum Bildpunkt. Bild: 320x240, Kamera wie in bild.c */
#pragma once
#include "welt.h"
#include "bild.h"
typedef struct { int art, z[3], vor[3], koerper, seite; float d[3], weg; } treffer_t;      /* art: 0 nichts, 1 Haus, 2 Stueck, 3 Boden; seite: Richtung aus dem Block heraus; weg: Bloecke vom Auge */
void ziel_suchen(const kamera_t *k, float zx, float zy, treffer_t *t);
bool ziel_punkt(const kamera_t *k, const float p[3], float *x, float *y);                  /* false = hinter der Kamera */
bool ziel_frei(const float von[3], const float bis[3], bool nur_nachbar);                 /* nichts Festes auf der Strecke? */
void ziel_flaeche(int x, int y, int z, int seite, float o[3], float n[3]);
