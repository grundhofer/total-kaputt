/* Bruchlast PS1. Ueberlappter Ablauf: Beim Bildwechsel startet Liste b, waehrend die CPU Liste b^1 baut. Der Statikkern rechnet zuletzt.
   Pruefhilfe: -DPLAN=n startet ohne Titel im freien Spiel mit Bauplan n, -DPRUEFEN laeuft die Zeichenliste ab, -DPROTOKOLL schreibt alle Kernaufrufe mit, -DSTOPPEN misst die Teile des Bildes. */
#include "welt.h"
#include "klang.h"
#include "ablauf.h"
#include "pad.h"
#include "karte.h"
#include "level.h"
#include "kleid.h"
#include "schaden.h"
#include "modi.h"
volatile u32 bild_nr, mess_cpu, mess_mal, mess_spiel, mess_kern, mess_gpu, max_cpu, max_gpu, max_mal, max_spiel, summe_cpu, summe_gpu, verpasst, liste_worte, haengt, laedt, pad_wert, max_frei, max_cpu_bild, max_gpu_bild, laden_takte, verpasst_bild;
volatile u16 verlauf[600][8];                /* letzte 600 Bilder, je 256 Takte: CPU, GPU, Kern, Koerper, Malen, Spiel, Bildnummer, Koerper wach | Flaechen sparen << 8 */
#ifdef PROTOKOLL
enum { LISTE = 5200 };       /* das Protokoll braucht Platz */
#else
enum { LISTE = 7000 };       /* gemessen hoechstens 3.504 Worte; malen() meldet jede Ueberschreitung als Haenger */
#endif
 static u32 speicher[2][LISTE]; static Zeit t_gpu; static int gpu_ende;

static volatile int ton_da; void __real_irq_c(void);
void __wrap_irq_c(void) { if (I_STAT & 2) { I_STAT = ~2u; GP1 = 0x02000000; } if (I_STAT & I_MASK & 1 && ton_da) klang_takt(); __real_irq_c(); }
/* Redux meldet das Listenende sofort, deshalb nachsehen. Beim ersten Blick nach langer Rechnung ist der Wert nur eine Obergrenze (grob) */
static u32 gpu_grob; static inline void gpu_blick(u32 grob) { if (!gpu_ende && !(D2_CHCR & (1u << 24)) && (GPUSTAT & (1u << 26))) { gpu_ende = 1; mess_gpu = takte(t_gpu, zeit()); gpu_grob = grob; } }

