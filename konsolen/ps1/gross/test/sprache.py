#!/usr/bin/env python3
"""Die Sprachfrage beim ersten Start, nur mit Tasten und am unveraenderten Programm (ohne pruef_ohne_frage).   sprache.py
Je Sprache: leere Karte, Frage, waehlen, Titel in dieser Sprache; dann Neustart mit der beschriebenen Karte: keine Frage, gleiche Sprache.
Dazu: ohne Karte kommt die Frage bei jedem Start; in den Optionen umgestellt bleibt umgestellt; Staende der Fassungen 1, 2 und 3 gelten als beantwortet, ein beschaedigter nicht;
Karte erst waehrend der Frage gesteckt: ihre Sterne bleiben. Bilder in build/test/sprache_*"""
import json, os, runpy, struct, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
SP = Path(__file__).resolve().parents[1]; T = SP / "build/test"; NAME = b"BESLES-00000BRUCHLA"; FRAGE, TITEL, MENUE, OPT = 18, 0, 2, 3
if sys.argv[1:2] == ["--mit"]:                 # innerer Aufruf: lauf.py mit eingelegter Karte; "ohne" = Schacht leer, "spaet:DATEI" = erst nach 150 VBlanks gesteckt
    karte = sys.argv[2]; sys.argv = sys.argv[3:]; echt = subprocess.run
    def run(b, *a, **k):
        if isinstance(b, list) and "-run" in b:
            o = Path(next(x for x in b if x.startswith("-memcard1="))[10:]); datei = karte.split(":")[-1]
            if datei != "ohne": o.write_bytes(Path(datei).read_bytes())
            if datei == "ohne" or karte.startswith("spaet:"):
                (o.parent / "schacht.lua").write_text("local n = 0; PCSX.settings.emulator.Mcd1Inserted = false\n" + ("SCHACHT = PCSX.Events.createEventListener('GPU::Vsync', function() n = n + 1; if n == 150 then PCSX.settings.emulator.Mcd1Inserted = true end end)\n" if datei != "ohne" else "")); b = b[:-1] + [f"-dofile={o.parent / 'schacht.lua'}", b[-1]]
        return echt(b, *a, **k)
    subprocess.run = run; runpy.run_path(sys.argv[0], run_name="__main__"); sys.exit()
V = {k: "u32" for k in "zustand sprache karte_zustand haengt verpasst punkt_nr".split()} | {"sterne_": "u32[12]", "wahl_an": "u32[8]", "bestwert": "u32[12]"}
def lauf(name, tasten, soll, karte=None, bilder=(), dauer=520):
    """soll: {VBlank: Ausdruck}. Rueckgabe: gut, Text, Karte danach"""
    j = T / f"sprache_{name}.json"; o = j.with_suffix(""); j.write_text(json.dumps(dict(dauer=dauer, eingaben=tasten, bilder=list(bilder), lesen=sorted(set(soll) | {dauer}), variablen=V, funktionen=[], pruefen=[{"wert": w, "bei": v} for v, w in soll.items()] + [{"wert": "haengt == 0 and verpasst == 0", "bei": dauer}])))
    b = [sys.executable, str(SP / "test/lauf.py"), str(SP / "build/bruchlast.elf"), str(j), "--aus", str(o), "--frist", "300"]; b = b if karte is None else [b[0], __file__, "--mit", str(karte)] + b[1:]
    q = subprocess.run(b, capture_output=True, text=True, env=dict(os.environ, BL_FRAGE="1")); f = [z.strip() for z in q.stdout.splitlines() if "FEHLER" in z]; return not q.returncode, f"{name}: {'gut' if not q.returncode else 'FEHLER ' + '; '.join(f)[:600] + q.stderr[-300:]}", o / "karte1.mcd"
def stand(p):                                  # (Ort, Inhalt) des Spielstands auf einer Karte
    r = p.read_bytes(); n = next(n for n in range(1, 16) if r[n * 128 + 10:n * 128 + 29] == NAME); return (n * 64 + 2) * 128, r, n
def summe(b):
    u = 0x42525543
    for x in b: u = (u * 33 + x) & 0xffffffff
    return struct.pack("<I", u) + b
def mit_stand(p, ziel, d, titel=None):
    o, r, n = stand(p); k = bytearray(r); k[o:o + 128] = d + bytes(128 - len(d)); k[n * 8192 + 4:n * 8192 + 4 + len(titel or b"")] = titel or b""; ziel.write_bytes(k); return ziel
