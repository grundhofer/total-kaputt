/* Die weiteren Spielarten: Schadensmodus (schaden_spiel.c), zu zweit (zuzweit_spiel.c), Begehen (innen.c). Jede hat eigene Zustaende; ablauf.c und bild.c reichen nur weiter. */
#ifndef MODI_H
#define MODI_H
#include "ablauf.h"
#include "welt.h"
enum { M_HAUPT, M_SCHADEN, M_ZWEI, M_INNEN }; extern volatile u32 modus;
int  modus_level(int schritt);               /* naechstes Level dieser Spielart, 0 = das jetzige oder das erste */
void wechsel(u32 z); void okton(void); void wahlton(void); void zur_wahl(void); void stand_sichern(void);      /* ablauf.c */
void knopf_wort(u32 *o, int x, int y, const char *k, int t, u32 f); void sterngross(u32 *o, int mx, int my, int voll, int gr); void sternchen(u32 *o, int x, int y, int voll);     /* bild.c */
char *geld_text(u32 hunderter, char *z, int plus);                      /* anzeige.c: 16986 -> 1.698.600 mit Eurozeichen */
/* spiel.c */
int  spiel_planen(u32 ta, u32 ne, int hoechstens);                      /* zielen und Ladungen legen, nichts rechnet. 1 = es soll gezuendet werden */
void regie_punkt(const s32 *ziel_, int bilder, int halt);               /* Kamerafahrt zu winkel, abstand, hoehe, neig, fokus_x, fokus_z; danach heim */
int  verdeckt_von(s32 w, s32 ne, s32 ab, const s32 *punkt_);           /* Bloecke zwischen Auge und Punkt */
void nass_los(s32 x, s32 z);                                            /* umgebung.c: Schwall und Pfuetze */
int  spiel_duell_zielen(u32 ta, u32 ne, int bereit); int spiel_duell_not(void); void spiel_duell_tun(int art); void spiel_duell_bild(void);
/* zuzweit_spiel.c */
void duell_los(int neu); void duell_schritt(u32 ta, u32 ne); void duell_malen(u32 *o); u32 duell_taste(u32 eins);      /* taste: das Pad dessen, der dran ist */
/* schaden_spiel.c */
extern volatile u32 geld_best[2], geld_zuletzt;
void schaden_los(void); void schaden_neue_karte(void); void schaden_schritt(u32 ta, u32 ne, u32 los); void schaden_malen(u32 *o); void schaden_wahl_malen(u32 *o, int y);
/* spiel.c */
int  spiel_innen_zielen(u32 ne, int weit); int spiel_innen_ladung(void); void spiel_scharf(void); void spiel_innen_bild(void); void spiel_innen_aussen(void);
/* innen.c */
extern u32 bild_bisher; extern volatile u32 in_lunte; extern int innen_an; extern volatile u32 in_best[3], in_sterne[3]; extern u32 *liste_ab;
void innen_los(void); void innen_schritt(u32 ta, u32 ne); void innen_malen(u32 *o); void innen_wahl_malen(u32 *o, int y); void innen_boden(u32 *o); extern int innen_drin, innen_schnitt;      /* schnitt: von aussen hineinsehen */ void luft_scheibe(int z); void innen_einrichtung(void); void innen_grenzen(int *yu, int *yo); void innen_ladung(const s32 *p, int seite);
void innen_flaeche(u32 *o, const Fl *f, const SVek *const *ek, const u32 *q);
#endif
