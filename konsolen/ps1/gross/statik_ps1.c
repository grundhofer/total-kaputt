/* Bindet den gemeinsamen Statikkern unveraendert ein (Raster 24 breit, siehe breit.py) und ergaenzt eine Auskunft:
   Der Kern rechnet eine Lage immer am Stueck, eine volle Decke kostet rund 375.000 Takte. Wer das vorher weiss, spart im selben Bild anderswo. */
#include "../../../kern2/kern/src/statik.c"
int st_schwer(void) { return S.hol == ST_KEINE && !S.warte && S.phase == P_FLUSS && S.y && S.voll[S.y - 1] > 90; }
int st_lose_(void) { return S.lose; }     /* nur fuers Protokoll */
