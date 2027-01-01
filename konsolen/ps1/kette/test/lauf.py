#!/usr/bin/env python3
"""Startet ein PS1-Programm stumm und ohne Fenster in PCSX-Redux, spielt Eingaben ab, speichert Bilder,
liest Variablen, misst Takte und prueft Erwartungen. Beendet sich selbst.

  lauf.py programm.elf ablauf.json [--aus ORDNER] [--einfach] [--profil] [--ton]

Rueckgabe 0 = alles erfuellt, 1 = Erwartung verfehlt, 2 = Lauf gescheitert."""
import argparse, bisect, json, os, re, shutil, struct, subprocess, sys, time, wave, zlib
from pathlib import Path

HIER = Path(__file__).resolve().parent
WURZEL = HIER.parents[3]
K = WURZEL / "ketten/ps1"
REDUX = K / "redux/PCSX-Redux.app/Contents/MacOS/PCSX-Redux"
BIOS = K / "redux/PCSX-Redux.app/Contents/Resources/share/pcsx-redux/resources/openbios.bin"
NM = K / "gcc/bin/mipsel-none-elf-nm"
ADDR2LINE = K / "gcc/bin/mipsel-none-elf-addr2line"
TASTEN = dict(SELECT=0, START=3, HOCH=4, RECHTS=5, RUNTER=6, LINKS=7, L2=8, R2=9, L1=10, R1=11,
              DREIECK=12, KREIS=13, KREUZ=14, QUADRAT=15)
BREITE = dict(u8=1, s8=1, u16=2, s16=2, u32=4, s32=4)


