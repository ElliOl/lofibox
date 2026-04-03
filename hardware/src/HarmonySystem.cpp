#include "HarmonySystem.h"
#include <math.h>

// Mirror of web version's CHORDS array
// MIDI note numbers — same values as JavaScript
const Chord HarmonySystem::CHORDS[4] = {
    {
        "Am7",
        {45, 45, 52, 48},           // A1 A1 E2 C2 (bass, -12 from web)
        {57, 60, 64, 67},           // A3 C4 E4 G4
        {69, 72, 74, 76, 79, 81},   // A4 C5 D5 E5 G5 A5
        6
    },
    {
        "Fmaj7",
        {41, 41, 48, 45},           // F1 F1 C2 A1
        {53, 57, 60, 64},           // F3 A3 C4 E4
        {65, 69, 72, 74, 76, 81},   // F4 A4 C5 D5 E5 A5
        6
    },
    {
        "Cmaj7",
        {36, 36, 43, 40},           // C1 C1 G1 E1
        {48, 52, 55, 59},           // C3 E3 G3 B3
        {64, 67, 71, 72, 74, 76},   // E4 G4 B4 C5 D5 E5
        6
    },
    {
        "G7",
        {43, 43, 50, 47},           // G1 G1 D2 B1
        {55, 59, 62, 65},           // G3 B3 D4 F4
        {67, 71, 74, 77, 79, 81},   // G4 B4 D5 F5 G5 A5
        6
    }
};

// Progression patterns — same as web version
const int HarmonySystem::PROGRESSIONS[4][4] = {
    {0, 0, 2, 2},   // Am7 Am7 Cmaj7 Cmaj7
    {0, 1, 2, 3},   // Am7 Fmaj7 Cmaj7 G7
    {0, 0, 1, 3},   // Am7 Am7 Fmaj7 G7
    {0, 2, 1, 2},   // Am7 Cmaj7 Fmaj7 Cmaj7
};

HarmonySystem::HarmonySystem()
    : progressionIdx(0), progressionStep(0) {}

void HarmonySystem::reset() {
    progressionIdx = 0;
    progressionStep = 0;
}

void HarmonySystem::advanceChord() {
    progressionStep = (progressionStep + 1) % 4;
}

const Chord& HarmonySystem::getCurrentChord() const {
    int chordIdx = PROGRESSIONS[progressionIdx][progressionStep % 4];
    return CHORDS[chordIdx];
}

const char* HarmonySystem::getChordName() const {
    return getCurrentChord().name;
}

void HarmonySystem::setProgression(int idx) {
    if (idx >= 0 && idx < 4)
        progressionIdx = idx;
}

float HarmonySystem::midiToHz(int midi) {
    return 440.0f * powf(2.0f, (midi - 69) / 12.0f);
}
