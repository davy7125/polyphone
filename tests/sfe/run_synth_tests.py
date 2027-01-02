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


def make_file(generators=(), default_modulators=(), modulators=()):
    file = SfeFile()
    file.curves = [("curve", [(0, 1000), (5000, 15000), (12000, 3000), (16256, 16000)])]
    values = [round(12000 * math.sin(2 * math.pi * FREQUENCY * i / RATE)) for i in range(RATE)]
    file.default_modulators = list(default_modulators)
    sample = file.add_sample("sine", wav(values), RATE, loop=(0, RATE))
    file.instruments.append(("sine", [Zone(sorted(generators) + [(53, sample)], modulators)]))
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


def test_links(synth):
    """Linked modulators: through a linear modulator, same sound as with the source used directly"""
    values = (0, 1, 16, 64, 65, 100, 126, 127)
    steps = [(0.1 + 0.2 * i, 0.3 + 0.2 * i) for i in range(len(values))]
    # Not compared: the linear, unipolar and descending shape, 1/128 higher through a link because the input goes up to 1
    shapes = [(name, kind | polarity | direction) for name, kind in (("linear", 0), ("concave", 0x400), ("convex", 0x800), ("switch", 0xC00), ("custom", 0x1000))
              for polarity in (0, 0x200) for direction in (0, 0x100) if kind | polarity != 0 or direction == 0]
    sources = [("controller", 0x94, lambda time, value: cc(time, 20, value)), ("pressure", 0x0D, lambda time, value: [(time, bytes([0xD0, value]))])]

    def play(case):
        number, (source, shape, isLinked) = case
        record = (0, 0) if shape & 0x1000 else None
        if isLinked:
            modulators = [modulator(source[1], 0x8001, 30), modulator(0x7F | shape, 52, 1200, 0, 0, record)]
        else:
            modulators = [modulator(source[1] | shape, 52, 1200, 0, 0, record)]
        events = [event for (time, _), value in zip(steps, values) for event in source[2](time, value)]
        data = synth.play("link_%d" % number, make_file([(54, 1)], (), modulators), events + note(0, 0.1, steps[-1][1] + 0.1))
        return [measure(data, start + 0.06, end - 0.01)[1] for start, end in steps]

    cases = [(source, shape, isLinked) for source in sources for _, shape in shapes for isLinked in (False, True)]
    with ThreadPoolExecutor(12) as executor:
        results = list(executor.map(play, enumerate(cases)))
    for i in range(0, len(cases), 2):
        name = next(name for name, shape in shapes if shape == cases[i][1])
        isRight = all(None not in pair and abs(pair[0] - pair[1]) < 0.3 for pair in zip(results[i], results[i + 1]))
        check("link, %s, %s%s%s" % (cases[i][0][0], name, ", bipolar" * (cases[i][1] & 0x200 != 0), ", descending" * (cases[i][1] & 0x100 != 0)), isRight,
              [[pitch and round(pitch, 1) for pitch in result] for result in results[i:i + 2]])


