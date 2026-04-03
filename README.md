# LO-BOX mk1

A lo-fi hardware beatbox / mutator synth. Plays a procedurally generated groove (beat, bass, pad, melody, vinyl texture) that slowly evolves over time via a mutate engine. Designed to set and forget — press play and let it drift.

## Concept

- 4-chord lo-fi harmony system (Am7 → Fmaj7 → Cmaj7 → G7)
- Seeded procedural pattern generation — seed knob scrubs through 1000 variations
- Per-track mutation: beat patterns evolve, basslines develop, melody shifts
- Mutate-down settle system — patterns gradually return toward their seed canon
- Track selector slider routes two parameter knobs to whichever track is selected (PO-style)
- Wow/flutter delay LFO, bitcrusher, convolution reverb
- Play/stop mode: stopped = live sound generator (drone + filter)

## Hardware target

**MCU**: Daisy Seed (STM32H7, built-in 24-bit audio codec, runs libDaisy + DaisySP)  
**Analog filter**: Optional external Sallen-Key or MS20-clone lowpass after DAC out  
**Controls**:
- 2 large rotary pots — Filter Cutoff, Filter Resonance
- 3 small rotary pots — Swing, Param A (context), Param B (context)  
- 1 rotary pot — Seed (0–999)
- 1 horizontal slider — Track selector (6 positions: none / beat / bass / pad / melody / vinyl)
- 2 vertical sliders — Crush (bitdepth), Mutate amount
- 1 rotary (rear panel) — Tempo
- 5 momentary buttons + LEDs — Part on/off (beat, bass, pad, melody, vinyl)
- 1 toggle button — Play / Stop
- 1 rotary pot — Wow/Flutter depth
- Power switch + 1/8" stereo output

---

## Repo Structure

```
lofi-box/
├── README.md               ← this file
├── web/                    ← browser reference implementation
│   └── index.html          ← self-contained Web Audio API version
└── hardware/               ← Daisy Seed C++ firmware
    ├── Makefile
    ├── include/
    │   ├── Sequencer.h
    │   ├── MutateEngine.h
    │   ├── SoundGen.h
    │   ├── HarmonySystem.h
    │   └── Controls.h
    └── src/
        ├── main.cpp
        ├── Sequencer.cpp
        ├── MutateEngine.cpp
        ├── SoundGen.cpp
        ├── HarmonySystem.cpp
        └── Controls.cpp
```

---

## Agent Setup Instructions

The following instructions are for an agent (Claude, Cursor, etc.) setting up this repository from scratch.

### 1. Create the GitHub repo

```bash
gh repo create lofi-box --private --description "LO-BOX mk1 — lo-fi hardware beatbox synth"
cd lofi-box
git init
```

Copy in the contents of this folder, then:

```bash
git add .
git commit -m "init: project structure, web reference, hardware stubs"
git push -u origin main
```

### 2. Web reference (`/web`)

The web version is a single self-contained HTML file using the Web Audio API. No build step, no dependencies. Open `web/index.html` directly in any modern browser.

To serve it locally:
```bash
cd web && python3 -m http.server 8080
```

The web version is the **source of truth for sound design and behaviour**. All DSP decisions (filter curves, envelope shapes, chord voicings, mutate logic) are prototyped here first and then ported to C++.

### 3. Hardware firmware (`/hardware`)

Target: **Daisy Seed** running libDaisy + DaisySP.

#### Prerequisites

```bash
# Install ARM toolchain
brew install --cask gcc-arm-embedded   # macOS
# or: apt install gcc-arm-none-eabi    # Linux

# Clone libDaisy into the hardware folder
cd hardware
git submodule add https://github.com/electro-smith/libDaisy.git libDaisy
git submodule add https://github.com/electro-smith/DaisySP.git DaisySP

# Build libDaisy
cd libDaisy && make
cd ../DaisySP && make
```

#### Build and flash

```bash
cd hardware
make
make program-dfu   # flash via USB DFU bootloader
```

#### Architecture notes for the agent implementing the firmware

The firmware should mirror the web version's architecture as closely as possible:

**`HarmonySystem`** — stores the 4 CHORDS and PROGRESSIONS arrays. Provides `getCurrentChord()` returning bass notes, pad voicing, and melody pool for the current progression step. Advances every 2 bars.

**`Sequencer`** — 16-step scheduler driven by a timer interrupt at `(60/bpm/4)` seconds per step. Reads live pattern arrays for kick/snare/hat/bass/melody. Calls into SoundGen to schedule voices. Handles swing by offsetting odd steps.

**`SoundGen`** — DSP voice pool. Each voice is a short-lived synthesis object (oscillator + envelope + filter). Implement:
- `playKick(float kickDecay)` — sine with pitch envelope, sub layer, soft clip
- `playSnare()` — noise burst + tonal body
- `playHat(float hatCharacter, bool open)` — bandpass noise morphing shaker→hat, ring oscs
- `playBass(int noteIdx, float tone, float noteLen)` — sawtooth + lowpass
- `playPad(int* voicing, float detune, float attack)` — detuned triangle pair per note
- `playMelody(int noteIdx, float noteLen)` — triangle, chord-pool aware
- Tape hiss: persistent noise buffer with LFO on gain

**`MutateEngine`** — mirrors the JS mutate functions. Fires on a timer scaled by the mutate pot. Has separate mutators for beat/bass/pad/melody/vinyl. Settle system walks patterns back toward canon at low mutate rates.

**`Controls`** — ADC polling for all pots and sliders. Debounce for buttons. Maps raw 12-bit ADC values to normalised 0–1 params. Track selector slider snaps to 6 positions. Seed knob maps 0–4095 ADC → 0–999 seed.

**Audio chain**: `SoundGen` → lowpass filter (biquad) → wow/flutter delay → bitcrusher → reverb send/return → master gain → codec out.

Use DaisySP's `Oscillator`, `AdEnv`, `Svf` (state variable filter) and `ReverbSc` where possible. Implement the bitcrusher and wow delay as custom DSP in the audio callback.

**Pin mapping** (suggested, adjust to PCB layout):
| Control | Daisy Pin |
|---|---|
| Filter Cutoff | ADC0 |
| Filter Res | ADC1 |
| Param A knob | ADC2 |
| Param B knob | ADC3 |
| Seed knob | ADC4 |
| Swing knob | ADC5 |
| Crush slider | ADC6 |
| Mutate slider | ADC7 |
| Tempo (rear) | ADC8 |
| Wow knob | ADC9 |
| Track selector | ADC10 |
| Play/Stop button | D0 |
| Part buttons (5x) | D1–D5 |
| Part LEDs (5x) | D6–D10 |

---

## Sound Design Reference

All target sounds are implemented in `web/index.html`. Key parameters to match in hardware:

| Sound | Key character |
|---|---|
| Kick | Sine pitch envelope 180→50Hz, 200ms–1.3s decay, soft clip at high decay |
| Hat | Bandpass noise 3.2kHz→10kHz morph, ring oscs at 5.9/7.4/9.2/11.8/16.2kHz |
| Bass | Sawtooth, per-chord lowpass 300–1500Hz, staccato to sustained |
| Pad | Detuned triangle pair, 4-note chord voicings, slow attack option |
| Melody | Triangle, chord-pool weighted selection, sparse |
| Filter | 2-pole lowpass, cutoff 200–8000Hz, res 0–18 |
| Reverb | ~2.2s room, 35% wet default |
| Wow | Delay modulated at 0.6Hz (wow) + 4.5Hz (flutter), max 4ms swing |
| Bitcrush | 8–16 bit depth + 1–4× sample rate reduction |