#ifdef STOPPEN
volatile u32 s_teil[28], s_teil_max[28]; Zeit s_t;
#define SPITZE_ for (int i = 0; i < 28; i++) s_teil_max[i] = s_teil[i];
#else
#define SPITZE_
#endif
u32 kern_spitze; int grossknall; /* Bilder nach einem Knall mit mehr als vier Ladungen (nur im freien Spiel moeglich): Zierat von vornherein kuerzen */ int eilig, knapp;                                   /* die Physik hat in diesem Bild schon fast den halben Rahmen verbraucht, oder der Kern war in den letzten Bildern teuer (nach einem Knall setzt er ein Bild aus und holt dann nach): Zierrat faellt aus. Haengt nur am Bild, nie an der Rechnung */
u32 *liste_ab, bild_bisher;                  /* so viele Takte hat dieses Bild vor dem Kern gebraucht */
static void malen(int b) {
    frei = liste_ab = speicher[b]; kamera_merken_(b); koepfe_start(b); u32 *vorn = SPAD_KOEPFE + 1, *hinten = SPAD_KOEPFE + OTN - 1; int wx = 0, wy = 0; if (wackel && wahl_an[O_WACKELN]) { int s = wackel > 6 ? 2 : 1, w = wackel > 2 ? 5 : 3; wx = (zufall(w) - w / 2) * s; wy = (zufall(w) - w / 2) * s; if (wackel > 8) wy += (wackel & 2 ? 1 : -1) * (wackel - 6) / 2; }     /* schwerer Stoss: vor allem auf und ab, klingt aus */
    S_START haus_malen(b); S_(0) for (int i = 1; i < MAXK; i++) if (koerper[i].da && koerper[i].nk) koerper_malen(&koerper[i], b); S_(1)
    haufen_malen(b); S_(2) truemmer_malen(b); S_(3) splitter_malen(); S_(4) staub_malen(); S_(5) dinge_malen(b); oben_malen(vorn - 1); spiel_malen(vorn); S_(6) band_malen(); S_(7) wucht_malen(vorn); S_(8) wetter_malen(vorn); blitz_malen(vorn); welle_malen(vorn + 1, b);
    if (innen_an || innen_schnitt) { innen_boden(hinten); innen_einrichtung(); } if (!innen_an || !innen_drin) schatten_malen(hinten); S_(9) sand_gemerkt(hinten, zustand == Z_AUFTAKT && uhr < 28 ? 0xa0a0a0 : 0x808080, b); S_(10) boden_malen(hinten, b); S_(11) himmel_malen(hinten, b, wx, wy); koepfe_ende(b); u32 n = (u32)(frei - speicher[b]); if (n > max_frei) max_frei = n; if (n > LISTE) haengt = 99;
}
#ifdef PRUEFEN
void welt_pruefen(void);
static void liste_pruefen(const u32 *k) {    /* nur im Test: Kette ablaufen, Worte zaehlen */
    u32 n = 0, w = 0; for (;;) { u32 h = *k; w += (h >> 24) + 1; if ((h & 0xffffff) == 0xffffff) break; if (++n > 20000 || (h & 0x3) || (h & 0xffffff) < 0x10000 || (h & 0xffffff) > 0x1fffff) { haengt = 100 + n; return; } k = (const u32 *)(0x80000000 | (h & 0xffffff)); } liste_worte = w;
}
#endif
void neu_laden(int plan) { gpu_warten(); Zeit t = zeit(); spiel_start(plan); laden_takte = takte(t, zeit()); pakete_nachziehen(0); pakete_nachziehen(1); laedt = 1; }
extern u32 paket[], paket_ende[];
int main(void) {
    ps1_start(); GP1 = 0x02000000; I_STAT = ~2u; I_MASK = 1; kleid_laden(); klang_start(); for (u32 *q = paket; q < paket_ende; q++) *q = 0; stand_laden(); ton_da = 1; ablauf_start();
    malen(0); licht_hochladen(); vblank_warten(); u32 letzt = vblank_zahl, vorher = 0; int b = 0; laedt = 0;
    for (;;) {
        licht_hochladen(); if (lastsicht) last_blinken(); umgebung_bild(); t_gpu = zeit(); gpu_ende = 0; ot_zeichnen(listenkopf[b]);
        int n = b ^ 1; Zeit t0 = zeit(); u32 ta = pad_alles(); if (ta == ~0u) ta = vorher; if (modus == M_ZWEI) ta = duell_taste(ta); pad_wert = ta;
        ablauf_schritt(ta, ta & ~vorher, vorher & ~ta); vorher = ta; { static int voll_; if (mess_cpu < 560000) { voll_ = 0; karte_schritt(); } else if (++voll_ > 300 && mess_cpu < 780000) karte_schritt(); }     /* ein Sektor kostet rund 220.000 Takte: warten, bis Luft ist; faellt im Hintergrund lange etwas, nach 10 s auch so */ pad_gross = (u8)(wahl_an[O_RUETTLER] && wackel ? klemme(50 + wackel * 14, 0, 255) : 0); pad_klein = wahl_an[O_RUETTLER] && wackel > 2;
        Zeit t1 = zeit(); gpu_blick(1); pakete_nachziehen(n); { u32 v = takte(t0, zeit()); kern_spitze = mess_kern > kern_spitze ? mess_kern : kern_spitze - (kern_spitze >> 3); v += kern_spitze < 130000 ? kern_spitze : 130000; if (sh_an) v += 50000;      /* Geld, Regie und Preisschilder kommen noch dazu */ knapp = (v > 420000) + (v > 490000); eilig = v > 400000 || mess_cpu > 940000; if (mess_cpu > 960000 && !knapp) knapp = 1; if (!knapp && kern_spitze > 290000) knapp = 1; if (grossknall) { grossknall--; knapp = 2; eilig = 1; } } malen(n); gpu_blick(1); Zeit t2 = zeit(); bild_bisher = takte(t0, t2); if (!stillstand && !eingefroren && (!sh_an || sh_laeuft)) bruecke_statik(); Zeit t3 = zeit(); gpu_blick(1);
        mess_spiel = takte(t0, t1); mess_mal = takte(t1, t2); mess_kern = takte(t2, t3); mess_cpu = takte(t0, t3);
        { u32 v = vblank_zahl; while (gpu_blick(0), !gpu_ende) if (vblank_zahl - v > 8) { haengt++; gpu_ende = 1; D2_CHCR = 0; GP1 = 0x01000000; break; } }     /* Sicherheitsnetz */
#ifdef PRUEFEN
        liste_pruefen(listenkopf[n]); if (bild_nr % 16 == 7) welt_pruefen();
#endif
        if (bild_nr > 2 && !laedt) { if (mess_cpu > max_cpu) { SPITZE_ max_cpu = mess_cpu; max_cpu_bild = bild_nr; } if (mess_gpu > max_gpu && !gpu_grob) { max_gpu = mess_gpu; max_gpu_bild = bild_nr; } if (mess_mal > max_mal) max_mal = mess_mal; if (mess_spiel > max_spiel) max_spiel = mess_spiel; summe_cpu += mess_cpu >> 8; summe_gpu += mess_gpu >> 8; }
        { volatile u16 *q = verlauf[bild_nr % 600]; q[0] = (u16)(mess_cpu >> 8); q[1] = (u16)(gpu_grob ? 0 : mess_gpu >> 8); q[2] = (u16)(mess_kern >> 8); q[3] = (u16)(koerper_takte >> 8); q[4] = (u16)(mess_mal >> 8); q[5] = (u16)(mess_spiel >> 8); q[6] = (u16)bild_nr; q[7] = (u16)(n_koerper | (u32)anzeige_sparen << 8); }
        if (vblank_zahl - letzt >= 2) { if (!laedt) { verpasst++; verpasst_bild = bild_nr; } vblank_warten(); } else while (vblank_zahl - letzt < 2) {}
        laedt = 0; letzt = vblank_zahl; bild_zeigen(b); b = n; bild_nr++;
    }
}
