#!/usr/bin/env python3
"""Zweite Meinung: spielt denselben Ablauf (JSON) in einem libretro-Kern ab, ohne Fenster und ohne Ton.
Kerne: mednafen_psx (eigene, unabhaengige Zeitrechnung) und swanstation (Ableger von DuckStation).

  gegenprobe.py programm.elf ablauf.json [--kern mednafen_psx|swanstation]

VBlanks zaehlen ab dem Moment, in dem das Programm im Speicher seine Marke vblank_zahl erhoeht.
Funktionsmessung (funktionen) geht hier nicht, nur Variablen, Eingaben und Bilder."""
import argparse, ctypes as C, json, re, struct, subprocess, sys, zlib
from pathlib import Path

WURZEL = Path(__file__).resolve().parents[4]
K = WURZEL / "ketten/ps1"
# libretro-Tastennummern
TASTEN = dict(KREUZ=0, QUADRAT=1, SELECT=2, START=3, HOCH=4, RUNTER=5, LINKS=6, RECHTS=7, KREIS=8, DREIECK=9, L1=10, R1=11, L2=12, R2=13)
FMT = dict(u8="B", s8="b", u16="H", s16="h", u32="I", s32="i")
OPT = {b"beetle_psx_skip_bios": b"enabled", b"beetle_psx_internal_resolution": b"1x(native)", b"beetle_psx_renderer": b"software", b"beetle_psx_cpu_dynarec": b"disabled",
       b"beetle_psx_crop_overscan": b"disabled", b"beetle_psx_dither_mode": b"1x(native)", b"beetle_psx_pgxp_mode": b"disabled",
       b"beetle_psx_cpu_freq_scale": b"100%(native)", b"beetle_psx_gpu_overclock": b"1x(native)", b"beetle_psx_gte_overclock": b"disabled",
       b"swanstation_GPU_Renderer": b"Software", b"swanstation_BIOS_PatchFastBoot": b"true", b"swanstation_CPU_ExecutionMode": b"Interpreter",
       b"swanstation_GPU_PGXPEnable": b"false", b"swanstation_GPU_ResolutionScale": b"1"}

p = argparse.ArgumentParser()
p.add_argument("elf", type=Path); p.add_argument("ablauf", type=Path)
p.add_argument("--kern", default="mednafen_psx"); p.add_argument("--aus", type=Path)
p.add_argument("--laut", action="store_true", help="Meldungen des Kerns zeigen")
a = p.parse_args()
elf = a.elf.resolve(); ab = json.loads(a.ablauf.read_text())
aus = (a.aus or elf.parent / f"gegen_{a.ablauf.stem}_{a.kern}").resolve(); aus.mkdir(parents=True, exist_ok=True)
sym = {t[2]: int(t[0], 16) for t in (z.split() for z in subprocess.run([K / "gcc/bin/mipsel-none-elf-nm", elf],
       capture_output=True, text=True, check=True).stdout.splitlines()) if len(t) == 3}

lib = C.CDLL(str(K / f"gegenprobe/{a.kern}_libretro.dylib"))
class Spiel(C.Structure): _fields_ = [("path", C.c_char_p), ("data", C.c_void_p), ("size", C.c_size_t), ("meta", C.c_char_p)]
class Var(C.Structure): _fields_ = [("key", C.c_char_p), ("value", C.c_char_p)]
# mednafen_psx bringt ein eigenes OpenBIOS mit und nimmt es, wenn kein BIOS im Ordner liegt
system = str(K / "gegenprobe" / ("leer" if a.kern == "mednafen_psx" else "system")).encode(); ablage = str(aus).encode()
fmt = 0; gedrueckt = set(); bild = None; halten = []

@C.CFUNCTYPE(None, C.c_int, C.c_char_p)
def melden(stufe, text):                     # die Werte hinter dem Format sind hier nicht erreichbar
    if a.laut: print("  Kern:", text.decode(errors="replace").strip())

@C.CFUNCTYPE(C.c_bool, C.c_uint, C.c_void_p)
def umgebung(cmd, d):
    global fmt
    cmd &= 0xffff
    if cmd in (9, 31): C.cast(d, C.POINTER(C.c_char_p))[0] = system if cmd == 9 else ablage; return True
    if cmd == 10: fmt = C.cast(d, C.POINTER(C.c_int))[0]; return True
    if cmd == 15:
        v = C.cast(d, C.POINTER(Var))[0]
        if v.key in OPT: C.cast(d, C.POINTER(Var))[0].value = OPT[v.key]; return True
        return False
    if cmd == 27: C.cast(d, C.POINTER(C.c_void_p))[0] = C.cast(melden, C.c_void_p).value; return True
    if cmd == 17: C.cast(d, C.POINTER(C.c_bool))[0] = False; return True
    if cmd == 3: C.cast(d, C.POINTER(C.c_bool))[0] = True; return True
    return False
