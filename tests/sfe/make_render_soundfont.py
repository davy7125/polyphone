#!/usr/bin/env python3
"""Writes the soundfont polyphone-test.sfe of the rendering tests (tests/render): what the SFe format adds to the sounds.

Usage: make_render_soundfont.py <file>
"""

import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sfe_writer import SfeFile, Zone, modulator, wav  # noqa: E402

# Generators of SFe
FILTER_TYPE, MAX_FILTER, FILTER_Q_OFFSET, VIB_TO_FILTER, VIB_TO_VOLUME, MOD_TO_AMPLITUDE, VIB_TO_AMPLITUDE = range(61, 68)
FADE_MOD_LFO, FADE_VIB_LFO, MOD_WAVEFORM, VIB_WAVEFORM, MOD_PHASE, VIB_PHASE, ENV2_TO_PITCH, ENV2_TO_FILTER = range(68, 76)
DELAY_ENV2, ATTACK_ENV2, HOLD_ENV2, DECAY_ENV2, SUSTAIN_ENV2, RELEASE_ENV2 = range(76, 82)
DECAY2, SUSTAIN2, GAIN, DELAY_VOICE, IGNORE_NOTE_OFF = range(84, 89)


def signed(value):
    return value & 0xFFFF


def main():
    generator = random.Random(7)
    file = SfeFile()
    length = 24000
    harmonics = [round(9000 * sum(math.sin(2 * math.pi * 220 * n * i / 48000) / n for n in range(1, 12))) for i in range(length)]
    noise = [generator.randint(-3000000, 3000000) for _ in range(length)]
    loud = [1.8 * math.sin(2 * math.pi * 440 * i / 44100) for i in range(4410)]
    tone = file.add_sample("harmonics", wav(harmonics), length, key=57, loop=(2400, 2400 + 48000 // 220 * 11 * 10))
    hiss = file.add_sample("noise", wav(noise, 24), length, key=60, loop=(0, length))
    high = file.add_sample("loud", wav(loud, rate=44100, is_float=True), 4410, rate=44100, key=69, loop=(0, 4410))

    # Default modulators: velocity, volume, pan, pitch wheel, a curve on the modulation wheel (its depth being the RPN 5), sends
    file.curves = [("steps", [(0, 0), (4096, 0), (4096, 8192), (12288, 8192), (16384, 16384)]), ("bend", [(0, 0), (8192, 2000), (16384, 16384)])]
    file.default_modulators = [
        modulator(0x0502, 48, 960), modulator(0x0587, 48, 960), modulator(0x058B, 48, 960), modulator(0x028A, 17, 500),
        modulator(0x020E, 52, 12700, 0x0010), modulator(0x1081, 6, 1600, 0x0011, record=(1, 0)),
        modulator(0x00DB, 16, 1000), modulator(0x00DD, 15, 1000)]

    looped = [(54, 1)]
    presets = [
        ("filters", tone, [(FILTER_TYPE, 1), (8, 7000), (9, 120), (22, 0), (VIB_TO_FILTER, 1800), (24, signed(-500))] + looped, []),
        ("notch", hiss, [(FILTER_TYPE, 4), (8, 8000), (FILTER_Q_OFFSET, signed(-200)), (10, 2400), (MOD_WAVEFORM, 2), (MAX_FILTER, 9500)] + looped, []),
        ("lfo", tone, [(MOD_TO_AMPLITUDE, 700), (MOD_WAVEFORM, 3), (22, 1200), (FADE_MOD_LFO, 0), (5, 100), (VIB_WAVEFORM, 1), (VIB_PHASE, 90),
                       (6, 80), (24, 800), (VIB_TO_VOLUME, 40)] + looped, []),
        ("envelopes", tone, [(33, 0x8000), (34, 0x8000), (36, 2400), (37, 300), (DECAY2, 3000), (SUSTAIN2, signed(-200)), (38, 0), (DELAY_ENV2, signed(-2400)),
                             (ATTACK_ENV2, signed(-1200)), (HOLD_ENV2, 0), (DECAY_ENV2, 1200), (SUSTAIN_ENV2, 400), (ENV2_TO_PITCH, 700),
                             (ENV2_TO_FILTER, 2400), (8, 8500)] + looped, []),
        ("alternating", tone, [(54, 4), (GAIN, 60)], [modulator(0x1081, 52, 400, record=(0, 0))]),
        ("delayed", high, [(DELAY_VOICE, signed(-1800)), (IGNORE_NOTE_OFF, 1), (36, signed(-600)), (37, 960), (48, 120)] + looped, []),
        ("release", tone, [(54, 2), (38, signed(-1200))], []),
        ("linked", tone, looped, [modulator(0x0081, 0x8001, 100), modulator(0x007F, 8, signed(-4000) - 65536), ]),
    ]
    for number, (name, sample, generators, modulators) in enumerate(presets):
        file.instruments.append((name, [Zone(generators + [(53, sample)], modulators)]))
        file.presets.append((name, number, 0, [Zone([(17, 100 * (number % 3 - 1) & 0xFFFF), (41, number)])]))
    file.presets.append(("kit", 0, 128, [Zone([(43, 36 | (59 << 8)), (41, 1)]), Zone([(43, 60 | (96 << 8)), (41, 3)])]))
    file.write(sys.argv[1])


if __name__ == "__main__":
    main()
