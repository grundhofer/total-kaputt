/* Hoerprobe, auf allen drei Konsolen gleich. TEIL 0: jeder Klang einzeln, 1: Einsturz, 2: Titel,
   3: Planung mit Geraeuschen, 4: gewonnen und verloren, 5: kurze Partie, vom Statikkern gerechnet (partie.h).
   plan_schritt einmal je VBlank aufrufen. */
#include "../ton.h"
#ifndef TEIL
#define TEIL 0
#endif
/* Calypsi 5.19 uebersetzt "a % b == 0" mit --target=snes falsch (prueft den Rest nicht), daher der Umweg. */
static uint8_t teilt(uint16_t a, uint16_t b) { volatile uint16_t r = a % b; return r == 0; }
#if TEIL == 0
#define PLAN_ENDE 4900u
static void plan_schritt(uint16_t t)
{
    uint16_t n = t / 160 + 1, r = t % 160;
    if (n >= TON_ANZAHL) return;
    if (n == TON_STAUB || n == TON_FEUER) { if (r == 0) ton_schleife((uint8_t)n, 127); if (r == 80) ton_schleife((uint8_t)n, 0); }
    else if (r == 0) ton_spiele((uint8_t)n, 127, 8, 0);
}
#elif TEIL == 1
#define PLAN_ENDE 960u
static uint16_t plan_z = 0x1234;
static uint8_t plan_w(uint8_t n) { plan_z = (uint16_t)((plan_z >> 1) ^ ((plan_z & 1) ? 0xB400u : 0u)); return (uint8_t)((plan_z & 255) % n); }
static void plan_schritt(uint16_t t)
{
    static const uint8_t bruch[8] = {TON_BRUCH_ZIEGEL, TON_BRUCH_ZIEGEL, TON_BRUCH_HOLZ, TON_BRUCH_ZIEGEL, TON_BRUCH_BETON, TON_BRUCH_GLAS, TON_BRUCH_ZIEGEL, TON_BRUCH_HOLZ};
    switch (t) {
    case 10: case 50: ton_spiele(TON_HAMMER_ZIEGEL, 127, 9, 0); ton_spiele(TON_KNISTERN_1, 127, 9, 0); break;
    case 90: ton_spiele(TON_KANONE, 127, 3, 0); break;
    case 105: ton_spiele(TON_BRUCH_ZIEGEL, 127, 9, -2); ton_spiele(TON_RIESELN, 127, 9, 0); break;
    case 130: ton_spiele(TON_KNISTERN_2, 127, 8, 0); break;
    case 150: ton_spiele(TON_KNARREN_1, 127, 6, 0); break;
    case 185: ton_spiele(TON_AECHZEN_1, 127, 10, 0); break;
    case 215: ton_spiele(TON_KNARREN_2, 127, 9, -1); break;
    case 240: case 260: case 280: ton_spiele(TON_PIEP, 127, 8, 0); break;
    case 300: ton_spiele(TON_KNALL_LANG, 127, 8, 0); ton_spiele(TON_KNALL_NAH, 70, 8, 3); break;
    case 350: ton_spiele(TON_KNISTERN_3, 127, 7, 0); break;
    case 375: ton_spiele(TON_AECHZEN_3, 127, 9, 0); break;
    case 395: ton_spiele(TON_KNARREN_3, 127, 6, 0); break;
    case 470: ton_schleife(TON_STAUB, 100); break;
    case 530: case 590: ton_spiele(TON_AUFPRALL_GROSS, 127, (uint8_t)(t / 60 - 2), 0); break;
    case 640: ton_schleife(TON_STAUB, 60); ton_spiele(TON_RIESELN, 127, 5, 0); ton_schleife(TON_FEUER, 127); break;
    case 690: ton_spiele(TON_RIESELN, 90, 11, 2); break;
    case 720: ton_schleife(TON_STAUB, 0); break;
    case 750: ton_schleife(TON_STAUB, 60); break;          /* noch im Ausklingen: muss wiederkommen */
    case 900: ton_schleife(TON_STAUB, 0); break;
    case 820: ton_schleife(TON_FEUER, 0); break;
    }
    if (t >= 450 && t < 640) {
        if (teilt(t, 5)) ton_spiele(bruch[plan_w(8)], (uint8_t)(80 + plan_w(48)), (uint8_t)(3 + plan_w(11)), (int8_t)(plan_w(7) - 3));
        if (teilt(t, 9)) ton_spiele(plan_w(3) ? TON_AUFPRALL_KLEIN : TON_AUFPRALL_MITTEL, 127, (uint8_t)(3 + plan_w(11)), (int8_t)(plan_w(5) - 2));
    }
}
#elif TEIL == 2
#define PLAN_ENDE 4700u
static void plan_schritt(uint16_t t)
{
    if (t == 5) ton_musik(MUSIK_TITEL, 200);
    if (t == 4500) ton_musik_aus(4);
}
#elif TEIL == 3
#define PLAN_ENDE 4400u
static void plan_schritt(uint16_t t)
{
    if (t == 5) ton_musik(MUSIK_PLANUNG, 200);
    if (t > 600 && t < 1500 && teilt(t, 90)) ton_spiele(TON_MENUE_WAHL, 127, 8, 0);
    if (t == 1520) ton_spiele(TON_LADUNG, 127, 9, 0);
    if (t == 1600) ton_spiele(TON_KNARREN_1, 127, 5, 0);
    if (t == 1700) ton_spiele(TON_AECHZEN_1, 127, 11, 0);
}
#elif TEIL == 5
#include "partie.h"
#define PLAN_ENDE 1900u
static void plan_schritt(uint16_t t)
{
    static uint16_t n;
    if (t == 5) ton_musik(MUSIK_PLANUNG, 200);
    if (t == 90 || t == 150) ton_spiele(TON_LADUNG, 127, 8, 0);
    if (t == 210) ton_musik_aus(4);
    if (t == 300 || t == 340 || t == 380) ton_spiele(TON_PIEP, 127, 8, t == 380 ? 5 : 0);
    while (n < PARTIE_ZAHL && partie[n].bild == t) {
        if (partie[n].nr > 100) ton_schleife((uint8_t)(partie[n].nr - 100), partie[n].laut);
        else ton_spiele(partie[n].nr, partie[n].laut, partie[n].seite, partie[n].stufe);
        n++;
    }
}
#else
#define PLAN_ENDE 700u
static void plan_schritt(uint16_t t)
{
    if (t == 5) ton_musik(MUSIK_GEWONNEN, 200);
    if (t == 230 || t == 255 || t == 280) ton_spiele(TON_STERN, 127, 8, (int8_t)((t - 230) / 25 * 2));
    if (t == 340) ton_musik(MUSIK_VERLOREN, 200);
}
#endif
