/* Haeuser fuer "Zu Fuss". haus_bauen(nr) nimmt ab ZF_AB diese Liste; ab SH_HAUS (100) stehen die Schadenskarten, darunter LV[] */
#pragma once
#include "level.h"
enum { ZF_AB = 200, ZF_ANZAHL = 6 };
typedef struct { u8 quelle; s8 start_x, start_z, deckung_x, deckung_z; u8 lunte; } ZfRegel;      /* 1/4 Block; so lange laeuft der Zeitzuender, Sekunden */
extern const LvLevel ZF_LV[ZF_ANZAHL]; extern const ZfRegel ZF_REGEL[ZF_ANZAHL];
