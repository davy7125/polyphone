#!/usr/bin/env python3
"""Check the xdta extension of the sf2 format (more than 65535 divisions, parameters or modulators).

Usage: run_tests.py <polyphone executable> <working directory>

Soundfonts are generated, converted by the command line of Polyphone (sf2 and sf3), then the files written are read by
this script and their content is compared with what was generated.
"""

import os
import struct
import subprocess
import sys

PAN, INSTRUMENT, FINE_TUNE, SAMPLE_ID = 17, 41, 52, 53
CHUNKS = (b'phdr', b'pbag', b'pmod', b'pgen', b'inst', b'ibag', b'imod', b'igen', b'shdr')


def chunk(name, data):
    return name + struct.pack('<I', len(data)) + data + b'\0' * (len(data) % 2)


def list_chunk(name, data):
    return chunk(b'LIST', name + data)


def make_elements(count, zone_count, child_generator, child_count):
    """Elements: a list of zones (generators, modulators), all different."""
    elements = []
    for i in range(count):
        zones = []
        for j in range(zone_count):
            generators = [(PAN, j % 1000 - 500), (FINE_TUNE, i % 99), (child_generator, (i + j) % child_count)]
            modulators = [(0x0081, PAN, j % 30000 - 15000, 0, 0)]
            zones.append((generators, modulators))
        elements.append(zones)
    return elements


def build_parts(elements):
    """Indexes of the headers, bags, generators and modulators, with the terminal records."""
    headers, bags, generators, modulators = [], [], [], []
    for zones in elements:
        headers.append(len(bags))
        for zone_generators, zone_modulators in zones:
            bags.append((len(generators), len(modulators)))
            generators += zone_generators
            modulators += zone_modulators
    headers.append(len(bags))
    bags.append((len(generators), len(modulators)))
    return headers, bags, generators, modulators


