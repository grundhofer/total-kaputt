/* Bruchlast: vom Ereignis der Statik zum Klang. Einmal einbinden, nach jedem st_tick aufrufen:
     while (st_ereignis(&e)) { ton_ereignis(&e, seite(e.zelle)); ... }   danach  ton_regeln_takt();
   Bremst die Flut: je Art nur ein Klang in einigen Ticks, sonst wird der Einsturz zu Rauschen.
   Die Vorboten werden je Tick gesammelt, der staerkste erklingt in ton_regeln_takt.
   C99, nur Ganzzahlen. seite: 0 links, 8 Mitte, 15 rechts, aus der Lage im Bild. */
#ifndef BRUCHLAST_TON_REGELN_H
#define BRUCHLAST_TON_REGELN_H
#include "statik.h"
#include "ton.h"

/* In Aufrufreihenfolge je Tick: ton_sprengung, st_tick, ton_ereignis, ton_aufprall, ton_regeln_takt */
enum { TR_HOLZ, TR_STAHL, TR_MAUER, TR_VORBOTEN };
static struct { u8 wunsch, seite, stufe, pause; } tr_vor[TR_VORBOTEN];   /* wunsch und stufe: 0 = keiner, 1 bis 3 */
static u8 tr_bruch[ST_STOFFE];          /* Ticks, bis derselbe Stoff wieder brechen darf */
static u8 tr_fuge, tr_auf[3], tr_riesel, tr_spreng;
static u8 tr_wucht;                     /* Ticks nach Sprengung oder grossem Aufprall: alles andere leiser, sonst uebersteuert es */
static u8 tr_folge;                     /* dreht die Tonhoehe weiter, damit nichts zweimal gleich klingt */

static s8 tr_stufe(void) { static const s8 t[8] = {0, -2, 1, -1, 2, -3, 0, 1}; return t[tr_folge++ & 7]; }

static void tr_weniger(u8 *p) { if (*p) (*p)--; }
static u8 tr_laut(u8 laut) { return tr_wucht ? (u8)(laut * 5 / 8) : laut; }

static void ton_regeln_takt(void)
{
    static const u8 erster[TR_VORBOTEN] = {TON_KNARREN_1, TON_AECHZEN_1, TON_KNISTERN_1};
    /* so lang wie der Klang selbst, auch 3 Halbtoene tiefer: sonst schneidet er sich selbst ab */
    static const u8 pause[TR_VORBOTEN][3] = {{20, 34, 58}, {34, 52, 86}, {10, 22, 38}};
    u8 i;
    for (i = 0; i < TR_VORBOTEN; i++) {
        u8 w = tr_vor[i].wunsch, l = 127;
        tr_weniger(&tr_vor[i].pause);
        if (!tr_vor[i].pause) tr_vor[i].stufe = 0;
        tr_vor[i].wunsch = 0;
        if (w <= tr_vor[i].stufe) continue;            /* Pause; nur ein staerkerer Vorbote bricht durch */
        tr_vor[i].stufe = w; tr_vor[i].pause = pause[i][w - 1];
        if (w == 3 && (tr_vor[0].stufe == 3 || tr_vor[1].stufe == 3 || tr_vor[2].stufe == 3)) l = 96;      /* zwei Starke zugleich */
        ton_spiele((u8)(erster[i] + w - 1), tr_laut(l), tr_vor[i].seite, tr_stufe());
    }
    for (i = 0; i < ST_STOFFE; i++) tr_weniger(&tr_bruch[i]);
    for (i = 0; i < 3; i++) tr_weniger(&tr_auf[i]);
    tr_weniger(&tr_fuge); tr_weniger(&tr_riesel); tr_weniger(&tr_spreng); tr_weniger(&tr_wucht);
}

/* staerke 1 bis 3 */
static void tr_vorbote(u8 stoff, u8 staerke, u8 seite)
{
    u8 i = stoff == ST_HOLZ ? TR_HOLZ : stoff == ST_BETON ? TR_STAHL : TR_MAUER;
    if (stoff == ST_LEER || staerke <= tr_vor[i].wunsch) return;
    tr_vor[i].wunsch = staerke; tr_vor[i].seite = seite;
}

