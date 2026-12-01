/***************************************************************************
**                                                                        **
**  Polyphone, a soundfont editor                                         **
**  Copyright (C) 2013-2026 Davy Triponney                                **
**                                                                        **
**  This program is free software: you can redistribute it and/or modify  **
**  it under the terms of the GNU General Public License as published by  **
**  the Free Software Foundation, either version 3 of the License, or     **
**  (at your option) any later version.                                   **
**                                                                        **
**  This program is distributed in the hope that it will be useful,       **
**  but WITHOUT ANY WARRANTY; without even the implied warranty of        **
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the          **
**  GNU General Public License for more details.                          **
**                                                                        **
**  You should have received a copy of the GNU General Public License     **
**  along with this program. If not, see http://www.gnu.org/licenses/.    **
**                                                                        **
****************************************************************************
**           Author: Davy Triponney                                       **
**  Website/Contact: https://www.polyphone.io                             **
**             Date: 01.01.2013                                           **
***************************************************************************/

#ifndef WEBPLAYER_H
#define WEBPLAYER_H

#include <cstdint>

// Web player: the synth core playing one soundfont at a time (a preset of the website, its only preset being played), in
// WebAssembly for an AudioWorklet (polyphone_player_worklet.js), or natively for the tests (tests/web_player). The synth
// is configured as the plugin does (no effect, clipping, real time), the notes being MIDI messages of one channel.
// Everything is called by one thread, the one computing the audio.

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define WEBPLAYER_EXPORT extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define WEBPLAYER_EXPORT extern "C"
#endif

// Frames computed at most by pp_render
#define WEBPLAYER_MAX_FRAMES 1024

// Synth at a sample rate (Hz), prepared once: 0 if the memory is missing
WEBPLAYER_EXPORT int pp_init(uint32_t sampleRate);

// Buffer for the content of a file, given to pp_load or pp_open (which release it): null if the memory is missing
WEBPLAYER_EXPORT void * pp_malloc(uint32_t size);
WEBPLAYER_EXPORT void pp_free(void * pointer);

// Content of an sf2 or sf3 file (pp_malloc) played instead of the current soundfont, the voices of which stop quickly:
// null if it is played, otherwise an error in English ("not enough memory" if the memory is missing), the buffer being
// released in both cases. pp_load reads everything at once (the samples of an sf3 are decompressed), pp_open reads the
// structure only, the samples being read afterwards by pp_load_next (the ones asked by the notes first, the notes
// asking for a sample not read yet being silent).
WEBPLAYER_EXPORT const char * pp_load(char * data, uint32_t size);
WEBPLAYER_EXPORT const char * pp_open(char * data, uint32_t size);

// Next samples of the soundfont opened, with their stereo part, until maxBytes of data are read (maxCompressedBytes if
// the soundfont has compressed samples, much longer to read), one sample at least: share of the data read, 1 once
// everything is read (nothing more to do), -1 if the memory is missing (the soundfont is not played anymore)
WEBPLAYER_EXPORT float pp_load_next(uint32_t maxBytes, uint32_t maxCompressedBytes);

// Last error of pp_load or pp_open
WEBPLAYER_EXPORT const char * pp_get_error();

// Notes (keys and velocities from 0 to 127), heard from the next frames computed
WEBPLAYER_EXPORT void pp_note_on(int key, int velocity);
WEBPLAYER_EXPORT void pp_note_off(int key);
WEBPLAYER_EXPORT void pp_all_notes_off();

// Master gain in dB (0 by default), reached progressively by the voices
WEBPLAYER_EXPORT void pp_set_gain(float gain);

// In real time (default), the quietest notes fade out if computing the voices takes too long; offline (tests), the
// rendering does not depend on the speed of the computer
WEBPLAYER_EXPORT void pp_set_real_time(int isRealTime);

// Compute frames (WEBPLAYER_MAX_FRAMES at most) in the buffers of the left and right channels: number of frames computed
WEBPLAYER_EXPORT int pp_render(uint32_t frameCount);
WEBPLAYER_EXPORT float * pp_get_left();
WEBPLAYER_EXPORT float * pp_get_right();

// Voices computed (information)
WEBPLAYER_EXPORT int pp_get_voice_count();

#endif // WEBPLAYER_H
