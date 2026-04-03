#include "daisy_seed.h"
#include "daisysp.h"
#include "HarmonySystem.h"
#include "SoundGen.h"
#include "Sequencer.h"
#include "MutateEngine.h"
#include "Controls.h"

using namespace daisy;
using namespace daisysp;

// --- Hardware instance ---
DaisySeed hw;

// --- Core modules ---
HarmonySystem harmony;
SoundGen      soundGen;
Sequencer     sequencer;
MutateEngine  mutateEngine;
Controls      controls;
AudioParams   audioParams;

// --- Audio callback ---
// Called at sample rate (nominally 48kHz) by the Daisy audio engine
void AudioCallback(AudioHandle::InputBuffer  in,
                   AudioHandle::OutputBuffer out,
                   size_t                    size)
{
    for (size_t i = 0; i < size; i++) {
        float sample = soundGen.Process();
        out[0][i] = sample;
        out[1][i] = sample;
    }
}

int main()
{
    hw.Init();
    hw.SetAudioBlockSize(4);   // small block for low latency
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);

    float sampleRate = hw.AudioSampleRate();

    // Init modules
    harmony.reset();
    soundGen.Init(sampleRate);
    sequencer.Init(&soundGen, &harmony);
    mutateEngine.Init(&sequencer, &soundGen, &harmony);
    controls.Init(&hw, &soundGen, &sequencer, &mutateEngine, &audioParams);

    // Start audio
    hw.StartAudio(AudioCallback);

    // Main loop
    uint32_t lastMs = 0;
    while (true) {
        uint32_t now = System::GetNow();

        // Poll controls at ~1kHz
        if (now - lastMs >= 1) {
            controls.Poll(now);
            sequencer.Tick(now);
            mutateEngine.Tick(now);
            lastMs = now;
        }

        // Yield — audio callback runs on interrupt
        System::Delay(1);
    }
}