@C.CFUNCTYPE(None, C.c_void_p, C.c_uint, C.c_uint, C.c_size_t)
def video(d, w, h, zeile):
    global bild
    if d: bild = (w, h, zeile, C.string_at(d, zeile * h))
@C.CFUNCTYPE(None, C.c_int16, C.c_int16)
def ton1(l, r): pass
@C.CFUNCTYPE(C.c_size_t, C.c_void_p, C.c_size_t)
def ton2(d, n): return n
@C.CFUNCTYPE(None)
def abfrage(): pass
@C.CFUNCTYPE(C.c_int16, C.c_uint, C.c_uint, C.c_uint, C.c_uint)
def eingabe(port, geraet, idx, taste):
    if port or geraet != 1: return 0
    if taste == 256: return sum(1 << t for t in gedrueckt)
    return int(taste in gedrueckt)

def png(pfad):
    w, h, z, d = bild
    if fmt == 1: rgb = b"".join(bytes(b for x in range(w) for b in (d[y*z+x*4+2], d[y*z+x*4+1], d[y*z+x*4])) for y in range(h))
    else:
        v = [struct.unpack_from(f"<{w}H", d, y * z) for y in range(h)]
        s = (11, 6, 6, 3) if fmt == 2 else (10, 5, 5, 3)
        rgb = bytes(b for r in v for q in r for b in ((q >> s[0] & 31) << 3, (q >> 3 & 0xfc) if fmt == 2 else (q >> 5 & 31) << 3, (q & 31) << 3))
    roh = b"".join(b"\0" + rgb[y*w*3:(y+1)*w*3] for y in range(h))
    t = lambda n, x: struct.pack(">I", len(x)) + n + x + struct.pack(">I", zlib.crc32(n + x))
    pfad.write_bytes(b"\x89PNG\r\n\x1a\n" + t(b"IHDR", struct.pack(">2I5B", w, h, 8, 2, 0, 0, 0)) + t(b"IDAT", zlib.compress(roh)) + t(b"IEND", b""))

lib.retro_set_environment(umgebung); lib.retro_set_video_refresh(video); lib.retro_set_audio_sample(ton1)
lib.retro_set_audio_sample_batch(ton2); lib.retro_set_input_poll(abfrage); lib.retro_set_input_state(eingabe)
lib.retro_init()
exe = elf.with_suffix(".exe"); daten = exe.read_bytes()
puffer = C.create_string_buffer(daten, len(daten))
lib.retro_load_game.restype = C.c_bool; lib.retro_get_memory_data.restype = C.c_void_p
if not lib.retro_load_game(C.byref(Spiel(str(exe).encode(), C.cast(puffer, C.c_void_p), len(daten), None))):
    sys.exit("Kern nimmt das Programm nicht an")
lib.retro_set_controller_port_device(0, 1)
ram = None
def lies(name, typ):
    m = re.fullmatch(r"(\w+)(?:\[(\d+)\])?", typ); n = int(m[2] or 1)
    w = struct.unpack_from(f"<{n}{FMT[m[1]]}", C.string_at(ram + (sym[name] & 0x1fffff), n * struct.calcsize(FMT[m[1]])))
    return list(w) if m[2] else w[0]

vb = None; werte = {}; n = 0; kennung = daten[2048:2048 + 64]
while vb is None or vb < ab["dauer"]:
    lib.retro_run(); n += 1
    ram = lib.retro_get_memory_data(2)
    if vb is None:
        if n > 2500: png(aus / "startet_nicht.png"); sys.exit(f"Programm startet nicht, Bild in {aus}")
        if not ram or C.string_at(ram + 0x10000, 64) != kennung or not 0 < lies("vblank_zahl", "u32") < 100: continue
        vb = lies("vblank_zahl", "u32")
    else: vb += 1
    for v, t, d in ab.get("eingaben", []):
        if vb == v: gedrueckt.add(TASTEN[t])
        if vb == v + d: gedrueckt.discard(TASTEN[t])
    if "absturz_ursache" in sym and lies("absturz_ursache", "u32"): sys.exit(f"Absturz bei {vb}: PC {lies('absturz_pc', 'u32'):08x}")
    if vb in ab.get("lesen", []) or vb == ab["dauer"]: werte[vb] = {k: lies(k, t) for k, t in ab["variablen"].items()}
    if vb in ab.get("bilder", []) and bild: png(aus / f"bild_{vb:05d}.png")
lib.retro_unload_game(); lib.retro_deinit()
(aus / "werte.json").write_text(json.dumps(werte, indent=1))
for v, w in werte.items(): print(f"  VBlank {v}: " + ", ".join(f"{k}={x}" for k, x in w.items()))
print(f"{a.kern}: {n} Bilder gelaufen, Ablage {aus}")
