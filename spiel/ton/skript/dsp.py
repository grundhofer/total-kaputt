"""Bausteine der Klangerzeugung. Alles wird gerechnet, es gibt keine Aufnahmen."""
import numpy as np
from scipy import signal

SR = 44100


def zeit(s): return np.arange(int(s * SR)) / SR
def db(x): return 10 ** (x / 20)


def huelle(n, an, ab):
    """Anstieg in an Sekunden, dann Abklingen um 60 dB in ab Sekunden."""
    t = np.arange(n) / SR
    return np.minimum(1, t / max(an, 1e-5)) * 10 ** (-3 * np.maximum(0, t - an) / ab)


def band(x, von=None, bis=None, ordnung=2):
    if von and bis: s = signal.butter(ordnung, [von, bis], 'band', fs=SR, output='sos')
    elif von: s = signal.butter(ordnung, von, 'high', fs=SR, output='sos')
    else: s = signal.butter(ordnung, bis, 'low', fs=SR, output='sos')
    return signal.sosfilt(s, x)


def farbe(zufall, n, steigung):
    """Rauschen mit Steigung in dB je Oktave (0 weiss, -3 rosa, -6 braun)."""
    f = np.fft.rfftfreq(n, 1 / SR); f[0] = f[1]
    s = np.fft.rfft(zufall.standard_normal(n)) * (np.maximum(f, 25) / 1000) ** (steigung / 6.02)
    s[0] = 0
    x = np.fft.irfft(s, n)
    return x / np.sqrt(np.mean(x * x))


def ring_filter(x, kurve):
    """Filter auf einem Ring: das Ergebnis laeuft ohne Naht im Kreis. kurve(f) = Verstaerkung."""
    f = np.fft.rfftfreq(len(x), 1 / SR)
    return np.fft.irfft(np.fft.rfft(x) * kurve(f), len(x))


def glocke(f, mitte, breite): return np.exp(-0.5 * (np.log2(np.maximum(f, 1) / mitte) / breite) ** 2)


def moden(n, liste, zufall=None, streu=0.0):
    """Summe abklingender Eigenschwingungen: (Hz, Staerke, Abklingzeit bis -60 dB)."""
    t = np.arange(n) / SR; x = np.zeros(n)
    for f, a, d in liste:
        ph = 0.0
        if zufall is not None:
            f *= 1 + streu * zufall.uniform(-1, 1); ph = zufall.uniform(0, 0.6)
        if f < SR * 0.45: x += a * np.sin(2 * np.pi * f * t + ph) * 10 ** (-3 * t / d)
    x[:22] *= np.linspace(0, 1, 22)
    return x


def resonanz(x, liste):
    """Klangkoerper: (Hz, Staerke, Guete) auf ein Anregungssignal."""
    y = np.zeros(len(x))
    for f, a, q in liste:
        b, c = signal.iirpeak(f, q, fs=SR); y += a * signal.lfilter(b, c, x)
    return y


def schlag(n, von, bis, fall, ab, an=0.001):
    """Tiefer Schlag: Ton, der in fall Sekunden von->bis faellt."""
    t = np.arange(n) / SR
    f = bis + (von - bis) * np.exp(-t / fall)
    return np.sin(2 * np.pi * np.cumsum(f) / SR) * huelle(n, an, ab)


def saettigen(x, staerke):
    """Weiche Begrenzung. Erzeugt Obertoene: die machen den Bass auf kleinen Lautsprechern hoerbar."""
    return np.tanh(staerke * x) / np.tanh(staerke)


def leg(ziel, x, ab, staerke=1.0):
    i = int(ab * SR); m = min(len(x), len(ziel) - i)
    if m > 0: ziel[i:i + m] += staerke * x[:m]


def norm(x, spitze=0.94):
    x = x - np.mean(x) if len(x) > 4000 else x
    return x * spitze / np.max(np.abs(x))


def ruhiger_anfang(x):
    """Schleife so drehen, dass sie an einer ruhigen Stelle nahe null beginnt: kein Knacks beim Start."""
    return np.roll(x, -int(np.argmin(np.abs(x) + np.abs(np.roll(x, -1)) + np.abs(np.roll(x, 1)))))


def raender(x, an=0.0008, aus=0.02):
    """Anfang und Ende auf null fuehren, damit nichts knackt."""
    x = x.copy(); a = max(2, int(an * SR)); b = min(int(aus * SR), len(x) // 2)
    x[:a] *= np.sin(np.linspace(0, np.pi / 2, a)) ** 2
    x[-b:] *= np.cos(np.linspace(0, np.pi / 2, b)) ** 2
    return x
