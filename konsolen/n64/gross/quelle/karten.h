/* Kleine Bilder der Haeuser fuer die Levelwahl: Schraegbild aus der Leveltabelle, ohne eigene Bilddaten. Eine Seite = 8 Bilder im Speicher */
#pragma once
#include "modus.h"
enum { KARTE_B = 36, KARTE_H = 28 };
void karten_leeren(void);
static inline int karten_ab(int n, int seite) { int a = seite * WAHL_SEITE; return a + WAHL_SEITE > n && n > WAHL_SEITE ? n - WAHL_SEITE : a; }      /* erste Karte; die letzte Seite ist immer voll */
void karten_takt(const modus_t *m, int seite);      /* je Bild in der Levelwahl: rechnet hoechstens ein Bild */
const uint16_t *karten_bild(int i);                 /* Platz auf der Seite, KARTE_B x KARTE_H, RGBA16; NULL = noch nicht da */
