/* Hoerprobe N64: spielt den gemeinsamen Plan ab. TEIL kommt aus dem Makefile. */
#include "messen.h"
#include "../../probe/plan.h"
volatile uint32_t pruef_bereit, bild, takt_max, frei_vorher, frei_nachher;
static volatile uint32_t vi;
static void zaehle(void) { vi++; }
MESS_PLATZ(ton);
int main(void)
{
	debug_init_isviewer();
	dfs_init(DFS_DEFAULT_LOCATION);
	display_init(RESOLUTION_320x240, DEPTH_16_BPP, 2, GAMMA_NONE, FILTERS_RESAMPLE);
	heap_stats_t h; sys_get_heap_stats(&h); frei_vorher = h.used;
	ton_start();
	sys_get_heap_stats(&h); frei_nachher = h.used;
	register_VI_handler(zaehle);
	pruef_bereit = PRUEF_LOS;
	for (;;) {
		uint32_t v = vi;
		while (vi == v) {}
		MESS_AN(ton);
		plan_schritt(bild > 60000 ? 60000 : bild);
		ton_takt();
		MESS_AUS(ton);
		bild++;
	}
}
