/* Kleid des Levels: Kacheln, Farben, Himmel und Requisit aus dem ROM holen. Das Bild ist dabei aus (rund 1,5 Bilder), der Aufrufer blendet wieder auf.
   Farben (4 Fassungen) und Himmel liegen danach im WRAM: der IRQ kennt so nur eine Bank. */
#pragma clang section text="wcode"
#include "haupt.h"
extern uint16_t farb_ist;
static __far uint16_t kleid_da;                         /* Level + 1, 0 = noch keins */
__attribute__((noinline)) static void holen(uint8_t art, uint8_t ziel, uint32_t q, uint16_t n)
{ R8(0x4300) = art; R8(0x4301) = ziel; R16(0x4302) = (uint16_t)q; R8(0x4304) = (uint8_t)(q >> 16); R16(0x4305) = n; MDMAEN = 1; }
static void ins_wram(uint16_t ziel, uint32_t q, uint16_t n) { R16(0x2181) = ziel; R8(0x2183) = 0; holen(0, 0x80, q, n); }
uint16_t kleid_laden(uint16_t nr)                       /* 1 = neu geladen, 0 = war schon da */
{
    const __far Ort *o = &ORT[nr]; uint32_t t = (uint32_t)o->tab << 16 | 1536, h = o->himmel; uint16_t i;
    if (kleid_da == nr + 1) return 0;
    kleid_da = nr + 1;
    __asm(" sei");
    INIDISP = 0x8f; HDMAEN = 0; helligkeit = 0;
    VMAIN = 0x80; VMADD = 0; for (i = 0; i < 32; i++, t += 2048) holen(1, 0x18, t, 512); holen(1, 0x18, o->k2, 16384);      /* erste Haelfte in den Luecken der Kacheltabelle */
    for (i = 0; i < 4; i++) { VMADD = 0x5680 + (i << 8); holen(1, 0x18, o->baum + (i << 7), 128); }      /* Sprite-Kachel 360, 32x32 */
    ins_wram((uint16_t)FARBEN_R, o->farben, 2048); ins_wram((uint16_t)HIMMEL, h, HIMMEL_LANG); ins_wram((uint16_t)HIMMEL_D, h + HIMMEL_LANG, HIMMEL_LANG);
    farb_ist = dunkel ? 3 : 0; farb_quelle = 0; R16(0x4312) = dunkel ? (uint16_t)HIMMEL_D : (uint16_t)HIMMEL;
    CGADD = 0; holen(0, 0x22, FARBEN_R + (dunkel ? 1536 : 0), 512);
    __asm(" cli");
    return 1;
}
