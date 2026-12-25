# HMPS VST3

## Build on GitHub
1. Create a new repository and upload everything in this folder, including `.github/workflows/build.yml`.
   Web upload can skip hidden folders: if so, use Add file > Create new file, name it
   `.github/workflows/build.yml` and paste the contents.
2. Open the **Actions** tab and wait for "Build VST3".
3. Download `HMPS-VST3-Windows.zip` from **Releases** (default branch) or from the run's Artifacts.

## Install in FL Studio (Windows)
1. Unzip and copy the `HMPS.vst3` folder to `C:\Program Files\Common Files\VST3\`.
2. Options > Manage plugins > Find installed plugins.
3. Add HMPS to a mixer insert.

## Parameters
Power, Input Format, DSP (A/B), Linear Phase, Low Cut, Low Cut Freq, dBFS Calibration,
Clip Guard, Input Gain, Sample Rate, Triode, Pentode, Tape, Process, Test Source.

## Differences from the web app
- Input Format, Sample Rate and Process change labels/indicators only, as in the web app.
  The DAW sets the real sample rate.
- Low cut is a true 18 dB/oct filter (the web code cascaded three 2nd-order filters).
- Clip Guard is a peak limiter written for the plugin, not the browser compressor.
- File loading and WAV export are done by FL Studio itself (File > Export).
- Power off mutes the output, as in the web app.
- Third-party company names and signature from the faceplate are not included.

## Licence
Built with JUCE (AGPLv3 or commercial licence). Check the terms before distributing.

## Interface (1.1)
Slim sage metal rack. Drag the bottom-right corner to resize. Click the nameplate to open the
graphs and rear panel. RESET clears the OVER lamps; double-click it for a factory reset.
