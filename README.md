# Fourier Deconstruct

Break a WAV signal into sine waves, edit them and rebuild a new signal.

![Screenshot of Fourier Deconstruct](Screenshot.png)

## Download

To just run the app (Windows), download the zip from **Releases**, extract it and run `FourierDeconstruct.exe`.

## Compile

You need Windows, Git, CLion and Visual Studio 2026 with the C++ workload.

1. Clone into a short path, such as `C:\dev`:

   ```
   git clone --recurse-submodules <repository-url>
   ```

2. Open the project in CLion or Visual Studio 2026.
3. Enable the `default` (Debug) or `release` CMake profile, using the Visual Studio toolchain.
4. Run `FourierDeconstruct`.

The first build compiles all dependencies and can take over an hour.

## Interface

| Area | What it does |
|---|---|
| Original (top) | The loaded audio. Drag to select the region to analyze |
| Wave list (left) | The 64 strongest sine waves. `[M]` is muted, `[S]` is solo |
| Spectrum (center) | Each wave by frequency and strength |
| Editor (right) | Frequency, amplitude, phase, mute and solo for the selected wave |
| Tool buttons | Low-pass, high-pass, mute quiet waves, pitch up or down, reset |
| Wave options | How many waves to use, keep remaining detail, show difference |
| Reconstructed (bottom) | The new signal, with the original in grey |
| Playback | Play the original region or the new signal |

## How to use

1. **File > Import WAV**.
2. Drag across the original to choose a region. This resets your edits.
3. Click a wave in the list or spectrum. Use the sliders, or drag its peak.
4. Press **Play new** to hear the result.
5. Use **File > Save As** to keep your project (`.fd`), **Open** to reload it, or **Export WAV** to create audio.

Only the first audio channel is used.
 