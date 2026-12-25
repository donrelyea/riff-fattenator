# Riff Fattenator

Riff Fattenator is a stereo guitar riff and chug stompbox pedalboard by Relyea. It is built to turn a single guitar riff or a sliced guitar track into a tight, mix-ready wall of sound.

Formats: VST3, AU, and Standalone. macOS builds are universal (`arm64` + `x86_64`).

## Signal chain

Left to right:

1. Input VU and Input Trim (`-24 dB` to `+12 dB`)
2. **CHUG GATE** — fast-attack noise gate with Threshold, Tight, and Range
3. **TIGHT BOOST** — pre-dirt tightening overdrive with Drive, Tight, Bite, and Level
4. **SUB / OCTAVE** — parallel sub-octave and octave-up fattener
5. **HEAVY DIRT** — Tight Chug, Chainsaw, Rodent Crunch, and Doom Fuzz voicings with parallel Blend
6. **STEREO DOUBLER** — micro-delay, detune, tilt, width, and mono-low crossover
7. **CAB SIM** — 4x12 Modern, 4x12 Vintage, 4x12 Doom, 2x12 Industrial, plus a clean Bypass footswitch
8. 7-band graphic EQ, limiter, Output VU, and Output Trim

Each pedal has a footswitch bypass and status LED. Nonlinear dirt stages run with 4x oversampling. A master Mix knob blends the processed board with the dry input.

## Presets

Factory presets are grouped as Modern Chug, Thrash & Metal, Doom & Stoner, Industrial & Chainsaw, and Riffinator Fatteners.

User presets save as `.rfpreset` files in:

- macOS: `~/Library/Application Support/Relyea/Riff Fattenator/Presets/`
- Other platforms: the user application-data folder under `Relyea/Riff Fattenator/Presets/`

Use SAVE / LOAD in the header, or step through factory and user presets with `<` and `>`.

## Build

Requirements: CMake 3.22+, Ninja, a C++20 compiler. JUCE 8 is fetched automatically.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build --output-on-failure
```

On macOS the configure step produces universal VST3, AU, and Standalone binaries.

## Identity

- Product: Riff Fattenator
- Vendor: Relyea
- Bundle ID: `com.relyea.rifffattenator`
