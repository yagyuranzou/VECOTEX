# VECOTƎX Architecture Notes

## Product premise

VECOTƎX treats audio as a signal structure that can be spatially rearranged, temporally reorganized and dynamically deformed. BOX means an independent processing domain with its own state and controls.

## Three BOXes

### SPACEBOX — spatial domain

Controls: Position, Width, Depth, Motion, Density.

Current implementation: mid/side redistribution, variable short reflection delay, stereo position gain and low-rate motion modulation. It is intentionally not marketed as convolution reverb or binaural/ambisonic spatialization.

### TIMEBOX — temporal domain

Controls: Form, Mutation, Density, Movement, Coupling, Feedback, Chaos.

Current implementation: Timebox >01 engine. It combines a short interpolated delay, sample-and-hold layer, nonlinear waveshaping, cross-channel coupling, bounded feedback and deterministic stochastic drift.

### FORCEBOX — dynamic / nonlinear domain

Controls: Pressure, Tension, Impact, Resistance, Instability.

Current implementation: drive-dependent saturation, transient differential emphasis, resistance blend and bounded modulation of output behavior.

## Signal flow

Input → TIMEBOX → SPACEBOX → FORCEBOX → Master Mix / Output

This initial serial signal path is the first stable implementation. The product architecture is designed to evolve toward cross-box modulation and selectable routing after the three individual engines are validated.

## Parameter and state model

All user-facing parameters are registered in JUCE AudioProcessorValueTreeState. This provides host automation and serialized session state. Parameters are normalized to 0–1 except Master Output, which uses -24 to +6 dB.

## Naming

Display name: `VECOTƎX`  
Source/project identifier: `VECOTEX`  
Plugin formats: VST3 / AU / Standalone
