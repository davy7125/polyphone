// Processor "polyphone-player" of an AudioWorklet: the synth core of Polyphone (polyphone_player.wasm, see README.md)
// playing one soundfont at a time, a preset of the website. The page sends the bytes of the module, then the files and
// the notes:
//   {type: 'init', wasm: ArrayBuffer}            -> {type: 'ready'} or {type: 'error', stage: 'init', message}
//   {type: 'load', id, data: ArrayBuffer}        -> {type: 'loaded', id, ms} or {type: 'error', stage: 'load', id, code, message}
//                                                   (code 'memory' if the memory is missing, 'invalid' otherwise)
//   {type: 'noteOn', key, velocity}, {type: 'noteOff', key}, {type: 'allNotesOff'}, {type: 'gain', db}
// The module is compiled here, from its bytes: a WebAssembly.Module is not given to a worklet by every browser. It has no
// glue of Emscripten, only a few functions of WASI to provide. A file is read progressively, its samples by parts of a few
// milliseconds per block of audio (LOAD_BYTES_PER_BLOCK), so that the audio and the notes go on: a note asking for a
// sample not read yet is silent, and its sample is read first. While loading, {type: 'progress', id, ratio} is sent from
// time to time.

// Data read per block of 128 frames while a file is loading, about 1.5 ms of computation (measured in node on the presets
// of FluidR3_GM: 0.9 ms per MB for an sf2, 160 ms per MB of Ogg Vorbis for an sf3), one sample at least: the largest preset
// of an sf3 (1.9 MB, 310 ms read at once) takes about 0.6 s, the largest one of an sf2 (11.5 MB) 6 blocks
const LOAD_BYTES_PER_BLOCK = 2097152;
const LOAD_COMPRESSED_BYTES_PER_BLOCK = 8192;

// Frames computed at most by a call of the module (WEBPLAYER_MAX_FRAMES of webplayer.h)
const MAX_FRAMES = 1024;

class PolyphonePlayerProcessor extends AudioWorkletProcessor
{
  constructor()
  {
    super();
    this._exports = null;
    this._memory = null;
    this._viewBuffer = null;
    this._left = null;
    this._right = null;
    this._isBroken = false;
    this._pendingLoad = null; // Received before the module is ready
    this._loading = null; // {id, start}
    this.port.onmessage = (event) => this._receive(event.data);
  }

  /*******************************
   * Messages of the page
   ******************************/
  _receive(message)
  {
    if (message == null || typeof message !== 'object')
      return;
    switch (message.type)
    {
      case 'init':
        this._init(message.wasm);
        break;
      case 'load':
        if (this._exports == null)
          this._pendingLoad = message; // The last one only
        else
          this._load(message.id, message.data);
        break;
      case 'noteOn':
        if (this._isReady())
          this._exports.pp_note_on(message.key | 0, message.velocity | 0);
        break;
      case 'noteOff':
        if (this._isReady())
          this._exports.pp_note_off(message.key | 0);
        break;
      case 'allNotesOff':
        if (this._isReady())
          this._exports.pp_all_notes_off();
        break;
      case 'gain':
        if (this._isReady())
          this._exports.pp_set_gain(+message.db || 0);
        break;
    }
  }

  _isReady()
  {
    return this._exports != null && !this._isBroken;
  }

  /*******************************
   * Module: compiled and instantiated with the WASI functions it imports
   ******************************/
  async _init(bytes)
  {
    if (this._exports != null)
    {
      this.port.postMessage({type: 'ready'});
      return;
    }
    try
    {
      const module = await WebAssembly.compile(bytes);
      const instance = await WebAssembly.instantiate(module, this._getImports(module));
      const exports = instance.exports;
      this._memory = exports.memory;

      // Constructors of the C++ code (module without main function)
      if (typeof exports._initialize === 'function')
        exports._initialize();
      if (!exports.pp_init(sampleRate))
        throw new Error('not enough memory');
      this._exports = exports;
      this.port.postMessage({type: 'ready'});
    }
    catch (error)
    {
      this.port.postMessage({type: 'error', stage: 'init', message: String(error && error.message || error)});
      return;
    }

    // A file received meanwhile
    if (this._pendingLoad != null)
    {
      const message = this._pendingLoad;
      this._pendingLoad = null;
      this._load(message.id, message.data);
    }
  }

