/* Bruchverhalten der Starrkoerper fuer das Spiel: beim Uebersetzen von koerper.c mit "-include haerte.h" vorschalten.
   lv_haerte und lv_stoss_ab stehen in uebergabe.c: im Normalfall 1 und 1, solange ein schlankes Stueck kippt hoeher. */
#ifndef HAERTE_H
#define HAERTE_H
extern unsigned char lv_haerte, lv_stoss_ab;
#define KOE_HAERTE   lv_haerte
#define KOE_STOSS_AB lv_stoss_ab
#endif
