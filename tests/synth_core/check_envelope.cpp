// Shape of the volume envelope: see README.md

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "enveloppevol.h"
#include "fastmaths.h"
#include "voicecontext.h"
#include "voiceparam.h"

static const float CHUNK_RATE = 3000.0f;
static int s_errorCount = 0;

// Zone with a decay (s) and a sustain (dB), the other parameters having their default values (1 ms for the durations)
class Zone : public ISynthZone
{
public:
    Zone() : _isSet(), _values() {}
    void set(AttributeType type, double value)
    {
        _isSet[type] = true;
        _values[type].shValue = static_cast<int16_t>(std::lround(value));
    }

    bool isPlayable() override { return true; }
    bool * getAttributeSet() override { return _isSet; }
    AttributeValue * getAttributeValues() override { return _values; }
    int getModulatorCount() override { return 0; }
    ModulatorData * getModulatorData(int) override { return nullptr; }

private:
    bool _isSet[GENERATOR_COUNT];
    AttributeValue _values[GENERATOR_COUNT];
};

class Instrument : public ISynthInstPrst
{
public:
    int getIndex() override { return 0; }
    bool isPlayable() override { return true; }
    int getPresetNumber() override { return 0; }
    int getBankNumber() override { return 0; }
    bool isAlwaysPlayed() override { return false; }
    ISynthZone * getGlobalZone() override { return &_globalZone; }
    int getZoneCount() override { return 1; }
    ISynthZone * getZone(int) override { return &zone; }
    Zone zone;

private:
    Zone _globalZone;
};

class Sample : public ISynthSample
{
public:
    bool loadData() override { return true; }
    void getData(uint32_t &length, int16_t * &data16, uint8_t * &data24, bool) override { length = 0; data16 = nullptr; data24 = nullptr; }
    float getScale() override { return 1.0f; }
    float getPeak() override { return 1.0f; }
    uint32_t getSampleRate() override { return 48000; }
    uint32_t getLength() override { return 0; }
    uint32_t getLoopStart() override { return 0; }
    uint32_t getLoopEnd() override { return 0; }
    uint32_t getRootKey() override { return 60; }
    int32_t getPitchCorrection() override { return 0; }
    SFSampleLink getSampleType() override { return monoSample; }
    int getLinkedSampleIndex() override { return -1; }
};

static double toDb(double level)
{
    return 20.0 * std::log10(std::max(level, 1e-9));
}

// Decay from a level (dB), at once or by blocks: the slope is 96 dB during the decay whatever the sustain, until its level
static void check(double decay, double sustainDb, double startDb, uint32_t blockSize)
{
    Instrument instrument;
    instrument.zone.set(champ_decayVolEnv, 1200.0 * std::log2(decay));
    instrument.zone.set(champ_sustainVolEnv, 10.0 * sustainDb);
    Sample sample;
    VoiceContext context;
    VoiceParam param(&context);
    param.initialize(0, nullptr, nullptr, nullptr, &instrument, &instrument.zone, &sample, 0, 60, 127, 0);

    EnveloppeVol envelope;
    envelope.initialize(CHUNK_RATE, false);
    envelope.startFrom(static_cast<float>(std::pow(10.0, -0.05 * startDb)));

    std::vector<float> data(static_cast<size_t>(1.6 * decay * CHUNK_RATE));
    for (uint32_t i = 0; i < data.size(); i += blockSize)
        envelope.getEnvelope(&data[i], std::min(blockSize, static_cast<uint32_t>(data.size()) - i), false, 60, 1.0f, &param);

    double maxError = 0.0;
    for (size_t i = 0; i < data.size(); i++)
    {
        const double change = 96.0 * static_cast<double>(i + 1) / (decay * CHUNK_RATE);
        const double expected = startDb < sustainDb ? -std::min(sustainDb, startDb + change) : -std::max(sustainDb, startDb - change);
        maxError = std::max(maxError, std::fabs(toDb(data[i]) - expected));
    }
    const bool isOk = maxError < 0.1;
    printf("%s decay %.1f s, attenuation from %g to %g dB, blocks of %u: %.3f dB from the straight line\n", isOk ? "OK    " : "FAILED",
           decay, startDb, sustainDb, blockSize, maxError);
    if (!isOk)
        s_errorCount++;
}

int main()
{
    FastMaths::initialize();
    for (double sustainDb : { 0.0, 3.0, 6.0, 12.0, 20.0, 40.0, 96.0, 144.0 })
        for (double decay : { 0.1, 4.0 })
            check(decay, sustainDb, 0.0, 64);

    // Blocks of other sizes, and note continuing another one that had a level above or under the sustain
    check(4.0, 12.0, 0.0, 1);
    check(4.0, 12.0, 0.0, 100000);
    check(4.0, 12.0, 6.0, 64);
    check(4.0, 12.0, 30.0, 64);
    return s_errorCount == 0 ? 0 : 1;
}
