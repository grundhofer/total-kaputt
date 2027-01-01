/* Eich-ROM: misst Grundkosten und zeigt sie als Tabelle auf dem Schirm.
 * Zweck: dieselbe ROM auf einer echten Konsole laufen lassen und die Zahlen vergleichen.
 * Alle Werte in eich_wert[], Reihenfolge wie in name[]. */
#include <libdragon.h>
#include "messen.h"

enum { ANZ = 20 };
volatile int pruef_bereit;
volatile float eich_wert[ANZ];

static const char *const name[ANZ] = {
	"nop                 CPU-Takte", "lw Treffer, frei    CPU-Takte", "lw Treffer, benutzt CPU-Takte",
	"mult + mflo         CPU-Takte", "mul.s Kette         CPU-Takte", "div.s Kette         CPU-Takte",
	"lw Fehltreffer      CPU-Takte", "lw ohne Cache       CPU-Takte", "sw Fehltr.+Rueckschr. Takte ",
	"RSP DMA 4 KB               us",
	"Fuellen 16 Bit      ms/Schirm", "Fuellen 32 Bit      ms/Schirm", "1-Takt 16 Bit       ms/Schirm",
	"1-Takt 16 Bit +Z    ms/Schirm", "1-Takt 16 Bit +Z+Alpha  dito ", "2-Takt 16 Bit +Z    ms/Schirm",
	"1-Takt 32 Bit +Z    ms/Schirm", "1-Takt 32 Bit +Z+Alpha  dito ", "Dreieck 8x8 RSP+RDP us/Stueck",
	"Dreieck 2x2 RSP+RDP us/Stueck",
};

#define R4(x) x x x x
#define R64(x) R4(R4(R4(x)))
#define CPU_TEST(n, je, vorher, befehl, ...) do { \
	uint32_t b = ~0u; \
	for (int l = 0; l < 8; l++) { \
		uint32_t t0 = TICKS_READ(); \
		asm volatile(".set push\n.set noreorder\n" vorher R64(R4(befehl)) ".set pop\n" __VA_ARGS__); \
		uint32_t d = TICKS_READ() - t0; \
		if (d < b) b = d; \
	} \
	eich_wert[n] = b * 2.0f / (256 * (je)); } while (0)

static uint32_t __attribute__((aligned(16))) feld[64 * 1024 / 4];

static void cpu_messen(void)
{
	uint32_t *p = feld;
	(void)*(volatile uint32_t *)p;
	disable_interrupts();
	CPU_TEST(0, 1, "", "nop\n", ::: "memory");
	CPU_TEST(1, 1, "", "lw $8, 0(%0)\n", :: "r"(p) : "$8");
	CPU_TEST(2, 1, "", "lw $8, 0(%0)\naddu $9, $8, $8\n", :: "r"(p) : "$8", "$9");
	CPU_TEST(3, 1, "", "mult %0, %0\nmflo $8\n", :: "r"(p) : "$8", "hi", "lo");
	CPU_TEST(4, 1, "mtc1 $0, $f4\nnop\n", "mul.s $f4, $f4, $f4\n", ::: "$f4");
	CPU_TEST(5, 1, "lui $8, 0x3f80\nmtc1 $8, $f4\nnop\n", "div.s $f4, $f4, $f4\n", ::: "$f4", "$8");
	uint32_t n = 4096, t0;
	data_cache_writeback_invalidate_all();
	t0 = TICKS_READ();
	for (volatile uint32_t *q = feld; q < feld + n * 4; q += 16)
		{ (void)q[0]; (void)q[4]; (void)q[8]; (void)q[12]; }
	eich_wert[6] = (TICKS_READ() - t0) * 2.0f / n;
	volatile uint32_t *u = UncachedAddr(feld);
	t0 = TICKS_READ();
	for (int i = 0; i < 256; i++) { (void)u[0]; (void)u[64]; (void)u[128]; (void)u[192]; }
	eich_wert[7] = (TICKS_READ() - t0) * 2.0f / 1024;
	for (int r = 0; r < 2; r++) {
		t0 = TICKS_READ();
		for (volatile uint32_t *q = feld; q < feld + n * 4; q += 16)
			q[0] = q[4] = q[8] = q[12] = 1;
		eich_wert[8] = (TICKS_READ() - t0) * 2.0f / n;
	}
	enable_interrupts();
	data_cache_writeback_invalidate_all();
}

