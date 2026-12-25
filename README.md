# Riff Fattenator

**Riff Fattenator** by **Relyea** is a stereo guitar riff and chug stompbox pedalboard. It is built to turn a single guitar riff or a sliced guitar track into a tight, mix-ready wall of sound.

Formats: VST3, AU, and Standalone. macOS builds are universal (`arm64;x86_64`).

- Product: `Riff Fattenator`
- Vendor: `Relyea`
- Manufacturer code: `Rely`
- Plugin code: `RfFt`
- Bundle ID: `com.relyea.rifffattenator`

## Signal chain

Left to right, every pedal has a footswitch, status LED, and click-free bypass:

1. **Input** — stereo VU and trim (`-24 dB` to `+12 dB`)
2. **Chug Gate** — fast-attack gate with Threshold, Tight, and Range
3. **Tight Boost** — pre-dirt high-pass tightening, upper-mid Bite, Drive, Level
4. **Sub / Octave** — parallel Sub -1 and Oct +1 fattener
5. **Heavy Dirt** — Tight Chug, Chainsaw, Rodent Crunch, Doom Fuzz (4× oversampled)
6. **Stereo Doubler** — Spread, Detune, Tilt, Width, Mono Low
7. **Cab Sim** — 4x12 Modern, 4x12 Vintage, 4x12 Doom, 2x12 Industrial, plus clean Bypass
8. **Sculpt EQ + Limiter + Output** — 7-band graphic EQ, ceiling limiter with GR readout, stereo output VU and trim

The nonlinear dirt stages run at 4× oversampling. A global **Mix** knob blends the processed board with the dry input.

## Presets

Factory presets are grouped as Modern Chug, Thrash & Metal, Doom & Stoner, Industrial & Chainsaw, and Riffinator Fatteners.

User presets save as `.rfpreset` files in:

`~/Library/Application Support/Relyea/Riff Fattenator/Presets/`

(`juce::File::userApplicationDataDirectory` on each platform.)

## Build (Linux)

```bash
sudo apt-get install -y ninja-build libasound2-dev libjack-jackd2-dev libcurl4-openssl-dev \
  libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev \
  libxinerama-dev libxrandr-dev libxrender-dev libwebkit2gtk-4.1-dev libglu1-mesa-dev mesa-common-dev

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Validate the VST3:

```bash
pluginval --strictness-level 5 --validate-in-process "build/RiffFattenator_artefacts/Release/VST3/Riff Fattenator.vst3"
```

## Build (macOS)

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --parallel
```

GitHub Actions workflow `.github/workflows/macos.yml` builds universal VST3, AU, and Standalone, runs tests and pluginval, and signs/notarizes when Apple secrets are present.
