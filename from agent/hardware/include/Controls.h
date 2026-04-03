#pragma once
#include "daisy_seed.h"
#include "MutateEngine.h"
#include "SoundGen.h"
#include "Sequencer.h"

using namespace daisy;

// ADC channel assignments — adjust to match PCB layout
enum AdcChannel {
    ADC_CUTOFF       = 0,
    ADC_RESONANCE    = 1,
    ADC_PARAM_A      = 2,
    ADC_PARAM_B      = 3,
    ADC_SEED         = 4,
    ADC_SWING        = 5,
    ADC_CRUSH        = 6,
    ADC_MUTATE       = 7,
    ADC_TEMPO        = 8,
    ADC_WOW          = 9,
    ADC_TRACK_SELECT = 10,
    ADC_COUNT        = 11
};

// GPIO pin assignments
enum GpioPin {
    PIN_PLAY_STOP    = 0,
    PIN_BTN_BEAT     = 1,
    PIN_BTN_BASS     = 2,
    PIN_BTN_PAD      = 3,
    PIN_BTN_MELODY   = 4,
    PIN_BTN_VINYL    = 5,
    PIN_LED_BEAT     = 6,
    PIN_LED_BASS     = 7,
    PIN_LED_PAD      = 8,
    PIN_LED_MELODY   = 9,
    PIN_LED_VINYL    = 10,
};

class Controls {
public:
    Controls();
    void Init(DaisySeed* hw, SoundGen* soundGen, Sequencer* seq,
              MutateEngine* mutate, AudioParams* audioParams);

    // Poll all controls — call from main loop at ~1kHz
    void Poll(uint32_t currentTimeMs);

private:
    DaisySeed*    hw;
    SoundGen*     soundGen;
    Sequencer*    seq;
    MutateEngine* mutate;
    AudioParams*  audioParams;

    // Smoothed ADC values (simple IIR)
    float smoothed[ADC_COUNT];

    // Button state for debounce
    bool  btnState[6];
    bool  btnPrev[6];
    uint32_t btnLastMs[6];

    // Part on/off state
    bool  partEnabled[5];

    // Track selector — snaps to 6 positions
    int   trackSelectPos;

    // Seed knob — maps 0–1 → 0–999
    uint32_t lastSeed;

    // Helpers
    float readSmoothed(int channel, float alpha = 0.05f);
    bool  buttonPressed(int idx);
    int   snapToPositions(float val, int positions);
    void  updateLEDs();
};
