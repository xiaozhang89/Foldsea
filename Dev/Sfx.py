"""FOLDSEA sound-effects master.

Run from the project directory with Python, NumPy and SciPy. No sample library
is read. Each cue gets an independent seed. The game consumes raw signed 16-bit
mono PCM at 48 kHz. Only the audition reel has a WAV header.
"""

from pathlib import Path
import wave
import numpy as np
from scipy import signal

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "Content" / "Folio" / "Audio"
PREVIEW = ROOT / "Dev" / "SfxPreview.wav"
RATE = 48000
PEAK = 10 ** (-3.0 / 20.0)
TAU = np.pi * 2
# Duration in seconds, preview gain. Rewind is tied to the recovery animation.
SPEC = {
    "tap":     (0.188, 0.32),
    "go":      (0.815, 0.57),
    "step":    (0.154, 0.16),
    "jump":    (0.427, 0.47),
    "slide":   (0.604, 0.32),
    "slam":    (0.346, 0.46),
    "land":    (0.295, 0.43),
    "dash":    (0.489, 0.54),
    "fold":    (1.045, 0.67),
    "invalid": (0.224, 0.35),
    "boost":   (0.602, 0.49),
    "spring":  (0.718, 0.53),
    "bird":    (0.213, 0.28),
    "ring":    (0.735, 0.46),
    "glass":   (0.839, 0.50),
    "perfect": (0.536, 0.41),
    "hit":     (0.646, 0.62),
    "rewind":  (0.820, 0.43),
    "save":    (0.547, 0.47),
    "ready":   (0.760, 0.42),
    "flight":  (1.879, 0.67),
    "gate":    (1.460, 0.45),
    "win":     (2.385, 0.68),
    "out":     (1.329, 0.55),
    "steer":   (0.201, 0.24),
    "roar":    (1.552, 0.64),
    "mirror":  (0.412, 0.57),
    "phoenix": (0.851, 0.63),
    "chain":   (0.815, 0.56),
    "unseal":  (2.046, 0.61),
}


def samples(seconds):
    return max(1, int(round(seconds * RATE)))


def clock(seconds):
    return np.arange(samples(seconds), dtype=np.float64) / RATE


def unit(a):
    return a / max(1e-10, np.sqrt(np.mean(a * a)))


def band(a, low, high, order=2):
    sos = signal.butter(order, (low, high), btype="bandpass", output="sos", fs=RATE)
    return signal.sosfilt(sos, a)


def attack(t, seconds):
    return -np.expm1(-t / max(1e-5, seconds))


def bump(t, center, rise, fall):
    dt = t - center
    return np.exp(-0.5 * (dt / np.where(dt < 0, rise, fall)) ** 2)


