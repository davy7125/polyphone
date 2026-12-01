// Node driver of the web player: plays a case of tests/web_player/cases with the worklet of the web player
// (sources/web_player/polyphone_player_worklet.js) and its WebAssembly module, as a browser runs them: the worklet is
// evaluated in a context that has only what an AudioWorkletGlobalScope has (no performance, no TextDecoder), its
// processor receives the messages of the page before each block of 128 frames, and a stereo 32-bit float wav file is
// written, to compare with the rendering of the native driver (native_driver.cpp).
// Usage: node node_driver.mjs <worklet> <wasm> <case> <soundfont directory> <output wav> [--measure]
// With --measure, the duration of each loading (message "loaded") is printed.

import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';

const BLOCK_FRAMES = 128;

const args = process.argv.slice(2);
const measure = args.includes('--measure');
const [workletPath, wasmPath, casePath, soundfontDir, outputPath] = args.filter((arg) => arg !== '--measure');
if (outputPath === undefined)
{
  console.error('Usage: node node_driver.mjs <worklet> <wasm> <case> <soundfont directory> <output wav> [--measure]');
  process.exit(1);
}

// Settings and events by block
let sampleRate = 48000;
let blockCount = 0;
let isRealTime = false;
const events = new Map();
for (const rawLine of fs.readFileSync(casePath, 'utf8').split('\n'))
{
  const words = rawLine.split('#')[0].trim().split(/\s+/).filter((word) => word !== '');
  if (words.length === 0)
    continue;
  if (words[0] === 'samplerate')
    sampleRate = Number(words[1]);
  else if (words[0] === 'blocks')
    blockCount = Number(words[1]);
  else if (words[0] === 'realtime')
    isRealTime = Number(words[1]) !== 0;
  else
  {
    const block = Number(words[0]);
    if (!events.has(block))
      events.set(block, []);
    events.get(block).push({command: words[1], arguments: words.slice(2)});
  }
}

// The worklet in its own context: AudioWorkletProcessor gives the port, registerProcessor keeps the class
const received = [];
let processorClass = null;
const context = vm.createContext({sampleRate: sampleRate});
vm.runInContext(`
  class AudioWorkletProcessor
  {
    constructor()
    {
      this.port = {onmessage: null, postMessage: (message) => __received(message)};
    }
  }
  globalThis.AudioWorkletProcessor = AudioWorkletProcessor;
  globalThis.registerProcessor = (name, processor) => __register(name, processor);
`, context);
context.__received = (message) => received.push(message);
context.__register = (name, processor) => {
  if (name !== 'polyphone-player')
    throw new Error('unexpected processor ' + name);
  processorClass = processor;
};
vm.runInContext(fs.readFileSync(workletPath, 'utf8'), context, {filename: path.basename(workletPath)});
if (processorClass === null)
  throw new Error('the worklet registered no processor');
const processor = new processorClass();
const send = (message) => processor.port.onmessage({data: message});

// Module ready
const wasm = fs.readFileSync(wasmPath);
send({type: 'init', wasm: wasm.buffer.slice(wasm.byteOffset, wasm.byteOffset + wasm.byteLength)});
for (let i = 0; i < 1000 && !received.some((message) => message.type === 'ready' || message.type === 'error'); i++)
  await new Promise((resolve) => setTimeout(resolve, 5));
const initAnswer = received.shift();
if (initAnswer === undefined || initAnswer.type !== 'ready')
{
  console.error('init failed: ' + JSON.stringify(initAnswer));
  process.exit(2);
}
processor._exports.pp_set_real_time(isRealTime ? 1 : 0); // Test only: offline unless the case says otherwise

// Blocks, the messages of the page coming before them
const left = new Float32Array(BLOCK_FRAMES);
const right = new Float32Array(BLOCK_FRAMES);
const output = new Float32Array(blockCount * BLOCK_FRAMES * 2);
let loadId = 0;
for (let block = 0; block < blockCount; block++)
{
  for (const event of events.get(block) || [])
  {
    switch (event.command)
    {
      case 'load': {
        const content = fs.readFileSync(path.join(soundfontDir, event.arguments[0]));
        send({type: 'load', id: ++loadId, data: content.buffer.slice(content.byteOffset, content.byteOffset + content.byteLength)});
        break;
      }
      case 'on':
        send({type: 'noteOn', key: Number(event.arguments[0]), velocity: Number(event.arguments[1])});
        break;
      case 'off':
        send({type: 'noteOff', key: Number(event.arguments[0])});
        break;
      case 'alloff':
        send({type: 'allNotesOff'});
        break;
      case 'gain':
        send({type: 'gain', db: Number(event.arguments[0])});
        break;
    }
  }

  processor.process([], [[left, right]], {});
  for (let i = 0; i < BLOCK_FRAMES; i++)
  {
    output[2 * (block * BLOCK_FRAMES + i)] = left[i];
    output[2 * (block * BLOCK_FRAMES + i) + 1] = right[i];
  }

  // Answers of the worklet
  while (received.length > 0)
  {
    const message = received.shift();
    if (message.type === 'error')
      console.error('error: ' + JSON.stringify(message));
    else if (message.type === 'loaded' && measure)
      console.log('loaded ' + message.id + ': ' + message.ms + ' ms (block ' + block + ')');
  }
}

// Stereo 32-bit float wav file
const dataSize = output.length * 4;
const header = Buffer.alloc(44);
header.write('RIFF', 0);
header.writeUInt32LE(36 + dataSize, 4);
header.write('WAVEfmt ', 8);
header.writeUInt32LE(16, 16);
header.writeUInt16LE(3, 20);
header.writeUInt16LE(2, 22);
header.writeUInt32LE(sampleRate, 24);
header.writeUInt32LE(sampleRate * 8, 28);
header.writeUInt16LE(8, 32);
header.writeUInt16LE(32, 34);
header.write('data', 36);
header.writeUInt32LE(dataSize, 40);
fs.writeFileSync(outputPath, Buffer.concat([header, Buffer.from(output.buffer)]));
