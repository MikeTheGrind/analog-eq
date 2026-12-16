# MIKETHEGRIND AUDIO — ANALOG EQ

A cross-platform stereo equalizer plug-in built with JUCE and C++.

## Targets
- Windows: VST3
- macOS: VST3 and Audio Unit (AU)

## Build locally
Requirements: CMake 3.22+, C++17 toolchain, and JUCE 8.

The automated workflow checks out JUCE into the build workspace. For a local build, clone JUCE into this repository as `JUCE/`, or install JUCE and provide `JUCE_DIR`.

```bash
cmake -S . -B build -DJUCE_DIR=/path/to/JUCE
cmake --build build --config Release
```

## Continuous integration
GitHub Actions builds Windows VST3 and macOS VST3/AU. Successful builds are uploaded as downloadable workflow artifacts.

## Project status
Initial development scaffold. The current DSP and editor are a foundation, not a release-ready commercial plug-in. Parameter smoothing, analyzer, preset management, UI refinement, validation in target DAWs, and release signing remain future work.
