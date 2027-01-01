/* Spielstand im EEPROM (4 Kbit = 512 Byte). Zwei Abschriften zu 176 Byte, abwechselnd beschrieben: faellt der Strom beim Schreiben aus, gilt die andere.
 * Jede hat Kennung, Fassung, laufende Nummer und CRC-32. Das Packen und Pruefen ist reines C und laeuft auch auf dem Mac (pruefung/speicher). */
#pragma once
#include <stdint.h>
#include <stdbool.h>
enum { SP_BYTES = 176, SP_FASSUNG = 1, SP_ABSCHRIFTEN = 2, SP_PLAETZE = 48 };
enum { SP_KEINER, SP_LEER, SP_GUT, SP_KAPUTT, SP_NEUER };      /* kein EEPROM; noch nie beschrieben; gelesen; beide Abschriften unbrauchbar; aus einer neueren Fassung (wird nicht ueberschrieben) */
enum { SO_MUSIK = 1, SO_TON = 2, SO_BLITZE = 4, SO_WACKELN = 8, SO_RUETTLER = 16, SO_REGIE = 32, SO_ALLE = 63 };
typedef struct {
	uint32_t nr, gelernt;                   /* laufende Nummer der Abschrift; schon gezeigte Hinweise */
	uint8_t optionen, sprache;
	uint8_t sterne[SP_PLAETZE]; uint16_t best[SP_PLAETZE];      /* Plaetze: MERK_* in modus.h */
	uint16_t siege[2];                      /* zu zweit: gewonnene Partien */
} spielstand_t;
extern spielstand_t stand;
void sp_vorgabe(spielstand_t *s);
void sp_packen(const spielstand_t *s, uint8_t aus[SP_BYTES]);
int  sp_auspacken(const uint8_t ein[SP_BYTES], spielstand_t *s);      /* SP_GUT, SP_LEER, SP_KAPUTT oder SP_NEUER */
int  sp_waehlen(const uint8_t ein[SP_ABSCHRIFTEN][SP_BYTES], spielstand_t *s, int *naechste);      /* beste Abschrift nehmen; naechste: in diese wird als Erstes geschrieben */

int  speicher_lesen(void);                  /* beim Einschalten; fuellt stand, auch ohne EEPROM */
int  speicher_lage(void);
void speicher_schreiben(void);              /* nur vormerken; mehrere Aufrufe kosten einen Vorgang */
void speicher_takt(void);                   /* je Bild: schreibt im Hintergrund, wartet nie */
bool speicher_schreibt(void);
void speicher_loeschen(void);               /* Sterne, Bestwerte und Hinweise auf Null; Sprache und Optionen bleiben */
