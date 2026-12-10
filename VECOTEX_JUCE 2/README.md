# VECOTƎX — Three-Box Signal Morphology System

**VT-001 / JUCE Plugin Project**  
SPACEBOX · TIMEBOX · FORCEBOX

VECOTƎX is an audio effect built around three parallel signal domains rather than a conventional collection of named effects. The plugin project includes a JUCE audio processor, host-automatable parameters, state save/restore, a three-tab interface, VST3/AU/Standalone build targets, and the original offline WAV processor.

## What is included

- `SPACEBOX`: stereo position, width, depth, motion and density. The current implementation uses variable short reflections, stereo mid/side redistribution and position-dependent gain.
- `TIMEBOX`: the original Timebox >01 C++ DSP core, with form, mutation, density, movement, coupling, feedback and chaos controls.
- `FORCEBOX`: pressure, tension, impact, resistance and instability shaping.
- Master mix and output trim.
- JUCE `AudioProcessorValueTreeState` parameters for host automation and project/session recall.
- Custom three-tab plugin editor.
- VST3, AU and Standalone formats declared in CMake.
- `vecotex_wav`: offline WAV processing utility retained from Timebox >01.

## Requirements

- macOS 10.15 or later (the CMake project sets this deployment target on Apple platforms).
- Xcode Command Line Tools / Xcode.
- CMake 3.22 or later.
- Git.
- Internet access for the first CMake configure, because JUCE 8.0.6 is fetched from the official JUCE GitHub repository. Subsequent builds can use the cached JUCE source. If you already have a JUCE source checkout, pass `-DJUCE_SOURCE_DIR=/path/to/JUCE` to build without downloading it.

Windows and Linux can also be used with a suitable C++ toolchain, CMake and JUCE dependencies. The AU format is macOS-only.

## Open and build on macOS

1. Unzip the project.
2. Double-click `BuildSupport/configure_macos.command` to generate and open the Xcode project, or open Terminal in the `VECOTEX_JUCE` folder.
3. To build all formats, double-click `BuildSupport/build_macos.command`, or run:

```bash
cmake -S . -B build -G Xcode -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target VECOTEX_VST3 VECOTEX_AU VECOTEX_Standalone
```

Or open the folder in CLion / Visual Studio Code with the CMake extension and configure `CMakeLists.txt`.

For a standard Makefiles build instead of Xcode:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The first configure downloads JUCE 8.0.6. If the download fails, check GitHub access and retry the configure command.

## Build only one format

```bash
cmake --build build --config Release --target VECOTEX_VST3
cmake --build build --config Release --target VECOTEX_AU
cmake --build build --config Release --target VECOTEX_Standalone
```

## Install / locate the plugin

CMake does not automatically copy the plugin into system plugin folders. After building, locate the `.vst3` or `.component` bundle under the build tree and copy it to the appropriate user plugin folder if desired:

- VST3: `~/Library/Audio/Plug-Ins/VST3/`
- AU: `~/Library/Audio/Plug-Ins/Components/`

Then rescan plugins in your DAW. The Standalone target can be launched directly from the build products.

## Offline WAV processor

The CLI tool is built by default:

```bash
./build/vecotex_wav input.wav output.wav
```

Optional values, each from `0.0` to `1.0`:

```text
form mutation density movement coupling feedback chaos mix output
```

Example:

```bash
./build/vecotex_wav input.wav output.wav 0.55 0.72 0.38 0.31 0.64 0.16 0.22 0.78 0.72
```

## Project structure

```text
VECOTEX_JUCE/
├── CMakeLists.txt
├── CMakePresets.json
├── BuildSupport/
│   ├── configure_macos.command
│   └── build_macos.command
├── README.md
├── ARCHITECTURE.md
├── CHANGELOG.md
├── LICENSE.txt
├── Source/
│   ├── PluginProcessor.h/.cpp
│   ├── PluginEditor.h/.cpp
│   ├── vecotex_dsp.h/.cpp
│   └── vecotex_wav.cpp
└── tests/
    └── smoke_test.sh
```

## Important development status

This is a complete first JUCE project source package, but this delivery environment has no JUCE SDK checkout and cannot reach GitHub. Therefore the JUCE plugin targets could not be compiled or tested here. The C++ Timebox DSP core and the retained WAV tool were compiled and smoke-tested in the previous Timebox >01 environment. A successful first build on your Mac requires CMake to fetch JUCE 8.0.6.

The three-box architecture and parameter system are implemented. The DSP algorithms are an initial functional interpretation, not yet a finished high-end production processor: SPACEBOX currently uses short reflection delay and stereo redistribution rather than convolution/3D spatialization; TIMEBOX retains its Timebox >01 time-domain engine rather than a full FFT/granular engine; FORCEBOX uses nonlinear shaping and dynamic interaction rather than a physical-model solver. These are intentional first implementation boundaries and are documented so the project does not claim features it does not yet contain.

Always begin auditioning with low monitor volume. FORCEBOX and feedback-related settings can create strong level and transient changes.

## Cloud build with GitHub Actions

This repository includes `.github/workflows/macos-build.yml`. After the project is pushed to a GitHub repository, the workflow can build universal macOS (Apple Silicon + Intel) AU, VST3 and Standalone bundles on a GitHub-hosted macOS runner.

To run it manually, open the repository on GitHub, select **Actions**, choose **VECOTƎX macOS Build**, then select **Run workflow**. When the run finishes, open that run and download the `VECOTEX-macOS-Universal` artifact. The artifact contains ZIP files for the bundles that were successfully produced.

The workflow is a build configuration, not a guarantee that the current source compiles. The first cloud run is the compile test; inspect its logs if it fails. GitHub-hosted runner availability and usage limits depend on the GitHub account and repository settings.
