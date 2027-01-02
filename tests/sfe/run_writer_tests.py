#!/usr/bin/env python3
"""Checks how the SFe files are written, and the conversions from and to sf2 / sf3 (see README.md)."""

import json
import math
import os
import random
import resource
import shutil
import signal
import struct
import subprocess
import sys
import tarfile
import time
from concurrent.futures import ThreadPoolExecutor

from sfe_writer import SfeFile, Zone, modulator, wav

TESTS = os.path.dirname(os.path.abspath(__file__))
REFUSED = (74, 75, 81, 82, 83, 87, 94)  # Groups whose file is not valid
failures = 0

CC1, DEPTH_RANGE, VIB_LFO_TO_PITCH = 0x0081, 0x0011, 6


def check(name, condition, details=""):
    global failures
    print("%-7s %s%s" % ("OK" if condition else "FAILED", name, "" if condition or details == "" else ": %s" % (str(details)[:500],)))
    if not condition:
        failures += 1


class Tester:
    def __init__(self, polyphone, tools, directory):
        self.polyphone = os.path.abspath(polyphone)
        self.tools = os.path.abspath(tools)
        self.directory = os.path.abspath(directory)
        self.environment = dict(os.environ, QT_QPA_PLATFORM="offscreen", LC_ALL="C.UTF-8", LANGUAGE="en")

    def path(self, name):
        return os.path.join(self.directory, name)

    def convert(self, source, destination, *options, **arguments):
        """Messages of Polyphone, None if the file cannot be converted"""
        result = subprocess.run([self.polyphone, source, "-f", "-o", destination, *options], stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, env=self.environment, **arguments)
        return result.stdout.decode("utf-8", "replace") if result.returncode == 0 else None

    def read(self, path):
        """Content of a file, "values" being the audio of each sample (None if it is not in the file)"""
        data = "%s.f32" % path
        result = subprocess.run([os.path.join(self.tools, "dump_soundfont"), path, data], stdout=subprocess.PIPE)
        content = json.loads(result.stdout)
        with open(data, "rb") as file:
            values = file.read()
        os.remove(data)
        position = 0
        content["values"] = []
        for sample in content["samples"]:
            end = position + 4 * sample["decoded"]
            content["values"].append(values[position:end])
            position = end
        return content

    def render(self, midi, soundfont):
        output = soundfont + ".wav"
        subprocess.run([os.path.join(self.tools, "render_midi"), midi, soundfont, output], stdout=subprocess.DEVNULL, check=True)
        with open(output, "rb") as file:
            data = file.read()
        os.remove(output)
        return data


def get_bytes(path):
    with open(path, "rb") as file:
        return file.read()


