/* Spielarten, Levellisten und Werkzeuge in EINER Tabelle (modus.c). So kommt eine Spielart dazu, ohne main.c oder modus.c zu aendern:
 *   In einer EIGENEN Datei  const modus_t modus_zufuss = {...};  anlegen und die Datei ins Makefile setzen. Mehr nicht.
 * Alle Namen der Spielarten sind hier schwach angemeldet (NOCH): Fehlt die Datei, ist die Adresse 0 und der Eintrag bleibt unsichtbar.
 * Dasselbe gilt fuer zusaetzliche Levellisten (liste_*) und Werkzeuge (werkzeug_*). Jeder Rueckruf darf 0 sein, dann gilt das Uebliche. */
#pragma once
#include "pad.h"
#include "anzeige.h"
#include "klang.h"
#define NOCH __attribute__((weak))

/* ---- Levellisten ---- */
/* Speicherplaetze im EEPROM, 3 Byte je Platz. Eine vergebene Nummer nie wieder umwidmen */
enum { MERK_AUFTRAG = 0, MERK_ZUFUSS = 24, MERK_SCHADEN = 32, MERK_FREI_40 = 40, MERK_PLAETZE = 48, MERK_KEINER = 255 };
typedef struct {
	uint8_t haus;                         /* Nummer in LV[], geht an ab_laden */
	uint8_t merk;                         /* Speicherplatz fuer Sterne und Bestwert, MERK_KEINER = wird nicht gemerkt */
	int16_t name, satz, satz2, tipp;      /* Texte T_..., 0 = keiner. satz2: zweite Zeile */
} platz_t;
typedef struct { const platz_t *platz; uint8_t n; } liste_t;
enum { LISTEN = 6, WAHL_SEITE = 8, WAHL_HOECHSTENS = 24 };

/* ---- Spielart ---- */
enum { MO_AUFTRAG, MO_ZUFUSS, MO_SCHADEN, MO_ZUZWEIT, MO_FREI, MODI };
typedef struct {
	uint8_t nr;                           /* MO_... */
	int16_t name, satz;                   /* Menue: Name und ein Satz darunter */
	const liste_t *liste[LISTEN];         /* der Reihe nach aneinandergehaengt, 0-Eintraege werden uebersprungen */
	uint8_t frei;                         /* fuer ab_laden: 0 = Vorrat, Kosten und Urteil des Levels, 1 = unbegrenzt ohne Urteil, 2 = wie 1, aber Feuer nur, wo das Level feuer hat */
	uint8_t auftakt;                      /* 1 = vor dem Spiel Name, Satz und Ziel zeigen, das Haus leuchtet auf */
	void (*wahl)(const platz_t *p);       /* Levelwahl: eigene Zeilen statt Satz, Ziel und Sparsam. Platz: y 184 bis 212 */
	void (*start)(const platz_t *p);      /* nach jedem Beginn und Neubeginn: das Haus steht, ab.tick ist 0 */
	kamera_t (*kamera)(void);             /* statt der Spielkamera */
	void (*tasten)(const kamera_t *k);    /* je Bild, statt der ueblichen Spieltasten. Werkzeug anwenden: sp_anwenden */
	uint8_t (*darf)(int werkzeug, const treffer_t *z);      /* vor jedem Eingriff: 0 = nein (Meldung selbst ausgeben), 1 = ja, 2 = ja, Hammer immer stark */
	void (*getan)(int werkzeug);          /* gleich nach einem angenommenen Eingriff */
	int  (*rest)(int werkzeug);           /* eigener Vorrat: -1 = unbegrenzt, 0 = leer */
	void (*tick)(void);                   /* nach jedem Tick des Spielkerns, 30 je Sekunde Spielzeit */
	uint8_t (*werten)(void);              /* je Bild im Spiel, statt der ueblichen Wertung: 1 = fertig, weiter zu ergebnis */
	void (*zeichnen)(const kamera_t *k);  /* statt der ueblichen Anzeige; laeuft auch hinter den Filmbalken (sp_film() fragen) */
	void (*ergebnis)(void);               /* Ergebnisbild je Bild, statt des ueblichen. Verlassen: sp_nochmal, sp_laden, sp_wahl, sp_menue */
	void (*szene)(int p, const float auge[3]);      /* 3D nach Haus, Schutt und Stuecken, vor Splittern und Staub. Kamera steht, sonst ist nichts gesetzt: Modus, Zeichenart und Matrix selbst setzen, eigene Matrix wieder abheben. Aufraeumen muss man sonst nichts */
	void (*ende)(void);                   /* Spielart wird verlassen */
} modus_t;
extern const modus_t modus_auftrag, modus_zuzweit, modus_frei;
extern const modus_t modus_zufuss NOCH;   /* begehen */
extern const modus_t modus_schaden NOCH;  /* schaden */
/* weitere Haeuser unter "Auftraege", nach den Leveln 1 bis 8 */
extern const liste_t liste_haeuser NOCH;  /* Bruecke, Wasserturm, Kirche, Silo */
extern const liste_t liste_stahl NOCH;    /* stahl */
extern const liste_t liste_extra NOCH;    /* Haelfte abreissen, Fassade retten, Kettenreaktion */
extern const liste_t liste_haupt, liste_zweit;

