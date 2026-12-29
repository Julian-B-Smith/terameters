# Terameters

Small visualizer plugins for audio. They're built from one shared host, and each meter is a single file that follows a small contract.

![preview](docs/preview.png)

**Ships with:** Oscilloscope · Spectrum · Waveform (band-tinted) · Loudness (BS.1770 M/S/I LUFS + peak) · Stereometer (goniometer + correlation) · Spectrogram

**Builds:**
- `Terameters`: the suite. One plugin where toolbar toggles choose which meters to tile.
- `TM Scope`, `TM Spectrum`, …: one plugin per meter, listed in `plugins.cmake`.

All of them pass audio through untouched. Double-click a meter to reset it.

## Build (macOS)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release     # fetches JUCE 8.0.9 (add -G Ninja if you have it)
cmake --build build -j8
```

VST3 and AU builds are copied to `~/Library/Audio/Plug-Ins/` automatically.

Useful flags:
- `-DTERAMETERS_SUITE_ONLY=ON` builds only the suite. Each plugin target recompiles JUCE, so this is much faster while you iterate.
- `-DTERAMETERS_JUCE_PATH=/path/to/JUCE` uses a local JUCE checkout instead of fetching one.
- `-DTERAMETERS_STANDALONE=ON` also builds standalone apps.
- `-DTERAMETERS_PREVIEW=ON` builds `TerametersPreview`, which renders every meter to PNG from a test signal without a DAW: `./build/TerametersPreview_artefacts/Release/TerametersPreview out/ 4`

## The contract

The whole contract is in `core/MeterContract.h`:

```cpp
class MyMeter : public tera::Meter {
    void prepare (double sampleRate) override;                     // optional
    void consume (const tera::AudioView& audio) override;          // new stereo samples since last tick
    void paint   (juce::Graphics&, juce::Rectangle<float>) override;
    void reset() override;                                         // optional, double-click
};
TERA_REGISTER_METER (MyMeter, "my-id", "My Meter", 360, 220)       // id, name, default size
```

The guarantee: every method runs on the UI thread. The audio thread only writes into a lock-free tap (`core/AudioTap.h`). The host drains the tap at 60 Hz and hands each meter every new sample, so a meter can allocate, keep state and skip locks.

`core/DspHelpers.h` has optional building blocks: `HistoryBuffer`, `SpectrumAnalyser` (windowed FFT plus per-pixel bin sampling), log-frequency helpers and `mid`/`side`. `core/Theme.h` controls all colors and fonts.

## Add a meter

```sh
tools/new-meter.sh peak-history "Peak History"
```

This creates `meters/peak-history.cpp` from the template, and the suite picks it up automatically. It also appends a standalone plugin line to `plugins.cmake` (pass `--no-plugin` to skip that). Then build.

## Known limits

- Meters live in the editor, so state like integrated LUFS resets when the plugin window closes.
- The peak readout is sample peak, not true peak.
- Not yet tested in a DAW or through AU validation (`auval`). The code compiles warning-free on Linux/VST3, and every meter's rendering was checked with the preview tool.

## License

Copyright (C) 2026 Julian Smith. Licensed under the GNU Affero General Public License, version 3 only (`AGPL-3.0-only`). See [LICENSE](LICENSE).

The build fetches [JUCE](https://juce.com), which is dual-licensed under AGPLv3 and a commercial license. Terameters uses it under AGPLv3.