def read_containers(path):
    """Containers of the samples of an SFe file"""
    data = get_bytes(path)
    is64 = data[:4] == b"RIFS"
    header = 12 if is64 else 8

    def chunks(start, end):
        result = {}
        while start < end:
            size = struct.unpack_from("<Q" if is64 else "<I", data, start + 4)[0]
            name = data[start:start + 4]
            if name == b"LIST":
                name = data[start + header:start + header + 4]
                result[name] = (start + header + 4, start + header + size)
            else:
                result[name] = (start + header, start + header + size)
            start += header + size + size % 2
        return result

    parts = chunks(header + 4, len(data))
    extended = chunks(*chunks(*parts[b"INFO"])[b"xdta"])
    headers, ends = chunks(*parts[b"pdta"])[b"shdr"][0], chunks(*parts[b"pdta"])[b"shdr"][1]
    smpl = chunks(*parts[b"sdta"])[b"smpl"][0]
    containers = []
    for i in range((ends - headers) // 46 - 1):
        low = struct.unpack_from("<II", data, headers + 46 * i + 20)
        high = struct.unpack_from("<II", data, extended[b"shdr"][0] + 46 * i + 20)
        containers.append(data[smpl + (low[0] | (high[0] << 32)):smpl + (low[1] | (high[1] << 32))])
    return containers


def get_zones(content):
    for kind in ("instruments", "presets"):
        for element in content[kind]:
            for i, zone in enumerate([element["global"]] + element["zones"]):
                yield "%s %s %d" % (kind, element["name"], i), zone


def normalize(content):
    """What is compared: not the number of a curve that is not used, nor what Polyphone writes itself"""
    content = {key: value for key, value in content.items() if key not in ("values", "warnings", "version")}
    content["infos"].pop("ISFT", None)
    for zone in [content["defaultModulators"]] + [zone for _, zone in get_zones(content)]:
        for item in zone["modulators"]:
            for i, key in enumerate(("source", "amountSource")):
                if item[key] >> 10 != 4:
                    item["curves"][i] = 0
    return content


def get_difference(first, second, path=""):
    if isinstance(first, dict) and isinstance(second, dict):
        for key in sorted(set(first) | set(second)):
            if first.get(key) != second.get(key):
                return get_difference(first.get(key), second.get(key), "%s.%s" % (path, key))
    if isinstance(first, list) and isinstance(second, list) and len(first) == len(second):
        for i, (value1, value2) in enumerate(zip(first, second)):
            if value1 != value2:
                return get_difference(value1, value2, "%s[%d]" % (path, i))
    return "" if first == second else "%s: %r / %r" % (path, first, second)


def test_round_trips(tester):
    """Files of the compliance tests saved twice"""
    with tarfile.open(os.path.join(TESTS, "sfe4-tests.tar.xz")) as archive:
        archive.extractall(tester.path("files"), filter="data")
    directory = tester.path("files")
    for current, _, names in os.walk(directory):
        if any(name.endswith(".sf4") for name in names):
            directory = current

    def test(name):
        group = int(name[5:7])
        source = os.path.join(directory, name)
        first, second = tester.path(name[:-4] + "-1.sfe"), tester.path(name[:-4] + "-2.sfe")
        if tester.convert(source, first) is None:
            return name, [] if group in REFUSED else ["cannot be converted"]
        errors = [] if group not in REFUSED else ["must be refused"]
        if tester.convert(first, second) is None or get_bytes(first) != get_bytes(second):
            errors.append("second save different")
        content1, content2 = tester.read(source), tester.read(first)
        for sample1, sample2, values1, values2 in zip(content1["samples"], content2["samples"], content1["values"], content2["values"]):
            if sample1["container"]["size"] == 0:  # Not in the file: replaced by silence
                sample2["container"], sample2["decoded"] = sample1["container"], sample1["decoded"]
            elif values1 != values2:
                errors.append("audio of %s" % sample1["name"])
        difference = get_difference(normalize(content1), normalize(content2))
        if difference:
            errors.append(difference)
        containers = [container for container in read_containers(source) if container]
        if any(container not in read_containers(first) for container in containers):
            errors.append("containers changed")
        midi = os.path.join(directory, name[:-4] + ".mid")
        if os.path.exists(midi) and tester.render(midi, source) != tester.render(midi, first):
            errors.append("different sound")
        os.remove(first)
        os.remove(second)
        return name, errors

    with ThreadPoolExecutor(8) as executor:
        for name, errors in executor.map(test, sorted(name for name in os.listdir(directory) if name.endswith(".sf4"))):
            check("round trip: %s" % name, not errors, errors)


def test_flac(tester):
    """Any length, sample rate and resolution: the same values in FLAC after a conversion to sf2"""
    generator = random.Random(1)
    for bits in (16, 24):
        file = SfeFile()
        maximum = (1 << (bits - 1)) - 1
        rates = [1, 7, 400, 44100, 65535, 65536, 97001, 192000, 655350, 655351, 1048576, 0xFFFFFFFF]
        lengths = [0, 1, 2, 3, 15, 16, 17, 100, 4095, 4096, 4097, 65535, 65536, 65537, 100000]
        for i, length in enumerate(lengths):
            values = [generator.randint(-maximum - 1, maximum) if i % 2 else round(maximum * math.sin(j / 30.0)) for j in range(length)]
            file.add_simple(file.add_sample("length %d" % length, wav(values, bits), length, rate=rates[i % len(rates)]), i)
        file.write(tester.path("lengths.sfe"))
        tester.convert(tester.path("lengths.sfe"), tester.path("lengths.sf2"))
        tester.convert(tester.path("lengths.sf2"), tester.path("lengths2.sfe"))
        contents = [tester.read(tester.path(name)) for name in ("lengths.sfe", "lengths.sf2", "lengths2.sfe")]
        check("FLAC: %d bits, lengths and sample rates" % bits,
              contents[0]["values"] == contents[1]["values"] == contents[2]["values"] and
              [sample["length"] for sample in contents[2]["samples"]] == lengths and
              [sample["rate"] for sample in contents[2]["samples"]] == [rates[i % len(rates)] for i in range(len(lengths))] and
              all(sample["container"]["type"] == 3 and sample["container"]["bits"] == bits for sample in contents[2]["samples"]))

        # Decoded by the reference decoder
        if shutil.which("flac"):
            is_same = True
            for length, container, values in zip(lengths, read_containers(tester.path("lengths2.sfe")), contents[0]["values"]):
                with open(tester.path("sample.flac"), "wb") as output:
                    output.write(container)
                raw = subprocess.run(["flac", "-s", "-d", "-c", "--force-raw-format", "--endian=little", "--sign=signed",
                                      tester.path("sample.flac")], stdout=subprocess.PIPE, check=True).stdout
                size = bits // 8
                decoded = [int.from_bytes(raw[i:i + size], "little", signed=True) / (maximum + 1) for i in range(0, length * size, size)]
                is_same &= struct.pack("<%df" % length, *decoded) == values and len(raw) == max(1, length) * size
            check("FLAC: %d bits, read by flac" % bits, is_same)


def make_sf2(tester):
    """sf2 file with what the conversion to SFe changes"""
    file = SfeFile()
    values = [round(20000 * math.sin(i / 20.0)) for i in range(3000)]
    sample = file.add_sample("sine", b"", 3000, loop=(100, 2900))
    rom = file.add_sample("in a ROM", b"", 500, loop=(10, 400))
    vibrato = lambda amount, transform=0: modulator(CC1, VIB_LFO_TO_PITCH, amount, 0, transform)
    file.infos = [(b"isng", "EMU8000"), (b"INAM", "test"), (b"ICRD", "October 24, 1996")]
    file.instruments = [
        ("vibrato", [Zone([(48, 101), (51, 3)], [vibrato(200)]),
                     Zone([(43, 0 | (59 << 8)), (53, sample)], [vibrato(2000)]),
                     Zone([(43, 60 | (127 << 8)), (53, sample)])]),
        ("large vibrato", [Zone([], [vibrato(-3000)]), Zone([(53, sample)], [vibrato(100)]), Zone([(53, sample)])]),
        ("SynthFont", [Zone([(14, 65530), (18, 12), (20, 1), (54, 1), (53, sample)])]),
        ("resonance", [Zone([(48, 65436), (53, rom)], [modulator(0x00C7, 9, 200), modulator(0x00DB, 16, 300)])]),
        ("other meaning", [Zone([(53, sample)], [modulator(0x1081, 8, 1000), modulator(CC1, 64, 500), modulator(0x0011, 8, 100),
                                                  modulator(0x0082, 8, 100, 0, 0x8000)])]),
    ]
    file.presets = [("preset %d" % i, i, 128 if i == 2 else 0, [Zone([(48, 77), (41, i)], [vibrato(30)])]) for i in range(5)]
    file.write_sf2(tester.path("source.sf2"), [values, None])


def get_modulators(zone):
    return sorted((item["source"], item["destination"], item["amount"], item["amountSource"]) for item in zone["modulators"])


def test_to_sfe(tester):
    make_sf2(tester)
    messages = tester.convert(tester.path("source.sf2"), tester.path("preserving.sfe"))
    source, content = tester.read(tester.path("source.sf2")), tester.read(tester.path("preserving.sfe"))
    check("sf2 to SFe: ROM sample replaced by silence", "in a ROM" in messages and max(map(abs, struct.unpack("<500f", content["values"][1]))) == 0 and
          content["values"][0] == source["values"][0], messages)
    check("sf2 to SFe: general information", content["infos"].get("ICRD") == "1996-10-24" and content["infos"]["isng"] == "SFe 4" and
          content["version"] == [4, 0] and content["infos"]["ISFT"] == "Polyphone 3.0", content["infos"])
    instruments = {element["name"]: [element["global"]] + element["zones"] for element in content["instruments"]}
    mdr = lambda amount: (CC1, VIB_LFO_TO_PITCH, amount, DEPTH_RANGE)
    plain = lambda amount: (CC1, VIB_LFO_TO_PITCH, amount, 0)
    check("sf2 to SFe: modulation wheel", [get_modulators(zone) for zone in instruments["vibrato"]] ==
          [[mdr(6400)], [mdr(0), plain(2000)], []] and
          [get_modulators(zone) for zone in instruments["large vibrato"]] == [[plain(-3000), mdr(0)], [plain(0), mdr(3200)], []],
          [get_modulators(zone) for name in ("vibrato", "large vibrato") for zone in instruments[name]])
    generators = instruments["SynthFont"][1]["generators"]
    check("sf2 to SFe: generators 14 and 20", generators.get("65") == -6 and generators.get("88") == 1 and "14" not in generators and
          instruments["SynthFont"][1]["unused"] == [[18, 12]], instruments["SynthFont"])
    check("sf2 to SFe: modulators that would have another meaning", get_modulators(instruments["other meaning"][1]) == [],
          instruments["other meaning"])
    defaults = [(0x0502, 48, 960, 0), (0x0102, 8, -2400, 0), (0x000D, 6, 50, 0), mdr(1600), (0x0587, 48, 960, 0), (0x028A, 17, 500, 0),
                (0x058B, 48, 960, 0), (0x00DB, 16, 200, 0), (0x00DD, 15, 200, 0), (0x020E, 52, 12700, 0x0010)]
    check("sf2 to SFe: default modulators of sf2", get_modulators(content["defaultModulators"]) == sorted(defaults), content["defaultModulators"])

    # Back to sf2: same file, the attenuations being rounded and the modulators without effect removed
    messages = tester.convert(tester.path("preserving.sfe"), tester.path("back.sf2"))
    back = tester.read(tester.path("back.sf2"))
    errors = []
    for (name, zone1), (_, zone2) in zip(get_zones(source), get_zones(back)):
        generators1 = {key: value for key, value in zone1["generators"].items() if key not in ("14", "20")}
        generators2 = zone2["generators"]
        attenuations = [generators.pop("48", 0) for generators in (generators1, generators2)]
        if generators1 != generators2 or abs(attenuations[0] - attenuations[1]) > 1:
            errors.append((name, generators1, generators2, attenuations))
        if "other meaning" not in name and get_modulators(zone1) != get_modulators(zone2):
            errors.append((name, get_modulators(zone1), get_modulators(zone2)))
    check("sf2 to SFe and back", not errors and not back["defaultModulators"]["modulators"] and back["version"] == [2, 4], errors)

    # Extended conversion
    tester.convert(tester.path("source.sf2"), tester.path("extended.sfe"), "--extended")
    content = tester.read(tester.path("extended.sfe"))
    resonance = next(element for element in content["instruments"] if element["name"] == "resonance")["zones"][0]
    check("sf2 to SFe, extended: modulators", len(content["defaultModulators"]["modulators"]) == 15 and len(content["curves"]) == 2 and
          all(curve["valid"] for curve in content["curves"]) and
          get_modulators(resonance) == sorted([(0x00C7, 9, 200, 0), (0x00DB, 16, 1000, 0), (0x02C7, 63, 0, 0x0CC7)]), resonance)


def test_from_sfe(tester):
    file = SfeFile()
    values = [round(20000 * math.sin(i / 20.0)) for i in range(3000)]
    sample = file.add_sample("三味線 shamisen", wav(values), 3000, loop=(100, 2900))
    loud = file.add_sample("a name that is longer than twenty bytes", wav([2.0 * math.sin(i / 20.0) for i in range(1000)], is_float=True), 1000)
    stereo = file.add_sample("stereo", wav(values, channels=2), 1500)
    file.curves = [("curve", [(0, 0), (8192, 1000), (16384, 16384)])]
    file.default_modulators = [modulator(0x0502, 48, 960), modulator(CC1, VIB_LFO_TO_PITCH, 1600, DEPTH_RANGE), modulator(0x00DB, 16, 1000)]
    file.instruments = [
        ("parameters", [Zone([(61, 1), (86, 100), (54, 4), (53, sample)], [modulator(CC1, 64, 500), modulator(0x1081, 8, 100, record=(0, 0))])]),
        ("vibrato", [Zone([(53, loud)], [modulator(CC1, VIB_LFO_TO_PITCH, 30)]), Zone([(54, 7), (53, stereo)])]),
        ("unknown", [Zone([(95 | 0x8000, 1), (53, sample)]), Zone([(95, 1), (53, sample)])]),
    ]
    file.presets = [("drums 1", 0, 0x0080, [Zone([(41, 0)])]), ("drums 2", 0, 0x0181, [Zone([(41, 1)])]), ("lsb", 3, 0x0502, [Zone([(41, 2)])])]
    file.write(tester.path("source.sfe"))
    for extension in ("sf2", "sf3"):
        messages = tester.convert(tester.path("source.sfe"), tester.path("from." + extension))
        content = tester.read(tester.path("from." + extension))
        for text in ("filterType (1), gain (1)", "custom curve: 1", "a parameter or a source that does not exist in the %s format: 1" % extension,
                     "forward loops: 1", "removed: 1", "unknown parameters: 1", "silence: stereo", "clipped: a name that", "128: drums 2",
                     "same numbers as another one: drums 2"):
            check("SFe to %s: warning \"%s\"" % (extension, text), text in messages, messages)
        zones = {element["name"]: element["zones"] for element in content["instruments"]}
        check("SFe to %s: content" % extension,
              [element["name"] for element in content["samples"]] == [element[0] for element in file.samples] and
              [element["bank"] for element in content["presets"]] == [128, 128, 0x0502] and
              zones["parameters"][0]["generators"].get("54") == 1 and "61" not in zones["parameters"][0]["generators"] and
              zones["parameters"][0]["modulators"] == [] and zones["vibrato"][1]["generators"].get("54") == 0 and
              get_modulators(zones["vibrato"][0]) == [(CC1, VIB_LFO_TO_PITCH, 80, 0)] and len(zones["unknown"]) == 1 and
              sorted(get_modulators(content["defaultModulators"])) == sorted([(0x0502, 48, 960, 0), (CC1, VIB_LFO_TO_PITCH, 50, 0), (0x00DB, 16, 1000, 0)]),
              (content["samples"], zones, content["defaultModulators"]))


def test_removed_elements(tester):
    """Divisions that are not played because of an unknown parameter: an instrument or a preset having no other one is removed. The flag
    "required" is never written for a known generator."""
    required = (95 | 0x8000, 1)
    file = SfeFile()
    sample = file.add_sample("三味線" * 3, wav([1000] * 100), 100)
    file.instruments = [
        ("emptied", [Zone([required, (53, sample)]), Zone([required, (53, sample)])]),
        ("emptied by its global zone", [Zone([required]), Zone([(53, sample)])]),
        ("played", [Zone([(53, sample)]), Zone([required, (53, sample)])]),
        ("already empty", [Zone([(51, 1)])]),
    ]
    file.presets = [
        ("without instrument", 0, 0, [Zone([(41, 0)]), Zone([(41, 1)])]),
        ("partly played", 1, 0, [Zone([(41, 0)]), Zone([(61 | 0x8000, 1), (41, 2)]), Zone([(41, 1)])]),
        ("not played", 2, 0, [Zone([required, (41, 2)])]),
        ("already empty", 3, 0, [Zone([(51, 1)])]),
    ]
    file.write(tester.path("removed.sfe"))
    for extension in ("sf2", "sf3"):
        messages = tester.convert(tester.path("removed.sfe"), tester.path("removed." + extension))
        content = tester.read(tester.path("removed." + extension))
        check("SFe to %s: elements without division removed" % extension,
              [(element["name"], len(element["zones"])) for element in content["instruments"]] == [("played", 1), ("already empty", 0)] and
              [(element["name"], len(element["zones"])) for element in content["presets"]] == [("partly played", 1), ("already empty", 0)] and
              content["presets"][0]["zones"][0]["generators"].get("41", 0) == 0 and
              "removed: emptied, emptied by its global zone, without instrument, not played" in messages,
              (messages, content["instruments"], content["presets"]))
        check("SFe to %s: name of more than 20 bytes" % extension, content["samples"][0]["name"] == "三味線" * 3, content["samples"])

    tester.convert(tester.path("removed.sfe"), tester.path("removed2.sfe"))
    data = get_bytes(tester.path("removed2.sfe"))
    pdta = data.rindex(b"pdta")
    flags = []
    for name in (b"pgen", b"igen"):
        start = data.index(name, pdta)
        flags += [number for number, _ in struct.iter_unpack("<HH", data[start + 8:start + 8 + struct.unpack_from("<I", data, start + 4)[0]]) if number & 0x8000]
    check("SFe to SFe: flag of the unknown generators only", flags == [95 | 0x8000] * 5, flags)


def test_imports(tester):
    """Audio files imported from an sfz file: FLAC, in 16 or 24 bits"""
    generator = random.Random(2)
    sounds = {
        "8": wav([generator.randint(-128, 127) for _ in range(3000)], 8),
        "16": wav([generator.randint(-32768, 32767) for _ in range(3000)], 16),
        "24": wav([generator.randint(-8388608, 8388607) for _ in range(3000)], 24),
        "float": wav([1.5 * math.sin(i / 20.0) for i in range(3000)], is_float=True),
    }
    with open(tester.path("import.sfz"), "w") as sfz:
        for i, (name, data) in enumerate(sounds.items()):
            sfz.write("<region> sample=%s.wav key=%d\n" % (name, 60 + i))
            with open(tester.path(name + ".wav"), "wb") as output:
                output.write(data)
    tester.convert(tester.path("import.sfz"), tester.path("import.sfe"))
    content = tester.read(tester.path("import.sfe"))
    for sample, values in zip(content["samples"], content["values"]):
        name = sample["name"]
        data = sounds[name][44:]
        if name == "float":
            expected = [max(-1.0, min(1.0, value)) for value in struct.unpack("<3000f", data)]
        elif name == "8":
            expected = [(value - 128) / 128 for value in data]
        else:
            size = int(name) // 8
            expected = [int.from_bytes(data[i:i + size], "little", signed=True) / (1 << (8 * size - 1)) for i in range(0, len(data), size)]
        difference = max(abs(value1 - value2) for value1, value2 in zip(expected, struct.unpack("<3000f", values)))
        check("import of a wav file: %s" % name, sample["container"]["type"] == 3 and
              sample["container"]["bits"] == (24 if name in ("24", "float") else 16) and difference <= (2.5e-7 if name == "float" else 0),
              (sample, difference))


def get_elements(path_content):
    """Generators of each instrument of one division, the global division included"""
    result = {}
    for element in path_content["instruments"]:
        generators = dict(element["global"]["generators"])
        generators.update(element["zones"][0]["generators"])
        result[element["name"]] = {int(key): value for key, value in generators.items()}
    return result


def test_exports(tester):
    """Parameters of SFe having an equivalent: same values after an export and an import"""
    file = SfeFile()
    values = [round(20000 * math.sin(i / 20.0)) for i in range(3000)]
    sample = file.add_sample("sine", wav(values), 3000, loop=(100, 2900))
    file.default_modulators = [modulator(0x0502, 48, 960)]
    cases = {
        "highpass": {61: 1, 8: 7000, 9: 120}, "bandpass": {61: 2, 8: 7000}, "peak": {61: 3, 8: 7000}, "notch": {61: 4, 8: 7000},
        "envelopes": {7: 300, 25: -1200, 26: -2400, 27: -600, 28: 0, 29: 300, 30: 100,
                      75: 1500, 76: -2400, 77: 0, 78: 100, 79: 1200, 80: 500, 81: -300},
        "lfos": {13: 50, 21: 0, 22: 300, 68: -600, 64: 700, 23: -1200, 24: -300, 69: -2400},
        "vibrato": {6: 40, 23: 0, 24: 500, 69: -1200},
        "playback": {54: 4, 86: 60, 87: -1200, 89: 300},
        "not released": {88: 1},
    }
    for i, (name, generators) in enumerate(cases.items()):
        file.add_simple(sample, i, name, sorted(generators.items()))
    file.presets.append(("drums", 5, 0x0382, [Zone([(41, 0)])]))
    file.write(tester.path("exports.sfe"))

    directory = tester.path("sfz")
    shutil.rmtree(directory, ignore_errors=True)
    os.makedirs(directory)
    messages = subprocess.run([tester.polyphone, "--convert", "sfz", tester.path("exports.sfe"), "-d", directory], stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, env=tester.environment).stdout.decode("utf-8")
    check("SFe to sfz: nothing lost", "without equivalent" not in messages, messages)
    for name, generators in cases.items():
        tester.convert(os.path.join(directory, "exports", name + ".sfz"), tester.path("import.sfe"))
        result = next(iter(get_elements(tester.read(tester.path("import.sfe"))).values()))
        differences = {key: (value, result.get(key)) for key, value in generators.items() if abs(value - result.get(key, 99999)) > 2}
        check("SFe to sfz and back: %s" % name, not differences, differences)

    messages = tester.convert(tester.path("exports.sfe"), tester.path("exports.dls"))
    check("SFe to dls: warnings", "filterType (4)" in messages and "gain" not in messages, messages)
    tester.convert(tester.path("exports.dls"), tester.path("import.sfe"))
    content = tester.read(tester.path("import.sfe"))
    check("SFe to dls and back: gain and drums", get_elements(content)["playback"].get(86) == 60 and
          [preset["bank"] for preset in content["presets"] if preset["name"] == "drums"] == [0x0382], (get_elements(content)["playback"], content["presets"]))


def test_failures(tester):
    """Disk full and writing interrupted: the file replaced is intact"""
    generator = random.Random(3)
    block = generator.randbytes(1 << 20)
    file = SfeFile()
    for i in range(4):  # 48 MB that cannot be compressed
        data = b"".join(bytes([i, j]) + block[2:] for j in range(12))
        header = b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 1, 48000, 96000, 2, 16) + b"data" + struct.pack("<I", len(data))
        file.add_simple(file.add_sample("noise %d" % i, b"RIFF" + struct.pack("<I", len(header) + len(data)) + header + data, len(data) // 2), i)
    file.write(tester.path("large.sfe"))
    tester.convert(tester.path("large.sfe"), tester.path("large.sf2"))
    os.makedirs(tester.path("output"), exist_ok=True)
    output = tester.path("output/result.sfe")
    shutil.copyfile(tester.path("source.sfe"), output)
    original = get_bytes(output)

    def limit():
        signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
        resource.setrlimit(resource.RLIMIT_FSIZE, (20 << 20, 20 << 20))

    for source in ("large.sfe", "large.sf2"):
        result = tester.convert(tester.path(source), output, preexec_fn=limit)
        check("disk full (%s)" % source, result is None and get_bytes(output) == original and os.listdir(tester.path("output")) == ["result.sfe"],
              (result, os.listdir(tester.path("output"))))
    killed = 0
    tester.convert(tester.path("large.sf2"), tester.path("large2.sfe"))
    expected = get_bytes(tester.path("large2.sfe"))
    for delay in (0.03, 0.06, 0.1, 0.15, 0.2, 0.25, 0.3, 0.4):
        process = subprocess.Popen([tester.polyphone, tester.path("large.sf2"), "-f", "-o", output], stdout=subprocess.DEVNULL,
                                   stderr=subprocess.DEVNULL, env=tester.environment)
        time.sleep(delay)
        process.kill()
        if process.wait() != 0:
            content = get_bytes(output) if os.path.exists(output) else None
            killed += (content == original)
            if content not in (original, expected):  # Possibly interrupted after the writing
                check("writing interrupted after %g s" % delay, False)
        shutil.copyfile(tester.path("source.sfe"), output)
    check("writing interrupted", killed > 0)


def test_copies(tester, edit_soundfonts):
    """Edition, undo and copies with the classes of the editor (tests/core), the sound of the copies being the one of a conversion"""
    renders = os.path.join(TESTS, "..", "render")
    subprocess.run([sys.executable, os.path.join(renders, "make_test_soundfont.py"), tester.path("test.sf2")], check=True)
    subprocess.run([sys.executable, os.path.join(TESTS, "make_render_soundfont.py"), tester.path("test.sfe")], check=True)
    tester.convert(tester.path("test.sf2"), tester.path("test.sf3"))
    result = subprocess.run([edit_soundfonts, tester.path("edit")] + [tester.path("test." + name) for name in ("sf2", "sf3", "sfe")],
                            stdout=subprocess.PIPE, env=dict(tester.environment, TMPDIR=tester.directory))
    print(result.stdout.decode("utf-8"), end="")
    check("edit_soundfonts", result.returncode == 0)

    def render(soundfont, case):
        output = os.path.basename(soundfont) + ".wav"
        subprocess.run([tester.polyphone, "-5", "-f", "-i", soundfont, "-c", os.path.join(renders, "cases", case), "-d", tester.directory,
                        "-o", output], stdout=subprocess.DEVNULL, env=tester.environment, check=True)
        return get_bytes(tester.path(output))

    for source, case in (("sf2", "test_presets.txt"), ("sfe", "sfe_presets.txt")):
        for destination in ("sf2", "sfe"):
            converted = tester.path("converted_%s.%s" % (source, destination))
            tester.convert(tester.path("test." + source), converted)
            expected = render(converted, case)
            for i in (0, 1):
                check("copies of %s in %s, default modulators %s" % (source, destination, "of the source" if i else "of the format"),
                      render(tester.path("edit/copy_%s_%d.%s" % (source, i, destination)), case) == expected)


def test_links(tester):
    """Linked modulators kept by the conversions, with the right positions, and removed if they have no effect anymore"""
    first, second, link, curve, pitch, gain = 0x94, 0x95, 0x7F, 0x1000, 52, 86

    def to(position):
        return 0x8000 | position

    def custom(source, destination, amount):
        return modulator(source | curve, destination, amount, record=(0, 0))

    plain = modulator(second, pitch, 600)
    chain = [modulator(first, to(1), 100), modulator(link, pitch, 1200)]
    cases = [
        # Name, modulators in the SFe file, then in the sf2 file
        ("chain kept", chain, chain),
        ("receiving modulator first", [modulator(link, pitch, 1200), modulator(first, to(0), 100)], None),
        ("amount 0 kept", [modulator(first, to(1), 0), chain[1]], None),
        ("positions updated", [custom(first, pitch, 50), modulator(first, to(3), 100), modulator(first, gain, 50), chain[1]], chain),
        ("end removed", [modulator(first, to(1), 100), modulator(link, gain, 100), plain], [plain]),
        ("end removed, two links", [modulator(first, to(1), 100), modulator(link, to(2), 100), modulator(link, gain, 100), plain], [plain]),
        ("only input removed", [custom(first, to(1), 100), chain[1], plain], [plain]),
        ("only input removed, two links", [custom(first, to(1), 100), modulator(link, to(2), 100), chain[1], plain], [plain]),
        ("one of two inputs removed", [custom(second, to(2), 100), modulator(first, to(2), 100), chain[1]], chain),
        ("identical ends", chain + [modulator(second, to(3), 100), modulator(link, pitch, 600)],
         [modulator(second, to(1), 100), modulator(link, pitch, 600)]),
        ("identical end without input", chain + [modulator(link, pitch, 600)], chain),
        ("cycle", [modulator(first, to(1), 100), modulator(link, to(2), 5), modulator(link, to(1), 5), plain], [plain]),
        ("link to itself", [modulator(link, to(0), 5), plain], [plain]),
        ("missing target", [modulator(first, to(50), 100), plain], [plain]),
        ("target that is not a link", [modulator(first, to(1), 100), plain], [plain]),
    ]
    cases = [(name, source, source if result is None else result) for name, source, result in cases]
    for name, source, result in cases:
        file = SfeFile()
        sample = file.add_sample("sine", wav([round(20000 * math.sin(i / 20.0)) for i in range(1000)]), 1000)
        file.curves = [("curve", [(0, 0), (16384, 16384)])]
        file.default_modulators = source
        file.add_simple(sample, 0)
        file.instruments[0][-1][0].modulators = source
        file.write(tester.path("links.sfe"))
        tester.convert(tester.path("links.sfe"), tester.path("links.sf2"))
        tester.convert(tester.path("links.sf2"), tester.path("links-2.sfe"))
        expected = [item[:4] for item in result]
        for path, conversion in (("links.sf2", "SFe to sf2"), ("links-2.sfe", "then to SFe")):
            content = tester.read(tester.path(path))
            lists = [[(item["source"], item["destination"], item["amount"], item["amountSource"]) for item in part["modulators"]]
                     for part in (content["instruments"][0]["zones"][0], content["defaultModulators"])]
            check("links, %s: %s" % (conversion, name), lists == [expected, expected], (lists, expected))


def main():
    if len(sys.argv) not in (4, 5):
        print("Usage: %s <polyphone executable> <directory of dump_soundfont and render_midi> <working directory> [<edit_soundfonts>]" % sys.argv[0])
        return 2
    tester = Tester(*sys.argv[1:4])
    os.makedirs(tester.directory, exist_ok=True)
    test_round_trips(tester)
    test_flac(tester)
    test_to_sfe(tester)
    test_from_sfe(tester)
    test_removed_elements(tester)
    test_links(tester)
    test_imports(tester)
    test_exports(tester)
    test_failures(tester)
    if len(sys.argv) == 5:
        test_copies(tester, os.path.abspath(sys.argv[4]))
    print("%d failure(s)" % failures)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
