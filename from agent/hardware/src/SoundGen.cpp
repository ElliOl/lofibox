#include "SoundGen.h"
#include <math.h>
#include <string.h>

// TODO: Implement DSP voices mirroring web/index.html
// Reference: each playX() function in the web version maps directly to a method here.
// Use DaisySP Oscillator, AdEnv, Svf for basic voice building blocks.
// See README.md for parameter ranges and target sound character.

SoundGen::SoundGen()
    : sampleRate(48000.f), wowPhase(0), flutterPhase(0), wowWriteIdx(0),
      crushPhaseAcc(0), crushLastSample(0),
      hissGain(0), hissLFOPhase(0), vinylEnabled(false),
      kickActive(false), snareActive(false), hatActive(false),
      bassActive(false), padActive(false), melodyActive(false), hatOpen(false)
{
    memset(wowBuffer, 0, sizeof(wowBuffer));
}

void SoundGen::Init(float sr) {
    sampleRate = sr;
    filter.Init(sr);
    filter.SetFreq(2000.f);
    filter.SetRes(0.3f);
    reverb.Init(sr);
    reverb.SetFeedback(0.6f);
    reverb.SetLpFreq(10000.f);
    kickOsc.Init(sr);   kickOsc.SetWaveform(Oscillator::WAVE_SIN);
    kickSub.Init(sr);   kickSub.SetWaveform(Oscillator::WAVE_SIN);
    bassOsc.Init(sr);   bassOsc.SetWaveform(Oscillator::WAVE_SAW);
    melodyOsc.Init(sr); melodyOsc.SetWaveform(Oscillator::WAVE_TRIANGLE);
    for (int i = 0; i < 8; i++) {
        padOscs[i].Init(sr);
        padOscs[i].SetWaveform(Oscillator::WAVE_TRIANGLE);
    }
    hatFilter.Init(sr);
    hatFilter.SetFreq(8000.f);
    hatFilter.SetRes(0.5f);
    kickEnv.Init(sr);   kickEnv.SetTime(ADENV_SEG_ATTACK, 0.001f);
    bassEnv.Init(sr);   bassEnv.SetTime(ADENV_SEG_ATTACK, 0.015f);
    padEnv.Init(sr);    padEnv.SetTime(ADENV_SEG_ATTACK, 0.5f);
    melodyEnv.Init(sr); melodyEnv.SetTime(ADENV_SEG_ATTACK, 0.02f);
    snareEnv.Init(sr);  snareEnv.SetTime(ADENV_SEG_ATTACK, 0.001f);
    hatEnv.Init(sr);    hatEnv.SetTime(ADENV_SEG_ATTACK, 0.001f);
    noise.Init();
}

void SoundGen::playKick() {
    float b = trackParamsBeat.B;
    kickOsc.SetFreq(180.f - b * 60.f);
    kickEnv.SetTime(ADENV_SEG_DECAY, 0.2f + b * 1.1f);
    kickEnv.Trigger();
    kickActive = true;
}

void SoundGen::playSnare() {
    snareEnv.SetTime(ADENV_SEG_DECAY, 0.18f);
    snareEnv.Trigger();
    snareActive = true;
}

void SoundGen::playHat(bool open) {
    float a = trackParamsBeat.A;
    float dur = open ? 0.06f + a * 0.7f : 0.008f + a * 0.12f;
    hatFilter.SetFreq(3200.f + a * 6800.f);
    hatEnv.SetTime(ADENV_SEG_DECAY, dur);
    hatEnv.Trigger();
    hatActive = true;
    hatOpen = open;
}

void SoundGen::playBass(int noteIdx, const Chord& chord) {
    int midi = chord.bassNotes[noteIdx % 4] - 12;
    bassOsc.SetFreq(HarmonySystem::midiToHz(midi));
    float noteLen = 1.5f + trackParamsBass.B * 4.f;
    bassEnv.SetTime(ADENV_SEG_DECAY, (60.f / audioParams.tempo / 4.f) * noteLen);
    bassEnv.Trigger();
    bassActive = true;
}

