#pragma once
#include <stdint.h>

// Chord voicing — mirrors web version's CHORDS array
struct Chord {
    const char* name;
    int bassNotes[4];   // MIDI note numbers, bass octave
    int padVoicing[4];  // MIDI note numbers, mid octave
    int melodyPool[6];  // MIDI note numbers, upper octave
    int melodyPoolSize;
};

// 4-chord lo-fi progression system
// Am7 → Fmaj7 → Cmaj7 → G7
class HarmonySystem {
public:
    HarmonySystem();

    // Call every 2 bars to advance the chord
    void advanceChord();

    // Reset to start of progression
    void reset();

    // Get current chord
    const Chord& getCurrentChord() const;

    // Get chord name string for display
    const char* getChordName() const;

    // Select a progression pattern (0-3)
    void setProgression(int idx);

    // Returns Hz for a given MIDI note number
    static float midiToHz(int midi);

private:
    static const Chord CHORDS[4];
    static const int PROGRESSIONS[4][4];

    int progressionIdx;     // which of the 4 progressions we're on
    int progressionStep;    // position within the current progression (0-3)
};
