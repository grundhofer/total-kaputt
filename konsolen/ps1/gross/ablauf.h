/* Zustaende des Spiels: Titel, Menue, Levelwahl, Auftakt, Spiel, Pause, Ergebnis */
#ifndef ABLAUF_H
#define ABLAUF_H
#include "ps1.h"
#include "texte.h"
enum { SPIEL_LV = 12 };                  /* Level des Hauptspiels; dahinter in LV[]: 13, 14 Schadenskarten, 15 bis 17 Haeuser zum Hineingehen */
enum { Z_TITEL, Z_KNALL, Z_MENUE, Z_OPTIONEN, Z_WAHL, Z_AUFTAKT, Z_SPIEL, Z_PAUSE, Z_ERGEBNIS, Z_ANSEHEN, Z_SH_PLAN, Z_SH_LAUF, Z_SH_ENDE, Z_ZW_SPIEL, Z_ZW_RUNDE, Z_IN_GEHEN, Z_IN_FALL, Z_IN_ENDE, Z_FRAGE };
enum { O_SPRACHE, O_MUSIK, O_TON, O_BLITZE, O_WACKELN, O_RUETTLER, O_REGIE, O_ZURUECK, O_ANZAHL };
void ablauf_start(void); int stand_laden(void);     /* von der Speicherkarte, einmal beim Start; 1 = gueltiger Stand */
void ablauf_schritt(u32 ta, u32 ne, u32 los);
void ablauf_schuss(void);                    /* ein Eingriff: Planungsmusik blendet aus */
void meldung(int text);
void anfahrt(int bilder); int werkzeug_da(int w); void ziffer_malen(u32 *o, int x, int y, int z);
void neu_laden(int plan);                    /* haupt.c */
extern volatile u32 zustand, uhr, punkt_nr, level_wahl, wahl_an[O_ANZAHL], meld_text, meld_rest, erg_gewonnen, erg_sterne, erg_punkte, erg_grund, sterne_[SPIEL_LV], bestwert[SPIEL_LV], fehlversuche[SPIEL_LV], eingefroren, start_halten, tipp_an, hinweis_text; extern volatile s32 balken; extern volatile u32 erg_offen;
#define KEIN_TEXT 0xffffffffu
#define TX(n) TEXTE[sprache][n]
extern int start_zu;                         /* Start ist noch von vorher gedrueckt: erst loslassen. Gilt fuer alle Spielarten */
extern u32 pause_her;                       /* von hier kam die Pause */
int pause_liste(u8 *l);                      /* Textnummern der Pause */
#endif