  _getImports(module)
  {
    const wasi = {
      // Time in nanoseconds, from Date (performance is not in every AudioWorkletGlobalScope)
      clock_time_get: (clockId, precision, timePointer) => {
        new DataView(this._memory.buffer).setBigUint64(timePointer, BigInt(Date.now()) * 1000000n, true);
        return 0;
      },
      // Messages of the C library: ignored, everything is said written
      fd_write: (fd, iovs, iovsLength, writtenPointer) => {
        const view = new DataView(this._memory.buffer);
        let written = 0;
        for (let i = 0; i < iovsLength; i++)
          written += view.getUint32(iovs + 8 * i + 4, true);
        view.setUint32(writtenPointer, written, true);
        return 0;
      },
      proc_exit: (code) => {
        throw new Error('the module stopped (code ' + code + ')');
      },
      // Linked by the C library, never called: no file is opened (bad file descriptor)
      fd_close: () => 8,
      fd_seek: () => 8
    };
    const env = {
      // The memory grew: the views are created again by _refreshViews
      emscripten_notify_memory_growth: () => {}
    };
    const provided = {wasi_snapshot_preview1: wasi, env: env};

    // Only what the module imports, an unknown function being refused
    const imports = {};
    for (const entry of WebAssembly.Module.imports(module))
    {
      const functions = provided[entry.module];
      if (entry.kind !== 'function' || functions == null || typeof functions[entry.name] !== 'function')
        throw new Error('unknown import ' + entry.module + '.' + entry.name);
      imports[entry.module] = imports[entry.module] || {};
      imports[entry.module][entry.name] = functions[entry.name];
    }
    return imports;
  }

  /*******************************
   * Files: the structure at once, then the samples a few per block
   ******************************/
  _load(id, data)
  {
    if (this._isBroken)
    {
      this.port.postMessage({type: 'error', stage: 'load', id: id, code: 'invalid', message: 'the module stopped'});
      return;
    }
    const start = Date.now();
    try
    {
      const size = data.byteLength;
      const pointer = this._exports.pp_malloc(size);
      if (pointer === 0)
      {
        this.port.postMessage({type: 'error', stage: 'load', id: id, code: 'memory', message: 'not enough memory'});
        return;
      }
      new Uint8Array(this._memory.buffer, pointer, size).set(new Uint8Array(data));
      const errorPointer = this._exports.pp_open(pointer, size); // The buffer is released by the module
      if (errorPointer !== 0)
      {
        this._loading = null;
        this._sendLoadError(id, this._readText(errorPointer));
        return;
      }
      this._loading = {id: id, start: start, sentRatio: 0};
      this._loadNext();
    }
    catch (error)
    {
      this._fail(id, error);
    }
  }

  _loadNext()
  {
    const loading = this._loading;
    const ratio = this._exports.pp_load_next(LOAD_BYTES_PER_BLOCK, LOAD_COMPRESSED_BYTES_PER_BLOCK);
    if (ratio < 0)
    {
      this._loading = null;
      this._sendLoadError(loading.id, 'not enough memory');
    }
    else if (ratio >= 1)
    {
      this._loading = null;
      this.port.postMessage({type: 'loaded', id: loading.id, ms: Date.now() - loading.start});
    }
    else if (ratio >= loading.sentRatio + 0.05)
    {
      loading.sentRatio = ratio;
      this.port.postMessage({type: 'progress', id: loading.id, ratio: ratio});
    }
  }

  _sendLoadError(id, text)
  {
    this.port.postMessage({type: 'error', stage: 'load', id: id, code: text === 'not enough memory' ? 'memory' : 'invalid',
      message: text});
  }

  _fail(id, error)
  {
    // A trap of the module (memory missing while growing, or a bug): nothing is computed anymore
    const text = String(error && error.message || error);
    const isMemory = error instanceof RangeError || /memory/i.test(text);
    this._isBroken = !(error instanceof RangeError);
    this._loading = null;
    this.port.postMessage({type: 'error', stage: 'load', id: id, code: isMemory ? 'memory' : 'invalid', message: text});
  }

  // Text in ASCII ending with 0 (TextDecoder is not in every AudioWorkletGlobalScope)
  _readText(pointer)
  {
    const bytes = new Uint8Array(this._memory.buffer);
    let text = '';
    for (let i = pointer; i < bytes.length && bytes[i] !== 0 && text.length < 1000; i++)
      text += String.fromCharCode(bytes[i]);
    return text;
  }

  /*******************************
   * Audio
   ******************************/
  _refreshViews()
  {
    // The buffer of the memory changes when it grows
    if (this._viewBuffer === this._memory.buffer)
      return;
    this._viewBuffer = this._memory.buffer;
    this._left = new Float32Array(this._viewBuffer, this._exports.pp_get_left(), MAX_FRAMES);
    this._right = new Float32Array(this._viewBuffer, this._exports.pp_get_right(), MAX_FRAMES);
  }

  process(inputs, outputs)
  {
    const output = outputs[0];
    if (!this._isReady() || output == null || output.length === 0)
      return true;
    try
    {
      if (this._loading != null)
        this._loadNext();
      const frameCount = Math.min(output[0].length, MAX_FRAMES);
      this._exports.pp_render(frameCount);
      this._refreshViews();
      output[0].set(this._left.subarray(0, frameCount));
      if (output.length > 1)
        output[1].set(this._right.subarray(0, frameCount));
    }
    catch (error)
    {
      if (this._loading != null)
        this._fail(this._loading.id, error);
      else
      {
        this._isBroken = true;
        this.port.postMessage({type: 'error', stage: 'render', message: String(error && error.message || error)});
      }
    }
    return true;
  }
}

registerProcessor('polyphone-player', PolyphonePlayerProcessor);