def write_soundfont(path, instruments, presets, xdta='needed'):
    """xdta: 'needed' (upper bits of the indexes), 'unsound' (wrong upper bits and a wrong number of records) or 'copied'
    (upper bits of the terminal bags being a copy of the lower ones, as in GeneralUser-xdta.sf2)."""
    sample_length = 100
    sample = struct.pack('<%dh' % sample_length, *[(i * 300) % 20000 - 10000 for i in range(sample_length)])
    low, high = {}, {}
    for prefix, elements, header_chunk in ((b'p', presets, b'phdr'), (b'i', instruments, b'inst')):
        headers, bags, generators, modulators = build_parts(elements)
        for target, shift in ((low, 0), (high, 16)):
            data = b''
            for i, index in enumerate(headers):
                index = (index >> shift) & 0xFFFF
                name = b'' if shift else (b'%s%d' % (prefix, i))
                if header_chunk == b'phdr':
                    program, bank = (0, 0) if shift else (i % 128, i // 128)
                    data += struct.pack('<20sHHHIII', name, program, bank, index, 0, 0, 0)
                else:
                    data += struct.pack('<20sH', name, index)
            target[header_chunk] = data
            target[prefix + b'bag'] = b''.join(struct.pack('<HH', (g >> shift) & 0xFFFF, (m >> shift) & 0xFFFF) for g, m in bags)
        low[prefix + b'gen'] = b''.join(struct.pack('<Hh', *g) for g in generators) + bytes(4)
        low[prefix + b'mod'] = b''.join(struct.pack('<HHhHH', *m) for m in modulators) + bytes(10)
        high[prefix + b'gen'] = bytes(4)
        high[prefix + b'mod'] = bytes(10)
    low[b'shdr'] = b''.join(struct.pack('<20sIIIIIBbHH', b'sample%d' % i, 0, sample_length, 10, 90, 44100, 60, 0, 0, 1)
                            for i in range(2)) + struct.pack('<20s26x', b'EOS')
    high[b'shdr'] = bytes(len(low[b'shdr']))
    if xdta == 'unsound':
        high[b'pbag'] = b'\1' * len(high[b'pbag'])
        high[b'shdr'] = high[b'shdr'][:-46]

    if xdta == 'copied':
        for name in (b'pbag', b'ibag'):
            high[name] = high[name][:-4] + low[name][-4:]

    info = (chunk(b'ifil', struct.pack('<HH', 2, 4)) + chunk(b'isng', b'EMU8000\0') + chunk(b'INAM', b'xdta test\0') +
            list_chunk(b'xdta', b''.join(chunk(name, high[name]) for name in CHUNKS)))
    content = (b'sfbk' + list_chunk(b'INFO', info) + list_chunk(b'sdta', chunk(b'smpl', sample + bytes(92))) +
               list_chunk(b'pdta', b''.join(chunk(name, low[name]) for name in CHUNKS)))
    with open(path, 'wb') as file:
        file.write(chunk(b'RIFF', content))


def read_chunks(data, start, end):
    chunks = {}
    while start + 8 <= end:
        name, size = struct.unpack_from('<4sI', data, start)
        assert start + 8 + size <= end, 'chunk %s too long' % name
        if name == b'LIST':
            chunks[data[start + 8:start + 12]] = read_chunks(data, start + 12, start + 8 + size)
        else:
            chunks[name] = data[start + 8:start + 8 + size]
        start += 8 + size + size % 2
    return chunks


def read_soundfont(path):
    """Instruments and presets as they were generated, and True if there is an xdta list."""
    with open(path, 'rb') as file:
        data = file.read()
    assert struct.unpack_from('<I', data, 4)[0] + 8 == len(data), 'wrong size in the header'
    chunks = read_chunks(data, 12, len(data))
    pdta, xdta = chunks[b'pdta'], chunks[b'INFO'].get(b'xdta')
    if xdta is not None:
        assert tuple(xdta) == CHUNKS, 'wrong chunks in xdta'
        for name in (b'phdr', b'pbag', b'inst', b'ibag', b'shdr'):
            assert len(xdta[name]) == len(pdta[name]), 'wrong size of %s in xdta' % name

    def get_values(name, record_size, offset):
        values = [struct.unpack_from('<H', pdta[name], i + offset)[0] for i in range(0, len(pdta[name]), record_size)]
        if xdta is not None:
            for i in range(len(values)):
                values[i] |= struct.unpack_from('<H', xdta[name], i * record_size + offset)[0] << 16
        return values

    result = []
    for prefix, header_chunk, size, offset in ((b'i', b'inst', 22, 20), (b'p', b'phdr', 38, 24)):
        headers = get_values(header_chunk, size, offset)
        first_generators, first_modulators = get_values(prefix + b'bag', 4, 0), get_values(prefix + b'bag', 4, 2)
        generators = list(struct.iter_unpack('<Hh', pdta[prefix + b'gen']))
        modulators = list(struct.iter_unpack('<HHhHH', pdta[prefix + b'mod']))
        assert first_generators[-1] == len(generators) - 1, 'wrong terminal index'
        assert first_modulators[-1] == len(modulators) - 1, 'wrong terminal index'
        elements = []
        for i in range(len(headers) - 1):
            zones = []
            for j in range(headers[i], headers[i + 1]):
                zone = (generators[first_generators[j]:first_generators[j + 1]],
                        modulators[first_modulators[j]:first_modulators[j + 1]])
                if zone != ([], []): # Empty global zone
                    zones.append(zone)
            elements.append(zones)
        result.append(elements)
    return result[0], result[1], xdta is not None


def sort_zones(elements):
    return [[(sorted(generators), modulators) for generators, modulators in zones] for zones in elements]


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    executable, directory = os.path.abspath(sys.argv[1]), sys.argv[2]
    os.makedirs(directory, exist_ok=True)

    small = (make_elements(3, 5, SAMPLE_ID, 2), make_elements(2, 4, INSTRUMENT, 3))
    large_instruments = (make_elements(70, 1000, SAMPLE_ID, 2), make_elements(70, 2, INSTRUMENT, 70))
    large_presets = (make_elements(70, 5, SAMPLE_ID, 2), make_elements(200, 350, INSTRUMENT, 70))
    cases = (('small', small, 'needed', False), ('unsound', small, 'unsound', False),
             ('copied', large_instruments, 'copied', True), ('large_instruments', large_instruments, 'needed', True),
             ('large_presets', large_presets, 'needed', True))

    success = True
    for name, (instruments, presets), xdta, is_extended in cases:
        source = os.path.join(directory, name + '.sf2')
        write_soundfont(source, instruments, presets, xdta)
        for extension in ('sf2', 'sf3'):
            target = os.path.join(directory, '%s_converted.%s' % (name, extension))
            process = subprocess.run([executable, '--convert', extension, source, '-o', target, '--force'],
                                     env=dict(os.environ, QT_QPA_PLATFORM='offscreen', LC_ALL='C.UTF-8', LANG='C.UTF-8'),
                                     stdout=subprocess.PIPE, stderr=subprocess.PIPE, universal_newlines=True)
            error = ''
            if process.returncode != 0:
                error = 'exit code %d: %s' % (process.returncode, process.stdout + process.stderr)
            else:
                try:
                    read_instruments, read_presets, has_xdta = read_soundfont(target)
                    if sort_zones(read_instruments) != sort_zones(instruments):
                        error = 'the instruments are different'
                    elif sort_zones(read_presets) != sort_zones(presets):
                        error = 'the presets are different'
                    elif has_xdta != is_extended:
                        error = 'xdta list ' + ('not expected' if has_xdta else 'missing')
                    elif ('xdta' in process.stderr) != is_extended:
                        error = 'warning ' + ('missing' if is_extended else 'not expected')
                except (AssertionError, KeyError, struct.error) as exception:
                    error = 'invalid file: %r' % exception
            print('%s %s to %s%s' % ('FAILED' if error else 'OK    ', name, extension, ': ' + error if error else ''))
            success = success and not error
    sys.exit(0 if success else 1)


if __name__ == '__main__':
    main()
