#include "Sequencer.h"
#include <string.h>

// Static null pattern templates
static const int NULL_PATTERN[16] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
static const int ZERO_PATTERN[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

Sequencer::Sequencer()
    : soundGen(nullptr), harmony(nullptr),
      playing(false), currentStep(0), barCount(0),
      bpm(85.f), swing(0.4f), melodyDensity(0.5f),
      lastStepTimeMs(0),
      partBeat(true), partBass(true), partPad(true),
      partMelody(false), partVinyl(false)
{
    memset(&live, 0, sizeof(live));
    memset(&canon, 0, sizeof(canon));
    // Init bass/melody to null (-1)
    for (int i = 0; i < 16; i++) {
        live.bass[i] = canon.bass[i] = -1;
        live.melody[i] = canon.melody[i] = -1;
    }
}

void Sequencer::Init(SoundGen* sg, HarmonySystem* h) {
    soundGen = sg;
    harmony  = h;
}

// Mulberry32 PRNG — identical algorithm to web version
uint32_t Sequencer::mulberry32(uint32_t& s) {
    s += 0x6D2B79F5u;
    uint32_t t = (s ^ (s >> 15)) * (1u | s);
    t = (t + ((t ^ (t >> 7)) * (61u | t))) ^ t;
    return (t ^ (t >> 14));
}

void Sequencer::generateFromSeed(uint32_t seed) {
    uint32_t s = seed;
    auto rng = [&]() -> float {
        return (float)(mulberry32(s) >> 1) / (float)0x7FFFFFFF;
    };

    // --- KICK --- beat 0 always, beat 8 usually
    for (int i = 0; i < 16; i++) live.kick[i] = 0;
    live.kick[0] = 1;
    live.kick[8] = rng() > 0.2f ? 1 : 0;
    int kickC[] = {2,3,4,5,6,7,10,11,13};
    float kickW[] = {0.3f,0.15f,0.35f,0.1f,0.25f,0.1f,0.2f,0.1f,0.15f};
    for (int i = 0; i < 9; i++) if (rng() < kickW[i]) live.kick[kickC[i]] = 1;

    // --- SNARE --- anchored 4, 12
    for (int i = 0; i < 16; i++) live.snare[i] = 0;
    live.snare[4] = 1;  live.snare[12] = 1;
    int ghostC[] = {2,6,9,11,14};
    for (int i = 0; i < 5; i++) if (rng() < 0.22f) live.snare[ghostC[i]] = 1;

    // --- HATS ---
    float density = 0.4f + rng() * 0.5f;
    for (int i = 0; i < 16; i++) {
        if (i % 2 == 0) live.hat[i] = rng() < 0.85f ? 1 : 0;
        else             live.hat[i] = rng() < density * 0.5f ? 1 : 0;
    }
    live.hat[0] = 1;

    // --- OPEN HAT ---
    for (int i = 0; i < 16; i++) live.openHat[i] = 0;
    int ohPos[] = {6,7,14,15,10,11};
    live.openHat[ohPos[(int)(rng() * 6) % 6]] = 1;
    if (rng() < 0.3f) live.openHat[ohPos[(int)(rng() * 6) % 6]] = 1;

    // --- BASS --- root on 0, seeded rhythm
    for (int i = 0; i < 16; i++) live.bass[i] = -1;
    live.bass[0] = 0;
    int bSlots[] = {2,4,6,8,10,12,14};
    float bWeights[] = {0.3f,0.55f,0.25f,0.65f,0.3f,0.45f,0.2f};
    for (int i = 0; i < 7; i++) {
        if (rng() < bWeights[i]) {
            float r = rng();
            live.bass[bSlots[i]] = r < 0.5f ? 0 : r < 0.75f ? 1 : r < 0.9f ? 2 : 3;
        }
    }
    // Ensure at least 2 bass hits
    bool hasExtra = false;
    for (int i = 0; i < 7; i++) if (live.bass[bSlots[i]] >= 0) hasExtra = true;
    if (!hasExtra) live.bass[8] = 0;

    // --- MELODY --- 1-3 sparse notes
    for (int i = 0; i < 16; i++) live.melody[i] = -1;
    int mCount = 1 + (int)(rng() * 3);
    int mSlots[] = {0,2,4,6,8,10,12,14};
    bool mUsed[16] = {};
    int firstSlot = rng() < 0.6f ? 0 : 4;
    live.melody[firstSlot] = (int)(rng() * 4);
    mUsed[firstSlot] = true;
    for (int n = 1; n < mCount; n++) {
        // Pick random unused slot
        int attempts = 0;
        while (attempts++ < 20) {
            int idx = (int)(rng() * 8) % 8;
            int slot = mSlots[idx];
            if (!mUsed[slot]) {
                live.melody[slot] = (int)(rng() * 5);
                mUsed[slot] = true;
                break;
            }
        }
    }

    // Save as canon (settle target)
    memcpy(&canon, &live, sizeof(LivePatterns));
}

void Sequencer::reset() {
    currentStep = 0;
    barCount = 0;
    lastStepTimeMs = 0;
    if (harmony) harmony->reset();
}

void Sequencer::setPlaying(bool p) {
    playing = p;
    if (p) reset();
}

void Sequencer::setPartEnabled(const char* part, bool enabled) {
    if      (!strcmp(part, "beat"))   partBeat   = enabled;
    else if (!strcmp(part, "bass"))   partBass   = enabled;
    else if (!strcmp(part, "pad"))    partPad    = enabled;
    else if (!strcmp(part, "melody")) partMelody = enabled;
    else if (!strcmp(part, "vinyl"))  partVinyl  = enabled;
}

void Sequencer::setTempo(float newBpm) { bpm = newBpm; }
void Sequencer::setSwing(float s)      { swing = s; }
void Sequencer::setMelodyDensity(float d) { melodyDensity = d; }

uint32_t Sequencer::getStepDurationMs(int step) const {
    float baseDur = (60000.f / bpm) / 4.f; // 16th note in ms
    if (swing > 0.f && (step % 2) != 0)
        baseDur *= (1.f + swing * 0.4f);
    return (uint32_t)baseDur;
}

void Sequencer::executeStep(int step) {
    int s = step % 16;

    // Advance chord every 2 bars (32 steps)
    if (s == 0) {
        barCount++;
        if (barCount % 2 == 0 && harmony)
            harmony->advanceChord();
    }

    const Chord& chord = harmony->getCurrentChord();

    if (partBeat) {
        if (live.kick[s])    soundGen->playKick();
        if (live.snare[s])   soundGen->playSnare();
        if (live.hat[s])     soundGen->playHat(false);
        if (live.openHat[s]) soundGen->playHat(true);
    }
    if (partBass && live.bass[s] >= 0)
        soundGen->playBass(live.bass[s], chord);
    if (partPad && s == 0)
        soundGen->playPad(chord);
    if (partMelody && live.melody[s] >= 0) {
        // Use melodyDensity as probability
        // Simple deterministic check using step as seed offset
        if ((float)(s * 7919 % 100) / 100.f < melodyDensity)
            soundGen->playMelody(chord);
    }
}

void Sequencer::Tick(uint32_t currentTimeMs) {
    if (!playing) return;
    if (currentTimeMs - lastStepTimeMs >= getStepDurationMs(currentStep)) {
        lastStepTimeMs = currentTimeMs;
        executeStep(currentStep);
        currentStep++;
    }
}
