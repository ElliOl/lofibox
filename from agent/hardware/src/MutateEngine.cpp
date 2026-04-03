#include "MutateEngine.h"
#include <string.h>

const TrackParams MutateEngine::DEFAULT_BEAT    = {0.4f, 0.5f};
const TrackParams MutateEngine::DEFAULT_BASS    = {0.5f, 0.5f};
const TrackParams MutateEngine::DEFAULT_PAD     = {0.3f, 0.4f};
const TrackParams MutateEngine::DEFAULT_MELODY  = {0.5f, 0.5f};
const TrackParams MutateEngine::DEFAULT_VINYL   = {0.4f, 0.2f};

MutateEngine::MutateEngine()
    : seq(nullptr), soundGen(nullptr), harmony(nullptr),
      rate(0.2f), trackContext(TrackContext::NONE),
      lastMutateMs(0), lastSettleMs(0), settling(false), rngState(12345) {}

void MutateEngine::Init(Sequencer* s, SoundGen* sg, HarmonySystem* h) {
    seq = s; soundGen = sg; harmony = h;
}

void MutateEngine::setRate(float r) {
    bool wasLow = rate < 0.15f;
    rate = r;
    if (r < 0.15f && !wasLow) startSettle();
    if (r >= 0.15f) settling = false;
}

void MutateEngine::setTrackContext(TrackContext ctx) { trackContext = ctx; }

float MutateEngine::rng() {
    rngState += 0x6D2B79F5u;
    uint32_t t = (rngState ^ (rngState >> 15)) * (1u | rngState);
    t = (t + ((t ^ (t >> 7)) * (61u | t))) ^ t;
    return (float)((t ^ (t >> 14)) >> 1) / (float)0x7FFFFFFF;
}

void MutateEngine::Tick(uint32_t now) {
    if (!seq || !seq->isPlaying()) return;

    if (rate < 0.15f) {
        if (now - lastSettleMs >= 2000) {
            lastSettleMs = now;
            settleStep();
        }
        return;
    }

    uint32_t interval = (uint32_t)(7000.f - rate * 5500.f);
    if (now - lastMutateMs < interval) return;
    lastMutateMs = now;

    float strength = rate;

    if (rate > 0.55f && rng() < rate * 0.35f && harmony)
        harmony->setProgression((int)(rng() * 4) % 4);

    switch (trackContext) {
        case TrackContext::BEAT:
            mutateKick(strength); mutateSnare(strength); mutateHats(strength); break;
        case TrackContext::BASS:   mutateBass(strength);   break;
        case TrackContext::PAD:    mutatePad(strength);    break;
        case TrackContext::MELODY: mutateMelody(strength); break;
        case TrackContext::VINYL:  mutateVinyl(strength);  break;
        default: {
            float s = strength * 0.45f;
            if (rng() < 0.5f) { mutateKick(s); mutateHats(s); }
            if (rng() < 0.5f) mutateBass(s);
            if (rng() < 0.4f) mutatePad(s);
            if (rng() < 0.4f) mutateMelody(s);
            break;
        }
    }
}

void MutateEngine::startSettle() { settling = true; lastSettleMs = 0; }

void MutateEngine::settleStep() {
    LivePatterns& live  = seq->getLivePatterns();
    LivePatterns& canon = seq->getCanonPatterns();
    if (!settlePattern(live.kick,   canon.kick,   16)) {}
    if (!settlePattern(live.snare,  canon.snare,  16)) {}
    if (!settlePattern(live.hat,    canon.hat,    16)) {}
    if (!settlePattern(live.bass,   canon.bass,   16)) {}
          settlePattern(live.melody, canon.melody, 16);
}

bool MutateEngine::settlePattern(int* live, const int* canon, int len) {
    int diffs[16]; int count = 0;
    for (int i = 0; i < len; i++) if (live[i] != canon[i]) diffs[count++] = i;
    if (count == 0) return false;
    int fix = diffs[(int)(rng() * count) % count];
    live[fix] = canon[fix];
    return true;
}

void MutateEngine::mutateKick(float strength) {
    LivePatterns& p = seq->getLivePatterns();
    float r = rng();
    if (r < 0.25f) {
        int g[] = {2,3,6,7,10,11,14,15};
        p.kick[g[(int)(rng()*8)%8]] = 1;
    } else if (r < 0.45f) {
        for (int i = 15; i > 0; i--)
            if (i != 8 && p.kick[i] && rng() < 0.5f) { p.kick[i] = 0; break; }
    } else if (r < 0.65f && strength > 0.5f) {
        p.kick[14] = p.kick[15] = 1;
    } else if (r < 0.8f) {
        p.kick[8] = 0;
        int alt[] = {7,9,10};
        p.kick[alt[(int)(rng()*3)%3]] = 1;
    } else {
        p.kick[8] = 1;
        p.kick[7] = p.kick[9] = p.kick[10] = 0;
    }
}

void MutateEngine::mutateSnare(float strength) {
    LivePatterns& p = seq->getLivePatterns();
    float r = rng();
    if (r < 0.3f) {
        int g[] = {2,6,9,13,14};
        p.snare[g[(int)(rng()*5)%5]] = 1;
    } else if (r < 0.5f) {
        int g[] = {2,6,9,13,14};
        for (int i = 0; i < 5; i++)
            if (p.snare[g[i]] && rng() < 0.4f) { p.snare[g[i]] = 0; break; }
    } else if (r < 0.7f && strength > 0.4f) {
        if (p.snare[4]) { p.snare[4] = 0; p.snare[3] = 1; }
        else            { p.snare[3] = 0; p.snare[4] = 1; }
    } else if (r < 0.85f && strength > 0.6f) {
        p.snare[13] = p.snare[14] = p.snare[15] = 1;
    } else {
        p.snare[13] = p.snare[14] = p.snare[15] = 0;
    }
}

