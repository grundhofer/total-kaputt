/* Zu zweit: abwechselnd eine Handlung, wer das Haus umwirft, gewinnt. Regeln: level/zuzweit.c (aus erweiterung/inhalt/zuzweit), hier nur Ablauf und Bild */
#pragma once
#include "modus.h"
void duell_neu(void);      /* neue Partie: Punkte auf Null */
int  duell_pilot(int zustand, int zeit);      /* Pruefprogramm: was der Pilot jetzt tun soll, 0 nichts, 1 A druecken, 2 seinen Weg spielen */
