#!/usr/bin/env python3
"""Wie weit stimmen die Takte des Emulators mit echten Konsolen ueberein?
Baut zwei Messprogramme aus nugget (MIT), laesst sie in PCSX-Redux laufen und vergleicht mit den Werten,
die das Projekt auf echten Geraeten gemessen hat: bus-timing (CPU, fuenf Konsolen) und gpu-timing (SCPH-1000 alte GPU, SCPH-5501 neue GPU).
Schreibt ketten/ps1/zeitpruefung.json."""
import json, os, statistics as st, subprocess, sys
from pathlib import Path

W = Path(__file__).resolve().parents[4]; K = W / "ketten/ps1"; N = K / "nugget/tests"
R = K / "redux/PCSX-Redux.app/Contents"
AB = K / "zeitpruefung"; AB.mkdir(exist_ok=True)
umg = dict(os.environ, PATH=f"{K/'gcc/bin'}:{os.environ['PATH']}", SDL_AUDIO_DRIVER="dummy", SDL_VIDEO_DRIVER="dummy")

def bauen(ordner):
    r = subprocess.run(["make", "-C", N / ordner, "TYPE=ps-exe", "all"], env=umg, capture_output=True, text=True)
    if r.returncode: sys.exit(r.stdout[-1500:] + r.stderr[-3000:])
    return next((N / ordner).glob("*.ps-exe"))

def laufen(exe, name, frist, genau=True):
    lua = AB / "ende.lua"
    lua.write_text("PCSX.settings.spu.Speed = 0\n")
    bef = [R / "MacOS/PCSX-Redux", "-no-ui", "-testmode", "-safe", f"-portable={AB}", f"-memcard1={AB/'a.mcd'}", f"-memcard2={AB/'b.mcd'}",
           f"-bios={R/'Resources/share/pcsx-redux/resources/openbios.bin'}", "-fastboot", "-2mb", "-softgpu", "-interpreter",
           "-no-gdb", "-no-webserver", f"-loadexe={exe}", f"-dofile={lua}", "-run"]
    if genau: bef[1:1] = ["-bustiming", "-gpudrawtiming"]
    log = AB / f"{name}.log"
    p = subprocess.Popen([str(x) for x in bef], stdout=open(log, "w"), stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, env=umg, cwd=AB)
    try: p.wait(frist)
    except subprocess.TimeoutExpired: p.terminate(); p.wait(10); print(f"  {name}: Frist von {frist} s erreicht, Ausgabe bis dahin wird benutzt")
    return log.read_text(errors="replace").splitlines()

def bericht(name, paare):
    ab = [100 * (e - h) / h for e, h in paare if h]
    b = sorted(abs(x) for x in ab)
    d = dict(messungen=len(b), mittel_prozent=round(st.mean(ab), 2), median_betrag=round(st.median(b), 2),
             p95_betrag=round(b[int(len(b) * .95)], 2), groesste=round(b[-1], 2), summe_prozent=round(100 * (sum(e for e, _ in paare) / sum(h for _, h in paare) - 1), 2))
    print(f"  {name}: {d}"); return d

erg = {}
hw_cpu = json.loads((N / "cpu/bus-timing/expected.json").read_text())      # Name -> [Takte, auf allen fuenf Geraeten gleich]
exe = bauen("cpu/bus-timing")
for genau in (True, False):
    name = "cpu_genau" if genau else "cpu_einfach"
    zeilen = laufen(exe, name, 240, genau)
    emu = {t[1]: int(t[2]) for t in (z.split() for z in zeilen) if len(t) == 6 and t[0] == "T"}
    erg[name] = bericht(f"CPU {'mit' if genau else 'ohne'} -bustiming", [(emu[k], v[0]) for k, v in hw_cpu.items() if v[1] and k in emu])
    erg[name]["schluss"] = [z for z in zeilen if "BUSTIMING-DONE" in z]

def q_werte(zeilen):
    aus = {}
    for z in zeilen:
        t = z.split()
        if len(t) == 15 and t[0] == "Q" and all(x.lstrip("-").isdigit() for x in t[1:]):
            aus[tuple(t[1:11])] = int(t[12]) - int(t[14])      # Median minus Leerlauf
    return aus
exe = bauen("gpu/timing")
emu = q_werte(laufen(exe, "gpu_genau", 900))
# Felder: Art (0 Dreieck, 1 Viereck, 2 Rechteck), Verlauf, Texturbits, halbtransparent, Texturfenster, kalter Cache, roh, Maske, Breite, Hoehe
GRUPPEN = {"ohne Texturfenster und Maskenbit": lambda k: k[4] == "0" and k[7] == "0",
           "davon deckend": lambda k: k[4] == "0" and k[7] == "0" and k[3] == "0",
           "davon halbtransparent mit Textur": lambda k: k[4] == "0" and k[7] == "0" and k[3] != "0" and k[2] != "0",
           "mit Texturfenster oder Maskenbit": lambda k: k[4] != "0" or k[7] != "0"}
for geraet in ("scph5501-r3", "scph1000-r3"):
    hw = q_werte((N / f"gpu/timing/results/{geraet}.log").read_text().splitlines())
    for g, passt in GRUPPEN.items():
        paare = [(emu[k], hw[k]) for k in hw if k in emu and passt(k)]
        if paare: erg[f"gpu {geraet} {g}"] = bericht(f"GPU gegen {geraet}, {g}", paare)
(K / "zeitpruefung.json").write_text(json.dumps(erg, indent=1))
