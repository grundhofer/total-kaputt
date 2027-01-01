/* Zeitmessung fuer Spiel und Pruefprogramm. Laeuft auf der Konsole und im Emulator gleich.
 *
 *   MESS_PLATZ(kern);              einmal, ausserhalb jeder Funktion
 *   MESS_AN(kern); ... MESS_AUS(kern);
 *
 * n64pruef findet alle Variablen mess_* ueber die ELF-Datei und schreibt sie als "stoppuhren"
 * in messwerte.json. Einheit im Speicher: COP0-Count, 46,875 MHz, also 2 CPU-Takte.
 */
#ifndef BRUCHLAST_MESSEN_H
#define BRUCHLAST_MESSEN_H
#include <stdint.h>
#include <libdragon.h>

/* Die ROM setzt pruef_bereit auf diesen Wert, sobald das Spiel laeuft; dann beginnt das Skript.
 * Ein fester Wert, weil an der Stelle vor dem Loeschen des BSS beliebige Reste stehen. */
#define PRUEF_LOS 0x4C4F5321

typedef struct { uint32_t beginn, letzte, groesste, anzahl; uint64_t summe; } mess_t;

#define MESS_PLATZ(n) mess_t mess_##n __attribute__((used))
#define MESS_AN(n)    (mess_##n.beginn = TICKS_READ())
#define MESS_AUS(n)   mess_aus(&mess_##n)

static inline void mess_aus(mess_t *m)
{
	uint32_t d = TICKS_READ() - m->beginn;
	m->letzte = d;
	if (d > m->groesste) m->groesste = d;
	m->anzahl++;
	m->summe += d;
}
#endif
