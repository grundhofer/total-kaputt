/* Spielstand auf der Speicherkarte in Schacht 1 */
#ifndef KARTE_H
#define KARTE_H
#include "ps1.h"
typedef struct { u32 summe; u16 best[12]; u8 sterne[12], wahl[8], version; u16 geld[2], innen[3]; u8 innen_sterne[3], frei_[5]; } Stand;      /* Version 3. Aeltere Staende (Version 1: acht Level, Version 2: zwoelf) werden beim Laden umgesetzt */
enum { KARTE_KEINE, KARTE_DA, KARTE_GESICHERT, KARTE_VOLL, KARTE_FEHLER };
extern volatile u32 karte_zustand;
int karte_laden(Stand *z);                   /* einmal beim Start, 1 = Stand gefunden */
void karte_sichern(const Stand *s);          /* merkt vor; karte_schritt schreibt dann in hoechstens 20 Bildern */
void karte_schritt(void);                    /* einmal je Bild, nach dem Pad */
#endif
