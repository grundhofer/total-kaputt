#pragma once
typedef struct { float winkel, neigung, abstand, mx, my, mz; } kamera_t;
void bild_anlegen(void);
void kamera_ort(const kamera_t *k, float auge[3], float mitte[3]);
void bild_zeichnen(const kamera_t *k, int bild, int zx, int zy, int blitz);
#define BILD_FX_FERN 312.6f      /* Brennweite in Punkten, 42 Grad hoch */
#define BILD_FX_FUSS 196.f       /* 63 Grad hoch */
#define BILD_SEITE (bild_rand * 2 / 5 & ~1)      /* seitlich schmaler */
extern int bild_rand;            /* dunkle Balken oben und unten in Punkten, gerade: das Blickfeld verengt sich, gemalt wird nur dazwischen */
extern float bild_fx, bild_nah, bild_roll;      /* roll: Bild kippt nach rechts, Tangens */
#define BILD_FX bild_fx