extern const modus_t *modus;              /* der gewaehlte, nie 0 */
int  modi_da(void);                       /* Zahl der sichtbaren Eintraege */
const modus_t *modus_nr(int i);           /* der i-te sichtbare */
int  platz_zahl(const modus_t *m);
const platz_t *platz_nr(const modus_t *m, int i);

/* ---- Werkzeuge ---- */
typedef struct {
	uint8_t nr;                           /* LV_HAMMER, LV_KANONE, LV_LADUNG, neue wie in kern2/level/level.h */
	uint8_t art, bild;                    /* zeichenbild(art, bild, ...) 28 x 28 Punkte */
	int16_t hilfe;                        /* Zeile unten rechts, z. B. "A SCHNEIDEN" */
	int  (*rest)(void);                   /* Vorrat: 0 = leer, -1 = unbegrenzt. 0 als Zeiger: ab_rest(nr) */
	bool (*dabei)(void);                  /* gibt es das Werkzeug in diesem Haus? 0 als Zeiger: Vorrat des Levels */
	void (*tun)(const kamera_t *k, bool stark);      /* A losgelassen. 0 als Zeiger: die drei alten in main.c */
	void (*halten)(const kamera_t *k, int vi);       /* je Bild, solange A gehalten ist (vi = Dauer); fuer Werkzeuge, die beim Halten arbeiten */
	void (*zeichnen)(const kamera_t *k);             /* Zusatz in der Anzeige, solange es gewaehlt ist */
} werkzeug_t;
extern const werkzeug_t werkzeug_brenner NOCH, werkzeug_seil NOCH, werkzeug_stuetze NOCH, werkzeug_birne NOCH;
enum { WERKZEUGE = 7 };
extern const werkzeug_t *const WERKZEUG[WERKZEUGE];      /* Reihenfolge der Taste B; schwache Eintraege koennen 0 sein */
const werkzeug_t *werkzeug_mit(int nr);
bool werkzeug_dabei(const werkzeug_t *w);
int  werkzeug_rest(const werkzeug_t *w);

/* ---- Zugriff auf den Ablauf in main.c ---- */
enum { TITEL, MENUE, OPTIONEN, WAHL, AUFTAKT, SPIEL, PAUSE, ERGEBNIS, FUSS };      /* FUSS: alles nach der Levelwahl in zufuss.c */
kamera_t *sp_kamera(void);                /* Blick des Spielers, vor Regie und Wackeln */
pad_t *sp_pad(void);
treffer_t *sp_ziel(void);                 /* was das Zielkreuz trifft */
void sp_zeiger(float *x, float *y);       void sp_zeiger_setzen(float x, float y);
int  sp_werkzeug(void);                   void sp_werkzeug_setzen(int nr);
int  sp_zustand(void);  int sp_zeit(void);      /* Zeit im Zustand in VI */
unsigned sp_vi(void);                     /* VI seit dem Start, wie im Pruefskript */
int  sp_vis(void);                        /* so viele VI dauerte das letzte Bild */
int  sp_platz(void);                      /* Nummer in der Levelliste */
int  sp_last(void);                       /* hoechste Last eines Blocks, 128 = bricht; alle 16 Bilder neu */
bool sp_film(void);                       /* Filmbalken: Zeitlupe oder Regie */
void sp_ziel_heim(const kamera_t *k);     /* Kreuz auf das Haus */
void sp_spielen(const kamera_t *k);       /* die ueblichen Spieltasten */
void sp_schauen(const kamera_t *k);       /* dasselbe, aber nur Kamera und Kreuz: A, B, Z und Zug zurueck tun nichts */
void sp_zuenden(void);                    /* alle gelegten Ladungen sofort */
void sp_ruhe(void);                       /* der Zug ist vorbei: Planungsmusik kommt wieder */
void sp_hud(const kamera_t *k);           /* die uebliche Anzeige */
void sp_anwenden(const kamera_t *k, bool stark);      /* Werkzeug am Ziel, fragt darf und meldet getan */
void sp_melden(int text, uint32_t farbe, int vi);
void sp_meldung_zeichnen(void);
bool sp_meldung_da(void);             /* steht gerade eine da? Dann dort nichts anderes hinschreiben: Schrift liegt immer ueber allen Kaesten */
void sp_ton(int nr);
void ton_piep(int stufe);
void sp_nochmal(void);                    /* dasselbe Haus von vorn */
void sp_laden(int platz);                 /* Haus aus der Liste laden, dann weiter wie nach der Levelwahl */
void sp_wahl(void); void sp_menue(void);
void sp_pads(uint8_t bits);               /* wer steuert: 1 = Anschluss 1, 2 = Anschluss 2, 3 = beide zusammen. Beim Verlassen der Spielart wieder 1 */
bool sp_pad_da(int anschluss);            /* 0 oder 1 */
bool sp_sterne(int merk, uint8_t sterne, uint16_t punkte);      /* merken und speichern; true = neuer Bestwert */
