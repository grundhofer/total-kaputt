/* Nur Mac: lv_uebergabe fuer spieler.c, aber mit den Regeln dieses Spiels (uebergabe_ps1.c, samt der Abweichung fuer frei kippende Stuecke). */
#include "uebergabe_ps1.c"
#undef st_entfernen
void ue_entfernen(u16 c) { st_entfernen(c); }
void ue_uebergabe(const LvLevel *l, void (*melden)(const StStueck *s)) {
    StStueck s; StBlock b; u8 k; (void)l;
    for (;;) {
        if ((k = koe_neu()) == 255) return; if (!st_stueck(&s)) { koe_neu_fertig(0, 0, 0); return; }
        ue_anfang(); while (st_stueck_block(&b)) ue_block(&b); if (melden) melden(&s); if (st_n > LV_BROESEL) while (!ue_rechnen(&s, k)) {}
        for (int i = 0; i < st_n; i++) { u16 c; if (ue_hole(i, &c) || st_n <= LV_BROESEL) koe_neu_block(c); }
        koe_neu_fertig(s.kx, s.kz, (u8)s.kippt); broesel[k] = st_n <= LV_BROESEL;
        if (quetsch_n) { k = koe_neu(); for (int q = 0; q < quetsch_n; q++) if (k == 255) koe_weg(quetsch[q]); else koe_neu_block(quetsch[q]); if (k != 255) { koe_neu_fertig(0, 0, 0); broesel[k] = 1; } }
    }
}
