#!/usr/bin/env python3
"""Checks how the SFe files are played, for what the compliance tests do not cover (see README.md)."""

import math
import os
import struct
import sys
from concurrent.futures import ThreadPoolExecutor

from run_tests import render, write_settings
from sfe_writer import SfeFile, Zone, modulator, wav

RATE = 48000
FREQUENCY = 480  # Of the sample
GM_ON, GM_OFF = "F0 7E 7F 09 01 F7", "F0 7E 7F 09 02 F7"
failures = 0


def check(name, condition, details=""):
    global failures
    print("%-7s %s%s" % ("OK" if condition else "FAILED", name, "" if condition or details == "" else ": %s" % (details,)))
    if not condition:
        failures += 1


def write_midi(path, events):
    """events: (time in seconds, bytes), a quarter being 0.5 s"""
    track, last = b"", 0
    for time, message in sorted(events, key=lambda event: event[0]):
        ticks = round(time * 960)
        delta, last = ticks - last, ticks
        length = bytes([delta & 0x7F])
        while delta > 0x7F:
            delta >>= 7
            length = bytes([0x80 | (delta & 0x7F)]) + length
        track += length + (message if message[0] != 0xF0 else bytes([0xF0, len(message) - 1]) + message[1:])
    track += b"\0\xFF\x2F\0"
    with open(path, "wb") as file:
        file.write(b"MThd" + struct.pack(">IHHH", 6, 0, 1, 480) + b"MTrk" + struct.pack(">I", len(track)) + track)


def cc(time, *values):
    """Successive controllers: number, value, number, value..."""
    return [(time, bytes([0xB0, values[i], values[i + 1]])) for i in range(0, len(values), 2)]


def nrpn(time, generator, offset):
    """Offset of a generator (sf2 section 9.6): data entry LSB then MSB"""
    return cc(time, 99, 120, 98, generator, 38, (offset + 8192) & 0x7F, 6, (offset + 8192) >> 7)


def note(preset=0, start=0.1, end=1.0):
    return [(start / 2, bytes([0xC0, preset])), (start, bytes([0x90, 60, 127])), (end, bytes([0x80, 60, 64]))]


def wheel(time, value):
    return [(time, bytes([0xE0, value & 0x7F, value >> 7]))]


def sysex(time, text):
    return [(time, bytes.fromhex(text))]


class Synth:
    def __init__(self, executable, directory):
        self.executable = os.path.abspath(executable)
        self.directory = os.path.abspath(directory)
        os.makedirs(self.directory, exist_ok=True)
        write_settings(self.directory)

    def play(self, name, file, events):
        """Rendering in 32-bit floats, two channels"""
        path = os.path.join(self.directory, name)
        file.write(path + ".sf4")
        write_midi(path + ".mid", events)
        code, messages = render(self.executable, self.directory, {"name": name, "effects": False}, self.directory)
        if code != 0:
            raise RuntimeError("%s: %s" % (name, messages))
        with open(path + ".wav", "rb") as output:
            data = output.read()
        for extension in (".sf4", ".mid", ".wav"):
            os.remove(path + extension)
        return data[data.index(b"data") + 8:]


