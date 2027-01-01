/* Zu zweit an einem Pad: wer das Haus umwirft, GEWINNT. C89, nur Ganzzahlen, kein malloc, 18 Byte Zustand. Kennt weder Haus noch Physik.
   Regeln:
   1. Abwechselnd genau eine Handlung. Aussetzen gibt es nicht. Wer ZZ_BEDENK Takte nicht handelt, schlaegt dort zu, wo das Kreuz steht (ZZ_ZWANG).
   2. Eine Handlung ist ein Hammerschlag (starker Schlag, Vorrat endlos), ein Kanonenschuss oder eine Ladung, die sofort zuendet. Kanone und Ladung hat jeder fuer sich.
      Der Hammer reicht nur ZZ_HOCH Bloecke hoch: sonst koennte man oben am Dach endlos Zeit schinden.
   3. Der Zug wirkt nach, bis ZZ_RUHE Takte lang alles still war. Was in dieser Zeit faellt, gehoert dem, der gehandelt hat.
   4. Eingestuerzt ist das Haus, sobald mindestens ziel Prozent des Gewichts nicht mehr stehen. Das zaehlt sofort, auch im Fallen. Teile darunter zaehlen nicht, bleiben aber fuer den naechsten weg.
   5. Unentschieden: zuege_max Zuege ohne Einsturz, nichts mehr zu treffen, oder das Haus faellt vor dem ersten Zug von selbst. */
#ifndef ZUZWEIT_H
#define ZUZWEIT_H
typedef unsigned char zz8; typedef unsigned short zz16;
enum { ZZ_HAMMER, ZZ_KANONE, ZZ_LADUNG, ZZ_ARTEN };
enum { ZZ_WAHL, ZZ_WIRKT, ZZ_ENDE };                                  /* phase */
enum { ZZ_NICHTS, ZZ_WECHSEL, ZZ_ZWANG, ZZ_SIEG, ZZ_REMIS };          /* Meldung von zz_takt */
#define ZZ_ENDLOS 255
#define ZZ_RUHE 30                       /* 1 s bei 30 Takten */
#define ZZ_LANG 1800                     /* nach 60 s wechselt der Zug auch bei Unruhe, der Nachlauf gehoert weiter dem Letzten */
#define ZZ_BEDENK 900                    /* 30 s */
#define ZZ_HOCH 4                        /* Lagen 0..3 */
#define ZZ_NIEMAND 2
typedef struct { zz8 phase, dran, letzter, sieger, zug, zuege_max, ziel, gefallen, vorrat[2][ZZ_ARTEN]; zz16 takt, ruhe; } Zuzweit;
void zz_start(Zuzweit *z, zz8 beginnt, zz8 ziel, zz8 zuege_max, zz8 kanonen, zz8 ladungen);
zz8  zz_darf(const Zuzweit *z, zz8 art, zz8 hoehe);   /* 1 = der, der dran ist, darf das */
zz8  zz_zug(Zuzweit *z, zz8 art, zz8 hoehe);          /* 1 = angenommen; die Konsole loest die Handlung danach selbst aus */
zz8  zz_takt(Zuzweit *z, zz8 gefallen, zz8 ruht, zz8 treffbar);   /* einmal je Takt. gefallen: Prozent, ruht: Kern und Koerper still, treffbar: 0 = kein Block mehr erreichbar */
#endif
