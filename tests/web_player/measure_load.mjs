// Duration of the reading of soundfonts by the WebAssembly module of the web player, in node: everything at once
// (pp_load), and progressively as the worklet does (pp_open, then pp_load_next with the budgets of the worklet, one call per
// block of audio, the longest call being the longest block delayed by the reading).
// Usage: node measure_load.mjs <wasm> <worklet> <soundfont>...

import fs from 'node:fs';
import path from 'node:path';

const [wasmPath, workletPath, ...files] = process.argv.slice(2);
if (files.length === 0)
{
  console.error('Usage: node measure_load.mjs <wasm> <worklet> <soundfont>...');
  process.exit(1);
}
const workletCode = fs.readFileSync(workletPath, 'utf8');
const budget = (name) => Number(new RegExp('const ' + name + ' = (\\d+);').exec(workletCode)[1]);
const bytesPerBlock = budget('LOAD_BYTES_PER_BLOCK');
const compressedBytesPerBlock = budget('LOAD_COMPRESSED_BYTES_PER_BLOCK');

let memory = null;
const wasi = {
  clock_time_get: (id, precision, pointer) => {
    new DataView(memory.buffer).setBigUint64(pointer, BigInt(Date.now()) * 1000000n, true);
    return 0;
  },
  fd_write: (fd, iovs, count, pointer) => {
    new DataView(memory.buffer).setUint32(pointer, 0, true);
    return 0;
  },
  proc_exit: (code) => { throw new Error('exit ' + code); },
  fd_close: () => 8,
  fd_seek: () => 8
};
const {instance} = await WebAssembly.instantiate(fs.readFileSync(wasmPath),
  {wasi_snapshot_preview1: wasi, env: {emscripten_notify_memory_growth: () => {}}});
const api = instance.exports;
memory = api.memory;
api._initialize();
api.pp_init(48000);

const copy = (content) => {
  const pointer = api.pp_malloc(content.length);
  new Uint8Array(memory.buffer, pointer, content.length).set(content);
  return pointer;
};
const text = (pointer) => {
  const bytes = new Uint8Array(memory.buffer);
  let result = '';
  for (let i = pointer; bytes[i] !== 0; i++)
    result += String.fromCharCode(bytes[i]);
  return result;
};

for (const file of files)
{
  const content = fs.readFileSync(file);
  for (let run = 0; run < 2; run++) // The first run includes the compilation of the code by the engine
  {
    let pointer = copy(content);
    let start = process.hrtime.bigint();
    const error = api.pp_load(pointer, content.length);
    const loadMs = Number(process.hrtime.bigint() - start) / 1e6;
    if (error !== 0)
    {
      console.log(path.basename(file) + ': ' + text(error));
      break;
    }
    api.pp_render(128);

    pointer = copy(content);
    start = process.hrtime.bigint();
    if (api.pp_open(pointer, content.length) !== 0)
      throw new Error('pp_open failed');
    const openMs = Number(process.hrtime.bigint() - start) / 1e6;
    let longestMs = 0;
    let totalMs = 0;
    let calls = 0;
    for (let ratio = 0; ratio >= 0 && ratio < 1; calls++)
    {
      start = process.hrtime.bigint();
      ratio = api.pp_load_next(bytesPerBlock, compressedBytesPerBlock);
      const callMs = Number(process.hrtime.bigint() - start) / 1e6;
      longestMs = Math.max(longestMs, callMs);
      totalMs += callMs;
    }
    api.pp_render(128);
    if (run === 1)
      console.log(path.basename(file) + ' (' + (content.length / 1e6).toFixed(2) + ' MB): pp_load ' + loadMs.toFixed(1) +
        ' ms; pp_open ' + openMs.toFixed(1) + ' ms then ' + calls + ' blocks of pp_load_next (' + totalMs.toFixed(1) +
        ' ms), the longest ' + longestMs.toFixed(1) + ' ms; memory ' + (memory.buffer.byteLength / 1e6).toFixed(0) + ' MB');
  }
}
