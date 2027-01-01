/* Schadensmodus, Ablauf und Regie: planen, zuenden, zuschauen, Rechnung. Haengt als modus_schaden in der Tabelle der Spielarten (modus.h) */
#pragma once
#include "modus.h"
#include "schaden.h"
int schaden_tempo(int preis);             /* main.c: VI je Tick. Zeitlupe an den Hoehepunkten; nur Anzeige, der Kern merkt nichts */
bool schaden_schwer(uint32_t kern);      /* kern: Dauer des letzten Ticks. true = hoechstens ein Tick je Bild */
