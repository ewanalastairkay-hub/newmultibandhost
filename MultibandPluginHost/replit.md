# Multiband Plugin Host

A JUCE-based multiband audio plugin host that allows you to load third-party plugins into frequency-specific bands.

## Overview

This project implements a 4-band multiband plugin host with the following features:
- Split audio into 4 adjustable frequency bands (0Hz-20kHz)
- Load VST3 plugins into each band's plugin slot
- Each band only processes audio in its frequency range
- Adjustable crossover frequencies with visual display
- Per-band gain control (drag vertically on bands)
- Overlap mode for smooth band transitions

## Project Structure

```
/
├── Source/
│   ├── PluginProcessor.h/cpp    - Main audio processor with APVTS
│   ├── PluginEditor.h/cpp       - UI with frequency display and band controls
│   ├── MultibandCrossover.h/cpp - Linkwitz-Riley filter crossover system
│   ├── PluginHostManager.h/cpp  - Plugin scanning and hosting
│   └── BandComponent.h/cpp      - Individual band UI component
├── JUCE/                        - JUCE framework (cloned from GitHub)
├── CMakeLists.txt               - CMake configuration
├── build.sh                     - Build script with X11 include paths
└── build/                       - Build output directory
```

## Building

Run the build script:
```bash
bash build.sh clean  # Clean rebuild
bash build.sh        # Incremental build
```

Output binaries are in:
- `build/MultibandPluginHost_artefacts/Release/Standalone/` - Standalone application
- `build/MultibandPluginHost_artefacts/Release/VST3/` - VST3 plugin

## Architecture

### Audio Processing Flow
1. Input audio is copied to 4 band buffers
2. MultibandCrossover applies Linkwitz-Riley filters to split frequency ranges
3. Each band applies its gain adjustment
4. PluginHostManager processes each band through its loaded plugin
5. Bands are summed back together for output

### Crossover Frequencies
- 3 crossover points divide the spectrum into 4 bands
- Default: 250Hz, 1000Hz, 4000Hz
- Draggable in the frequency display

### Plugin Hosting
- Scans for VST3 plugins in standard locations
- Plugins can be loaded into any band's slot
- Plugin state is saved/restored with the session

## Requirements

- JUCE 8
- C++17 compiler (Clang 14)
- X11 development libraries
- CMake 3.22+

## Recent Changes

- 2025-12-29: Fixed crossover processing logic
  - Rewrote MultibandCrossover::process() to use proper single-pass cascade
  - Each filter instance now processes audio exactly once per block
  - Fixed filter state issues that caused incorrect band isolation
  - Renamed getBandFrequency/setBandFrequency to getCrossoverFrequency/setCrossoverFrequency

- 2024-12-29: Initial implementation
  - Created multiband crossover system with 4 bands
  - Implemented plugin hosting for VST3 plugins
  - Built UI with draggable frequency bands and gain control
  - Added overlap mode toggle
  - Disabled LV2 format due to build issues on NixOS

## Cross-Platform Builds

This project includes a GitHub Actions workflow (`.github/workflows/build.yml`) that automatically builds the plugin for:
- **macOS** (VST3 + AU, Universal Binary for Intel & Apple Silicon)
- **Windows** (VST3)
- **Linux** (VST3)

To use it:
1. Push this project to a GitHub repository
2. Go to the "Actions" tab
3. Run the "Build Multiband Plugin Host" workflow
4. Download the built plugins from the workflow artifacts

## Notes

- The standalone app shows an ALSA warning about /dev/snd/seq - this is expected in cloud environments without MIDI hardware
- VST3 plugin works correctly when loaded in a DAW with proper audio hardware
- AU (Audio Unit) format is only built on macOS
