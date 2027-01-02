#!/usr/bin/env python3
"""Checks how the SFe files are read, for what the compliance tests do not cover (see README.md)."""

import json
import math
import os
import random
import struct
import subprocess
import sys

from sfe_writer import SfeFile, Zone, modulator, wav

failures = 0


def check(name, condition, details=""):
    global failures
    print("%-7s %s%s" % ("OK" if condition else "FAILED", name, "" if condition or details == "" else ": %s" % (details,)))
    if not condition:
        failures += 1


class Reader:
    def __init__(self, executable, directory):
        self.executable = executable
        self.directory = directory

    def path(self, name):
        return os.path.join(self.directory, name)

    def read(self, path):
        data = self.path("data.f32")
        result = subprocess.run([self.executable, path, data], stdout=subprocess.PIPE)
        content = json.loads(result.stdout)
        if "error" not in content:
            with open(data, "rb") as file:
                values = file.read()
            content["data"] = struct.unpack("<%df" % (len(values) // 4), values)
            os.remove(data)
        return content

    def write(self, file, name):
        file.write(self.path(name))
        return self.read(self.path(name))


def make_signals(bits):
    """Signals covering the ways of coding of FLAC, as integers"""
    generator = random.Random(bits)
    maximum = (1 << (bits - 1)) - 1
    return {
        "sine": [round(0.7 * maximum * math.sin(i / 17.0)) for i in range(20000)],
        "noise": [generator.randint(-maximum - 1, maximum) for _ in range(5000)],
        "silence": [0] * 9000,
        "constant": [maximum] * 4608,
        "extremes": [maximum if i % 3 else -maximum - 1 for i in range(6000)],
        "decay": [round(maximum * math.exp(-i / 3000.0) * math.sin(i * i / 1e5)) for i in range(30000)],
        "wasted bits": [(round(maximum * 0.5 * math.sin(i / 40.0)) >> 3) << 3 for i in range(10000)],
        "one value": [maximum // 2],
        "short": [generator.randint(-100, 100) for _ in range(17)],
    }


def test_flac(reader):
    """The same values in WAV and in FLAC files written by the reference encoder, with various options"""
    options = {
        8: [[], ["-8"]],
        16: [["-0"], ["-5"], ["-8", "-e", "-p"], ["--lax", "-b", "16384", "-l", "32"], ["-b", "192"], ["-b", "1000"],
             ["--lax", "-r", "0,15"], ["--padding=5000"], ["-l", "0"]],
        24: [["-0"], ["-8"], ["--lax", "-b", "65535", "-l", "24"]],
        32: [["-5"]],
    }
    for bits, lists in options.items():
        signals = make_signals(bits)
        for option in lists:
            file = SfeFile()
            expected = []
            for name, values in signals.items():
                source, target = reader.path("source.wav"), reader.path("source.flac")
                with open(source, "wb") as output:
                    output.write(wav(values, bits))
                subprocess.run(["flac", "--silent", "--force", "-o", target] + option + [source], check=True, stderr=subprocess.DEVNULL)
                with open(target, "rb") as flac:
                    file.add_sample(name, flac.read(), len(values))
                if bits == 32:
                    values = [min((value + 128) >> 8, 8388607) << 8 for value in values]  # Rounded to 24 bits
                expected += [value / (1 << (bits - 1)) for value in values]
            content = reader.write(file, "flac.sfe")
            different = [i for i, (a, b) in enumerate(zip(content["data"], expected)) if a != b]
            check("FLAC %d bits %s" % (bits, " ".join(option)),
                  len(content["data"]) == len(expected) and not different and
                  all(sample["container"]["type"] == 3 and sample["container"]["bits"] == bits for sample in content["samples"]),
                  (len(content["data"]), len(expected), different[:3]))

    # Truncated or corrupted stream: what is before is read, the rest is silent
    values = make_signals(16)["decay"]
    with open(reader.path("source.wav"), "wb") as output:
        output.write(wav(values))
    subprocess.run(["flac", "--silent", "--force", "--no-padding", "-o", reader.path("source.flac"), reader.path("source.wav")], check=True)
    with open(reader.path("source.flac"), "rb") as flac:
        data = flac.read()
    corrupted = bytearray(data)
    corrupted[len(data) * 2 // 3] ^= 0x10
    for name, container in (("truncated", data[:len(data) // 2]), ("corrupted", bytes(corrupted))):
        file = SfeFile()
        file.add_sample(name, container, len(values))
        result = reader.write(file, "flac.sfe")["data"]
        count = next((i for i in range(len(values), 0, -1) if result[i - 1] != 0), 0)
        check("FLAC %s" % name, len(result) == len(values) and 4096 <= count < len(values) and
              all(result[i] == values[i] / 32768 for i in range(count)), count)

    # Two channels: silent, as the other containers
    with open(reader.path("source.wav"), "wb") as output:
        output.write(wav(values, channels=2))
    subprocess.run(["flac", "--silent", "--force", "-o", reader.path("source.flac"), reader.path("source.wav")], check=True)
    file = SfeFile()
    with open(reader.path("source.flac"), "rb") as flac:
        file.add_sample("stereo", flac.read(), 100)
    content = reader.write(file, "flac.sfe")
    check("FLAC stereo", content["samples"][0]["decoded"] == 0 and content["warnings"][2] == 1)


def test_names(reader):
    """UTF-8 names, a character being cut between pdta and xdta"""
    names = ["Flûte traversière à bec d'orgue", "三味線三味線三味線三味線三", "x" * 19 + "é" + "suite", "exactly twenty chars", "  spaces  "]
    file = SfeFile()
    for name in names:
        file.add_sample(name, wav([0] * 100), 100)
    file.add_simple(0, 0, "Hörner")
    file.curves = [("Courbe élargie", [(0, 0), (16384, 16384)])]
    invalid = b"abc\xff\xfe\xe9def"
    file.add_sample(invalid, wav([0] * 100), 100)
    file.infos.append((b"ICMT", "Commentaire ♪ " * 6000))
    content = reader.write(file, "names.sfe")
    read = [sample["name"] for sample in content["samples"]]
    check("UTF-8 names", read[:-1] == [name.strip() for name in names], read)
    check("invalid UTF-8", read[-1] == "abc\ufffd\ufffd\ufffddef", read[-1])
    check("name of a preset and of a curve", content["presets"][0]["name"] == "Hörner" and content["curves"][0]["name"] == "Courbe élargie")
    check("long comment", content["infos"]["ICMT"] == "Commentaire ♪ " * 6000)


def test_required_generators(reader):
    """Unknown generators kept, the zone being ignored if they are required"""
    file = SfeFile()
    sample = file.add_sample("sample", wav([1000] * 100), 100)
    file.instruments.append(("local", [
        Zone([(150, 7), (53, sample)]),
        Zone([(0x8000 | 150, 8), (53, sample)]),
        Zone([(0x8000 | 48, 20), (14, 3), (53, sample)]),  # Known generator: the flag has no effect. 14 is unknown.
        Zone([(0x8000 | 14, 3), (53, sample)]),
    ]))
    file.instruments.append(("global", [Zone([(0x8000 | 151, 9)]), Zone([(53, sample)]), Zone([(53, sample)])]))
    file.presets.append(("preset", 0, 0, [Zone([(0x8000 | 61, 1), (41, 0)]), Zone([(41, 1)])]))
    content = reader.write(file, "required.sfe")
    zones = content["instruments"][0]["zones"]
    check("required flag in a zone", [zone["ignored"] for zone in zones] == [False, True, False, True], zones)
    check("unknown generators kept", [zone["unused"] for zone in zones] == [[[150, 7]], [[0x8000 | 150, 8]], [[14, 3]], [[0x8000 | 14, 3]]])
    check("flag of a known generator", zones[2]["generators"]["48"] == 50, zones[2])
    check("required flag in a global zone", all(zone["ignored"] for zone in content["instruments"][1]["zones"]))
    check("generator of the instruments in a preset, its flag having no effect", content["presets"][0]["zones"][0]["unused"] == [[61, 1]] and
          not content["presets"][0]["zones"][0]["ignored"])
    check("number of ignored zones", content["warnings"][0] == 4, content["warnings"])


def test_attenuation(reader):
    """Every attenuation of a file is read and written again with the same value"""
    values = list(range(-1440, 1441))
    file = SfeFile()
    sample = file.add_sample("sample", wav([0] * 100), 100)
    file.instruments.append(("attenuation", [Zone([(48, value), (53, sample)]) for value in values]))
    content = reader.write(file, "attenuation.sfe")
    read = [zone["generators"]["48"] for zone in content["instruments"][0]["zones"]]
    check("attenuation: round trip", [math.floor(value * 0.4 + 0.5) for value in read] == values)
    check("attenuation: 0.02 dB at most", max(abs(a * 0.04 - b * 0.1) for a, b in zip(read, values)) <= 0.02 + 1e-9)


def test_large_file(reader):
    """RIFS file of more than 4 GB, with a sample after the limit (sparse file)"""
    signal = [round(20000 * math.sin(i / 9.0)) for i in range(5000)]
    for name, position in (("before", 0), ("after", (1 << 32) + 12346), ("across", (1 << 32) - 3000)):
        file = SfeFile(is64=True)
        file.add_sample(name, wav(signal), len(signal), position=position)
        file.smpl_size = (1 << 32) + 1000000
        content = reader.write(file, "large.sfe")
        size = os.path.getsize(reader.path("large.sfe"))
        os.remove(reader.path("large.sfe"))
        check("sample %s 4 GB (file of %.2f GB)" % (name, size / (1 << 30)),
              content.get("data") == tuple(value / 32768 for value in signal), content.get("error", ""))


def test_lengths(reader):
    """Length of a sample that has nothing to do with its container"""
    file = SfeFile()
    file.add_sample("huge", wav([1] * 10), 0xFFFFFFFF)
    file.add_sample("empty", wav([1] * 10), 0)
    file.add_sample("float", wav([0.5, -3.0, float("nan"), float("inf"), 1.5], is_float=True), 5)
    content = reader.write(file, "lengths.sfe")
    samples = content["samples"]
    check("huge length limited", samples[0]["decoded"] == 28800010, samples[0])
    check("empty sample", samples[1]["decoded"] == 0)
    values = content["data"][-5:]
    check("values beyond 1 kept, NaN and infinity replaced", samples[2]["scale"] == 3 and
          all(abs(a - b) < 1e-6 for a, b in zip(values, (0.5, -3, 0, 0, 1.5))), values)


def test_long_names_sf2(reader):
    """Names of more than 20 characters of an sf2 file with an xdta list"""
    def chunk(name, data):
        return name + struct.pack("<I", len(data)) + data + b"\0" * (len(data) % 2)

    def names(text):
        data = text.encode("latin-1").ljust(40, b"\0")
        return data[:20], data[20:]
    titles = ["A very long name of a preset", "An instrument whose name is éé long", "A sample of the same kind, 40 characters"]
    first, second = zip(*(names(title) for title in titles))
    parts = [
        (b"phdr", first[0] + bytes(18) + b"EOP".ljust(24, b"\0") + struct.pack("<H", 1) + bytes(12), second[0] + bytes(18 + 38)),
        (b"pbag", struct.pack("<HHHH", 0, 0, 1, 0), bytes(8)), (b"pmod", bytes(10), bytes(10)),
        (b"pgen", struct.pack("<HHHH", 41, 0, 0, 0), bytes(4)),
        (b"inst", first[1] + bytes(2) + b"EOI".ljust(20, b"\0") + struct.pack("<H", 1), second[1] + bytes(2 + 22)),
        (b"ibag", struct.pack("<HHHH", 0, 0, 1, 0), bytes(8)), (b"imod", bytes(10), bytes(10)),
        (b"igen", struct.pack("<HHHH", 53, 0, 0, 0), bytes(4)),
        (b"shdr", first[2] + struct.pack("<IIIIIBbHH", 0, 100, 0, 0, 44100, 60, 0, 0, 1) + b"EOS".ljust(46, b"\0"), second[2] + bytes(26 + 46)),
    ]
    info = b"INFO" + chunk(b"ifil", struct.pack("<HH", 2, 4)) + chunk(b"INAM", b"names\0") + \
        chunk(b"LIST", b"xdta" + b"".join(chunk(part[0], part[2]) for part in parts))
    body = b"sfbk" + chunk(b"LIST", info) + chunk(b"LIST", b"sdta" + chunk(b"smpl", bytes(292))) + \
        chunk(b"LIST", b"pdta" + b"".join(chunk(part[0], part[1]) for part in parts))
    path = reader.path("names.sf2")
    with open(path, "wb") as file:
        file.write(chunk(b"RIFF", body))
    content = reader.read(path)
    read = [content["presets"][0]["name"], content["instruments"][0]["name"], content["samples"][0]["name"]] if "error" not in content else content
    check("long names of an sf2 file", read == titles, read)


def main():
    if len(sys.argv) != 3:
        print("Usage: %s <dump_soundfont executable> <working directory>" % sys.argv[0])
        return 2
    os.makedirs(sys.argv[2], exist_ok=True)
    reader = Reader(sys.argv[1], sys.argv[2])
    for test in (test_names, test_required_generators, test_attenuation, test_lengths, test_large_file, test_long_names_sf2, test_flac):
        test(reader)
    print("%d failure(s)" % failures)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