void SoundGen::playPad(const Chord& chord) {
    float detuneAmt = trackParamsPad.A * 0.025f;
    float attack    = 0.1f + trackParamsPad.B * 1.2f;
    padEnv.SetTime(ADENV_SEG_ATTACK, attack);
    padEnv.SetTime(ADENV_SEG_DECAY, (60.f / audioParams.tempo) * 4.f);
    for (int i = 0; i < 4; i++) {
        float hz = HarmonySystem::midiToHz(chord.padVoicing[i]);
        padOscs[i*2].SetFreq(hz);
        padOscs[i*2+1].SetFreq(hz * (1.f + detuneAmt));
    }
    padEnv.Trigger();
    padActive = true;
}

void SoundGen::playMelody(const Chord& chord) {
    // Simple: pick first note in pool for now
    // TODO: weighted random selection matching web version
    int midi = chord.melodyPool[0];
    melodyOsc.SetFreq(HarmonySystem::midiToHz(midi));
    float noteLen = 1.f + trackParamsMelody.B * 3.f;
    melodyEnv.SetTime(ADENV_SEG_DECAY, (60.f / audioParams.tempo / 4.f) * noteLen);
    melodyEnv.Trigger();
    melodyActive = true;
}

float SoundGen::Process() {
    // TODO: Full DSP chain — see README and web/index.html for reference
    // Stub: sum active voices, apply filter, bitcrush, wow, reverb
    float mix = 0.f;
    // (voice processing goes here)
    mix = applyBitcrush(mix);
    mix = applyWowDelay(mix);
    filter.Process(mix);
    mix = filter.Low();
    float reverbL, reverbR;
    reverb.Process(mix, mix, &reverbL, &reverbR);
    mix = mix * (1.f - audioParams.reverb * 0.4f) + reverbL * audioParams.reverb * 0.6f;
    if (vinylEnabled) mix += processTapeHiss();
    return mix;
}

float SoundGen::applyBitcrush(float in) {
    float crush = audioParams.crush;
    int   bitDepth  = (int)(16.f - crush * 8.f);
    float sampleRed = 1.f + crush * 3.f;
    float step = 2.f / powf(2.f, (float)bitDepth);
    crushPhaseAcc += 1.f;
    if (crushPhaseAcc >= sampleRed) {
        crushPhaseAcc -= sampleRed;
        crushLastSample = step * floorf(in / step + 0.5f);
    }
    return crushLastSample;
}

float SoundGen::applyWowDelay(float in) {
    float wow     = audioParams.wow;
    wowPhase     += 0.6f / sampleRate;
    flutterPhase += 4.5f / sampleRate;
    if (wowPhase     > 1.f) wowPhase     -= 1.f;
    if (flutterPhase > 1.f) flutterPhase -= 1.f;
    float lfo = sinf(wowPhase * 6.2832f) * wow * 0.003f
              + sinf(flutterPhase * 6.2832f) * wow * 0.0005f;
    float delaySamples = lfo * sampleRate;
    if (delaySamples < 0.f) delaySamples = 0.f;
    wowBuffer[wowWriteIdx] = in;
    int readIdx = (wowWriteIdx - (int)delaySamples + WOW_BUF_SIZE) % WOW_BUF_SIZE;
    wowWriteIdx = (wowWriteIdx + 1) % WOW_BUF_SIZE;
    return wowBuffer[readIdx];
}

float SoundGen::processTapeHiss() {
    hissLFOPhase += 0.18f / sampleRate;
    if (hissLFOPhase > 1.f) hissLFOPhase -= 1.f;
    float lfo = 1.f + 0.15f * sinf(hissLFOPhase * 6.2832f);
    return noise.Process() * hissGain * lfo;
}

void SoundGen::setVinylEnabled(bool on) {
    vinylEnabled = on;
    hissGain = on ? trackParamsVinyl.A * 0.08f : 0.f;
}

void SoundGen::setAudioParams(const AudioParams& p) {
    audioParams = p;
    applyFilter();
    applyWow(p.wow);
}

void SoundGen::applyFilter() {
    filter.SetFreq(audioParams.cutoff);
    filter.SetRes(audioParams.resonance / 20.f); // normalise to 0-1
}

void SoundGen::applyWow(float amount) {
    audioParams.wow = amount;
}

void SoundGen::setTrackParams(const char* track, const TrackParams& p) {
    if      (!strcmp(track, "beat"))    trackParamsBeat    = p;
    else if (!strcmp(track, "bass"))    trackParamsBass    = p;
    else if (!strcmp(track, "pad"))     trackParamsPad     = p;
    else if (!strcmp(track, "melody"))  trackParamsMelody  = p;
    else if (!strcmp(track, "texture")) trackParamsVinyl   = p;
}
