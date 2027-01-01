/* Vom Ereignis zum Klang. Alle Aufrufe hier sind gegen die Unterbrechung geschuetzt, in der die Musik laeuft. */
#ifndef KLANG_H
#define KLANG_H
#include "koerper.h"
#include "ton.h"
void klang_start(void);                                 /* braucht die Bank ton_vb; danach darf sie weg */
void klang_takt(void);                                  /* einmal je VBlank, in der Unterbrechung */
void klang_bild(void);                                  /* einmal je Bild, nach allen Ereignissen */
void klang_kern(const StEreignis *e, int x);            /* x: Bildschirmpunkt 0..319 */
void klang_aufprall(int bloecke, int tempo, int x); void klang_wucht(int laut, int x), klang_fall(void);
void klang_knall(int gross, int x);
void klang(int nr, int laut, int x, int stufe);
void klang_musik(int stueck);
void klang_musik_aus(int schritt);
void klang_feuer(int laut);
void klang_still(void);
extern volatile u32 ton_an, musik_an, n_klang, n_musik, klang_letzter;
#endif