def png(pfad, w, h, rgb):
    def teil(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    zeilen = b"".join(b"\0" + rgb[y * w * 3:(y + 1) * w * 3] for y in range(h))
    pfad.write_bytes(b"\x89PNG\r\n\x1a\n" + teil(b"IHDR", struct.pack(">2I5B", w, h, 8, 2, 0, 0, 0))
                     + teil(b"IDAT", zlib.compress(zeilen, 6)) + teil(b"IEND", b""))


def aus_15bit(roh):
    tab = [(v << 3) | (v >> 2) for v in range(32)]
    aus = bytearray(len(roh) // 2 * 3)
    for i, (v,) in enumerate(struct.iter_unpack("<H", roh)):
        aus[i * 3], aus[i * 3 + 1], aus[i * 3 + 2] = tab[v & 31], tab[v >> 5 & 31], tab[v >> 10 & 31]
    return bytes(aus)


def profil_lesen(pfad, nm):
    """Befehle je Funktion (ohne aufgerufene) aus der callgrind-Datei; Zeilen nach 'calls=' sind Summen und zaehlen nicht."""
    starts = sorted((int(t[0], 16), t[2]) for t in (z.split() for z in nm.splitlines()) if len(t) == 3 and t[1] in "tT")
    adressen = [a for a, _ in starts]; summe = {}; auslassen = False
    for z in pfad.read_text().splitlines():
        if z.startswith("calls="): auslassen = True
        elif z.startswith("0x"):
            if not auslassen:
                a, n = z.split(); a = int(a, 16)
                i = bisect.bisect_right(adressen, a) - 1
                name = starts[i][1] if i >= 0 and a < 0x80200000 else "(BIOS)"
                summe[name] = summe.get(name, 0) + int(n)
            auslassen = False
    return dict(sorted(summe.items(), key=lambda x: -x[1]))


def lua(w):
    if isinstance(w, bool): return "true" if w else "false"
    if isinstance(w, (int, float)): return str(w)
    if isinstance(w, str): return json.dumps(w)
    if isinstance(w, (list, tuple)): return "{" + ",".join(lua(x) for x in w) + "}"
    if isinstance(w, set): return "{" + ",".join(f"[{x}]=true" for x in sorted(w)) + "}"
    if isinstance(w, dict): return "{" + ",".join(f"{k}={lua(v)}" for k, v in w.items() if v is not None) + "}"
    raise TypeError(w)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("elf", type=Path); p.add_argument("ablauf", type=Path)
    p.add_argument("--aus", type=Path)
    p.add_argument("--einfach", action="store_true", help="ohne Bus- und GPU-Zeiten (schnell, Takte unbrauchbar)")
    p.add_argument("--profil", action="store_true", help="Befehle je Funktion zaehlen (dazu profil.callgrind)")
    p.add_argument("--ton", action="store_true", help="Ton in ton.wav schreiben (bleibt stumm)")
    p.add_argument("--frist", type=int, default=300, help="Abbruch nach so vielen Sekunden")
    a = p.parse_args()
    elf = a.elf.resolve(); ab = json.loads(a.ablauf.read_text())
    aus = (a.aus or elf.parent / ("test_" + a.ablauf.stem)).resolve()
    if aus.exists():
        if not (aus / "roh.txt").exists() and any(aus.iterdir()):
            sys.exit(f"{aus} ist kein Testordner, breche ab")
        shutil.rmtree(aus)
    aus.mkdir(parents=True)
    for f, t in ((REDUX, "Emulator"), (NM, "GCC")):
        if not f.exists(): sys.exit(f"{t} fehlt: {f} (siehe LIESMICH.md, make einrichten)")

    sym = {}
    nm = subprocess.run([NM, elf], capture_output=True, text=True, check=True).stdout
    for z in nm.splitlines():
        t = z.split()
        if len(t) == 3: sym[t[2]] = int(t[0], 16)
    variablen = []
    for name, typ in ab.get("variablen", {}).items():
        m = re.fullmatch(r"(\w+)(?:\[(\d+)\])?", typ)
        if name not in sym: sys.exit(f"Variable {name} nicht im Programm")
        variablen.append(dict(name=name, typ=m[1], breite=BREITE[m[1]], adresse=sym[name], anzahl=int(m[2] or 1)))
    funktionen = []
    for name in ab.get("funktionen", []):
        if name not in sym: sys.exit(f"Funktion {name} nicht im Programm (static? dann noinline setzen)")
        funktionen.append(dict(name=name, adresse=sym[name]))
    pruefen = ab.get("pruefen", [])
    lesen = set(ab.get("lesen", [])) | {e["bei"] for e in pruefen if "bei" in e} | {e["ab"] for e in pruefen if "ab" in e} | {ab["dauer"]}
    konfig = dict(ordner=str(aus), eintritt=struct.unpack_from("<I", elf.read_bytes(), 24)[0], dauer=ab["dauer"],
                  eingaben=[[v, TASTEN[t], d] for v, t, d in ab.get("eingaben", [])],
                  bilder=set(ab.get("bilder", [])), vram=set(ab.get("vram", [])), lesen=lesen,
                  lesen_jedes=bool(ab.get("lesen_jedes")), variablen=variablen, funktionen=funktionen,
                  absturz=sym.get("absturz_ursache"))
    (aus / "konfig.lua").write_text("KONFIG = " + lua(konfig) + "\n")

    exe = elf.with_suffix(".exe")
    bef = [str(REDUX), "-no-ui", "-testmode", "-safe", "-portable=" + str(aus), "-memcard1=" + str(aus / "karte1.mcd"),
           "-memcard2=" + str(aus / "karte2.mcd"), "-noupdate", "-bios=" + str(BIOS), "-fastboot", "-2mb", "-softgpu",
           "-interpreter", "-debugger", "-no-gdb", "-no-webserver", "-loadexe=" + str(exe),
           "-dofile=" + str(aus / "konfig.lua"), "-dofile=" + str(HIER / "lauf.lua"), "-run"]
    if not a.einfach: bef[1:1] = ["-bustiming", "-gpudrawtiming"]
    if a.profil: bef.append("-callgrind=" + str(aus / "profil.callgrind"))
    if a.ton: bef.append("-wavdump=" + str(aus / "ton.wav"))
    umgebung = dict(os.environ, SDL_AUDIO_DRIVER="dummy", SDL_VIDEO_DRIVER="dummy")
    t0 = time.time()
    with open(aus / "emulator.log", "w") as log:
        try:
            rc = subprocess.run(bef, stdout=log, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                                cwd=aus, env=umgebung, timeout=a.frist).returncode
        except subprocess.TimeoutExpired:
            rc = "Frist abgelaufen"
    dauer = time.time() - t0

    roh = (aus / "roh.txt").read_text().splitlines() if (aus / "roh.txt").exists() else []
    werte, erg = {}, dict(programm=str(elf), genaue_zeiten=not a.einfach, sekunden=round(dauer, 1), werte={}, funktionen={}, bilder=[])
    fehler = [] if rc == 0 else [f"Emulator: {rc}, siehe {aus/'emulator.log'}"]
    for z in roh:
        t = z.split()
        if t[0] == "werte":
            z_, i = {"takte": int(t[2])}, 3
            for v in variablen:
                w = [int(x) for x in t[i:i + v["anzahl"]]]; i += v["anzahl"]
                z_[v["name"]] = w if v["anzahl"] > 1 else w[0]
            werte[int(t[1])] = z_
        elif t[0] == "bild":
            vb, w, h, tiefe = map(int, t[1:5])
            r = aus / f"bild_{vb:05d}.roh"; d = r.read_bytes()
            rgb = aus_15bit(d[:w * h * 2]) if tiefe == 0 else d[:w * h * 3]
            ziel = aus / f"bild_{vb:05d}.png"; png(ziel, w, h, rgb); r.unlink(); erg["bilder"].append(str(ziel))
        elif t[0] == "funktion":
            erg["funktionen"][t[1]] = dict(aufrufe=int(t[2]), min=int(t[3]), mittel=int(t[4]), max=int(t[5]))
        elif t[0] == "absturz":
            pc = t[3]
            ort = subprocess.run([ADDR2LINE, "-fe", elf, "0x" + pc], capture_output=True, text=True).stdout.split("\n")
            fehler.append(f"Absturz bei VBlank {t[1]}: Ursache {int(t[2],16)>>2&31}, PC {pc} ({' '.join(ort).strip()}), Adresse {t[4]}")
        elif t[0] == "fehler":
            fehler.append(z)
    for vb in ab.get("vram", []):
        r = aus / f"vram_{vb:05d}.roh"
        if r.exists(): png(r.with_suffix(".png"), 1024, 512, aus_15bit(r.read_bytes())); r.unlink()
    if not roh or not roh[-1].startswith("ende 0"): fehler.append("Lauf nicht vollstaendig")
    erg["werte"] = werte
    if a.profil and (aus / "profil.callgrind").exists():
        erg["profil_befehle"] = profil_lesen(aus / "profil.callgrind", nm)
        alle = sum(erg["profil_befehle"].values())
        for n, b in list(erg["profil_befehle"].items())[:12]: print(f"  Profil {100 * b / alle:5.1f} %  {b / ab['dauer']:9.0f} Befehle je VBlank  {n}")
    if a.ton and (aus / "ton.wav").exists():
        with wave.open(str(aus / "ton.wav")) as w:
            d = w.readframes(w.getnframes()); je = w.getframerate() / 59.82 * 4     # Byte je VBlank, stereo 16 Bit
            erg["ton"] = dict(sekunden=round(w.getnframes() / w.getframerate(), 2))
        for vb in werte:      # mittlere Lautstaerke der 4 VBlanks vor dem Lesezeitpunkt, vom Ende her gezaehlt
            ende = len(d) - int((ab["dauer"] - vb) * je) // 4 * 4
            v = [x for (x,) in struct.iter_unpack("<h", d[max(0, ende - int(4 * je) // 4 * 4):max(0, ende)])]
            werte[vb]["laut"] = int((sum(x * x for x in v) / max(1, len(v))) ** .5)

    # Erwartungen: {"wert": Ausdruck ueber Variablen, "bei": VBlank}; mit "ab" stehen Werte von frueher als alt.NAME bereit
    class Alt(dict): __getattr__ = dict.__getitem__
    ok = not fehler; zeilen = []
    for e in pruefen:
        try:
            namen = dict(werte[e.get("bei", ab["dauer"])]); namen["f"] = Alt({k: Alt(v) for k, v in erg["funktionen"].items()})
            if "ab" in e: namen["alt"] = Alt(werte[e["ab"]])
            gut = bool(eval(e["wert"], {"__builtins__": {}, "abs": abs, "min": min, "max": max, "sum": sum, "all": all}, namen))
        except Exception as x:
            gut = False; e = dict(e, wert=e["wert"] + f"  [{type(x).__name__}: {x}]")
        ok &= gut; zeilen.append(f"  {'ok    ' if gut else 'FEHLER'} VBlank {e.get('bei', ab['dauer'])}: {e['wert']}")
    erg.update(fehler=fehler, bestanden=ok)
    (aus / "ergebnis.json").write_text(json.dumps(erg, indent=1))
    for vb in sorted(werte)[-12:]: print(f"  VBlank {vb}: " + ", ".join(f"{k}={v}" for k, v in werte[vb].items()))
    for n, f in erg["funktionen"].items(): print(f"  Funktion {n}: {f['aufrufe']}x, Takte min {f['min']} mittel {f['mittel']} max {f['max']}")
    if "ton" in erg: print("  Ton:", erg["ton"])
    print("\n".join(zeilen + ["  FEHLER " + f for f in fehler]))
    print(f"{'BESTANDEN' if ok else 'NICHT BESTANDEN'} in {dauer:.1f} s, Ablage {aus}")
    sys.exit(0 if ok else 2 if fehler else 1)


main()
