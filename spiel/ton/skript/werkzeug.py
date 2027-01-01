"""Gemeinsames fuer die drei Konsolen: Pfade, WAV, Packen, Notenbytes."""
import os, subprocess, sys, tempfile, wave
import numpy as np
from scipy import signal
import musik

HIER = os.path.dirname(os.path.abspath(__file__)); TON = os.path.dirname(HIER); PROJEKT = os.path.dirname(os.path.dirname(TON))
TMP = os.environ.get('TON_TMP') or tempfile.mkdtemp(prefix='ton_')
os.makedirs(TMP, exist_ok=True)


def wav(pfad, x, sr):
    os.makedirs(os.path.dirname(pfad), exist_ok=True)
    with wave.open(pfad, 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(int(round(sr))); w.writeframes(np.clip(np.round(x * 32767), -32768, 32767).astype('<i2').tobytes())


def umtasten(x, sr, ziel, ring=False):
    """Abtastrate aendern. ring: Schleife bleibt nahtlos; Laenge = gewuenschte Zahl der Werte."""
    if ring:
        n = ziel; s = np.fft.rfft(x); m = n // 2 + 1
        t = np.zeros(m, complex); k = min(m, len(s)); t[:k] = s[:k]; t[-1] = 0
        return np.fft.irfft(t, n) * n / len(x)
    from fractions import Fraction
    f = Fraction(int(round(ziel)), int(round(sr))).limit_denominator(2000)
    return signal.resample_poly(x, f.numerator, f.denominator)


def hoehen(x, grenze=2.0, ring=True):
    """Gleicht aus, was die Zwischenwerte des Tonchips (SNES, PS1) an Hoehen schlucken."""
    n = len(x); p = 0 if ring else 64; y = np.r_[np.zeros(p), x, np.zeros(p)]
    w = 2 * np.pi * np.fft.rfftfreq(len(y)); return np.fft.irfft(np.fft.rfft(y) * np.minimum(grenze, 1 / (.64 + .36 * np.cos(w))), len(y))[p:p + n]


def chip(x, sr, ausgabe, schleife=None, dauer=.4):
    """So klingt ein Klang aus dem Tonchip: Zwischenwerte mit glockenfoermigem Fenster ueber vier Werte.
    Die Breite (0,629 Werte) ist aus den Eckwerten 0,64 und 0,18 geschaetzt; der Vergleich steht in LIESMICH.md."""
    if schleife is not None and len(x) / sr < dauer: x = np.r_[x, np.tile(x[schleife:], int(dauer * sr / (len(x) - schleife)) + 1)][:int(dauer * sr)]
    q = np.r_[np.zeros(2), x, np.zeros(4)]; p = np.arange(int(len(x) * ausgabe / sr)) * sr / ausgabe; i = p.astype(int); f = p - i
    g = [np.exp(-(d + k) ** 2 / (2 * .629 ** 2)) for k, d in ((1, f), (0, f), (-1, f), (-2, f))]; u = sum(g)
    return sum(w / u * q[i + 1 + k] for k, w in enumerate(g))


def packe(art, x, schleife=None):
    """x in -1..1 -> (Bytes, entpackte Werte). Fuellt am Anfang nichts, am Ende mit Nullen auf."""
    L = 16 if art == 'brr' else 28
    if len(x) % L: x = np.r_[x, np.zeros(L - len(x) % L)]
    e, a, u = (os.path.join(TMP, n) for n in ('e.raw', 'a.bin', 'u.raw'))
    np.clip(np.round(x * 32767), -32768, 32767).astype('<i2').tofile(e)
    w = os.path.join(TMP, 'wandler')
    if not os.path.exists(w): subprocess.run(['cc', '-O2', '-o', w, os.path.join(HIER, 'wandler.c')], check=True)
    subprocess.run([w, art, e, a, str(-1 if schleife is None else schleife)], check=True)
    subprocess.run([w, 'un' + art, a, u], check=True)
    d = open(a, 'rb').read(); y = np.fromfile(u, '<i2') / 32768
    return d, y, 10 * np.log10(np.sum(x * x) / (np.sum((x - y) ** 2) + 1e-12))


def noten_bytes(stueck, instr_nr, basis, tief=24):
    """Noten in den Bytestrom fuer SNES und PS1. basis = Adresse des Stuecks (Zeiger sind absolut)."""
    stimmen, laenge = musik.ereignisse(stueck); koepfe = []; koerper = b''; anfang = basis + 2 + 2 * len(stimmen)
    for e, seite in stimmen:
        b = bytearray([0xE0 | (8 + seite)]); alt = (None, None, None); schl = None; ziel = stueck['schleife']
        for z, art, n, ins, v, l in e:
            if ziel is not None and z == 16 * ziel and schl is None: schl = len(b); alt = (None, None, None)    # nach dem Sprung alles neu setzen
            if art == 'an':
                if ins != alt[0]: b.append(0xC0 | instr_nr[ins])
                if v != alt[1]: b.append(0xD0 | v)
            if l != alt[2]: b.append(0x80 | (l - 1))
            alt = (ins if art == 'an' else alt[0], v if art == 'an' else alt[1], l)
            b.append({'halt': 0x60, 'aus': 0x61}.get(art, n - tief))
        koepfe.append(anfang + len(koerper))
        if ziel is None: b.append(0xFF)
        else:
            assert schl is not None, stueck['name']; q = anfang + len(koerper) + schl; b += bytes([0xF0, q & 255, q >> 8])
        koerper += bytes(b)
    return bytes([stueck['tempo'], len(stimmen)]) + b''.join(k.to_bytes(2, 'little') for k in koepfe) + koerper


def bereich():
    """Je Instrument tiefste und hoechste Note ueber alle Stuecke."""
    r = {}
    for s in musik.STUECKE:
        for e, _ in musik.ereignisse(s)[0]:
            for _, art, n, i, _, _ in e:
                if art == 'an': a, b = r.get(i, (127, 0)); r[i] = (min(a, n), max(b, n))
    return r
