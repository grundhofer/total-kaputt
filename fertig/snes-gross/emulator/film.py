"""Nimmt eine Partie stumm und ohne Fenster als mp4 auf, Bild und Ton aus demselben Lauf in bsnes: film.py PAD.txt VON BIS ZIEL.mp4 [ZWISCHENORDNER]
PAD.txt ist die Mitschrift der Knoepfe aus einer Partie in Mesen (konsolen/snes/gross/build/lauf-partie-5A/pad.txt nach pruefung/partien.sh 5A).
256 x 224 Punkte, 4-fach mit harten Kanten. Mit EINZEL=1200,1300 legt es statt des Films diese Bilder als PNG neben ZIEL ab (Original, ohne Vergroesserung). DIREKT=6: fuer Mitschriften, die mit BL_DIREKT=6 ohne Titel in Haus 6 beginnen. Nur Pad 1, Partien mit zwei Pads gehen nicht."""
import os, subprocess, sys, tempfile
hier = os.path.dirname(os.path.abspath(__file__)); P = hier + '/../../..'; bs = P + '/ketten/snes/bsnes'; pad, von, bis, ziel = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
z = sys.argv[5] if len(sys.argv) > 5 else tempfile.mkdtemp()
q = open(P + '/konsolen/snes/kette/werkzeug/zweitmeinung.c').read()
def tausche(a, b): global q; assert a in q, a; q = q.replace(a, b)
tausche('plan[64]', 'plan[4096]'); tausche('n_plan < 64', 'n_plan < 4096'); tausche('foto_b = b; foto_h = h; foto_p = p;', 'foto_b = b; foto_h = h; foto_p = p; film(d, b, h, p);')
tausche('static void zeichnen(', '''static long ab;
static void film(const void *d, unsigned b, unsigned h, size_t p) { static uint8_t z[256 * 224 * 3]; unsigned f = b / 256, fy = h / 224, x, y; if (bild < ab) return;
  for (y = 0; y < 224; y++) for (x = 0; x < 256; x++) { const uint8_t *q = (const uint8_t *)d + y * fy * p; uint8_t *o = z + (y * 256 + x) * 3;
    if (format == RETRO_PIXEL_FORMAT_XRGB8888) { uint32_t w = ((const uint32_t *)q)[x * f]; o[0] = w >> 16; o[1] = w >> 8; o[2] = w; } else { uint16_t w = ((const uint16_t *)q)[x * f]; int g = format == RETRO_PIXEL_FORMAT_RGB565;
      unsigned r5 = w >> (g ? 11 : 10) & 31, g5 = g ? w >> 6 & 31 : w >> 5 & 31, b5 = w & 31; o[0] = r5 << 3 | r5 >> 2; o[1] = g5 << 3 | g5 >> 2; o[2] = b5 << 3 | b5 >> 2; } }
  fwrite(z, 1, sizeof z, stderr); }
static void zeichnen(''')
tausche('    if (!d)\n        return;\n    foto =', '    if (!d) { if (bild >= ab && foto) film(foto, foto_b, foto_h, foto_p); return; }\n    foto =')
tausche('if (l < RETRO_LOG_WARN)', 'if (1)'); tausche('n = atol(v[3]);', 'n = atol(v[3]); ab = atol(getenv("AB")); setvbuf(stderr, 0, _IOFBF, 1 << 20);')
tausche('printf("%.0f\\n", a.timing.sample_rate);', 'printf("%.6f %.6f\\n", a.timing.sample_rate, a.timing.fps); fflush(stdout);')
open(z + '/film.c', 'w').write(q); subprocess.run(['clang', '-O2', '-w', f'-I{P}/ketten/snes/bsnes-src/bsnes/bsnes/target-libretro', z + '/film.c', '-o', z + '/film'], check=True)
T = [l for l in open(pad).read().split('\n') if ':' in l]; roh = open(z + '/bild.rgb', 'wb')
sys.path.insert(0, P + '/konsolen/snes/gross/pruefung'); import pruefrom; rom = z + '/film.sfc'      # die Mitschriften beginnen beim Titel: ROM ohne Sprachfrage
pruefrom.mach(hier + '/../total-kaputt.sfc', P + '/konsolen/snes/gross/build/spiel/bruchlast_symbole.lua', rom, int(os.environ.get('DIREKT', 0)))
rate, fps = map(float, subprocess.run([z + '/film', bs + '/bsnes_libretro.dylib', rom, str(bis), z + '/wram', z + '/ppm', z + '/ton', *T], check=True, stdout=subprocess.PIPE, stderr=roh, env={**os.environ, 'AB': str(von)}, text=True).stdout.split()); roh.close()
N = 256 * 224 * 3; n = os.path.getsize(z + '/bild.rgb') / N; print('Bilder', n, 'erwartet', bis - von + 1, 'Rate', rate, fps); assert n == bis - von + 1
f = open(z + '/bild.rgb', 'rb')
if os.environ.get('EINZEL'):
    for b in map(int, os.environ['EINZEL'].split(',')):
        f.seek((b - von) * N); subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '256x224', '-i', '-', f'{ziel}{b}.png'], input=f.read(N), check=True)
else:
    t = open(z + '/ton', 'rb').read(); je = rate / fps; a = round((von - 1) * je) * 4; open(z + '/ton.s16', 'wb').write(t[a:round(bis * je) * 4])
    print('Ton', len(t) / 4 / rate, 's, Bilder', bis / fps, 's'); D = (bis - von + 1) / fps
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '256x224', '-r', f'{fps:.6f}', '-i', z + '/bild.rgb', '-f', 's16le', '-ar', str(round(rate)), '-ac', '2', '-i', z + '/ton.s16',
      '-vf', 'scale=1024:896:flags=neighbor,format=yuv420p', '-c:v', 'libx264', '-preset', 'slow', '-crf', '18', '-tune', 'animation', '-colorspace', 'smpte170m', '-color_primaries', 'smpte170m', '-color_trc', 'smpte170m',
      '-af', f'aresample=48000,afade=t=in:d=0.15,afade=t=out:st={D - .6:.3f}:d=0.6', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', '-shortest', ziel], check=True)
for x in ('bild.rgb', 'ton', 'ton.s16', 'wram', 'ppm', 'film', 'film.c', 'film.sfc'):
    if os.path.exists(f'{z}/{x}'): os.remove(f'{z}/{x}')
