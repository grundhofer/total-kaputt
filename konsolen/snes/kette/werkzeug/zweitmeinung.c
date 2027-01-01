/* Zweitmeinung: fuehrt ein ROM im bsnes-Kern (libretro) aus, ohne Fenster und Ton.
 *
 * zweitmeinung KERN.dylib ROM.sfc BILDER WRAM.bin BILD.ppm TON.raw [von-bis:TASTE ...]
 * Tasten: b y select start up down left right a x l r. Bilder zaehlen ab 1.
 * Schreibt am Ende die 128 KB WRAM das letzte Bild und den Ton
 * (16 Bit, stereo, Rate siehe Ausgabe) als Datei. Es wird nichts abgespielt. */
#include <dlfcn.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "libretro.h"

static const char *const namen[12] = { "b", "y", "select", "start", "up", "down", "left", "right", "a", "x", "l", "r" };
static struct { long von, bis; int taste; } plan[64];
static int n_plan;
static long bild;
static enum retro_pixel_format format = RETRO_PIXEL_FORMAT_0RGB1555;
static uint8_t *foto;
static unsigned foto_b, foto_h;
static size_t foto_p;

static void melden(enum retro_log_level l, const char *f, ...)
{
    va_list a;
    if (l < RETRO_LOG_WARN)
        return;
    va_start(a, f);
    vfprintf(stderr, f, a);
    va_end(a);
}
static bool umgebung(unsigned c, void *d)
{
    switch (c) {
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: format = *(enum retro_pixel_format *)d; return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((struct retro_log_callback *)d)->log = melden; return true;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char **)d = "/nonexistent"; return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE: *(bool *)d = true; return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {          /* genaue statt schnelle Bausteine */
        struct retro_variable *v = d;
        v->value = NULL;
        if (!strcmp(v->key, "bsnes_ppu_fast") || !strcmp(v->key, "bsnes_dsp_fast") ||
            !strcmp(v->key, "bsnes_coprocessor_delayed_sync") || !strcmp(v->key, "bsnes_cpu_fastmath"))
            v->value = "OFF";
        return v->value != NULL;
    }
    }
    return false;
}
static void zeichnen(const void *d, unsigned b, unsigned h, size_t p)
{
    if (!d)
        return;
    foto = realloc(foto, p * h);
    memcpy(foto, d, p * h);
    foto_b = b; foto_h = h; foto_p = p;
}
static FILE *tonband;
static void ton(int16_t l, int16_t r) { fwrite(&l, 2, 1, tonband); fwrite(&r, 2, 1, tonband); }
static size_t toene(const int16_t *d, size_t n) { fwrite(d, 4, n, tonband); return n; }
static void abfragen(void) {}
static int16_t taste(unsigned port, unsigned geraet, unsigned idx, unsigned id)
{
    int i;
    (void)idx;
    if (port || (geraet & 255) != RETRO_DEVICE_JOYPAD)
        return 0;
    for (i = 0; i < n_plan; i++)
        if (plan[i].taste == (int)id && bild >= plan[i].von && bild <= plan[i].bis)
            return 1;
    return 0;
}

#define HOL(n) typeof(&n) p_##n = (typeof(&n))dlsym(so, #n); if (!p_##n) { fprintf(stderr, "fehlt: " #n "\n"); return 1; }

int main(int c, char **v)
{
    struct retro_game_info spiel = { 0 };
    void *so;
    FILE *f;
    long n, i;
    unsigned x, y;

    if (c < 7) { fprintf(stderr, "Aufruf steht im Quelltext\n"); return 2; }
    if (!(so = dlopen(v[1], RTLD_NOW))) { fprintf(stderr, "%s\n", dlerror()); return 1; }
    HOL(retro_set_environment) HOL(retro_set_video_refresh) HOL(retro_set_audio_sample)
    HOL(retro_set_audio_sample_batch) HOL(retro_set_input_poll) HOL(retro_set_input_state)
    HOL(retro_init) HOL(retro_load_game) HOL(retro_run) HOL(retro_get_memory_data)
    HOL(retro_get_memory_size) HOL(retro_set_controller_port_device) HOL(retro_get_system_av_info)
    n = atol(v[3]);
    for (i = 7; i < c && n_plan < 64; i++) {
        char name[16];
        if (sscanf(v[i], "%ld-%ld:%15s", &plan[n_plan].von, &plan[n_plan].bis, name) != 3) { fprintf(stderr, "Taste? %s\n", v[i]); return 2; }
        for (x = 0; x < 12 && strcmp(name, namen[x]); x++) ;
        if (x == 12) { fprintf(stderr, "Taste? %s\n", v[i]); return 2; }
        plan[n_plan++].taste = (int)x;
    }
    f = fopen(v[2], "rb");
    if (!f) { perror(v[2]); return 1; }
    fseek(f, 0, SEEK_END); spiel.size = (size_t)ftell(f); rewind(f);
    spiel.data = malloc(spiel.size);
    if (fread((void *)spiel.data, 1, spiel.size, f) != spiel.size) return 1;
    fclose(f);
    spiel.path = v[2];

    p_retro_set_environment(umgebung);
    p_retro_set_video_refresh(zeichnen);
    p_retro_set_audio_sample(ton);
    p_retro_set_audio_sample_batch(toene);
    p_retro_set_input_poll(abfragen);
    p_retro_set_input_state(taste);
    tonband = fopen(v[6], "wb");
    if (!tonband) { perror(v[6]); return 1; }
    p_retro_init();
    if (!p_retro_load_game(&spiel)) { fprintf(stderr, "ROM nicht angenommen\n"); return 1; }
    p_retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
    { struct retro_system_av_info a; p_retro_get_system_av_info(&a); printf("%.0f\n", a.timing.sample_rate); }
    for (bild = 1; bild <= n; bild++)
        p_retro_run();

    f = fopen(v[4], "wb");
    if (!f) { perror(v[4]); return 1; }
    fwrite(p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM), 1, p_retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM), f);
    fclose(f);
    f = fopen(v[5], "wb");
    if (!f) { perror(v[5]); return 1; }
    fprintf(f, "P6\n%u %u\n255\n", foto_b, foto_h);
    for (y = 0; y < foto_h; y++)
        for (x = 0; x < foto_b; x++) {
            uint8_t *q = foto + y * foto_p, rgb[3];
            if (format == RETRO_PIXEL_FORMAT_XRGB8888) {
                uint32_t w = ((uint32_t *)q)[x];
                rgb[0] = w >> 16; rgb[1] = w >> 8; rgb[2] = w;
            } else {
                uint16_t w = ((uint16_t *)q)[x];
                int g6 = format == RETRO_PIXEL_FORMAT_RGB565;
                rgb[0] = (w >> (g6 ? 11 : 10) & 31) << 3;
                rgb[1] = g6 ? (w >> 5 & 63) << 2 : (w >> 5 & 31) << 3;
                rgb[2] = (w & 31) << 3;
            }
            fwrite(rgb, 1, 3, f);
        }
    fclose(f);
    fflush(NULL);
    _Exit(0);           /* bsnes raeumt beim Entladen nicht immer sauber auf */
}
