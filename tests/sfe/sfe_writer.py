"""Minimal writer of SFe files (and of sf2 files with an xdta list), for the tests of Polyphone.

Everything is written as it is given, without any check: invalid files can be made.
"""

import struct

NO_RECORD = None


def modulator(source, destination, amount, amount_source=0, transform=0, record=NO_RECORD):
    """record: (source curve, amount source curve[, 8 reserved bytes]), its flag being added to the transform"""
    return source, destination, amount, amount_source, transform, record


class Zone:
    def __init__(self, generators=(), modulators=()):
        self.generators = list(generators)  # (number, value), the index of the sample or of the instrument being the last one
        self.modulators = list(modulators)


class SfeFile:
    def __init__(self, is64=False):
        self.is64 = is64
        self.infos = [(b"isng", "SFe 4"), (b"INAM", "test")]
        self.version = (4, 0)
        self.curves = []  # (name, [(x, y)...])
        self.default_modulators = []
        self.samples = []
        self.instruments = []  # (name, [zones])
        self.presets = []  # (name, preset, bank, [zones])
        self.smpl_size = None  # Sparse file if it is given
        self._smpl = []  # (position, bytes)
        self._end = 0

    def add_sample(self, name, container, length, rate=48000, key=60, loop=(0, 0), link=0, sample_type=1, position=None):
        if position is None:
            position = self._end + self._end % 2
        self._smpl.append((position, container))
        self._end = max(self._end, position + len(container))
        self.samples.append((name, position, position + len(container), loop, rate, key, length, link, sample_type))
        return len(self.samples) - 1

    def add_simple(self, sample, preset, name=None, generators=()):
        """Instrument and preset playing a sample"""
        name = name or "element %d" % preset
        self.instruments.append((name, [Zone(list(generators) + [(53, sample)])]))
        self.presets.append((name, preset, 0, [Zone([(41, len(self.instruments) - 1)])]))

    # Chunks: lists of bytes, or of (size, function writing it) for the sample data

    def chunk(self, name, data):
        header = struct.pack("<4sQ" if self.is64 else "<4sI", name, len(data))
        return header + data + b"\0" * (len(data) % 2)

    @staticmethod
    def names(name):
        data = name if isinstance(name, bytes) else name.encode("utf-8")
        data = data.ljust(40, b"\0")[:40]
        return data[:20], data[20:]

    def _level(self, elements, is_preset):
        """Chunks of pdta and of xdta"""
        headers, extended_headers, bags, extended_bags = b"", b"", b"", b""
        mods, records, gens = b"", b"", b""
        bag_count = gen_count = mod_count = 0

        def header(name, index, preset=0, bank=0):
            first, second = self.names(name)
            if is_preset:
                return (first + struct.pack("<HHHIII", preset, bank, index & 0xFFFF, 0, 0, 0),
                        second + struct.pack("<HHHIII", 0, 0, index >> 16, 0, 0, 0))
            return first + struct.pack("<H", index & 0xFFFF), second + struct.pack("<H", index >> 16)

        def add_bag():
            nonlocal bags, extended_bags
            bags += struct.pack("<HH", gen_count & 0xFFFF, mod_count & 0xFFFF)
            extended_bags += struct.pack("<HH", gen_count >> 16, mod_count >> 16)

        for element in elements:
            name, zones = element[0], element[-1]
            first, second = header(name, bag_count, *(element[1:3] if is_preset else ()))
            headers += first
            extended_headers += second
            for zone in zones:
                add_bag()
                bag_count += 1
                for number, value in zone.generators:
                    gens += struct.pack("<HH", number, value & 0xFFFF)
                    gen_count += 1
                for item in zone.modulators:
                    data, record = self._modulator(item)
                    mods += data
                    records += record
                    mod_count += 1
        first, second = header("EOP" if is_preset else "EOI", bag_count)
        headers += first
        extended_headers += second
        add_bag()
        prefix = b"p" if is_preset else b"i"
        names = (b"phdr" if is_preset else b"inst", prefix + b"bag", prefix + b"mod", prefix + b"gen")
        return (list(zip(names, (headers, bags, mods + bytes(10), gens + bytes(4)))),
                list(zip(names, (extended_headers, extended_bags, records + bytes(16), bytes(4)))))

    @staticmethod
    def _modulator(item):
        source, destination, amount, amount_source, transform, record = item
        if record is None:
            return struct.pack("<HHhHH", source, destination, amount, amount_source, transform), b""
        reserved = record[2] if len(record) > 2 else bytes(8)
        return (struct.pack("<HHhHH", source, destination, amount, amount_source, transform | 0x8000),
                struct.pack("<II", record[0], record[1]) + reserved)

    def write(self, path):
        presets, extended_presets = self._level(self.presets, True)
        instruments, extended_instruments = self._level(self.instruments, False)
        shdr, extended_shdr = b"", b""
        for name, start, end, loop, rate, key, length, link, sample_type in self.samples:
            first, second = self.names(name)
            shdr += first + struct.pack("<IIIIIBbHH", start & 0xFFFFFFFF, end & 0xFFFFFFFF, loop[0], loop[1], rate, key, 0,
                                        link & 0xFFFF, sample_type)
            extended_shdr += second + struct.pack("<IIIIIBbHH", start >> 32, end >> 32, 0, 0, length, 0, 0, link >> 16, 0)
        shdr += b"EOS".ljust(46, b"\0")
        extended_shdr += bytes(46)

        pdta = b"pdta" + b"".join(self.chunk(*part) for part in presets + instruments + [(b"shdr", shdr)])
        xdta = b"xdta" + b"".join(self.chunk(*part)
                                  for part in extended_presets + extended_instruments + [(b"shdr", extended_shdr)])
        info = b"INFO" + self.chunk(b"ifil", struct.pack("<HH", *self.version))
        for name, text in self.infos:
            data = text if isinstance(text, bytes) else text.encode("utf-8") + b"\0"
            info += self.chunk(name, data + b"\0" * (len(data) % 2))
        default_modulators = [self._modulator(item) for item in self.default_modulators]
        info += self.chunk(b"DMOD", b"".join(item[0] for item in default_modulators) + bytes(10))
        info += self.chunk(b"XMOD", b"".join(item[1] for item in default_modulators) + bytes(16))
        if self.curves:
            curves = struct.pack("<I", len(self.curves))
            for name, points in self.curves:
                curves += name.encode("utf-8").ljust(40, b"\0")[:40] + struct.pack("<H", len(points))
                curves += b"".join(struct.pack("<HH", *point) for point in points)
            info += self.chunk(b"CURV", curves)
        info += self.chunk(b"LIST", xdta)

        # The sample data can be larger than 4 GB: holes in the file
        smpl_size = self.smpl_size or self._end
        header_size = 12 if self.is64 else 8
        size_format = "<4sQ" if self.is64 else "<4sI"
        before = self.chunk(b"LIST", info)
        after = self.chunk(b"LIST", pdta)
        sdta_size = 4 + header_size + smpl_size + smpl_size % 2
        total = 4 + len(before) + header_size + sdta_size + len(after)
        with open(path, "wb") as file:
            file.write(struct.pack(size_format, b"RIFS" if self.is64 else b"RIFF", total) + b"SFe4" + before)
            file.write(struct.pack(size_format, b"LIST", sdta_size) + b"sdta" + struct.pack(size_format, b"smpl", smpl_size))
            start = file.tell()
            for position, data in self._smpl:
                file.seek(start + position)
                file.write(data)
            file.seek(start + smpl_size + smpl_size % 2)
            file.write(after)


    def write_sf2(self, path, sample_data, version=(2, 1)):
        """Same elements in an sf2 file, without xdta list and with the default modulators of sf2. sample_data: list of 16-bit values of
        each sample, None if it is in a ROM"""
        smpl, shdr = b"", b""
        for (name, _, _, loop, rate, key, length, link, sample_type), values in zip(self.samples, sample_data):
            start = len(smpl) // 2
            if values is None:
                sample_type, start = sample_type | 0x8000, 5000
            else:
                length = len(values)
                smpl += struct.pack("<%dh" % length, *values) + bytes(92)
            shdr += self.names(name)[0] + struct.pack("<IIIIIBbHH", start, start + length, start + loop[0], start + loop[1], rate, key, 0,
                                                      link, sample_type)
        shdr += b"EOS".ljust(46, b"\0")
        info = b"INFO" + self.chunk(b"ifil", struct.pack("<HH", *version))
        for name, text in self.infos:
            data = text if isinstance(text, bytes) else text.encode("utf-8") + b"\0"
            info += self.chunk(name, data + b"\0" * (len(data) % 2))
        pdta = b"pdta" + b"".join(self.chunk(*part) for part in
                                  self._level(self.presets, True)[0] + self._level(self.instruments, False)[0] + [(b"shdr", shdr)])
        content = b"sfbk" + self.chunk(b"LIST", info) + self.chunk(b"LIST", b"sdta" + self.chunk(b"smpl", smpl)) + self.chunk(b"LIST", pdta)
        with open(path, "wb") as file:
            file.write(self.chunk(b"RIFF", content))


def wav(values, bits=16, rate=48000, channels=1, is_float=False):
    """values: integers, or numbers if is_float"""
    if is_float:
        data = struct.pack("<%df" % len(values), *values)
        bits = 32
    elif bits == 8:
        data = bytes(value + 128 for value in values)
    else:
        size = bits // 8
        data = b"".join((value & ((1 << bits) - 1)).to_bytes(size, "little") for value in values)
    block = channels * bits // 8
    fmt = struct.pack("<HHIIHH", 3 if is_float else 1, channels, rate, rate * block, block, bits)
    body = b"WAVE" + b"fmt " + struct.pack("<I", 16) + fmt + b"data" + struct.pack("<I", len(data)) + data + b"\0" * (len(data) % 2)
    return b"RIFF" + struct.pack("<I", len(body)) + body
