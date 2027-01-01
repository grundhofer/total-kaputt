/* Haeuser: Leveltabelle -> Baustoff und Aussehen je Zelle. Ohne libdragon, laeuft auch im Pruefprogramm auf dem Mac. */
#pragma once
#include "level.h"
#include <stdbool.h>

/* Aussehen eines Blocks. Die Reihenfolge benutzen netz.c und teilchen.c. LADEN: mit Brettern vernagelt, BLIND: dunkles Fenster vor einer Mauer, SCHERBE: zersprungenes Fenster, nur Aussehen. DING: Fahrzeug oder Tank, gezeichnet in schaden_kleid.c. WASSER: nur Tropfen. STAHL: Profil statt Wuerfel, zeichnet stahl_bild.c */
enum { M_LUFT, M_ZIEGEL, M_PUTZ, M_BETON, M_HOLZ, M_GLAS, M_LADEN, M_BLIND, M_SCHERBE, M_DACHV, M_DACHH, M_DING, M_WASSER, M_STAHL, M_ZAHL };
enum { HAEUSER = LV_ANZAHL };

typedef struct {
	const LvLevel *l;
	u8 stoff[ST_ZELLEN];        /* fuer den Statikkern */
	u8 sicht[ST_ZELLEN];        /* M_* */
	u8 nachbar[ST_ZELLEN];      /* 1 = soll heil bleiben */
	u16 hz[1700], nz[1200], nh, nn;      /* Zellen des Hauses und der Nachbarn */
} HausBau;
void haus_bauen(HausBau *b, int nr);
