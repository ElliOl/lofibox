#pragma once
#include "daisy_seed.h"
#include "daisysp.h"
#include "HarmonySystem.h"

using namespace daisy;
using namespace daisysp;

// Per-track tweak params — set by the A/B knobs via Controls
struct TrackParams {
    float A = 0.5f;   // track-specific param A (see README for per-track meaning)
    float B = 0.5f;   // track-specific param B
};

// Global DSP params
struct AudioParams {
    float cutoff    = 2000.f;
    float resonance = 4.f;
    float reverb    = 0.35f;
    float wow       = 0.3f;
    float crush     = 0.25f;
    float swing     = 0.4f;
    float mutate    = 0.2f;
    float tempo     = 85.f;
};

class SoundGen {
public:
    SoundGen();
    void Init(float sampleRate);

    // Called from audio callback — returns mixed sample
    float Process();

    // Trigger voices — called by Sequencer at scheduled steps
    void playKick();
    void playSnare();
    void playHat(bool open);
    void playBass(int noteIdx, const Chord& chord);
    void playPad(const Chord& chord);
    void playMelody(const Chord& chord);

    // Param setters (called from Controls)
    void setAudioParams(const AudioParams& p);
    void setTrackParams(const char* track, const TrackParams& p);
    void setVinylEnabled(bool on);

    // Apply filter params live
    void applyFilter();
    void applyWow(float amount);

private:
    float sampleRate;
    AudioParams audioParams;
    TrackParams trackParamsBeat, trackParamsBass, trackParamsPad,
                trackParamsMelody, trackParamsVinyl;

    // --- DSP objects (DaisySP) ---
    Svf         filter;
    ReverbSc    reverb;
    Oscillator  kickOsc, kickSub;
    Oscillator  padOscs[8];      // 4 notes x 2 detuned oscs
    Oscillator  bassOsc;
    Oscillator  melodyOsc;
    WhiteNoise  noise;
    Svf         hatFilter;
    AdEnv       kickEnv, snareEnv, hatEnv, bassEnv, padEnv, melodyEnv;

    // --- Wow/flutter delay ---
    // Simple single-sample delay with LFO on delay time
    float       wowPhase;
    float       flutterPhase;
    static const int WOW_BUF_SIZE = 4096;
    float       wowBuffer[WOW_BUF_SIZE];
    int         wowWriteIdx;

    // --- Bitcrusher state ---
    float       crushPhaseAcc;
    float       crushLastSample;

    // --- Tape hiss ---
    float       hissGain;
    float       hissLFOPhase;
    bool        vinylEnabled;

    // Internal helpers
    float processKick();
    float processSnare();
    float processHat();
    float processBass();
    float processPad();
    float processMelody();
    float processTapeHiss();
    float applyBitcrush(float in);
    float applyWowDelay(float in);

    // Voice active flags + phase trackers
    bool  kickActive, snareActive, hatActive, bassActive, padActive, melodyActive;
    bool  hatOpen;
    float kickPhase, snarePhase, hatPhase, bassPhase, padPhase, melodyPhase;
};
