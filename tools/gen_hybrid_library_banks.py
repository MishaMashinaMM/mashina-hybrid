#!/usr/bin/env python3
"""Original C3-rooted Web Library collections; no change to firmware starter.
SMP4 uses signed PCM8, the existing 32-slot/490496-byte pool and checksums.
Only standard-library math; generated assets are deterministic.
"""
import base64
import math
import struct
import sys
import zlib
from pathlib import Path
from gen_drum_sampler_starter import make_hybrid, RATE

CAPACITY = 490496
ROOT = 440 * 2 ** ((48 - 69) / 12)
HEADER = 1024
# Integer harmonics of C3. Distinct harmonic shapes, no recorded source
# material. Keep highest harmonic below Nyquist at the source rate.
FAMILIES = (
    ("ROUND", (1, .08, .19)),
    ("BRASS", (1, .82, .56, .42, .28, .22, .18, .14)),
    ("REED", (1, .12, .7, .08, .44, .04, .22, .03, .14)),
    ("GLASS", (1, .05, .35, .04, .12, .08, .31, .03, .18)),
    ("HOLLOW", (1, 0, .32, 0, .20, 0, .13, 0, .1)),
    ("STRING", (1, .74, .35, .23, .39, .22, .14, .22, .12, .09)),
    ("ORGAN", (1, .56, .29, .18, .09, .15, .05, .04)),
    ("METAL", (1, -.41, .32, -.20, .14, -.30, .22, .11, -.09)),
)
# name, duration, attack, release, floor envelope, decay, brightness
VARIANTS = (
    ("BASS", .90, .006, .08, .56, 4.0, .70),
    ("KEY", 1.20, .009, .12, .14, 3.8, 1.0),
    ("PAD", 2.00, .29, .34, .84, .6, .88),
    ("PLUCK", .65, .004, .09, .025, 6.8, 1.0),
)

def pack(slots):
    assert len(slots) == 32
    h, payload = bytearray(HEADER), bytearray()
    for i, (name, rate, pcm) in enumerate(slots):
        assert 1 <= len(name) <= 16 and len(pcm)
        assert all(32 <= b <= 126 for b in name.encode("ascii"))
        struct.pack_into("<III16s", h, 20 + i * 28, len(payload), len(pcm), rate, name.encode("ascii"))
        payload.extend(pcm)
    assert len(payload) <= CAPACITY
    struct.pack_into("<4sIIII", h, 0, b"SMP4", 4, 0, len(payload), zlib.crc32(payload))
    struct.pack_into("<I", h, HEADER - 4, zlib.crc32(h[:-4]))
    return bytes(h + payload)

def steady(harmonics):
    """Four seconds of constant-level C3, with de-clicked ends."""
    n = RATE * 4
    norm = sum(map(abs, harmonics))
    pcm = bytearray(n)
    for k in range(n):
        t = k / RATE
        env = min(1, t / .012, (n - 1 - k) / (RATE * .045))
        angle = math.tau * ROOT * t
        signal = sum(a * math.sin((j+1) * angle) for j, a in enumerate(harmonics)) / norm
        pcm[k] = round(105 * env * signal) & 255
    return bytes(pcm)

def sustained():
    _, j = make_hybrid()
    slots = [(s["name"], s["rate"], base64.b64decode(s["pcm"])) for s in j["slots"]]
    tones = (
        ("SINE HOLD", (1,)),
        ("TRI HOLD", (1, 0, -.111, 0, .04)),
        ("SAW HOLD", (1, .5, .333, .25, .2, .167, .143)),
        ("SQUARE HOLD", (1, 0, .333, 0, .2, 0, .143)),
        ("REED HOLD", FAMILIES[2][1]),
        ("ORGAN HOLD", FAMILIES[6][1]),
    )
    for k, (name, harmonics) in enumerate(tones):
        slots[k] = (name, RATE, steady(harmonics))
    return pack(slots)

def texture(harmonics, variant, family_index):
    style, seconds, attack, release, floor, decay, brightness = variant
    n = round(seconds * RATE)
    pcm = bytearray(n)
    # Fundamental remains at C3. Harmonics become darker as the sound
    # decays; PAD has slow, periodic brightness movement rather than detune.
    harmonics = tuple(a if j == 0 else a * brightness for j, a in enumerate(harmonics))
    norm = sum(map(abs, harmonics))
    for k in range(n):
        t = k / RATE
        env = min(1, t / attack, (n - 1 - k) / (RATE * release))
        env *= floor + (1 - floor) * math.exp(-decay * t)
        phase = math.tau * ROOT * t
        bright = .46 + .54 * math.exp(-(1.4 + .17 * family_index) * t)
        if style == "PAD":
            bright = .78 + .20 * math.sin(math.tau * (.47 + .06 * family_index) * t)
        elif style == "BASS":
            bright *= .8
        sig = sum(a * (bright ** (j / 3)) * math.sin((j + 1) * phase)
                  for j, a in enumerate(harmonics)) / norm
        pcm[k] = round(max(-127, min(127, 116 * env * sig))) & 255
    return bytes(pcm)

def instruments():
    slots = []
    # Group by playing style, so the first six default track assignments
    # already offer six distinct timbres. All 32 are rooted at C3.
    for v in VARIANTS:
        for i, (name, harmonics) in enumerate(FAMILIES):
            slots.append((f"{name} {v[0]}", RATE, texture(harmonics, v, i)))
    return pack(slots)

def main():
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    for filename, data in (("SUSTAINED.SMP", sustained()), ("INSTRUMENTS.SMP", instruments())):
        (out / filename).write_bytes(data)
        print(f"{filename}: 32 sounds, {len(data)-HEADER} / {CAPACITY} PCM bytes")

if __name__ == "__main__":
    main()