static void ton_ereignis(const StEreignis *e, u8 seite)
{
    static const u8 bruch[ST_STOFFE] = {TON_KEIN, TON_BRUCH_ZIEGEL, TON_BRUCH_HOLZ, TON_BRUCH_BETON, TON_BRUCH_GLAS};
    if (e->art == ST_E_KNARREN) tr_vorbote(st_zelle(e->zelle), 1, seite);      /* ueber 75 % */
    else if (e->art == ST_E_RISS) {     /* Rissstufe 1 bis 3. Nicht die Ausnutzung: die springt oft sofort ueber 100 % */
        u8 r = st_riss(e->zelle);
        tr_vorbote(st_zelle(e->zelle), r > 3 ? 3 : r, seite);
    } else if (e->art == ST_E_BRUCH) {  /* Fuge reisst: der Stoff bricht hoerbar, aber leiser als ein zerstoerter Block */
        u8 s = st_zelle(e->zelle);
        if (tr_fuge || s == ST_LEER || s >= ST_STOFFE || tr_bruch[s]) return;
        tr_fuge = 3; ton_spiele(bruch[s], tr_laut(80), seite, tr_stufe());
    } else if (e->art == ST_E_ZERSTOERT && e->wert < ST_STOFFE && bruch[e->wert]) {
        if (tr_bruch[e->wert]) return;
        tr_bruch[e->wert] = 4; ton_spiele(bruch[e->wert], tr_laut(127), seite, tr_stufe());
    }
}

/* Eine Ladung zuendet; je Ladung einmal aufrufen. gross = 1: mit langem Nachhall.
   Zwei gleiche Knalle im selben Augenblick wuerden sich genau addieren und uebersteuern, daher die Sperre. */
static void ton_sprengung(u8 gross, u8 seite)
{
    if (tr_spreng > 26) return;                                 /* bis 4 Ticks nach einem Knall: geht darin unter */
    if (tr_spreng) ton_spiele(TON_KNALL_NAH, 60, seite, tr_stufe());
    else if (gross) { ton_spiele(TON_KNALL_LANG, 127, 8, 0); ton_spiele(TON_KNALL_NAH, 70, seite, 3); }
    else ton_spiele(TON_KNALL_NAH, 127, seite, 0);
    tr_spreng = 30; tr_wucht = 15;
}

/* Ein Stueck schlaegt auf. bloecke = Groesse, tempo in 1/256 Block je Tick */
static void ton_aufprall(u16 bloecke, u16 tempo, u8 seite)
{
    static const u8 pause[3] = {3, 4, 8};
    u8 g = bloecke > 20 ? 2 : bloecke > 3 ? 1 : 0;
    u8 laut = tempo >= 128 ? 127 : (u8)(48 + tempo / 2 + tempo / 8);
    if (tempo < 16) return;                                     /* rollt nur */
    if (g == 2) { seite = (u8)(4 + seite / 2); laut = (u8)(laut - laut / 8); }     /* viel Bass: nie ganz auf eine Seite, das uebersteuert */
    if (!tr_auf[g]) {
        tr_auf[g] = pause[g];
        ton_spiele((u8)(TON_AUFPRALL_KLEIN + g), tr_laut(laut), seite, bloecke > 60 ? -3 : tr_stufe());
        if (g == 2) tr_wucht = 20;
    }
    if (bloecke > 8 && !tr_riesel) { tr_riesel = 12; ton_spiele(TON_RIESELN, tr_laut((u8)(laut * 3 / 4)), seite, tr_stufe()); }
}

/* Anteil der sichtbaren Staubwolke 0-127, etwa alle 8 Bilder nachstellen; 0 laesst ausklingen */
static void ton_staubwolke(u8 dichte)
{
    static u8 alt;
    if (dichte == alt) return;
    alt = dichte; ton_schleife(TON_STAUB, dichte);
}
#endif