def test_link_rules(synth):
    """Linked modulators: input, identical and ignored modulators, for the values of two controllers"""
    first, second, link, constant = 0x94, 0x95, 0x7F, 0
    descending, bipolar, concave, convex, switch, custom = 0x100, 0x200, 0x400, 0x800, 0xC00, 0x1000

    def to(position, source, amount, *others):
        return modulator(source, 0x8000 | position, amount, *others)

    def end(source, amount, amount_source=0, transform=0):
        return modulator(source, 52, amount, amount_source, transform, (0, 0) if source & custom else None)

    def curve(x):  # See make_file
        points = [(0, 1000), (5000, 15000), (12000, 3000), (16256, 16000)]
        following = next((i for i, point in enumerate(points) if point[0] > x), None)
        if following is None:
            return points[-1][1] / 16384
        (x1, y1), (x2, y2) = points[following - 1], points[following]
        return (y1 + (y2 - y1) * (x - x1) / (x2 - x1)) / 16384

    top = 1200 * 127 / 128
    chain = [to(1, first, 100), end(link, 1200)]
    cases = [
        # Name, lists of modulators (default, global zone, zone, preset), then values of the controllers and pitch
        ("amount without effect on the range", ([], [], [to(1, first, 1), end(link, 1200)], []), [(64, 0, 600), (127, 0, top)]),
        ("negative amount", ([], [], [to(1, first, -100), end(link, 1200)], []), [(0, 0, 1200), (64, 0, 600), (127, 0, 1200 - top)]),
        ("linear, descending", ([], [], [to(1, first, 100), end(link | descending, 1200)], []), [(0, 0, 1200), (127, 0, 1200 - top)]),
        ("linear, bipolar", ([], [], [to(1, first, 100), end(link | bipolar, 1200)], []), [(0, 0, -1200), (64, 0, 0), (96, 0, 600)]),
        ("constant input, linear", ([], [], [to(1, constant, 100), end(link, 1200)], []), [(0, 0, 1200)]),
        ("constant input, concave", ([], [], [to(1, constant, 100), end(link | concave, 1200)], []), [(0, 0, top)]),
        ("constant input, convex", ([], [], [to(1, constant, 100), end(link | convex, 1200)], []), [(0, 0, top)]),
        ("constant input, concave, bipolar", ([], [], [to(1, constant, 100), end(link | concave | bipolar, 1200)], []), [(0, 0, 1200)]),
        ("constant input, custom", ([], [], [to(1, constant, 100), end(link | custom, 1200)], []), [(0, 0, 1200 * 16000 / 16384)]),
        ("switch", ([], [], [to(1, first, 100), end(link | switch, 1200)], []), [(63, 0, 0), (64, 0, 1200)]),
        ("switch, descending", ([], [], [to(1, first, 100), end(link | switch | descending, 1200)], []), [(63, 0, 1200), (64, 0, 0)]),
        ("weighted sum", ([], [], [to(2, first, 100), to(2, second, 300), end(link, 1200)], []),
         [(64, 0, 150), (0, 64, 450), (64, 64, 600), (127, 127, top)]),
        ("weighted sum, custom", ([], [], [to(2, first, 100), to(2, second, 300), end(link | custom, 1200)], []),
         [(64, 0, 1200 * curve(2048)), (50, 37, 1200 * curve(16384 * (50 + 3 * 37) / 512))]),
        ("bipolar and unipolar inputs", ([], [], [to(2, first | bipolar, 100), to(2, second, 100), end(link, 1200)], []),
         [(0, 0, 0), (64, 0, 400), (64, 64, 600)]),
        ("bipolar amount source", ([], [], [to(1, first, 100, second | bipolar), end(link, 1200)], []),
         [(0, 0, 600), (64, 0, 300), (64, 64, 600), (64, 96, 750)]),
        ("constant with the bipolar flag", ([], [], [to(2, constant | bipolar, 100), to(2, first, 100), end(link, 1200)], []),
         [(0, 0, 800), (64, 0, 1000)]),
        ("absolute value", ([], [], [to(1, first | bipolar, 100, 0, 2), end(link, 1200)], []), [(0, 0, 1200), (64, 0, 0), (96, 0, 600)]),
        ("absolute value, negative amount", ([], [], [to(1, first, -100, 0, 2), end(link, 1200)], []), [(0, 0, 0), (64, 0, 600)]),
        ("two links in a row", ([], [], [to(1, first, 100), to(2, link, 50), end(link | descending, 1200)], []), [(0, 0, 1200), (64, 0, 600)]),
        ("links in reverse order", ([], [], [end(link | descending, 1200), to(0, link, 50), to(1, first, 100)], []), [(0, 0, 1200), (64, 0, 600)]),
        ("positions with ignored modulators", ([], [], [modulator(first, 99, 50), to(3, first, 100), modulator(first, 52, 50, 0, 1), end(link, 1200)], []),
         [(64, 0, 600)]),
        ("default modulators", ([modulator(first, 99, 50)] + [to(2, first, 100), end(link, 1200)], [], [], []), [(64, 0, 600)]),
        ("default modulators, superseded", (chain, [], [to(1, second, 100), end(link, 600)], []), [(64, 0, 0), (64, 64, 300)]),
        ("default modulators, global zone and zone", (chain, [end(link, 300)], [to(1, second, 100), end(link, 600, 0, 2)], []), [(64, 0, 600), (64, 64, 900)]),
        ("identical ends", ([], [], chain + [to(3, second, 100), end(link, 600)], []), [(64, 0, 0), (64, 64, 300)]),
        ("identical inputs", ([], [], [to(2, first, 100), to(2, first, 300), end(link, 1200), to(4, first, 100), end(link, 600, second)], []),
         [(64, 0, 600), (64, 64, 750)]),
        ("identical inputs, the last one being 0", ([], [], [to(3, first, 100), to(3, first, 0), to(3, second, 100), end(link, 1200)], []),
         [(127, 0, 0), (0, 64, 600)]),
        ("global zone, same end", ([], chain, [to(1, second, 100), end(link, 600)], []), [(64, 0, 0), (64, 64, 300)]),
        ("global zone, other end", ([], chain, [to(1, first, 100), end(link, 1200, second)], []), [(64, 0, 600), (64, 64, 900)]),
        ("global zone, end repeated without input", ([], chain, [end(link, 600)], []), [(64, 0, 600)]),
        ("global zone, chain turned off by its end", ([], chain, [to(1, first, 100), end(link, 0)], []), [(64, 64, 0)]),
        ("global zone, chain turned off by its input", ([], chain, [to(1, first, 0), end(link, 1200)], []), [(64, 64, 0)]),
        ("link to the global zone", ([], [end(link, 1200)], [to(0, first, 100)], []), [(64, 0, 0)]),
        ("instrument and preset", ([], [], chain, [to(1, second, 100), end(link, 600)]), [(64, 0, 600), (0, 64, 300), (64, 64, 900)]),
        ("target that is not a link", ([], [], [to(1, first, 100), end(second, 600)], []), [(64, 0, 0), (64, 64, 300)]),
        ("target that is ignored", ([], [], [to(1, first, 100), modulator(link, 99, 1200), end(second, 600)], []), [(64, 0, 0), (64, 64, 300)]),
        ("target that does not exist", ([], [], [to(50, first, 100), end(second, 600)], []), [(64, 0, 0), (64, 64, 300)]),
        ("cycle", ([], [], [to(1, first, 100), to(2, link, 100), to(1, link, 100), end(second, 600)], []), [(64, 0, 0), (64, 64, 300)]),
        ("link to itself", ([], [], [to(1, first, 100), to(1, link, 100), end(second, 600)], []), [(64, 0, 0), (64, 64, 300)]),
        ("link without input", ([], [], [end(link | descending, 1200), end(second, 600)], []), [(64, 0, 0), (64, 64, 300)]),
        ("link as the amount source", ([], [], [to(1, first, 100), end(link, 1200), modulator(second, 52, 600, link), end(second, 100)], []),
         [(64, 0, 600), (64, 64, 650)]),
        ("ignored input not counted", ([], [], [to(2, first, 300, 0, 1), to(2, second, 100), end(link, 1200)], []), [(127, 64, 600)]),
        ("input of amount 0 not counted", ([], [], [to(2, first | bipolar, 0), to(2, second, 100), end(link, 1200)], []), [(0, 64, 600)]),
        ("inputs of amount 0 only", ([], [], [to(1, first, 0), to(3, link | descending, 300), to(3, second, 100), end(link, 1200)], []), [(0, 0, 0), (0, 64, 600)]),
    ]

    def play(case):
        number, (_, lists, checks) = case
        file = make_file([(54, 1)], lists[0], lists[2])
        file.instruments[0][1].insert(0, Zone([(54, 1)], lists[1]))
        file.presets[0][-1][0].modulators = list(lists[3])
        events = [event for i, values in enumerate(checks) for event in cc(0.1 + 0.2 * i, 20, values[0], 21, values[1])]
        data = synth.play("rule_%d" % number, file, events + note(0, 0.1, 0.2 + 0.2 * len(checks)))
        return [measure(data, 0.16 + 0.2 * i, 0.29 + 0.2 * i)[1] for i in range(len(checks))]

    with ThreadPoolExecutor(12) as executor:
        for (name, _, checks), pitches in zip(cases, executor.map(play, enumerate(cases))):
            isRight = all(pitch is not None and abs(pitch - values[2]) < 0.3 for pitch, values in zip(pitches, checks))
            check("links: " + name, isRight, ([pitch and round(pitch, 1) for pitch in pitches], [round(values[2], 1) for values in checks]))


def main():
    if len(sys.argv) != 3:
        print("Usage: %s <polyphone executable or render_midi> <working directory>" % sys.argv[0])
        return 2
    synth = Synth(*sys.argv[1:])
    test_changes(synth)
    test_scales(synth)
    test_links(synth)
    test_link_rules(synth)
    print("%d failure(s)" % failures)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