static void rsp_messen(void)
{
	rspq_wait();
	disable_interrupts();
	uint32_t t0 = TICKS_READ();
	*SP_DMA_SPADDR = 0;     /* DMEM, nur lesen: Inhalt bleibt unveraendert */
	*SP_DMA_RAMADDR = PhysicalAddr(feld);
	*SP_DMA_WRLEN = 4096 - 1;
	while (*SP_DMA_BUSY) {}
	eich_wert[9] = TICKS_READ() - t0;
	eich_wert[9] = eich_wert[9] / (TICKS_PER_SECOND / 1e6f);
	enable_interrupts();
}

static void viereck(float x0, float y0, float x1, float y1)
{
	float a[] = {x0, y0, 0.5f}, b[] = {x1, y0, 0.5f}, c[] = {x0, y1, 0.5f}, d[] = {x1, y1, 0.5f};
	rdpq_triangle(&TRIFMT_ZBUF, a, b, c);
	rdpq_triangle(&TRIFMT_ZBUF, b, d, c);
}

static void rdp_messen(int n, surface_t *ziel, surface_t *z, int art)
{
	enum { MAL = 16 };
	rdpq_attach(ziel, z);
	if (art == 0) rdpq_set_mode_fill(RGBA32(0, 0, 60, 255));
	else {
		rdpq_set_mode_standard();
		rdpq_mode_combiner(art == 4 ? RDPQ_COMBINER2((0,0,0,PRIM),(0,0,0,PRIM),(0,0,0,COMBINED),(0,0,0,COMBINED)) : RDPQ_COMBINER_FLAT);
		if (art == 3) rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
		rdpq_mode_zbuf(art >= 2, art == 2 || art == 4);
		rdpq_set_prim_color(RGBA32(20, 30, 80, 128));
	}
	rspq_wait();
	uint32_t t0 = TICKS_READ();
	for (int i = 0; i < MAL; i++) {
		if (art == 0) rdpq_fill_rectangle(0, 0, 320, 240);
		else viereck(0, 0, 320, 240);
	}
	rspq_wait();
	eich_wert[n] = (TICKS_READ() - t0) / (TICKS_PER_SECOND / 1e3f) / MAL;
	rdpq_detach_wait();
}

static void dreiecke_messen(int n, surface_t *ziel, surface_t *z, int kante)
{
	enum { ANZAHL = 1024 };
	rdpq_attach(ziel, z);
	rdpq_set_mode_standard();
	rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
	rdpq_mode_zbuf(true, true);
	rspq_block_begin();                 /* CPU bleibt draussen; der RSP rechnet die Kanten mit */
	for (int i = 0; i < ANZAHL / 2; i++) {
		int x = i % 32 * 10, y = i / 32 * 10;
		viereck(x, y, x + kante, y + kante);
	}
	rspq_block_t *b = rspq_block_end();
	rspq_wait();
	uint32_t t0 = TICKS_READ();
	rspq_block_run(b);
	rspq_wait();
	eich_wert[n] = (TICKS_READ() - t0) / (TICKS_PER_SECOND / 1e6f) / ANZAHL;
	rspq_block_free(b);
	rdpq_detach_wait();
}

int main(void)
{
	debug_init_isviewer();
	display_init(RESOLUTION_320x240, DEPTH_16_BPP, 2, GAMMA_NONE, FILTERS_RESAMPLE);
	rdpq_init();
	rdpq_text_register_font(1, rdpq_font_load_builtin(FONT_BUILTIN_DEBUG_MONO));
	surface_t s16 = surface_alloc(FMT_RGBA16, 320, 240), s32 = surface_alloc(FMT_RGBA32, 320, 240);
	surface_t *z = display_get_zbuf();

	cpu_messen();
	rsp_messen();
	rdp_messen(10, &s16, NULL, 0);
	rdp_messen(11, &s32, NULL, 0);
	rdp_messen(12, &s16, NULL, 1);
	rdp_messen(13, &s16, z, 2);
	rdp_messen(14, &s16, z, 3);
	rdp_messen(15, &s16, z, 4);
	rdp_messen(16, &s32, z, 2);
	rdp_messen(17, &s32, z, 3);
	dreiecke_messen(18, &s16, z, 8);
	dreiecke_messen(19, &s16, z, 2);

	for (int i = 0; i < ANZ; i++) debugf("%2d %s %8.3f\n", i, name[i], eich_wert[i]);
	for (;;) {
		rdpq_attach_clear(display_get(), NULL);
		rdpq_text_printf(NULL, 1, 12, 14, "Bruchlast N64-Eichung");
		for (int i = 0; i < ANZ; i++)
			rdpq_text_printf(NULL, 1, 12, 26 + i * 10, "%s %8.3f", name[i], eich_wert[i]);
		rdpq_detach_show();
		pruef_bereit = PRUEF_LOS;
	}
}
