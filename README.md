# lila. — master clipper
## v0.1.0 development source

**This is the source/build package, not a precompiled Windows VST3.**
The DSP core is independent of JUCE and has been compiled and tested on Linux. The JUCE VST3 wrapper and editor have not been compiled or hosted in FL Studio in this workspace (JUCE, CMake and the Windows toolchain were unavailable). No FL Studio validation, pluginval, commercial-release QA or certified loudness/true-peak measurements have been performed. Treat this version as a development preview.

### Windows build (FL Studio)

1. Install Visual Studio 2022 Community with the **Desktop development with C++** workload, including the Windows SDK and CMake tools. Install Git for Windows.
2. Extract this ZIP to a normal folder.
3. Run **Build-Windows.bat**. It fetches the pinned JUCE 8.0.6 checkout on first configuration, generates a Visual Studio solution, builds Release x64 and runs the core unit tests.
4. If successful, the full VST3 bundle is copied to `dist\Lila.vst3`. Copy the **entire directory**, not the inner binary, to `C:\Program Files\Common Files\VST3\Lila.vst3` (Windows may ask for permission).
5. In FL Studio: Options > Manage plugins > Find installed plugins. Verify it is classified as an effect. Add Lila to the master mixer channel.
6. Start with Drive at zero; raise slowly while level matching to avoid mistaking volume for quality. Monitor the final output, especially after processing, mix, or gain changes.

If JUCE is already on your computer, set environment variable `LILA_JUCE_PATH` to the JUCE source directory before running the script. This avoids the network download. For a remote Windows build, the optional GitHub Actions workflow runs on windows-2022 and packages the resulting VST3 bundle; upload this project to your own repository and run the workflow. The workflow has not been executed from this workspace.

### Workflow

- **Drive**: boost/cut the input to the clipper.
- **Shape**: change the width and character of the clipping knee (disabled for exact hard clipping).
- **Ceiling**: internal oversampled clipping threshold, not a guaranteed true-peak output ceiling.
- **Clean**: short, gentle clipping knee.
- **Soft**: wider, rounded knee.
- **Hard**: mathematically exact hard clip at the internal threshold.
- **Rage**: denser asymmetric-in-slope but odd-symmetric amplitude knee with an earlier plateau; still bounded.
- **Punch**: transient-aware pre-clip accent.
- **Body**: bass-aware dynamic reduction of upper-frequency headroom consumption (does not magically restore low end already destroyed by clipping).
- **Comp**: linked three-band compression with capped upward gain; first-order complementary band reconstruction.
- **Width**: side-channel enhancement above bass focus with low-frequency side reduction.
- **Clarity**: dynamic top-band attenuation before clipping.
- **Mix**: latency-aligned blend. Default 100%.
- **4x HQ**: oversampling selector (1x–16x, fixed 24-sample latency).
- **Delta**: difference between latency-aligned original and full wet/dry output.
- **Power**: internal smoothed bypass.
- **A/B**: temporary independent parameter snapshots (editor-session only).
- **Advanced**: output gain, filter boundaries, attack/release, guard and approximate level matching.

### Mastering notes and limitations

Lila is intentionally configured with all extra enhancement controls at zero by default, Clean at 0 dB drive and -1 dB internal ceiling. Oversampling filters can introduce output overshoot and a small top-band rolloff. A clipper creates harmonic distortion when driven; use moderate drive and compare levels when aiming for transparent masters.

'TP EST.' is a four-phase windowed-sinc reconstructed peak estimate; not a standards-certified true-peak meter. 'LUFS EST.' is approximate K-weighted exponentially averaged loudness, not integrated or gated BS.1770 LUFS. Use a trusted external loudness/true-peak meter for final decisions.

The optional Guard is a stereo-linked sample-peak guard with 0.8 dB safety margin and smooth gain recovery, not a guaranteed true-peak limiter. It is off by default. The audio engine uses finite impulse response oversampling, 1x to 16x. Changing factor resets the selected filter state and fades in the processed path; critical realtime automation and host PDC behavior still need host tests.

The factory presets are 16 initial, manually chosen parameter sets geared for mastering. They are not audio-auditioned in this environment. A/B comparison, preset browsing, all displayed controls and live peak history use the actual engine/APVTS, not simulated values.

### Source and validation

- Source/LilaDSP.h: independent C++17 signal processor and oversampling.
- Source/PluginProcessor.*: JUCE effect wrapper, host parameters, state and meters.
- Source/PluginEditor.*: drafted native custom editor with layered charcoal/plum surfaces, tactile matte controls, live display and expandable advanced controls. No extra vendor branding appears.
- Tests/: independent tests and results from the Linux compiler.
- Build-Windows.bat: native Windows build helper.
- .github/workflows/windows-vst3.yml: optional Windows CI build.

For core tests without JUCE:
```sh
g++ -std=c++17 -O3 Tests/dsp_test.cpp -o lila_test && ./lila_test
g++ -std=c++17 -O3 Tests/alias_test.cpp -o lila_alias && ./lila_alias
```

Before distribution or sale, build and validate on actual target hosts, run pluginval, confirm stability at a range of block sizes, compare against a reference clipper at matched loudness, check distortion/aliasing and peak meter calibration, and review JUCE licensing. A compatible JUCE license is required for distributing a JUCE-based product; review its official license terms for your intended use. Third-party dependencies are not included in this ZIP.
