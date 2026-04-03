#include "Controls.h"
#include <string.h>

Controls::Controls()
    : hw(nullptr), soundGen(nullptr), seq(nullptr), mutate(nullptr),
      audioParams(nullptr), trackSelectPos(0), lastSeed(0)
{
    memset(smoothed,   0, sizeof(smoothed));
    memset(btnState,   0, sizeof(btnState));
    memset(btnPrev,    0, sizeof(btnPrev));
    memset(btnLastMs,  0, sizeof(btnLastMs));
    for (int i = 0; i < 5; i++) partEnabled[i] = (i < 3); // beat/bass/pad on by default
}

void Controls::Init(DaisySeed* h, SoundGen* sg, Sequencer* s,
                    MutateEngine* m, AudioParams* ap)
{
    hw = h; soundGen = sg; seq = s; mutate = m; audioParams = ap;

    // Configure ADC
    AdcChannelConfig adcCfg[ADC_COUNT];
    adcCfg[ADC_CUTOFF].InitSingle(hw->GetPin(15));
    adcCfg[ADC_RESONANCE].InitSingle(hw->GetPin(16));
    adcCfg[ADC_PARAM_A].InitSingle(hw->GetPin(17));
    adcCfg[ADC_PARAM_B].InitSingle(hw->GetPin(18));
    adcCfg[ADC_SEED].InitSingle(hw->GetPin(19));
    adcCfg[ADC_SWING].InitSingle(hw->GetPin(20));
    adcCfg[ADC_CRUSH].InitSingle(hw->GetPin(21));
    adcCfg[ADC_MUTATE].InitSingle(hw->GetPin(22));
    adcCfg[ADC_TEMPO].InitSingle(hw->GetPin(23));
    adcCfg[ADC_WOW].InitSingle(hw->GetPin(24));
    adcCfg[ADC_TRACK_SELECT].InitSingle(hw->GetPin(25));
    hw->adc.Init(adcCfg, ADC_COUNT);
    hw->adc.Start();

    // Configure GPIO buttons (input, pulled up)
    // TODO: set actual pin numbers to match PCB layout
}

float Controls::readSmoothed(int ch, float alpha) {
    float raw = hw->adc.GetFloat(ch);
    smoothed[ch] = smoothed[ch] + alpha * (raw - smoothed[ch]);
    return smoothed[ch];
}

int Controls::snapToPositions(float val, int positions) {
    int pos = (int)(val * positions);
    if (pos >= positions) pos = positions - 1;
    return pos;
}

bool Controls::buttonPressed(int idx) {
    // Simple debounce — returns true on rising edge with 30ms guard
    // TODO: read actual GPIO state
    return false;
}

void Controls::Poll(uint32_t now) {
    // --- Filter ---
    audioParams->cutoff    = 200.f + readSmoothed(ADC_CUTOFF)    * 7800.f;
    audioParams->resonance = readSmoothed(ADC_RESONANCE) * 18.f;
    audioParams->swing     = readSmoothed(ADC_SWING);
    audioParams->crush     = readSmoothed(ADC_CRUSH);
    audioParams->wow       = readSmoothed(ADC_WOW);
    audioParams->mutate    = readSmoothed(ADC_MUTATE);
    audioParams->tempo     = 60.f + readSmoothed(ADC_TEMPO) * 80.f;

    soundGen->setAudioParams(*audioParams);
    seq->setTempo(audioParams->tempo);
    seq->setSwing(audioParams->swing);
    mutate->setRate(audioParams->mutate);

    // --- Seed knob ---
    uint32_t seed = (uint32_t)(readSmoothed(ADC_SEED) * 999.f);
    if (seed != lastSeed) {
        lastSeed = seed;
        seq->generateFromSeed(seed);
    }

    // --- Track selector (snaps to 6 positions) ---
    int newPos = snapToPositions(readSmoothed(ADC_TRACK_SELECT), 6);
    if (newPos != trackSelectPos) {
        trackSelectPos = newPos;
        TrackContext ctx = (TrackContext)newPos;
        mutate->setTrackContext(ctx);
        // Route A/B knobs to selected track via SoundGen
        // (param routing handled in next Poll tick via A/B reads below)
    }

    // --- Param A/B knobs — route to active track context ---
    float paramA = readSmoothed(ADC_PARAM_A);
    float paramB = readSmoothed(ADC_PARAM_B);
    TrackContext ctx = mutate->getTrackContext();
    if (ctx == TrackContext::NONE) {
        // Global: A=reverb, B=wow
        audioParams->reverb = paramA;
        audioParams->wow    = paramB;
        soundGen->setAudioParams(*audioParams);
    } else {
        const char* trackName = "";
        switch (ctx) {
            case TrackContext::BEAT:   trackName = "beat";    break;
            case TrackContext::BASS:   trackName = "bass";    break;
            case TrackContext::PAD:    trackName = "pad";     break;
            case TrackContext::MELODY: trackName = "melody";  break;
            case TrackContext::VINYL:  trackName = "texture"; break;
            default: break;
        }
        TrackParams tp; tp.A = paramA; tp.B = paramB;
        soundGen->setTrackParams(trackName, tp);
    }

    // --- Play/Stop button ---
    if (buttonPressed(PIN_PLAY_STOP)) {
        bool playing = !seq->isPlaying();
        seq->setPlaying(playing);
        if (playing) seq->generateFromSeed(lastSeed ? lastSeed : (uint32_t)(now % 1000));
    }

    // --- Part buttons ---
    const char* partNames[] = {"beat","bass","pad","melody","vinyl"};
    for (int i = 0; i < 5; i++) {
        if (buttonPressed(PIN_BTN_BEAT + i)) {
            partEnabled[i] = !partEnabled[i];
            seq->setPartEnabled(partNames[i], partEnabled[i]);
        }
    }

    updateLEDs();
}

void Controls::updateLEDs() {
    // TODO: write partEnabled[i] state to GPIO LED pins
}