void MutateEngine::mutateHats(float strength) {
    LivePatterns& p = seq->getLivePatterns();
    float r = rng();
    if (r < 0.3f) {
        for (int i = 1; i < 16; i++)
            if (!p.hat[i] && rng() < 0.25f) { p.hat[i] = 1; break; }
    } else if (r < 0.5f) {
        int count = 0;
        for (int i = 0; i < 16; i++) if (p.hat[i]) count++;
        if (count > 4)
            for (int i = 1; i < 16; i++)
                if (p.hat[i] && rng() < 0.3f) { p.hat[i] = 0; break; }
    } else if (r < 0.65f && strength > 0.4f) {
        p.hat[12] = p.hat[13] = p.hat[14] = p.hat[15] = 1;
    } else if (r < 0.75f && strength > 0.5f) {
        for (int i = 0; i < 16; i++) p.hat[i] = (i % 4 == 0) ? 1 : 0;
    } else if (r < 0.85f) {
        int swing8[] = {0,3,4,7,8,11,12,15};
        for (int i = 0; i < 16; i++) p.hat[i] = 0;
        for (int i = 0; i < 8; i++) p.hat[swing8[i]] = 1;
    } else {
        for (int i = 0; i < 16; i++) p.hat[i] = (i % 2 == 0) ? 1 : 0;
    }
    if (rng() < strength * 0.4f) {
        for (int i = 0; i < 16; i++) p.openHat[i] = 0;
        int ohPos[] = {6,7,14,15};
        p.openHat[ohPos[(int)(rng()*4)%4]] = 1;
    }
}

void MutateEngine::mutateBass(float strength) {
    LivePatterns& p = seq->getLivePatterns();
    int slots[] = {2,4,6,8,10,12,14};
    float r = rng();
    if (r < 0.25f) {
        // Add a note at an empty slot
        for (int i = 0; i < 7; i++) {
            if (p.bass[slots[i]] < 0 && rng() < 0.4f) {
                p.bass[slots[i]] = (int)(rng() * 4); break;
            }
        }
    } else if (r < 0.45f) {
        // Remove a non-root note
        for (int i = 6; i >= 0; i--)
            if (p.bass[slots[i]] >= 0 && rng() < 0.4f) { p.bass[slots[i]] = -1; break; }
    } else if (r < 0.65f) {
        // Change a note value
        for (int i = 0; i < 7; i++) {
            if (p.bass[slots[i]] >= 0 && rng() < 0.3f) {
                p.bass[slots[i]] = (int)(rng() * 4); break;
            }
        }
    } else if (r < 0.8f && strength > 0.5f && p.bass[8] >= 0) {
        p.bass[7] = p.bass[8]; p.bass[8] = -1;
    } else {
        // Walking pattern
        for (int i = 0; i < 7; i++)
            p.bass[slots[i]] = i % 4;
    }
}

void MutateEngine::mutatePad(float strength) {
    // Pad has no step pattern — just advance chord at high strength
    if (strength > 0.6f && rng() < strength * 0.3f && harmony)
        harmony->advanceChord();
}

void MutateEngine::mutateMelody(float strength) {
    LivePatterns& p = seq->getLivePatterns();
    int slots[] = {0,2,4,6,8,10,12,14};
    float r = rng();
    if (r < 0.25f) {
        for (int i = 0; i < 8; i++)
            if (p.melody[slots[i]] < 0 && rng() < 0.4f) {
                p.melody[slots[i]] = (int)(rng() * 5); break;
            }
    } else if (r < 0.45f) {
        for (int i = 7; i >= 1; i--)
            if (p.melody[slots[i]] >= 0 && rng() < 0.4f) { p.melody[slots[i]] = -1; break; }
    } else if (r < 0.6f) {
        for (int i = 0; i < 8; i++)
            if (p.melody[slots[i]] >= 0 && rng() < 0.3f) {
                p.melody[slots[i]] = (int)(rng() * 5); break;
            }
    } else if (r < 0.75f) {
        // Shift a note ±2 steps
        for (int i = 1; i < 7; i++) {
            if (p.melody[slots[i]] >= 0 && rng() < 0.3f) {
                int note = p.melody[slots[i]];
                int dest = (rng() < 0.5f) ? slots[i]-2 : slots[i]+2;
                if (dest >= 0 && dest < 16 && p.melody[dest] < 0) {
                    p.melody[slots[i]] = -1;
                    p.melody[dest] = note;
                }
                break;
            }
        }
    } else {
        // Sparse reset
        for (int i = 0; i < 16; i++) p.melody[i] = -1;
        p.melody[0] = 0;
        if (rng() < 0.6f) p.melody[8] = (int)(rng() * 4) + 1;
    }
}

void MutateEngine::mutateVinyl(float strength) {
    if (!soundGen) return;
    TrackParams vp;
    vp.A = 0.2f + rng() * 0.6f * strength;
    vp.B = rng() * strength;
    soundGen->setTrackParams("texture", vp);
}
