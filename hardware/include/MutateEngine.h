#pragma once
#include <stdint.h>
#include "Sequencer.h"
#include "SoundGen.h"
#include "HarmonySystem.h"

// Tracks which track's params the A/B knobs are addressing
enum class TrackContext {
    NONE = 0,   // global — A=reverb, B=wow
    BEAT,
    BASS,
    PAD,
    MELODY,
    VINYL
};

class MutateEngine {
public:
    MutateEngine();
    void Init(Sequencer* seq, SoundGen* soundGen, HarmonySystem* harmony);

    // Call from main loop — fires mutation if interval has elapsed
    void Tick(uint32_t currentTimeMs);

    // Mutate rate 0–1 (from slider)
    void setRate(float rate);

    // Which track the knobs are targeting
    void setTrackContext(TrackContext ctx);
    TrackContext getTrackContext() const { return trackContext; }

    // Called when mutate drops below threshold — starts settle
    void startSettle();

    // Returns true if currently settling back toward canon
    bool isSettling() const { return settling; }

private:
    Sequencer*      seq;
    SoundGen*       soundGen;
    HarmonySystem*  harmony;

    float           rate;
    TrackContext    trackContext;
    uint32_t        lastMutateMs;
    uint32_t        lastSettleMs;
    bool            settling;

    // Simple PRNG for mutation randomness
    uint32_t        rngState;
    float           rng();

    // --- Per-track mutators ---
    void mutateKick(float strength);
    void mutateSnare(float strength);
    void mutateHats(float strength);
    void mutateBass(float strength);
    void mutatePad(float strength);
    void mutateMelody(float strength);
    void mutateVinyl(float strength);

    // --- Settle (walk patterns back toward canon) ---
    void settleStep();
    bool settlePattern(int* live, const int* canon, int len);
    void settleTrackParam(TrackParams& params, const TrackParams& defaults);

    static const TrackParams DEFAULT_BEAT;
    static const TrackParams DEFAULT_BASS;
    static const TrackParams DEFAULT_PAD;
    static const TrackParams DEFAULT_MELODY;
    static const TrackParams DEFAULT_VINYL;
};
