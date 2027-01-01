/* Pruefszenen fuer koerper.c: laufen nativ und im MIPS-Zaehlmodell */
#ifndef PR_SZENEN_H
#define PR_SZENEN_H
#include "koerper.h"
extern const char *const PR_NAME[]; extern const u32 PR_ANZAHL;
extern u32 pr_tick, pr_gesamt; extern u8 pr_weich;   /* pr_weich: schwere Treffer zerstoeren stehende Bloecke */
void pr_start(u32 nr);      /* ab 1000: Zufallsszene */
u32  pr_schritt(void);      /* 0 = zu Ende */
u32  pr_hash(void);
void pr_ereignis(const KoeEreignis *e); void pr_last(const KoeLast *l);   /* Rueckrufe, nur mit PR_MELDEN */
void mess_vor(void); void mess_nach(void);   /* nur mit PR_ZEIT: um jeden koe_tick */
#endif
