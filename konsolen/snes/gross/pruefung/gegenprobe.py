"""Zweite Meinung: spielt eine in Mesen mit dem Pad gespielte Partie in bsnes nach. gegenprobe.py LAUF [LAUF ...], z. B. gegenprobe.py partie-1A frei
Knoepfe aus build/lauf-NAME/pad.txt (schreibt plaene/spieler.lua). Verglichen werden Sterne, Punkte und verpasste Takte; Bild und Ton nach build/bsnes/."""
import array, os, re, struct, subprocess, sys, zlib
hier = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); kern = f'{hier}/../../../ketten/snes/bsnes'; ab = f'{hier}/build/bsnes'; os.makedirs(ab, exist_ok=True)
# Das Werkzeug der Kette merkt sich nur 64 Tastendruecke und verschluckt den Rest: eigene Fassung mit groesserer Tabelle
q = open(f'{hier}/../kette/werkzeug/zweitmeinung.c').read(); assert 'plan[64]' in q; Z = f'{ab}/zweitmeinung'
open(Z + '.c', 'w').write(q.replace('plan[64]', 'plan[4096]').replace('n_plan < 64', 'n_plan < 4096'))
subprocess.run(['clang', '-O1', '-w', f'-I{kern}/../bsnes-src/bsnes/bsnes/target-libretro', Z + '.c', '-o', Z], check=True)
sym = {m[1]: int(m[2], 16) & 0x1ffff for m in re.finditer(r'\["(\w+)"\]=\{(0x\w+)', open(f'{hier}/build/spiel/bruchlast_symbole.lua').read())}
sys.path.insert(0, f'{hier}/pruefung'); import pruefrom; ROM = f'{ab}/pruef.sfc'; pruefrom.mach(f'{hier}/build/spiel/bruchlast.sfc', f'{hier}/build/spiel/bruchlast_symbole.lua', ROM)      # wie in pruefen.sh: ohne Sprachfrage
st = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
def lauf(name, bild=None):
    T = open(f'{hier}/build/lauf-{name}/pad.txt').read().split('\n'); n = bild or int([z for z in T if z.startswith('ende')][0].split()[1]); T = [z for z in T if ':' in z]
    a = [f'{ab}/{name}.{x}' for x in ('wram', 'ppm', 'raw')]
    subprocess.run([Z, kern + '/bsnes_libretro.dylib', ROM, str(n), *a, *T], check=True, stdout=subprocess.PIPE)
    w = open(a[0], 'rb').read(); u = lambda s, i=0: w[sym[s] + 2 * i] | w[sym[s] + 2 * i + 1] << 8
    _, m, _, px = open(a[1], 'rb').read().split(b'\n', 3); b, h = map(int, m.split()); f = b // 256
    ze = b''.join(b'\0' + b''.join(px[(y * b + x) * 3:(y * b + x) * 3 + 3] for x in range(0, b, f)) for y in range(0, h, f))
    open(f'{ab}/{name}.png', 'wb').write(b'\x89PNG\r\n\x1a\n' + st(b'IHDR', struct.pack('>IIBBBBB', b // f, h // f, 8, 2, 0, 0, 0)) + st(b'IDAT', zlib.compress(ze)) + st(b'IEND', b''))
    t = array.array('h'); t.frombytes(open(a[2], 'rb').read()); s = 32040 * 2; laut = [round((sum(v * v for v in t[i:i + s:7]) / (s / 7)) ** .5) for i in range(0, len(t) - s, s)]
    print(name, 'bsnes: Sterne', [u('sterne', i) for i in range(14)], 'Punkte', [u('punkte', i) for i in range(14)], 'Schadensmodus', [u('schaden_best', i) for i in range(2)], 'Siege', [u('siege', i) for i in range(2)], 'verpasst', u('verpasst'), 'Tonbefehle verloren', w[sym['ton_verloren']], 'Bild', n)
    print('  Ton je Sekunde (Effektivwert, 32768 = voll):', *laut, ' am Anschlag:', sum(abs(v) > 32760 for v in t))
    for x in a: os.remove(x)
for n in sys.argv[1:]: lauf(*n.split('@')[:1], *map(int, n.split('@')[1:]))
os.remove(ROM)
