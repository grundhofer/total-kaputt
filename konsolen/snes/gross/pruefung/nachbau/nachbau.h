/* Nur Mac: ersetzt die Speicherbaenke des SNES durch Felder. Wird beim Uebersetzen vor die Quellen aus quelle/ geschaltet. */
#ifndef NACHBAU_H
#define NACHBAU_H
#include <stdint.h>
#include <string.h>
#define __far
#define SATZ_GR 0x1A00
extern uint8_t R40[0x20000], IRAM[0x1000], DP[0x200], *R41, HAEUSER[SATZ_GR * 64], BLICK_[0x1000], VEKT[0x10000], LEERTAB[0x40000];
uint8_t *kern_speicher(void);
static inline int32_t mul16(int16_t a, int16_t b) { return (int32_t)a * b; }
static inline int16_t div16(int16_t a, uint16_t b) { return b ? (int16_t)(a / (int32_t)b) : 0; }
#define k_laden b_laden
#define k_takt b_takt
#define k_treffer b_treffer
#define k_sprengung b_sprengung
#define k_auflast b_auflast
#define k_lastbild b_lastbild
#define k_lastbild_aus b_lastbild_aus
#define k_sichern b_sichern
#define k_zurueck b_zurueck
#define k_ordnen b_ordnen
#define k_setzen b_setzen
#define k_entfernen b_entfernen
#define k_seil b_seil
#endif
