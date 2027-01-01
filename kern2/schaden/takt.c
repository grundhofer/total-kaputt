/* Rechenzeit ganzer Level auf MIPS I (Zaehlmodell r3000.c): derselbe Ablauf wie level/spieler.c, aber ohne Bibliothek. pr_start(100 * Level + 10 * Zeitlage + Weg) */
#include "../level/level.h"
#include "../level/uebergabe.h"
#include "koerper.h"
#include "schaden.h"
#define SZ (LV_NX * LV_NY * LV_NZ)
void *memset(void *p, int v, unsigned long n) { u8 *q = p; while (n--) *q++ = (u8)v; return p; }
void *memcpy(void *z, const void *q, unsigned long n) { u8 *a = z; const u8 *b = q; while (n--) *a++ = *b++; return z; }
static const LvLevel *l; static const LvWeg *w; static u8 haus[SZ], nb[SZ], alles[SZ], k[ST_ZELLEN]; static u16 tick, zt, wart; static u8 i_, an; static s16 seit; u32 pr_zeit[4];
static u16 kern(u8 x, u8 y, u8 z) { return ST_IDX(x - l->kern_x, y, z - l->kern_z); }
static void nichts(const StStueck *s) { (void)s; seit = 0; }
__attribute__((noinline)) void m_statik(void) {   /* Budget wie im Spiel */
  s32 b = ST_BUDGET; u8 i, n = 0; for (i = 0; i < KOE_KOERPER; i++) n += koe_koerper(i)->zustand == KOE_WACHT;
  if (ST_PROFIL == ST_PROFIL_N64) b = n >= 8 ? b * 9 / 16 : b; else b = n > 6 ? b / 4 : n > 1 ? b / 3 : n ? b / 2 : b; st_tick((u16)b); }
__attribute__((noinline)) void m_uebergabe(void) { u16 c; StEreignis e; lv_uebergabe(l, nichts); while (st_ereignis(&e)) { } while ((c = st_aenderung()) != ST_KEINE) if (!st_zelle(c)) { koe_weg((u16)LV_IDX(c % ST_NX + l->kern_x, c / ST_LAGE, c / ST_NX % ST_NZ + l->kern_z)); sh_weg(c); } }
__attribute__((noinline)) void m_koerper(void) { koe_tick(0); }
__attribute__((noinline)) void m_folge(void) { KoeEreignis e; KoeLast q; lv_ue_danach(); while (koe_ereignis(&e)) { } while (koe_last(&q)) { u8 x = q.zelle % LV_NX, z = q.zelle / LV_NX % LV_NZ, y = (u8)(q.zelle / (LV_NX * LV_NZ)); u16 c; if (x < l->kern_x || z < l->kern_z || x >= l->kern_x + ST_NX || z >= l->kern_z + ST_NZ) continue; c = kern(x, y, z); if (!st_zelle(c)) continue; st_auflast(c, q.gewicht, q.dauer); if (q.energie) st_treffer(c, q.richtung, q.energie); if (q.dauer) sh_last(c, q.gewicht, q.energie); } }
__attribute__((noinline)) void m_alles(void) { sh_tick(); m_statik(); m_uebergabe(); m_koerper(); m_folge(); }
void pr_start(u32 a) {
  StHaus h = {ST_NX, ST_NY, ST_NZ, 0, 0, k}; u16 i; l = &LV[a / 100 - 1]; w = &l->weg[a % 10]; wart = (u16)(10 + a / 10 % 10 * 7); lv_bauen(l->haus, l->haus_n, haus); lv_bauen(l->nachbar, l->nachbar_n, nb); for (i = 0; i < SZ; i++) alles[i] = haus[i] ? haus[i] : nb[i];
  lv_kern(l, alles, k); koe_start(); lv_ue_start(); for (i = 0; i < SZ; i++) koe_steht(i, alles[i]); st_laden(&h); for (i = 0; i < 3000 && !st_ruht(); i++) st_tick(65535); for (i = 0; i < 60; i++) st_tick(ST_BUDGET); while (st_aenderung() != ST_KEINE) { } sh_start(); }
u32 pr_schritt(void) {
  u8 i; tick++; if (wart) wart--; else if (i_ < w->anzahl) { const LvSchritt *q = &w->schritt[i_++]; u16 c = kern(q->x, q->y, q->z); wart = 45; if (q->art == LV_HAMMER) { st_treffer(c, q->richtung, q->wert > 1 ? LV_E_STARK : LV_E_LEICHT); } else if (q->art == LV_KANONE) st_treffer(c, q->richtung, LV_E_KANONE);
    else if (q->art == LV_ZUENDEN) { for (i = 0; i < i_; i++) if (w->schritt[i].art == LV_LADUNG) st_sprengung(kern(w->schritt[i].x, w->schritt[i].y, w->schritt[i].z), l->ladung_radius, LV_E_LADUNG); wart = 300; } else wart = 1; }
  m_alles(); for (i = 0; i < KOE_KOERPER; i++) { u8 z = koe_koerper(i)->zustand; if (z == KOE_WACHT || z == KOE_BAUT || z == KOE_ZERFAELLT) seit = 0; } if (!st_ruht() || sh_offen()) seit = 0; return i_ < w->anzahl || wart || ++seit < 45 ? tick < 2400 : 0; }
u32 pr_hash(void) { return sh_summe(); }
