/* Speicherplan des SNES-Kerns. Auf dem SA-1 gilt er in Bank $41 (Datenbank = $41 waehrend der Kern rechnet),
   auf dem Rechner in einem Feld von 64 KB. Beide Seiten benutzen dieselben Adressen, Abzuege lassen sich also direkt vergleichen.
   Zellindex i = (y+1)*SY + (z+1)*SZ + (x+1)*2: rundum liegt eine leere Zelle, deshalb gibt es nirgends eine Randpruefung,
   und derselbe Index trifft Byte- und Wortfelder (je zwei Byte teilen sich ein Wort). */
#ifndef PLAN_KERN_H
#define PLAN_KERN_H
#if ST_PROFIL == ST_PROFIL_SNES
#define SZ 32
#define SY 512
#define A_FELD(n) (0x2000u + (n) * 0x1400u)
#define A_SCH(n)  (0x9800u + (n) * 0x200u)
#define A_BIT(n)  (0xB200u + (n) * 0x140u)
#define A_LI    0xBE80        /* Zellen je Lage, nah nach fern */
#define A_KL    0xC4C0        /* Zellen je Lage, nach Scheiben */
#define A_UE    0xCBD0        /* ueberlastete Fugen: Zelle | Fuge/2, Schaden je Tick */
#define A_TAB   0xD200        /* Tabellen je Fugenart */
#define UE_MAX  256
#define A_ST    0xD8C0        /* Bloecke des gerade uebergebenen Bruchstuecks */
#define A_VL    0xDF00        /* Verschlungenes: Richtung zum Halt */
#define A_NL    0xE220        /* geaenderte Zellen */
#define A_ENDE  0xE860
#define A_S     0x1E00
#define A_SI1   0xF380        /* Sicherung fuer den Zug zurueck: Block und Fugen, Treffer und Fuge unten (Worte), dann seitliche Fugen (Byte) */
#define A_SI2   0xE880        /* derselbe Platz wie die Bauliste beim Laden */
#define A_SI3   0x1AE0        /* start/sa1.scm haelt $1AE0 bis $1DFF frei */
typedef u16 Reihe;
#else                          /* nur zum Pruefen auf dem Rechner: grosses Raster, 32-Bit-Reihen */
#define SZ 64
#define SY 1024
#define A_FELD(n) (0x02000 + (n) * 0x5000)
#define A_SCH(n)  (0x30000 + (n) * 0x400)
#define A_BIT(n)  (0x40000 + (n) * 0x800)
#define A_LI    0x48000
#define A_KL    0x4B000
#define A_UE    0x50000
#define A_TAB   0x52000
#define UE_MAX  1024
#define A_ST    0x54000
#define A_VL    0x56000
#define A_NL    0x58800
#define A_ENDE  0x5A800
#define A_S     0x01000
#define A_SI1   0x5B000
#define A_SI2   0x5E000
#define A_SI3   0x5F000
typedef u32 Reihe;
#endif
#define SX 2
#endif
