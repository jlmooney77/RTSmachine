"""Render the four original, mono AudioLab sound effects with standard Python."""
import array
import math
from pathlib import Path
import random
import sys
import wave


def render(name, duration, seed):
    rate = 48000
    rng = random.Random(seed)
    samples = []
    slow = fast = 0.
    for i in range(int(rate * duration)):
        t = i / rate
        white = rng.uniform(-1., 1.)
        slow += .044 * (white - slow)
        fast += .47 * (white - fast)
        dust = fast - slow
        if name == "Discharge":
            # Sharp compressed air transient with a descending mechanical thump.
            v = 1.3*dust*math.exp(-48*t) + 2*slow*math.exp(-12*t)
            v += .62*math.sin(math.tau*(76*t + 3.8*(1-math.exp(-45*t))))*math.exp(-18*t)
        elif name == "Ricochet":
            v = dust*math.exp(-90*t) + .6*slow*math.exp(-16*t)
            for f in (1190, 2011, 3221, 4117):
                v += .12*math.sin(math.tau*f*t)*math.exp(-t*(9+f/320))
        elif name == "Restore":
            # Filtered air and a single rising, softly gated sweep.
            v = (.23*dust + .29*math.sin(math.tau*(320*t+460*t*t)))*math.sin(math.pi*t/duration)**2
        else:
            # Two staggered latch impacts and a short resonant tail.
            v = 0.
            for offset in (0., .142):
                u = t-offset
                if u >= 0:
                    v += (dust*1.6*math.exp(-48*u) + slow*math.exp(-17*u)
                          + .29*math.sin(math.tau*227*u)*math.exp(-15*u)
                          + .11*math.sin(math.tau*793*u)*math.exp(-12*u))
        samples.append(v * min(1., t/.002, (duration-t)/.035))
    scale = 20480/max(map(abs, samples))
    pcm = array.array("h", (round(v*scale) for v in samples))
    if sys.byteorder != "little":
        pcm.byteswap()
    with wave.open(str(Path(__file__).with_name(name+".wav")), "wb") as output:
        output.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        output.writeframes(pcm.tobytes())


if __name__ == "__main__":
    for seed, (name, duration) in enumerate((("Discharge", .38), ("Ricochet", .42),
                                             ("Restore", .55), ("Latch", .64))):
        render(name, duration, seed)
