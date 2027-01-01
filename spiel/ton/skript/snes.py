"""SNES: BRR packen, Tabellen und Noten legen, Tonprogramm uebersetzen -> snes/ton.bin (64-KB-Klang-RAM ab $0200)."""
import csv, os, subprocess
import numpy as np
from satz import *
from werkzeug import *
from klaenge import baue, ruhiger_anfang, SR
from pruefen import lautheit
from musik import INSTRUMENTE, GELIEHEN

ANFANG, TABELLEN, GRENZE = 0x0200, 0x0700, 0xF000       # ab $F000: 4 KB Hallpuffer
HALLTAKT = 2
PEGEL = .85              # Luft nach oben, wenn viele Stimmen zugleich laut sind

# Name: Rate in Hz, Sekunden, Ausblenden (0 = eigene kurze Fassung statt Abschneiden)
EIGENE = {
    'hammer_ziegel': (11000, .20, .05), 'hammer_holz': (9000, .19, .05), 'hammer_beton': (11000, .17, .05),
    'kanone': (8000, .54, .2), 'ladung': (11000, .165, .02), 'knall_nah': (9000, .58, .25),
    'knarren_1': (7000, .42, 0), 'knarren_2': (7000, .72, 0), 'knarren_3': (7000, 1.12, 0),
    'aechzen_2': (5200, .95, 0), 'aechzen_3': (5200, 1.55, 0),
    'knistern_1': (11000, .2, 0), 'knistern_2': (11000, .38, 0), 'knistern_3': (10000, .60, 0),
    'bruch_ziegel': (10000, .36, .12), 'bruch_holz': (10000, .42, .12), 'bruch_beton': (8000, .42, .15), 'bruch_glas': (12000, .34, .12),
    'aufprall_mittel': (7000, .55, .2)}
SCHLEIFE = {'staub': (3000, 1.0), 'feuer': (7000, .56), 'rieseln': (10000, .5)}
# Abgeleitete: (Quelle, Tonhoehe, Abfall in s bis -60 dB oder 0, zweite Lage, Verzug in Takten)
ABGELEITET = {
    'knall_lang': ('knall_nah', .58, 0, '_grollen_lang', 0), 'aufprall_gross': ('aufprall_mittel', .6, 0, '_grollen_kurz', 0),
    'aufprall_klein': ('aufprall_mittel', 1.75, 0, None, 0), 'aechzen_1': ('aechzen_2', 1.36, 0, None, 0),
    'piep': ('_piep', 1, .8, None, 0), 'menue_wahl': ('takt:F5', 1, 0, None, 0),
    'menue_ok': ('zupf:A4', 1, .5, '_ok2', 4), 'stern': ('glocke:D6', 1, 1.0, '_stern2', 3)}
INTERN = {  # Lautstaerke hier fest in LUFS
    '_grollen_lang': ('staub', .8, 4.2, None, 0, -10), '_grollen_kurz': ('staub', .95, 2.0, None, 0, -12),
    '_ok2': ('zupf:D5', 1, .6, None, 0, -18), '_stern2': ('glocke:A6', 1, 1.0, '_stern3', 3, -16), '_stern3': ('glocke:D7', 1, 1.4, None, 0, -17)}
AUSGLEICH = {'piep': 4, 'rieseln': 4, 'menue_ok': 2.5}      # dB: hier senkt die Huellkurve schon die ersten 100 ms (in bsnes gemessen)
PERIODE = [0, 2048, 1536, 1280, 1024, 768, 640, 512, 384, 320, 256, 192, 160, 128, 96, 80, 64, 48, 40, 32, 24, 20, 16, 12, 10, 8, 6, 5, 4, 3, 2, 1]
ANSTIEG = [4.1, 2.6, 1.5, 1.0, .64, .38, .26, .16, .096, .064, .04, .024, .016, .01, .006, 0]
ABFALL = [1.2, .74, .44, .29, .18, .11, .074, .037]


