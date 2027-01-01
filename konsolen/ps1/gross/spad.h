/* Rechnet mit dem Stapel im lokalen Speicher der CPU (1 KB, ohne Wartezeit). Unterbrechungen haben einen eigenen Stapel.
   Nur fuer Aufrufe, die den lokalen Speicher nicht selbst benutzen und weniger als 990 Byte Stapel brauchen. Der Bau prueft das (stapel.py). */
#ifndef SPAD_H
#define SPAD_H
void spad_ruf(void (*f)(unsigned), unsigned wert);
#endif
