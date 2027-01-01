/* Szenentreiber: spielt feste Eingriffe gegen die Schnittstelle ab. Laeuft nativ, als wasm und im MIPS-Zaehlmodell. */
#ifndef SZENEN_H
#define SZENEN_H
#include "statik.h"
enum { A_ENTFERNE = 1, A_TREFFER, A_SPRENGE, A_TRENNE, A_AUFLAST };
typedef struct { u16 tick; u8 art; s8 p[6]; u16 wert; u8 zusatz; } Aktion;   /* p = x0,x1,y0,y1,z0,z1 */
typedef struct { u8 haus; u16 ticks; u16 budget; u8 n; const Aktion *a; } Szene;
extern const Szene SZENE[]; extern const u16 SZENEN; extern const StHaus *const SZ_HAUS[];
#define SZ_LADEN_MAX 3000

void sz_start(u32 nr);       /* laedt und schwingt ein */
u32  sz_schritt(void);       /* ein Tick; 0 = Szene zu Ende */
u32  sz_hash(void);
u32  sz_anzahl(void);
/* Beobachtung fuer den nativen Lauf */
typedef struct { u16 tick, laden_ticks; u8 alt[ST_ZELLEN]; u16 stueck_bloecke; u8 fehler; } SzStand;
extern SzStand sz;
/* Bei SZ_MELDEN ruft der Treiber diese Funktionen auf (pruefling.c) */
void sz_m_stueck(const StStueck *s); void sz_m_block(const StBlock *b); void sz_m_ereignis(const StEreignis *e); void sz_m_aktion(const Aktion *a);
#endif
