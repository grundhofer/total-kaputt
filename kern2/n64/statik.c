/* Statikkern fuer das N64: derselbe Kern wie kern/src/statik.c, nur ist eine Lage teilbar (lage_n64.h).
   Uebersetzen mit den Ordnern n64/, kern/src/ und kern/include/ im Suchpfad. */
#define ST_TEILBAR 1
#include "../kern/src/statik.c"
u32 st_pausen(void) { return S.pausen; }   /* so oft hat eine Lage angehalten */
