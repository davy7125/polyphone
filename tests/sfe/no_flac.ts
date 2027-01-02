/**
 * Replaces the FLAC encoder of spessasynth_sfe in measure.mjs: the banks are only built for their MIDI files and measures, their
 * content is not used.
 */
export default () => ({ isReady: () => true });

export class Encoder {
    metadata = {};
    encode = () => true;
    getState = () => 0;
    rawData = [];
    destroy = () => undefined;
}

export const exportFlacData = () => new Uint8Array();