def adsr(an=0, halt=1, ab=0, sinken=99):
    a = min(range(16), key=lambda i: abs(ANSTIEG[i] - an)); d = min(range(8), key=lambda i: abs(ABFALL[i] - (ab or .037)))
    s = max(0, min(7, round(halt * 8) - 1)); r = 0 if sinken >= 60 else min(range(1, 32), key=lambda i: abs(np.log(PERIODE[i] * 1768 / 32000 / sinken)))
    return bytes([0x80 | d << 4 | a, s << 5 | r])


def tonwert(sr, faktor=1.0): return min(0x3FFF, round(sr * faktor / 32000 * 4096))


def main():
    klang = {}; bericht = []                             # Name -> (Nummer, Rate, entpackt, Grundnote)
    daten = []

    def lege(name, x, sr, schleife=None, note=None):
        x = hoehen(x, ring=schleife == 0); x = x * .93 / np.max(np.abs(x)); d, y, snr = packe('brr', x, schleife)
        klang[name] = (len(daten), sr, y, note); daten.append((name, d, None if schleife is None else schleife // 16 * 9))
        wav(f'{TMP}/snes_wav/{name}__snes.wav', y, sr); bericht.append((name, round(sr), round(len(y) / sr, 3), len(d), round(snr, 1)))
        open(f'{TON}/snes/brr/{name}.brr', 'wb').write(d)

    os.makedirs(TON + '/snes/brr', exist_ok=True)
    for n in os.listdir(TON + '/snes/brr'): os.remove(f'{TON}/snes/brr/{n}')
    for n, (sr, s, aus) in EIGENE.items():
        x = umtasten(baue(n, dauer=None if aus else s), SR, sr); x = x[:int(s * sr)]
        if aus: b = min(len(x) // 2, int(aus * sr)); x[-b:] *= np.cos(np.linspace(0, np.pi / 2, b)) ** 2
        lege(n, x, sr)
    for n, (sr, s) in SCHLEIFE.items():
        z = np.random.default_rng(len(n)); import klaenge
        x = klaenge.rieseln_kreis(z, s) if n == 'rieseln' else getattr(klaenge, n)(z, s)
        w = int(round(s * sr / 16)) * 16; lege(n, ruhiger_anfang(umtasten(x, SR, w, ring=True)), w / s, 0)
    t = np.arange(32) / 32; lege('_piep', np.sin(4 * np.pi * t) + .3 * np.sin(12 * np.pi * t), 1046.5 * 16, 0)
    for n, i in INSTRUMENTE.items():
        if n in GELIEHEN: klang[n] = klang[GELIEHEN[n]][:3] + (60,); continue
        x, sr, note, schl = i[5](1); lege(n, x, sr, schl, note)

    def quelle(q):
        n, _, note = q.partition(':')
        nr, sr, y, g = klang[n]
        from musik import midi
        return nr, sr * (2 ** ((midi(note) - g) / 12) if note else 1), y, n

    # ---- Geraeuschtabelle
    alle = [s[0] for s in SATZ] + list(INTERN); nummer = {n: i + 1 for i, n in enumerate(alle)}; eff = bytearray(10)
    laut = []
    for n in alle:
        s = next((s for s in SATZ if s[0] == n), None)
        q, f, sink, zweit, verzug = (ABGELEITET.get(n) or INTERN.get(n, (n, 1, 0, None, 0)))[:5]
        if n == 'rieseln': sink = 2.2
        nr, sr, y, _ = quelle(q); sr *= f
        schl = daten[nr][2]; l0 = lautheit(chip(y, sr, 32000, None if schl is None else schl // 9 * 16), 32000); ziel = s[3] if s else INTERN[n][5]
        v = 10 ** ((ziel - l0 + AUSGLEICH.get(n, 0)) / 20); voll = min(255, round(255 * PEGEL * v))      # Mitte: beide Seiten mit -3 dB, zusammen 0
        laut.append((n, round(l0, 1), ziel, voll))
        prio, grenze, hall = (s[1], s[2], s[4]) if s else (12 if 'grollen' in n else 7, 2, 1)
        eff += bytes([nr]) + adsr(an=.06 if q in ('staub', 'feuer') else 0, sinken=sink or 99) + tonwert(sr).to_bytes(2, 'little') + bytes([voll, prio | hall << 7, grenze, nummer.get(zweit, 0), verzug])

    # ---- Instrumente, Tonhoehen
    ber = bereich(); inr = {n: i for i, n in enumerate(INSTRUMENTE)}; ins = b''; hoehe = b''
    lieder_a = TABELLEN; eff_a = lieder_a + 8; ins_a = eff_a + len(eff); hoehe_a = ins_a + 8 * len(inr)
    for n, (an, halt, ab, sink, aus, _, v, hall) in INSTRUMENTE.items():
        nr, sr, y, g = klang[n]; u, o = ber[n]
        ins += bytes([nr]) + adsr(an, halt, ab, sink) + bytes([round(255 * PEGEL * v), hall << 7, u - 24]) + (hoehe_a + len(hoehe)).to_bytes(2, 'little')
        for m in range(u, o + 1):
            p = sr * 2 ** ((m - g) / 12) / 32000 * 4096; assert p < 0x4000, (n, m); hoehe += round(p).to_bytes(2, 'little')
    lied_a = hoehe_a + len(hoehe); lieder = b''; zeiger = b''
    for s in musik.STUECKE:
        a = lied_a + len(lieder); zeiger += a.to_bytes(2, 'little'); lieder += noten_bytes(s, inr, a)
    verz_a = (lied_a + len(lieder) + 255) & ~255; k_a = verz_a + 4 * len(daten); verz = b''; brr = b''
    for _, d, schl in daten:
        a = k_a + len(brr); verz += a.to_bytes(2, 'little') + (a + (schl or 0)).to_bytes(2, 'little'); brr += d
    ende = k_a + len(brr)

    # ---- Tonprogramm
    open(TON + '/snes/ton_adr.inc', 'w').write('; erzeugt von skript/snes.py\n' + ''.join(f'.DEFINE {n} ${w:x}\n' for n, w in (
        ('EFF', eff_a), ('INS', ins_a), ('LIEDER', lieder_a), ('KLANGSEITE', verz_a >> 8), ('HALLSEITE', GRENZE >> 8), ('HALLTAKT', HALLTAKT))))
    W = PROJEKT + '/ketten/snes/pvsneslib/pvsneslib/devkitsnes/bin'
    subprocess.run([W + '/wla-spc700', '-q', '-o', TMP + '/t.o', 'treiber.spc'], cwd=TON + '/snes', check=True)
    open(TMP + '/t.link', 'w').write(f'[objects]\n{TMP}/t.o\n'); subprocess.run([W + '/wlalink', '-b', '-S', TMP + '/t.link', TMP + '/t.bin'], check=True)
    prog = open(TMP + '/t.bin', 'rb').read(); code = len(prog); assert code <= TABELLEN - ANFANG, code; prog = prog.ljust(TABELLEN - ANFANG, b'\0')
    bild = prog + zeiger + eff + ins + hoehe + lieder; bild += bytes(verz_a - ANFANG - len(bild)) + verz + brr
    print(f'Tonprogramm {code} B, Tabellen {lied_a - TABELLEN} B, Noten {len(lieder)} B, Klaenge {len(brr)} B in {len(daten)} Stuecken, Ende ${ende:04x} von ${GRENZE:04x}, frei {GRENZE - ende} B')
    assert ende <= GRENZE, f'{ende - GRENZE} Byte zu viel'
    open(TON + '/snes/ton.bin', 'wb').write(bild)
    open(TON + '/snes/ton_groesse.h', 'w').write(f'#define TON_BYTES {len(bild)}u\n')
    open(TON + '/ton.h', 'w').write(kopf())
    with open(TON + '/snes/klaenge.csv', 'w', newline='') as o:
        w = csv.writer(o); w.writerow(('klang', 'rate_hz', 'dauer_s', 'bytes', 'stoerabstand_db')); w.writerows(bericht)
    for b in bericht: print('  %-16s %6d Hz %6.3f s %5d B  %5.1f dB' % b)
    for l in laut: print('  laut %-16s gemessen %6.1f Ziel %5.1f -> %3d%s' % (l[:4] + ('  zu leise um %.1f dB' % (l[2] - 1.4 - l[1]) if l[3] == 255 and l[2] - 1.4 > l[1] else '',)))


if __name__ == '__main__': main()
