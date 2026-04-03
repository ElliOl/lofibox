#pragma once
#include <stdint.h>
#include "HarmonySystem.h"
#include "SoundGen.h"

// 16-step sequencer with live mutable patterns
// Mirrors the web version's liveKick/liveSnare/liveHat/liveBass/liveMelody arrays

struct LivePatterns {
    int kick[16];
    int snare[16];
    int hat[16];
    int openHat[16];
    int bass[16];       // -1 = null (no hit), 0-3 = chord tone index
    int melody[16];     // -1 = null, 0-4 = melody pool index
};

class Sequencer {
public:
    Sequencer();
    void Init(SoundGen* soundGen, HarmonySystem* harmony);

    // Call from main loop — advances sequencer if enough time has passed
    void Tick(uint32_t currentTimeMs);

    // Generate patterns from seed (Mulberry32 PRNG, mirrors web version)
    void generateFromSeed(uint32_t seed);

    // Reset to start
    void reset();

    // Start/stop
    void setPlaying(bool playing);
    bool isPlaying() const { return playing; }

    // Per-part on/off
    void setPartEnabled(const char* part, bool enabled);

    // Tempo (BPM)
    void setTempo(float bpm);

    // Swing amount (0–1)
    void setSwing(float swing);

    // Melody play probability (0–1, maps to trackParams.melody.A)
    void setMelodyDensity(float density);

    // Direct access to live patterns for mutation
    LivePatterns& getLivePatterns() { return live; }
    LivePatterns& getCanonPatterns() { return canon; }

private:
    SoundGen*      soundGen;
    HarmonySystem* harmony;

    LivePatterns live;
    LivePatterns canon;

    bool    playing;
    int     currentStep;
    int     barCount;
    float   bpm;
    float   swing;
    float   melodyDensity;
    uint32_t lastStepTimeMs;

    bool partBeat, partBass, partPad, partMelody, partVinyl;

    // Returns step duration in ms, accounting for swing on odd steps
    uint32_t getStepDurationMs(int step) const;

    // Execute one step — triggers voices via SoundGen
    void executeStep(int step);

    // Simple LCG-based PRNG seeded per call (matches web Mulberry32 output closely)
    static uint32_t mulberry32(uint32_t& state);
};