def edge(a, begin=0.0007, end=0.009):
    """Cosine edges, including a hard zero at either sample boundary."""
    a = a.copy()
    for buf, seconds in ((a, begin), (a[::-1], end)):
        n = min(len(a) // 2, max(2, samples(seconds)))
        buf[:n] *= 0.5 - 0.5 * np.cos(np.linspace(0.0, np.pi, n))
    return a


def wavelet(freq, phase=0):
    return np.sin(np.cumsum(freq) * (TAU / RATE) + phase)


class Cue:
    """An additive, mono workstation. Times and decays are in seconds."""

    def __init__(self, name, seed):
        self.rng = np.random.default_rng(seed)
        self.duration = SPEC[name][0]
        self.data = np.zeros(samples(self.duration))
        self.wet, self.room = 0.085, min(0.37, self.duration * 0.7)

    def place(self, at, a, gain=1.0, backwards=False):
        i = round(at * RATE)
        if i < 0 or i >= len(self.data):
            raise ValueError(f"Sound falls outside cue at {at}")
        b = edge(a)
        if backwards:
            b = b[::-1]
        n = min(len(b), len(self.data) - i)
        self.data[i:i+n] += gain * b[:n]

    def noise(self, t, lo, hi, order=2):
        # Discard filter transient before a sound begins.
        lead = samples(0.025)
        a = self.rng.standard_normal(len(t) + lead)
        return unit(band(a, lo, hi, order)[lead:])

    def wobble(self, t, speed):
        # Low-rate random control voltage, linear between independent targets.
        k = int(np.ceil(t[-1] * speed)) + 2
        return np.interp(t * speed, np.arange(k), self.rng.uniform(-1, 1, k))

    def puff(self, at, amp, lo, hi, decay, rise=0.001, reverse=False, rough=0.0):
        t = clock(decay * 6 + rise * 3)
        e = attack(t, rise) * np.exp(-t / decay)
        if rough:
            e *= np.maximum(0, 1 + rough * self.wobble(t, 68))
        self.place(at, self.noise(t, lo, hi) * e, amp, reverse)

    def thump(self, at, amp, start, end, decay, bend, rise=0.002, reverse=False):
        t = clock(decay * 6 + rise * 2)
        pitch = end + (start - end) * np.exp(-t / bend)
        pitch *= 1.0 + self.wobble(t, 19) * 0.009
        a = wavelet(pitch, 0.18) * attack(t, rise) * np.exp(-t / decay)
        self.place(at, a, amp, reverse)

    def modes(self, at, amp, fundamental, spectrum, duration, rise=0.001, flex=0.01, reverse=False):
        # Individual inharmonic resonances of one struck object. Each mode
        # has its own decay time. Higher modes die before the lower ones.
        t = clock(duration)
        a = np.zeros_like(t)
        for ratio, level, decay in spectrum:
            f = fundamental * ratio
            if f > 12500:
                continue
            pitch = f * (1 + flex * np.exp(-t / 0.011))
            pitch += self.wobble(t, 24) * min(f * 0.0014, 1.8)
            a += level * wavelet(pitch, self.rng.uniform(-0.4, 0.4)) * np.exp(-t / decay)
        self.place(at, a * attack(t, rise), amp, reverse)

    def air(self, at, length, amp, path, peak=0.37, width=0.24, throat=0.68, ripple=0.17, grit=0.12):
        """A moving air column. Sweep the centre of a noise spectrum, never a note."""
        t = clock(length)
        u = t / length
        contour = np.interp(u, np.linspace(0, 1, len(path)), np.log2(path))
        contour += 0.07 * self.wobble(t, 17)
        a, energy = np.zeros_like(t), np.zeros_like(t)
        for center in (74, 123, 207, 346, 583, 981, 1650, 2790, 4680, 7860):
            if np.log2(center) < contour.min() - throat * 3.7:
                continue
            if np.log2(center) > contour.max() + throat * 3.7:
                continue
            w = np.exp(-0.5 * ((contour - np.log2(center)) / throat) ** 2)
            a += self.noise(t, center * 0.67, center * 1.36) * w
            energy += w * w
        a /= np.sqrt(np.maximum(energy, 0.0001))
        a += grit * self.noise(t, 2800, 8800)
        e = bump(u, peak, max(0.06, peak * 0.52), width)
        e *= attack(t, min(0.007, length * 0.024)) * (1 + ripple * self.wobble(t, 47))
        self.place(at, a * e, amp)

    def silk(self, at, length, amp, count=32, bias=0.43, tone=1.0):
        # Fibres buckling in successive ridges. A cloud of short, irregular
        # impulses excites two bands of tissue and the paper's stiffer back.
        t = clock(length)
        impacts = np.zeros_like(t)
        indices = self.rng.integers(0, len(t), count)
        weight = self.rng.uniform(0.24, 0.93, count) ** 2
        np.add.at(impacts, indices, weight)
        e = signal.lfilter([1.0], [1.0, -np.exp(-1 / (RATE * 0.0036))], impacts)
        e = unit(e + 0.25 * e.mean())
        e *= bump(t / length, bias, 0.26, 0.245)
        high = self.noise(t, 1650 * tone, 5840 * tone)
        grain = self.noise(t, 530 * tone, 1510 * tone)
        low = self.noise(t, 165 * tone, 510 * tone)
        paper = 0.55 * high + 0.76 * grain + 0.43 * low
        self.place(at, paper * e, amp)

    def crease(self, at, amp, size=1.0):
        self.puff(at, amp * 0.51, 1850 / size, 6320 / size, 0.009 * size, 0.00055)
        self.puff(at + 0.003, amp * 0.88, 410 / size, 1340 / size, 0.012 * size)
        self.thump(at, amp * 0.85, 820 / size, 240 / size, 0.012 * size, 0.003 * size)
        self.silk(at + 0.004, 0.064 * size, amp * 0.18, count=16, bias=0.22, tone=1/size)

    def wood(self, at, amp, size=1, muted=False):
        d = (0.71 if muted else 1.0) * size
        self.modes(at, amp, 243 / size, (
            (1, 0.92, 0.027*d), (1.712, 0.66, 0.024*d), (2.51, 0.39, 0.018*d),
            (4.211, 0.25, 0.012*d), (6.51, 0.12, 0.008*d)), 0.168*d, flex=0.038)
        self.puff(at, amp*0.38, 203/size, 1040/size, 0.020*d)
        self.puff(at, amp*(0.11 if muted else 0.24), 1280/size, 4650/size, 0.009*d, 0.00048)

    def jewel(self, at, amp, freq, tail, reverse=False):
        self.modes(at, amp, freq, (
            (1.0, 1.0, 0.172*tail), (1.0167, 0.23, 0.139*tail),
            (1.713, 0.37, 0.101*tail), (2.608, 0.16, 0.086*tail),
            (3.773, 0.10, 0.042*tail), (5.332, 0.05, 0.038*tail)),
            tail, rise=0.0019, flex=0.012, reverse=reverse)

    def bronze(self, at, amp, freq, tail):
        self.modes(at, amp, freq, (
            (1, 1.0, 0.245*tail), (1.011, 0.58, 0.226*tail),
            (1.642, 0.39, 0.145*tail), (2.133, 0.33, 0.195*tail),
            (2.159, 0.18, 0.13*tail), (3.431, 0.20, 0.089*tail),
            (4.827, 0.11, 0.072*tail), (6.36, 0.064, 0.055*tail),
            (8.71, 0.036, 0.041*tail)), tail, rise=0.0047, flex=0.003)
        self.puff(at, amp * 0.24, 381, 2190, 0.022, 0.0012)
        self.puff(at + 0.021, amp * 0.13, 125, 498, 0.072, 0.008)

    def facets(self, at, length, amp, count, low, high):
        # Scattered pieces decelerating and hitting the deck. Microscopic
        # resonances come from the size distribution of the broken pieces.
        for _ in range(count):
            u = self.rng.random() ** 1.57
            t0 = at + u*length
            strength = amp * (1.05-u*0.86) * self.rng.uniform(0.44, 1.0)
            pitch = self.rng.uniform(low, high)
            decay = self.rng.uniform(0.009, 0.033)
            self.modes(t0, strength, pitch, (
                (1, 0.76, decay), (1.55, 0.47, decay*0.72),
                (2.73, 0.25, decay*0.48)), decay * 5, rise=0.0006, flex=0.018)
            self.puff(t0, strength*0.24, 1850, 7840, 0.006)

    def thunder(self, at, amp, length):
        self.thump(at, amp*1.95, 148, 47, length*0.19, 0.028)
        self.puff(at, amp*0.89, 41, 134, length*0.23, 0.0045, rough=0.33)
        self.puff(at + 0.006, amp*0.43, 114, 439, length*0.12, 0.003, rough=0.51)
        t = clock(length * 0.90)
        roll = self.noise(t, 40, 166) + 0.27*self.noise(t, 175, 480)
        e = 0.60*bump(t/length, 0.21, 0.041, 0.064) + 0.29*bump(t/length, 0.41, 0.09, 0.143)
        self.place(at+length*0.04, roll * e * (1 + self.wobble(t, 30)*0.36), amp)

    def finish(self):
        a = self.data
        # The same small wooden space unifies the dry effects. Hero events
        # receive a longer diffuse reflection, darker than the direct source.
        t = clock(self.room)
        ir = self.noise(t, 130, 4300) * np.exp(-t * 6.4 / self.room) * attack(t, 0.014)
        ir /= np.linalg.norm(ir)
        ir = np.pad(ir, (samples(0.012), 0))
        for ms, strength in ((0.016, 0.56), (0.0234, -0.42), (0.0339, 0.33), (0.0481, -0.21)):
            ir[samples(ms)] += strength
        reflected = signal.fftconvolve(a, ir)[:len(a)]
        a = a + reflected * self.wet
        a = band(a, 31, 12400, order=2)
        a = edge(a, 0.00045, min(0.066, self.duration * 0.137))
        # Cap isolated fibre spikes without flattening the quieter resonances.
        reference = max(np.percentile(np.abs(a), 99.90), np.max(np.abs(a)) * 0.39)
        a = np.tanh(a * (0.89 / reference))
        return a * (PEAK / np.max(np.abs(a)))


def design(name, seed):
    s = Cue(name, seed)

    if name == "tap":
        # A small jade key seated in a wooden case.
        s.wood(0, 0.76, 0.54, True)
        s.jewel(0.003, 0.37, 1307, 0.124)
        s.puff(0.009, 0.14, 820, 3310, 0.013)
        s.wet = 0.045

    elif name == "go":
        s.wood(0, 0.77, 0.97)
        s.crease(0.014, 0.57)
        s.air(0.008, 0.43, 0.29, [230, 490, 1420, 2390], 0.25, 0.26)
        s.silk(0.025, 0.228, 0.16, 69, 0.36)
        s.thump(0.084, 1.15, 203, 68, 0.092, 0.039)
        s.bronze(0.092, 0.71, 488, 0.655)
        s.wet, s.room = 0.15, 0.56

    elif name == "step":
        # Sole brushing a lacquered plank, followed by heel and toe.
        s.puff(0, 0.17, 730, 2780, 0.019, 0.0024, rough=0.35)
        s.wood(0.003, 0.75, 1.18, True)
        s.thump(0.002, 0.93, 181, 86, 0.026, 0.012)
        s.puff(0.006, 0.22, 115, 410, 0.031)
        s.puff(0.031, 0.21, 185, 760, 0.011, 0.0019)
        s.silk(0.017, 0.061, 0.046, 15, 0.44, 0.74)
        s.wet = 0.052

    elif name == "jump":
        s.wood(0, 0.62, 1.25, True)
        s.thump(0, 0.76, 192, 76, 0.041, 0.022)
        s.air(0, 0.343, 0.52, [139, 429, 884, 1548, 2388], 0.26, 0.255)
        s.silk(0.011, 0.185, 0.16, 36, 0.41, 0.85)
        s.crease(0.063, 0.56, 1.18)
        s.crease(0.096, 0.23, 0.9)
        s.puff(0.104, 0.16, 1230, 4700, 0.052, 0.015, rough=0.55)

    elif name == "slide":
        s.wood(0, 0.44, 1.46, True)
        s.crease(0.012, 0.35, 1.52)
        t = clock(0.541)
        u = t / t[-1]
        # Textured stick/slip friction. Plank seams pulse irregularly as the
        # courier moves across them, with a breathy falloff near the exit.
        phases = np.cumsum((193 - 116*u) * (1 + s.wobble(t, 40) * 0.38)) / RATE
        grooves = 0.71 + 0.29 * np.sin(TAU * phases)
        e = attack(t, 0.019) * (1 - u ** 2.5) * (1 + s.wobble(t, 38) * 0.3)
        friction = 0.7*s.noise(t, 160, 440) + 0.47*s.noise(t, 540, 1800) + 0.24*s.noise(t, 1800, 4400)
        s.place(0.005, friction * grooves * e, 0.44)
        s.puff(0.022, 0.21, 2800, 5680, 0.185, 0.045, rough=0.4)
        s.air(0, 0.552, 0.147, [1850, 1170, 660, 245], 0.28, 0.37, 0.77, 0.21)
        s.silk(0.027, 0.42, 0.12, 139, 0.40, 0.75)
        for j, at in enumerate((0.063, 0.155, 0.281, 0.438)):
            s.puff(at, 0.37 - 0.065*j, 142, 575, 0.019, 0.002)
        s.wet = 0.044

    elif name == "slam":
        # The downward dive stops short of a landing impact.
        s.crease(0, 0.47, 1.09)
        s.air(0.001, 0.295, 0.67, [2140, 801, 257, 114, 73], 0.355, 0.22, 0.59, 0.16)
        s.thump(0.026, 0.94, 272, 54, 0.081, 0.036, 0.012)
        s.silk(0.033, 0.162, 0.119, 29, 0.24)
        s.puff(0.117, 0.4, 48, 155, 0.038, 0.009)

    elif name == "land":
        s.wood(0, 0.86, 1.42)
        s.thump(0.001, 1.49, 186, 63, 0.054, 0.015)
        s.puff(0.004, 0.42, 72, 307, 0.056)
        s.wood(0.026, 0.44, 1.13, True)
        s.silk(0.014, 0.123, 0.138, 31, 0.26, 0.87)
        s.puff(0.02, 0.18, 668, 2120, 0.043, 0.006, rough=0.51)

    elif name == "dash":
        s.crease(0, 0.64, 0.86)
        s.air(0, 0.295, 0.78, [760, 2310, 970, 233, 116], 0.192, 0.213, 0.71, 0.11, 0.185)
        s.air(0.023, 0.414, 0.35, [436, 238, 120, 71], 0.142, 0.31, 0.75)
        s.thump(0.031, 1.43, 202, 64, 0.07, 0.034)
        s.silk(0.046, 0.198, 0.16, 53, 0.142)
        s.crease(0.054, 0.42, 0.65)
        s.puff(0.049, 0.29, 2720, 6290, 0.039, rough=0.53)
        s.wet = 0.102

    elif name == "fold":
        # Signature gesture. Paper strains in two directions, snaps over its
        # spine, then a short roll of thunder travels through the new floor.
        s.crease(0, 0.73, 0.99)
        s.air(0.004, 0.298, 0.64, [174, 498, 1540, 2860], 0.33, 0.225, 0.78)
        s.silk(0.005, 0.205, 0.42, 66, 0.53, 0.86)
        s.silk(0.047, 0.174, 0.18, 43, 0.39, 1.18)
        s.crease(0.101, 0.64, 0.77)
        s.crease(0.147, 0.94, 1.27)
        s.air(0.088, 0.48, 0.49, [1890, 862, 281, 172, 87], 0.233, 0.285)
        s.wood(0.161, 0.52, 1.38)
        s.thunder(0.157, 0.79, 0.795)
        s.silk(0.159, 0.348, 0.136, 59, 0.29, 0.85)
        s.wet, s.room = 0.147, 0.659

    elif name == "invalid":
        s.wood(0.001, 0.92, 1.133, True)
        s.puff(0.014, 0.31, 137, 390, 0.021)
        s.wood(0.078, 0.63, 1.184, True)
        s.thump(0.001, 0.54, 142, 94, 0.071, 0.052)
        s.modes(0.041, 0.27, 137, ((1, 1, 0.047), (1.085, 0.89, 0.034),
                  (3, 0.5, 0.024)), 0.18, rise=0.014, flex=0.024)
        s.puff(0.083, 0.22, 152, 416, 0.018)
        s.wet = 0.045

    elif name == "boost":
        # Three pressure ridges race past underfoot, then merge into one rush.
        s.thump(0.003, 0.67, 146, 54, 0.08, 0.02)
        s.puff(0.002, 0.26, 82, 333, 0.085)
        for j, at in enumerate((0.004, 0.092, 0.163)):
            s.crease(at, 0.34, 1.19 - j*0.18)
            s.thump(at, 0.63, 278, 113, 0.031, 0.014)
            s.air(at, 0.116, 0.34 + j*0.052, [172, 491, 1180], 0.27, 0.21, 0.55)
        s.air(0.136, 0.398, 0.257, [470, 1170, 2200, 2920], 0.22, 0.26, 0.51)
        s.wet = 0.094

    elif name == "spring":
        s.wood(0, 0.47, 1.05)
        s.thump(0.003, 1.18, 231, 70, 0.054, 0.019)
        t = clock(0.476)
        # A flexible lacquered board: one continuously bending resonance.
        f = 138 + 351*(1-np.exp(-t/0.098)) + 64*np.sin(TAU*18*t)*np.exp(-t/0.109)
        a = wavelet(f) + 0.35 * wavelet(f*2.261) + 0.19 * wavelet(f*3.391)
        s.place(0.016, a * attack(t, 0.007) * np.exp(-t/0.122), 0.88)
        s.air(0.009, 0.592, 0.21, [330, 820, 1740, 3290], 0.225, 0.27, 0.79)
        s.crease(0.04, 0.32, 0.98)
        s.silk(0.045, 0.248, 0.15, 48, 0.22)
        s.wet, s.room = 0.135, 0.535

    elif name == "bird":
        # This collectible can fire rapidly. Short, warm, no hard upper partial.
        s.jewel(0, 0.86, 1042, 0.207)
        s.wood(0, 0.13, 0.54, True)
        s.thump(0.001, 0.32, 683, 474, 0.016, 0.005)
        s.puff(0, 0.13, 1390, 3560, 0.008)
        s.wet = 0.051

    elif name == "ring":
        s.puff(0, 0.19, 326, 1630, 0.032)
        s.jewel(0, 0.97, 692, 0.644)
        s.modes(0.013, 0.28, 694, ((1.011, 0.90, 0.14), (2.012, 0.44, 0.081)),
                0.62, rise=0.016, flex=0.0015)
        s.air(0, 0.401, 0.068, [440, 1602, 3610], 0.22, 0.238, 0.52)
        s.facets(0.043, 0.267, 0.119, 9, 1360, 2550)
        s.wet, s.room = 0.18, 0.55

    elif name == "glass":
        s.crease(0, 0.66, 1.28)
        s.thump(0.002, 1.03, 208, 54, 0.057, 0.024)
        s.puff(0.002, 0.65, 178, 640, 0.054)
        s.puff(0.006, 0.37, 1960, 7600, 0.058, 0.002, rough=0.57)
        s.puff(0.015, 0.23, 880, 3240, 0.096, 0.003, rough=0.81)
        s.silk(0.019, 0.233, 0.19, 86, 0.29, 1.28)
        s.facets(0.009, 0.315, 0.48, 32, 823, 3270)
        s.facets(0.094, 0.556, 0.19, 23, 1640, 3940)
        s.wet, s.room = 0.116, 0.53

    elif name == "perfect":
        s.air(0, 0.284, 0.24, [398, 1401, 3440, 1580], 0.217, 0.188, 0.42)
        s.silk(0.005, 0.117, 0.14, 26, 0.39, 1.08)
        s.modes(0.043, 0.85, 1096, ((1, 0.84, 0.096), (1.128, 0.41, 0.067),
                (1.725, 0.29, 0.045), (2.425, 0.21, 0.061)), 0.44,
                rise=0.00093, flex=-0.079)
        s.thump(0.039, 0.54, 312, 129, 0.041, 0.021)
        s.facets(0.054, 0.179, 0.138, 7, 1700, 3150)
        s.wet, s.room = 0.135, 0.383

    elif name == "hit":
        s.wood(0, 0.81, 1.52)
        s.thump(0, 1.90, 223, 46, 0.117, 0.024)
        s.puff(0, 0.78, 65, 269, 0.089, rough=0.56)
        s.puff(0.006, 0.38, 470, 1516, 0.064, rough=0.84)
        s.crease(0.012, 0.74, 1.38)
        s.crease(0.028, 0.57, 1.73)
        s.silk(0.028, 0.254, 0.28, 59, 0.26, 0.65)
        s.wood(0.087, 0.38, 1.69)
        s.air(0.016, 0.51, 0.25, [930, 276, 161, 76], 0.17, 0.31, 0.61)
        s.wet, s.room = 0.161, 0.479

    elif name == "rewind":
        # Reversed paper catches accelerate as time closes up. Avoid a sharp
        # transient at the end so the separate recovery cue can land cleanly.
        s.air(0, 0.797, 0.48, [1590, 421, 148, 491, 1340, 2780], 0.703, 0.154, 0.51, 0.11)
        s.air(0.037, 0.731, 0.31, [112, 178, 340, 684], 0.489, 0.253, 0.42)
        t = clock(0.719)
        u = t / t[-1]
        a = s.noise(t, 274, 1680)
        pressure = (0.5 - 0.5*np.cos(TAU*(3.6*u+7.7*u*u)))**2
        s.place(0.008, a * pressure * bump(u, 0.66, 0.42, 0.32), 0.38)
        for at in (0.019, 0.161, 0.287, 0.39, 0.475, 0.536, 0.583, 0.618, 0.641):
            s.puff(at, 0.35, 435, 2450, 0.017, 0.0009, reverse=True)
        s.thump(0.159, 0.74, 287, 62, 0.096, 0.064, 0.008, reverse=True)
        s.jewel(0.416, 0.41, 837, 0.304, reverse=True)
        s.wet, s.room = 0.064, 0.265

    elif name == "save":
        # The page settles and a physical clasp catches.
        s.wood(0, 0.48, 1.26, True)
        s.thump(0, 0.82, 162, 74, 0.058, 0.035)
        s.silk(0.004, 0.129, 0.144, 37, 0.34)
        s.air(0.003, 0.171, 0.22, [155, 435, 1080], 0.42, 0.18)
        s.wood(0.092, 0.84, 0.81, True)
        s.jewel(0.094, 0.65, 854, 0.417)
        s.wet = 0.121

    elif name == "ready":
        s.air(0, 0.334, 0.22, [305, 876, 3116], 0.52, 0.22, 0.55)
        s.jewel(0.003, 0.43, 981, 0.18, reverse=True)
        s.wood(0.18, 0.43, 0.67, True)
        s.jewel(0.18, 0.85, 981, 0.501)
        s.thump(0.18, 0.57, 184, 82, 0.059, 0.027)
        s.facets(0.192, 0.334, 0.114, 9, 1410, 2490)
        s.wet, s.room = 0.136, 0.49

    elif name == "flight":
        # Air is displaced in a large arc. Folding wings open in staggered
        # pairs. A single low resonant breath trails the paper ray overhead.
        s.crease(0, 0.71, 1.09)
        s.silk(0.005, 0.476, 0.34, 158, 0.29, 0.99)
        s.air(0.001, 0.779, 0.38, [190, 473, 993, 1730, 649], 0.27, 0.25, 0.79)
        s.thunder(0.073, 0.57, 1.224)
        for at, strength in ((0.082, 1.0), (0.137, 0.68), (0.479, 0.51), (0.743, 0.24)):
            s.crease(at, 0.61*strength, 1.62)
            s.air(at, 0.571, 0.48*strength, [163, 480, 271, 118], 0.18, 0.344)
            s.silk(at, 0.326, 0.258*strength, 96, 0.28, 0.71)
        t = clock(1.427)
        u = t / t[-1]
        pitch = 72 + 46*bump(u, 0.26, 0.214, 0.34) - 19*u + 1.9*s.wobble(t, 9)
        breath = wavelet(pitch) + 0.5*wavelet(pitch*2.174) + 0.21*wavelet(pitch*3.17)
        breath += 0.35*s.noise(t, 109, 450)
        breath += 0.34*wavelet(pitch*4.14) + 0.149*wavelet(pitch*6.42)
        s.place(0.096, breath * bump(u, 0.326, 0.11, 0.236), 0.72)
        s.facets(0.219, 0.76, 0.081, 16, 1440, 2350)
        s.air(0.479, 1.3, 0.18, [611, 389, 244, 136], 0.21, 0.31, 0.84)
        s.wet, s.room = 0.19, 1.24

    elif name == "gate":
        s.wood(0, 0.47, 1.29, True)
        s.bronze(0.004, 0.93, 359, 1.427)
        s.air(0.029, 0.624, 0.048, [348, 733, 1359, 511], 0.21, 0.321)
        s.wet, s.room = 0.212, 1.289

    elif name == "win":
        # A single festival gong strike under an opening fan. Rockets burst
        # at different depths behind a shower of paper and bright fragments.
        s.wood(0, 0.62, 1.315)
        s.crease(0.009, 0.62, 1.21)
        s.air(0.004, 0.639, 0.295, [223, 761, 1980, 3170], 0.22, 0.232, 0.72)
        s.thunder(0.049, 0.49, 1.12)
        s.bronze(0.068, 1.01, 454, 2.147)
        s.jewel(0.083, 0.31, 1270, 1.338)
        s.facets(0.312, 1.147, 0.165, 34, 1670, 3580)
        s.silk(0.078, 0.59, 0.176, 153, 0.29)
        s.facets(0.089, 0.938, 0.19, 29, 1210, 3110)
        for at, power in ((0.448, 0.72), (0.627, 0.41), (0.971, 0.52), (1.145, 0.235)):
            s.puff(at, 0.42*power, 76, 274, 0.102, rough=0.4)
            s.thump(at, 0.89*power, 169, 50, 0.13, 0.023)
            s.puff(at, 0.36*power, 515, 2740, 0.029)
            s.silk(at + 0.034, 0.384, 0.24*power, 65, 0.49, 1.21)
        s.air(0.327, 1.693, 0.125, [537, 1360, 830, 431], 0.283, 0.319, 0.68)
        s.wet, s.room = 0.181, 1.435

    elif name == "out":
        s.wood(0, 0.59, 1.71)
        s.thump(0, 1.07, 143, 43, 0.194, 0.088)
        s.puff(0.006, 0.41, 59, 287, 0.163, rough=0.38)
        s.silk(0.017, 0.373, 0.205, 81, 0.21, 0.74)
        s.air(0.017, 1.118, 0.26, [1180, 382, 153, 94, 62], 0.183, 0.237, 0.613)
        s.puff(0.254, 0.34, 40, 128, 0.163, 0.047)
        for j, at in enumerate((0.09, 0.175, 0.291, 0.462, 0.717)):
            s.wood(at, 0.43 - j*0.069, 1.39, True)
        s.wet, s.room = 0.177, 0.875

    elif name == "steer":
        s.air(0, 0.176, 0.53, [355, 874, 435, 227], 0.253, 0.259, 0.72, 0.162)
        s.silk(0.002, 0.112, 0.185, 32, 0.39, 0.77)
        s.puff(0.017, 0.29, 164, 410, 0.028, 0.0028)
        s.wet = 0.027

    elif name == "roar":
        # Descending, roughened glottal pulses form a dragon's breath.
        t=clock(1.09)
        f=np.interp(t,[0,.093,.26,.59,.99],[53,105,87,61,43])*(1+.079*s.wobble(t,31))
        glottis=signal.sawtooth(np.cumsum(f)*TAU/RATE, width=.69)
        rattle=(.68+.38*s.wobble(t,85))*(1+.19*wavelet(f*.44))
        roar=(unit(band(glottis,62,187))*.54+unit(band(glottis,240,501))*.56+
              unit(band(glottis,677,1150))*.31+.23*s.noise(t,258,1350))
        s.place(0,np.tanh(1.35*roar*rattle)*bump(t,.16,.084,.336)*attack(t,.032),.8)
        s.thump(.18,.81,132,56,.19,.10)
        s.air(.186,1.337,.48,[129,339,807,1770,2498],.788,.162,.66,.31)
        s.silk(.37,.76,.136,44,.64,.84)
        s.wet=.142
    elif name == "mirror":
        # A sheet of polished metal flexes into a dome.
        s.crease(0,.52,.64)
        s.modes(.004,.63,768,[(1,1,.091),(2.34,.61,.082),(3.77,.3,.095),(5.28,.12,.079)],.38)
        s.air(.0,.38,.19,[3360,932,317],.173,.41,.5)
        s.thump(.003,.4,539,103,.073,.021)
        s.wet=.134
    elif name == "phoenix":
        # Impulse, feather strokes and the reflection leaping away.
        s.thump(0,1.08,226,65,.148,.04)
        s.thunder(.018,.47,.41)
        s.crease(.008,.58,.89)
        s.silk(.033,.523,.31,71,.38,.78)
        s.air(.012,.77,.47,[145,779,2410,967,320],.29,.39,.59,.15)
        s.air(.204,.543,.31,[411,1102,3925],.71,.197,.45)
        s.facets(.051,.31,.18,11,2067,6069)
        s.wet=.097
    elif name == "chain":
        # Two interlocking iron bands tear apart in fast succession.
        s.thump(.0,.74,213,47,.116,.069)
        for pos,base,level in [(0,246,.68),(.034,387,.53),(.091,502,.35),(.151,211,.15)]:
            s.modes(pos,level,base,[(1,1,.125),(2.18,.49,.194),(3.67,.61,.139),
                    (5.94,.21,.116),(7.31,.17,.12)],.62)
            s.puff(pos,.28,508,3320,.023)
        s.facets(.061,.42,.19,19,1501,5307)
        s.wet=.16
    elif name == "unseal":
        t=clock(1.83)
        bend=np.interp(t,[0,.096,.21,.56,.83,1.41,1.83],[161,303,351,265,341,532,386])
        airy=wavelet(bend*(1+.017*s.wobble(t,16)))+.19*wavelet(2.04*bend)
        s.place(.0,airy*attack(t,.125)*bump(t,.46,.33,.54),.56)
        s.air(0,1.8,.54,[65,205,571,1690,740,362],.32,.42,.9)
        s.thump(.02,.86,109,52,.351,.174)
        s.silk(.128,1.316,.129,89,.31,.91)
        s.facets(.193,1.125,.162,31,2367,7615)
        s.wet=.29
        s.room=.59
    else:
        raise KeyError(name)

    return s.finish()


def pcm(a):
    return np.rint(np.clip(a, -1, 1) * 32767).astype("<i2").tobytes()


def run_preview(cues):
    """A short mock run for checking masking and headroom before integration."""
    events = (
        (0.05, "tap"), (0.29, "go"), (0.83, "step"), (0.99, "step"),
        (1.12, "steer"), (1.15, "step"), (1.26, "bird"), (1.34, "step"),
        (1.43, "bird"), (1.49, "jump"), (1.63, "bird"), (1.79, "bird"),
        (1.94, "ring"), (2.20, "slam"), (2.39, "land"), (2.59, "step"),
        (2.75, "step"), (2.89, "slide"), (3.11, "perfect"), (3.39, "step"),
        (3.55, "boost"), (3.69, "step"), (3.83, "step"), (3.95, "step"),
        (4.08, "dash"), (4.18, "glass"), (4.34, "step"), (4.49, "step"),
        (4.66, "fold"), (4.96, "perfect"), (5.19, "land"), (5.33, "step"),
        (5.50, "gate"), (5.63, "step"), (5.77, "step"), (5.87, "spring"),
        (6.16, "bird"), (6.33, "bird"), (6.57, "ring"), (6.98, "land"),
        (7.20, "hit"), (7.39, "rewind"), (8.21, "save"), (8.56, "step"),
        (8.73, "steer"), (8.79, "step"), (8.96, "bird"), (9.02, "ready"),
        (9.19, "step"), (9.39, "jump"), (9.69, "flight"), (10.41, "bird"),
        (10.59, "bird"), (10.77, "bird"), (11.01, "ring"), (11.40, "win"),
    )
    out = np.zeros(samples(13.95))
    rng = np.random.default_rng(5931)
    left = True
    for at, name in events:
        a = cues[name]
        if name in ("step", "bird", "steer"):
            pitch = rng.uniform(0.981, 1.019)
            if name == "step":
                pitch *= 0.951 if left else 1.045
                left = not left
            a = np.interp(np.arange(0, len(a)-1, pitch), np.arange(len(a)), a)
        i = round(at*RATE)
        out[i:i+len(a)] += a * SPEC[name][1]
    if np.max(np.abs(out)) > 0.95:
        raise ValueError("Preview exceeds the test mix peak budget")
    return out


def render():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    previews = []
    cues = {}
    for i, (name, (duration, gain)) in enumerate(SPEC.items()):
        seed = 314159 + sum((j+1)*ord(c) for j, c in enumerate(name))
        a = design(name, seed)
        assert len(a) == samples(duration)
        assert np.isfinite(a).all() and abs(np.max(np.abs(a)) - PEAK) < 1e-6
        raw = pcm(a)
        assert raw[:2] == raw[-2:] == bytes(2)
        (OUTPUT / (name + ".pcm")).write_bytes(raw)
        cues[name] = a
        previews.extend((a * gain, np.zeros(samples(0.21))))
        loud = np.sqrt(np.mean(a*a))
        print(f"{i+1:2} {name:8} {duration:6.3f} s  gain {gain:4.2f}  RMS {20*np.log10(loud):5.1f} dB")

    with wave.open(str(PREVIEW), "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(RATE)
        # Live run first, then a second of space and the individual samples.
        wav.writeframes(pcm(np.concatenate([run_preview(cues), np.zeros(RATE), *previews])))


if __name__ == "__main__":
    render()
