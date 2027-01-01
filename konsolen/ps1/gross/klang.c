/* Klang: Bank, Musik und 24 Stimmen aus spiel/ton, unveraendert eingebunden. ton_takt laeuft im VBlank, deshalb sperrt jeder Aufruf aus dem Spiel kurz die Unterbrechung. */
#include "welt.h"
#include "klang.h"
#include "ps1/ton_ps1.c"
volatile u32 ton_an = 1, musik_an = 1, n_klang, n_musik, klang_letzter;     /* die drei letzten fuer die Pruefung */
#define SICHER(x) { u32 m_ = I_MASK; I_MASK = 0; (void)I_MASK; x; I_MASK = m_; }
/* Begrenzer: Trifft sich mehreres im selben Augenblick (Knall, langer Knall, Aufprall), wird das Spaetere leiser. Sonst uebersteuert die Summe. laerm klingt je Bild um ein Zehntel ab */
static u32 laerm; enum { LAERM_VOLL = 17000 };
static void s_spiele(u8 nr, u8 laut, u8 seite, s8 st) { if (!ton_an || nr == 0 || nr >= TON_ANZAHL) return; { u32 e = (u32)ton_eff[nr].laut * laut / 127, platz = laerm < LAERM_VOLL ? LAERM_VOLL - laerm : 0; if (e > platz) { if (platz < e * 2 / 5) platz = e * 2 / 5; laut = (u8)(laut * platz / e); e = platz; } laerm += e; } n_klang++; klang_letzter = nr; SICHER(ton_spiele(nr, laut, seite, st)) }
static void s_schleife(u8 nr, u8 laut) { if (!ton_an) laut = 0; SICHER(ton_schleife(nr, laut)) }
#define ton_spiele s_spiele
#define ton_schleife s_schleife
#include "ton_regeln.h"
#undef ton_spiele
#undef ton_schleife
static u8 seite(int x) { return (u8)klemme(x / 20, 0, 15); }
void klang_start(void) { ton_start(); }
void klang_takt(void) { ton_takt(); }
void klang_bild(void) { laerm -= laerm / 10; ton_regeln_takt(); if (bild_nr % 8 == 3) ton_staubwolke((u8)(ton_an ? klemme((s32)(n_staub_px >> 9), 0, 100) : 0)); }
void klang_kern(const StEreignis *e, int x) { ton_ereignis(e, seite(x)); }
void klang_aufprall(int bloecke, int tempo, int x) { ton_aufprall((u16)bloecke, (u16)tempo, seite(x)); }
/* Der Augenblick, auf den alles wartet: das erste schwere Stueck schlaegt auf. Unter den Aufprall kommt der tiefe lange Knall; davor, im Fall, schweigen die Vorboten. */
void klang_wucht(int laut, int x) { laut = laut * 7 / 8; s_spiele(TON_AUFPRALL_GROSS, (u8)laut, (u8)(4 + seite(x) / 2), -5); s_spiele(TON_KNALL_LANG, (u8)(laut * 7 / 8), 8, -7); tr_wucht = 24; tr_auf[2] = 10; }
void klang_fall(void) { for (int i = 0; i < TR_VORBOTEN; i++) tr_vor[i].wunsch = 0; tr_wucht = 40; }
void klang_knall(int gross, int x) { ton_sprengung((u8)gross, seite(x)); }
void klang(int nr, int laut, int x, int stufe) { s_spiele((u8)nr, (u8)laut, seite(x), (s8)stufe); }
void klang_musik(int st) { if (musik_an) { n_musik = (u32)st + 1; SICHER(ton_musik((u8)st, 200)) } }
void klang_musik_aus(int schritt) { n_musik = 0; SICHER(ton_musik_aus((u8)schritt)) }
void klang_feuer(int laut) { static int alt; if (!ton_an) laut = 0; if (laut == alt) return; alt = laut; s_schleife(TON_FEUER, (u8)laut); }
void klang_still(void) { SICHER(ton_alles_aus()) for (int i = 0; i < TR_VORBOTEN; i++) tr_vor[i].wunsch = 0; }
