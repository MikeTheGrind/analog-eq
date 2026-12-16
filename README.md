# MIKETHEGRIND AUDIO — ANALOG EQ

A cross-platform stereo equalizer plug-in built with JUCE 8 and C++17.

## Targets
- Windows: VST3
- macOS: VST3 and Audio Unit (AU)

## Current features
- Seven-band EQ with a logarithmic response graph and draggable frequency/gain nodes.
- Live FFT spectrum display for the input signal and the signal after EQ.
- Analog Character stage with Drive, Saturation, output level, parameter smoothing, and 2x oversampling for the nonlinear stage.
- 51 factory profiles, including metal/rock rhythm and lead guitars, 7/8/9-string and drop-tuned guitars, classic tube-amp-inspired voicings, modern high-gain tones, bass, drums, vocals, and mix-bus starting points. Each profile includes a short usage description.
- Instrument setup menu for electric guitar or bass, dynamic string-count choices, and 30 stored tuning options with note names and lowest-string frequency summaries. Guitar choices cover 6–9 strings; bass choices cover 4–9 strings.
- Instrument, string-count, and tuning selections are stored as plug-in parameters and therefore travel with DAW projects and user preset XML files.
- User presets can be saved to and loaded from XML files through asynchronous file dialogs.
- Plug-in parameters and host state are serialized through the JUCE AudioProcessorValueTreeState.

## Build locally
Requirements: CMake 3.22+, a C and C++17 toolchain, and JUCE 8.

The automated workflow checks out JUCE into the build workspace. For a local build, clone JUCE into this repository as `JUCE/`, or install JUCE and provide `JUCE_DIR`.

```bash
cmake -S . -B build -DJUCE_DIR=/path/to/JUCE
cmake --build build --config Release
```

## Continuous integration
GitHub Actions builds Windows VST3 and macOS VST3/AU. Successful builds are uploaded as downloadable workflow artifacts.

## Project status
This is an active development build, not a release-ready commercial plug-in. The current DSP/editor features still require successful cross-platform CI, listening tests in target DAWs, preset round-trip testing, and further real-time audio-thread safety review before release.
