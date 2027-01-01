/**
 * Measures the renders of the SFe compliance tests with the `verify` functions of spessasynth_sfe, whatever the
 * synthesizer that made them. Bundled with the sources of spessasynth_sfe into measure.mjs by build_measure.sh.
 *
 *   node measure.mjs list                          groups and tests, as JSON
 *   node measure.mjs midi <directory>              names of the MIDI files that are not the ones of these sources
 *   node measure.mjs verify <render.wav> <group>   measures of a stereo render at 48 kHz, as JSON
 */
import * as fs from "node:fs";
import path from "node:path";
import { BasicSoundBank } from "spessasynth_core";
import { BankBuilder } from "./framework/bank_builder";
import { addClick, DEFAULT_CLICK_CHANNEL, playClick } from "./framework/click";
import { levelDb } from "./framework/measure";
import {
    layoutTests,
    TEST_OFFSET,
    Timeline,
    writeGroupMIDI
} from "./framework/midi_writer";
import { SAMPLE_RATE } from "./framework/samples";
import { type Group, groupBaseName } from "./framework/types";
import { Measurements } from "./framework/verify";
import { GROUPS } from "./groups";

/** As `SILENCE_DB` of verify.ts, which does not export it. */
const SILENCE_DB = -90;

/** As `buildBank` and `buildTimeline` of group_build.ts, which are not exported. */
function build(group: Group) {
    const bank = new BasicSoundBank("sfe", group.dmod === "default");
    const builder = new BankBuilder(bank);
    if (typeof group.dmod === "function") group.dmod(bank, builder);
    if (group.clickChannel !== null) addClick(builder);
    const handles = group.tests.map((test) => test.bank(builder) as unknown);
    const layout = layoutTests(group.tests);
    const built = layout.map(({ test }, i) => {
        const timeline = new Timeline(test.id, test.length);
        const clickChannel =
            group.clickChannel === undefined
                ? DEFAULT_CLICK_CHANNEL
                : group.clickChannel;
        timeline.preamble(() => {
            timeline.marker(-TEST_OFFSET, `${test.id} ${test.title}`);
            if (group.preamble !== "none") timeline.gsReset(-TEST_OFFSET);
            if (clickChannel !== null)
                playClick(timeline, -TEST_OFFSET, clickChannel);
            if (group.preamble === undefined || group.preamble === "gs-reset")
                for (const ch of test.channels ?? [0]) {
                    timeline.cc(-TEST_OFFSET + 0.2, ch, 91, 0);
                    timeline.cc(-TEST_OFFSET + 0.2, ch, 93, 0);
                }
        });
        const result: unknown = test.midi(timeline, handles[i]);
        return { timeline, result };
    });
    return { layout, handles, built };
}

function midiOf(group: Group) {
    const { layout, built } = build(group);
    return writeGroupMIDI(
        group,
        built.map(({ timeline }, i) => ({ layout: layout[i], timeline }))
    );
}

/** Both channels of a wav file: 16 or 24-bit integers, or 32-bit floats. */
function readWav(file: string) {
    const data = fs.readFileSync(file);
    let format = 0;
    let bits = 0;
    for (let p = 12; p + 8 <= data.length; ) {
        const id = data.toString("latin1", p, p + 4);
        const size = data.readUInt32LE(p + 4);
        const start = p + 8;
        if (id === "fmt ") {
            format = data.readUInt16LE(start);
            bits = data.readUInt16LE(start + 14);
            // WAVE_FORMAT_EXTENSIBLE: the format begins the GUID
            if (format === 0xfffe) format = data.readUInt16LE(start + 24);
            if (
                data.readUInt16LE(start + 2) !== 2 ||
                data.readUInt32LE(start + 4) !== SAMPLE_RATE
            )
                throw new Error(`${file} is not stereo at ${SAMPLE_RATE} Hz`);
        } else if (id === "data") {
            const read: ((at: number) => number) | undefined =
                format === 3 && bits === 32
                    ? (at) => data.readFloatLE(at)
                    : format === 1 && bits === 16
                      ? (at) => data.readInt16LE(at) / 32_767
                      : format === 1 && bits === 24
                        ? (at) => data.readIntLE(at, 3) / 8_388_607
                        : undefined;
            if (!read) throw new Error(`${file}: unknown sample format`);
            const bytes = bits / 8;
            const count = Math.floor(
                Math.min(size, data.length - start) / (2 * bytes)
            );
            const left = new Float32Array(count);
            const right = new Float32Array(count);
            for (let i = 0; i < count; i++) {
                left[i] = read(start + 2 * bytes * i);
                right[i] = read(start + 2 * bytes * i + bytes);
            }
            return { left, right };
        }
        p = start + size + (size % 2);
    }
    throw new Error(`${file} has no data`);
}

/** The render, followed by silence until the end of the last test if it is shorter. */
function pad(x: Float32Array, length: number) {
    if (x.length >= length) return x;
    const padded = new Float32Array(length);
    padded.set(x);
    return padded;
}

function verify(file: string, group: Group) {
    const { layout, handles, built } = build(group);
    const wav = readWav(file);
    const length = Math.ceil(layout[layout.length - 1].end * SAMPLE_RATE);
    const left = pad(wav.left, length);
    const right = pad(wav.right, length);
    return layout.map((slot, i) => {
        const r = new Measurements(slot.test.id, slot.origin, left, right);
        if (slot.test.verify)
            try {
                slot.test.verify(r, handles[i], built[i].result);
                if (r.lines.length === 0) r.failures.push("nothing measured");
            } catch (error) {
                r.failures.push(
                    error instanceof Error ? error.message : String(error)
                );
            }

        // A test still heard at the end of its slot would be heard in the next one. The last 10 ms are not measured: a renderer
        // can play the events of the next test at the beginning of their audio block.
        const from = Math.round((slot.end - 0.3) * SAMPLE_RATE);
        const to = Math.round((slot.end - 0.01) * SAMPLE_RATE);
        const tail = Math.max(
            levelDb(left.subarray(from, to)),
            levelDb(right.subarray(from, to))
        );
        if (tail > SILENCE_DB)
            r.failures.push(`still sounding at ${tail.toFixed(1)} dB at its end`);
        return {
            id: slot.test.id,
            measured: slot.test.verify !== undefined,
            lines: r.lines,
            failures: r.failures
        };
    });
}

const [command, ...args] = process.argv.slice(2);
let output: unknown;
if (command === "list")
    output = GROUPS.map((group) => ({
        number: group.number,
        name: groupBaseName(group),
        expect: group.expect ?? "load",
        effects: group.effects ?? false,
        tests: group.tests.map((test) => ({
            id: test.id,
            title: test.title,
            section: test.section,
            measured: test.verify !== undefined,
            coreFinding: test.coreFinding
        }))
    }));
else if (command === "midi")
    output = GROUPS.map((group) => `${groupBaseName(group)}.mid`).filter(
        (name, i) =>
            !fs
                .readFileSync(path.join(args[0], name))
                .equals(midiOf(GROUPS[i]))
    );
else if (command === "verify") {
    const group = GROUPS.find((g) => g.number === Number(args[1]));
    if (!group) throw new Error(`No group ${args[1]}`);
    output = verify(args[0], group);
} else throw new Error("Usage: measure.mjs list|midi|verify");
fs.writeSync(1, `${JSON.stringify(output)}\n`);