def measure(data, start, end):
    """Level in dB and pitch in cents (0 for the sample) of the left channel between two times"""
    values = struct.unpack("<%df" % (len(data) // 4), data)[::2][int(start * RATE):int(end * RATE)]
    level = 20 * math.log10(max(1e-9, math.sqrt(2 * sum(value * value for value in values) / len(values))))
    crossings = [i - values[i] / (values[i] - values[i - 1]) for i in range(1, len(values)) if values[i - 1] < 0 <= values[i]]
    if len(crossings) < 2:
        return level, None
    period = (crossings[-1] - crossings[0]) / (len(crossings) - 1)
    return level, 1200 * math.log2(RATE / period / FREQUENCY)


def make_file(generators=(), default_modulators=()):
    file = SfeFile()
    values = [round(12000 * math.sin(2 * math.pi * FREQUENCY * i / RATE)) for i in range(RATE)]
    file.default_modulators = list(default_modulators)
    sample = file.add_sample("sine", wav(values), RATE, loop=(0, RATE))
    file.instruments.append(("sine", [Zone(sorted(generators) + [(53, sample)])]))
    file.presets.append(("sine", 0, 0, [Zone([(41, 0)])]))
    return file


def test_changes(synth):
    """Level and pitch before and after messages received during a note, the sound being stable"""
    loop = [(54, 1)]
    bend = [modulator(0x020E, 52, 12700, 0x0010)]
    full = 12700 * 8191 / 8192
    cases = [
        # Name, messages, level and pitch before 0.5 s, then after
        ("pitch wheel before a note", wheel(0, 16383), (0, full / 64), (0, full / 64)),
        ("pitch wheel moved during a note", wheel(0.5, 16383), (0, 0), (0, full / 64)),
        ("pitch wheel at its minimum during a note", wheel(0.5, 0), (0, 0), (0, -12700 / 64)),
        ("sensitivity changed during a note", wheel(0, 16383) + cc(0.5, 101, 0, 100, 0, 6, 12), (0, full / 64), (0, full * 12 / 128)),
        ("offset before a note", nrpn(0, 48, 100), (-10, 0), (-10, 0)),
        ("offset during a note", nrpn(0.5, 48, 100), (0, 0), (-10, 0)),
        ("offsets of several generators", nrpn(0, 48, 60) + nrpn(0, 52, -40) + nrpn(0.5, 51, 3), (-6, -40), (-6, 260)),
        ("offset replaced", nrpn(0, 48, 100) + nrpn(0.5, 48, 30), (-10, 0), (-3, 0)),
        ("offset beyond the limit of a generator", nrpn(0, 48, 30) + nrpn(0.5, 48, -300), (-3, 0), (0, 0)),
        ("offset applied by the data entry MSB only", nrpn(0, 48, 0) + cc(0.3, 38, 100) + cc(0.5, 6, 64), (0, 0), (-10, 0)),
        ("data entry LSB kept for another generator", cc(0, 99, 120, 98, 52, 38, 50, 6, 64, 98, 48, 6, 64), (-5, 50), (-5, 50)),
        ("offset 0", nrpn(0, 48, 100) + nrpn(0.5, 48, 0), (-10, 0), (0, 0)),
        ("number in several messages", cc(0, 99, 120, 98, 100, 98, 48, 38, 100, 6, 64) + cc(0.5, 98, 48, 6, 64), (0, 0), (-10, 0)),
        ("number not finished", nrpn(0, 52, 40) + cc(0, 98, 100) + cc(0.5, 38, 100, 6, 64), (0, 40), (0, 40)),
        ("registered parameter selected after", nrpn(0, 48, 100) + cc(0.5, 101, 127, 100, 127, 6, 65), (-10, 0), (-10, 0)),
        ("reset all controllers: offset kept", nrpn(0, 48, 100) + cc(0.5, 121, 0, 6, 65), (-10, 0), (-10, 0)),
        ("offset ignored in GM", sysex(0, GM_ON) + nrpn(0.02, 48, 100) + nrpn(0.5, 48, 100), (0, 0), (0, 0)),
        ("system reset: offset removed", nrpn(0, 48, 100) + sysex(0.02, GM_OFF), (0, 0), (0, 0)),
        ("offset of another channel", [(time, bytes([0xB1]) + message[1:]) for time, message in nrpn(0, 48, 100)], (0, 0), (0, 0)),
    ]

    def play(case):
        return synth.play("change_%d" % cases.index(case), make_file(loop, bend), case[1] + note())

    reference = measure(synth.play("change", make_file(loop, bend), note()), 0.3, 0.45)[0]
    with ThreadPoolExecutor(8) as executor:
        for (name, _, before, after), data in zip(cases, executor.map(play, cases)):
            measures = [measure(data, 0.3, 0.45), measure(data, 0.6, 0.95)]
            isRight = all(pitch is not None and abs(level - reference - expected[0]) < 0.05 and abs(pitch - expected[1]) < 0.3
                          for (level, pitch), expected in zip(measures, (before, after)))
            check(name, isRight, [(round(level - reference, 2), pitch and round(pitch, 2)) for level, pitch in measures])


def test_scales(synth):
    """Offset of each generator: same sound as with the value of the generator changed in the file"""
    # Parameters with which every generator is heard
    base = {5: 50, 6: 60, 7: 300, 8: 9000, 9: 100, 10: 500, 11: 700, 13: 30, 15: 200, 16: 300, 17: 100, 21: -5000, 22: 200, 23: -6000, 24: 100,
            25: -6000, 26: -4000, 27: -5000, 28: -2000, 29: 500, 30: -1000, 31: 20, 32: 30, 33: -7000, 34: -5000, 35: -6000, 36: -1500, 37: 200,
            38: -1500, 39: 20, 40: 30, 48: 50, 51: 2, 52: 20, 54: 1, 56: 90, 58: 55,
            61: 0, 62: 11000, 63: 50, 64: 600, 65: 25, 66: 200, 67: 150, 68: -4000, 69: -5000, 70: 0, 71: 0, 72: 40, 73: 70, 74: 250, 75: 400,
            76: -6000, 77: -4000, 78: -5000, 79: -2000, 80: 300, 81: -1000, 82: 20, 83: 30, 84: -1000, 85: 100, 86: 40, 87: -6000, 88: 0, 89: 100}
    scales = dict.fromkeys((5, 6, 7, 8, 10, 11, 62, 64, 74, 75), 2)
    scales.update(dict.fromkeys((21, 23, 25, 26, 27, 28, 30, 33, 34, 35, 36, 38, 68, 69, 76, 77, 78, 79, 81, 84, 87), 2))
    scales.update({22: 4, 24: 4})
    scales.update(dict.fromkeys((54, 58, 61, 70, 71, 88), 0))  # Neither a value, nor modified during a note
    silent = (15, 16, 89)  # Effects

    def play(generator, name, offset, isMessage):
        generators = dict(base)
        if generator == 62:  # Limit that is reached
            generators[62] = 8500
        if not isMessage:
            generators[generator] += offset
        # The key scaling needs another key than 60
        events = [(time, message[:1] + bytes([70]) + message[2:] if message[0] in (0x80, 0x90) else message) for time, message in note()]
        return synth.play("scale_%d_%s" % (generator, name), make_file([(key, value & 0xFFFF) for key, value in generators.items()]),
                          events + (nrpn(0, generator, offset) if isMessage else []))

    def compare(generator):
        scale = scales.get(generator, 1)
        results = [play(generator, "base", 0, False), play(generator, "message", 20, True)]
        if scale == 0:
            return results[0] == results[1]
        results.append(play(generator, "file", 20 * scale, False))
        return results[1] == results[2] and (results[0] != results[1] or generator in silent)

    with ThreadPoolExecutor(12) as executor:
        results = dict(zip(base, executor.map(compare, base)))
    check("offset of each generator (%d)" % len(base), all(results.values()), [generator for generator, result in results.items() if not result])


def main():
    if len(sys.argv) != 3:
        print("Usage: %s <polyphone executable or render_midi> <working directory>" % sys.argv[0])
        return 2
    synth = Synth(*sys.argv[1:])
    test_changes(synth)
    test_scales(synth)
    print("%d failure(s)" % failures)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