def titel(p): _, r, n = stand(p); return r[n * 8192 + 4:n * 8192 + 68].split(b"\0")[0].decode("shift_jis")
def sprache(s):
    e = []; gut = 1; w = "ENGLISCH" if s else "DEUTSCH"; an, aus = ("RUNTER", "RECHTS")[s], "KREUZ" if s else "START"
    # Englisch: einmal umstellen. Deutsch: hin und her, dann bestaetigen
    t = [[170, an, 4]] + ([] if s else [[190, "LINKS", 4]]) + [[230, aus, 6]]; g, z, k = lauf(f"{w}_erst", t, {160: f"zustand == {FRAGE} and punkt_nr == 0", 220: f"zustand == {FRAGE} and punkt_nr == {s}", 300: f"zustand == {TITEL} and sprache == {s}", 500: f"sprache == {s} and karte_zustand == 2"}, bilder=(160, 220, 320)); e.append(z); gut &= g
    if g: g, z = (titel(k).strip() == "ＴＯＴＡＬ　ＫＡＰＵＴＴ", f"  Name auf der Karte: {titel(k)}"); e.append(z); gut &= g
    g, z, k2 = lauf(f"{w}_wieder", [[260, "START", 6]], {100: f"zustand == {TITEL} and sprache == {s}", 250: f"zustand == {TITEL} and sprache == {s}", 560: f"zustand == {MENUE} and sprache == {s}"}, k, (250, 560), 570); e.append(z); gut &= g
    g, z, k3 = lauf(f"{w}_option", [[260, "START", 6], [560, "HOCH", 4], [580, "KREUZ", 6], [620, "RECHTS", 4], [660, "KREIS", 6]], {640: f"zustand == {OPT} and sprache == {1 - s}", 1100: f"zustand == {MENUE} and karte_zustand == 2"}, k, dauer=1110)      # gesichert wird erst, wenn hinter dem Menue nichts mehr faellt (haupt.c, gemessen nach 4 s)
    e.append(z); gut &= g
    g, z, _ = lauf(f"{w}_option_wieder", [], {200: f"zustand == {TITEL} and sprache == {1 - s}"}, k3, dauer=210); e.append(z); gut &= g; return gut, e, k
T.mkdir(parents=True, exist_ok=True); N = int(os.environ.get("ZUGLEICH", 2)); S = 1
with ThreadPoolExecutor(N) as p:
    R = list(p.map(sprache, (1, 0)))
    for g, e, _ in R: S &= g; print("\n".join(e), flush=True)
    karte = R[1][2]; b = [100 + 7 * i for i in range(12)]; s = [i % 8 for i in range(12)]; w = [1, 1, 1, 1, 1, 1, 0, 0]; alt = "ＢＲＵＣＨＬＡＳＴ".encode("shift_jis") + bytes(6)
    K = {1: mit_stand(karte, T / "karte_v1.mcd", summe(struct.pack("<8H8B8BB3x", *b[:8], *s[:8], *w, 1)), alt), 2: mit_stand(karte, T / "karte_v2.mcd", summe(struct.pack("<12H12B8BB3x", *b, *s, *w, 2)), alt), 3: mit_stand(karte, T / "karte_v3.mcd", summe(struct.pack("<12H12B8BB19x", *b, *s, *w, 3)), alt), 0: mit_stand(karte, T / "karte_kaputt.mcd", b"\x55" * 68)}
    A = [(f"fassung{f}", [], {200: f"zustand == {TITEL} and sprache == 1 and bestwert[7] == 149"}, K[f], (), 210) for f in (1, 2, 3)] + [("beschaedigt", [], {200: f"zustand == {FRAGE} and bestwert[7] == 0"}, K[0], (), 210)]
    A += [("ohne_karte", [[170, "RUNTER", 4], [230, "KREUZ", 6]], {160: f"zustand == {FRAGE}", 400: f"zustand == {TITEL} and sprache == 1 and karte_zustand == 0"}, "ohne", (), 410)]
    A += [("spaete_karte", [[330, "RUNTER", 4], [390, "KREUZ", 6]], {320: f"zustand == {FRAGE} and bestwert[7] == 0", 700: f"zustand == {TITEL} and sprache == 1 and karte_zustand == 2 and bestwert[7] == 149 and sterne_[7] == 7"}, f"spaet:{K[3]}", (), 710)]
    for g, z, _ in p.map(lambda a: lauf(*a), A): S &= g; print(z, flush=True)
    # ein alter Stand, im Spiel neu gesichert: Inhalt bleibt, der Name auf der Karte ist der neue
    g, z, k = lauf("alter_name", [[260, "START", 6], [560, "HOCH", 4], [580, "KREUZ", 6], [660, "KREIS", 6]], {1100: f"zustand == {MENUE} and karte_zustand == 2 and sprache == 1 and bestwert[7] == 149 and sterne_[7] == 7"}, K[3], (), 1110); S &= g; print(z)
    if g: o, r, _ = stand(k); g = titel(k).strip() == "ＴＯＴＡＬ　ＫＡＰＵＴＴ" and r[o + 4:o + 56] == K[3].read_bytes()[o + 4:o + 56]; S &= g; print(f"  Name vorher {titel(K[3])}, nachher {titel(k)}, Werte {'gleich' if g else 'VERAENDERT'}")
sys.exit(not S)
