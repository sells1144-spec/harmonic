# HMPS — AD/DA Converter & Harmonic Processor (VST3 for FL Studio)

Native C++ / JUCE 8 VST3 port of the HMPS web app, configured to compile automatically via **GitHub Actions** into ready-to-load `.vst3` binaries for Windows and macOS.

## Included Parameters (100% Ported & Automatable in FL Studio)
1. **Power** (`power`) — Master unit power / mute
2. **DSP Enable** (`dspOn`) — A/B bypass for harmonic processing
3. **Input Format** (`inputFormat`) — `OPTICAL` / `AES` / `S/PDIF`
4. **Sample Rate Mode** (`sampleRateMode`) — `WC`, `44.1K`, `48K`, `88.2K`, `96K`, `176.4K`, `192K`
5. **Process Mode** (`processMode`) — 12-position `24-BIT` / `20-BIT` / `16-BIT` × `DIGITAL` / `A/D` / `D/A` / `ANA`
6. **Input Gain** (`inputGain`) — `-24.0 dB` to `+12.0 dB`
7. **Triode** (`triode`) — `0.0` to `10.0` (asymmetric even-order harmonics)
8. **Pentode** (`pentode`) — `0.0` to `10.0` (tanh odd-order harmonics)
9. **Tape** (`tape`) — `0.0` to `10.0` (atan magnetic saturation)
10. **Linear Phase FIR** (`linPhase`) — 127-tap Blackman-windowed-sinc Linear Phase FIR convolver
11. **SSL Low Cut Enable** (`lowCutOn`) — 18 dB/oct Butterworth High-Pass Filter toggle
12. **SSL Low Cut Frequency** (`lowCutFreq`) — `16 Hz` to `350 Hz`
13. **dBFS Calibration** (`dbfsCal`) — `-14 dBFS`, `-16 dBFS`, `-18 dBFS` meter reference
14. **Clip Guard** (`clipGuard`) — `-0.3 dBFS` brickwall soft limiter

## How to Compile with GitHub Actions (No Local Compiler Needed)
1. Extract this ZIP and create a new repository on GitHub.
2. Push all files (including the hidden `.github/workflows/build-vst3.yml` folder) to `main`.
3. Open the **Actions** tab on GitHub — the workflow starts automatically and builds both Windows and macOS `.vst3` bundles using JUCE 8.0.4.
4. When the run finishes, scroll to **Artifacts** and download `HMPS-VST3-Windows` (or `HMPS-VST3-macOS`).
5. Copy `HMPS Harmonic Processor.vst3` into your FL Studio VST3 folder:
   - **Windows:** `C:\Program Files\Common Files\VST3\`
   - **macOS:** `/Library/Audio/Plug-Ins/VST3/`
6. In FL Studio: **Options → Manage plugins → Find installed plugins**.
