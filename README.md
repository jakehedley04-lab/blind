# Blind

A "mix by ear" tone-shaping plugin (VST3, Windows 10/11 64-bit).

![Blind](docs/screenshot.png)

No knobs and, by default, no numbers. Each section is a tonal quality with an **up arrow** (more), a
**label box** and a **down arrow** (less). Every click is one small, fixed step.

| Section | Steps | One step does |
|---|---|---|
| Weight | −6…+6 | Low shelf at 100 Hz, ±1 dB |
| Warmth | −6…+6 | Bell at 250 Hz, Q 0.8, ±1 dB |
| Presence | −6…+6 | Bell at 3 kHz, Q 1.0, ±1 dB |
| Brightness | −6…+6 | High shelf at 8 kHz, ±1 dB |
| Compressed | −6…+6 | **+**: soft-knee compressor (step 1 = −6 dB / 1.5:1, each step −3 dB and +0.4 ratio; 10 ms / 120 ms, 6 dB knee, makeup gain). **−**: transient enhancer, about +1 dB on attacks per step |
| Grit | 0…+6 | tanh saturation at 2x oversampling, level-compensated |
| Wider | −6…+6 | **+**: side +1 dB per step, side below 120 Hz removed (lows stay mono). **−**: side reduced in equal steps, −6 = mono |

Signal order: Weight → Warmth → Presence → Brightness → Compressed → Grit → Wider → Auto gain match → Output.

**Auto gain match** (on by default) measures K-weighted short-term loudness (3 s window, ITU-R BS.1770 filter) of
the input and of the processed signal, and slowly (about 1.5 s) applies a correction of up to ±12 dB so the output
is as loud as the input. It freezes when the input drops below −60 dBFS.

With **details** switched on:

![Blind with details on](docs/screenshot-details.png)

**Interactions:** click an arrow = one step. Double-click a label box = reset that section to 0.
Top-right switches: **details** (show numbers), **gain match**, **bars** (position bars).

All seven sections and Gain Match are host parameters (automatable, saved with your project). Details and Bars
are saved with your project too. Latency is 0 samples. Every change is smoothed over 50 ms.

---

## Option A: download a ready-made build (no compiling)

Each time code is pushed to GitHub, a build runs automatically:

1. Open the repository on GitHub and click the **Actions** tab.
2. Click the newest green ✔ run of **Build Windows VST3**.
3. Under **Artifacts**, download **Blind-VST3-Windows-x64** (you must be signed in to GitHub).
4. Unzip it. You'll get a folder called **`Blind.vst3`**. Go to [Install the plugin](#install-the-plugin).

## Option B: build it yourself (Windows 10, Visual Studio 2022)

### 1. Install the tools (one time only)

1. Download **Visual Studio 2022 Community** (free) from <https://visualstudio.microsoft.com/vs/community/>.
2. Run the installer. On the **Workloads** tab, tick **Desktop development with C++**.
   On the right, make sure these are ticked (they are by default):
   - *MSVC v143 – VS 2022 C++ x64/x86 build tools*
   - *Windows 11 SDK* (or *Windows 10 SDK*)
   - *C++ CMake tools for Windows*
3. Click **Install** and wait. Restart the PC if asked.

You do **not** need to download JUCE or Git. The build downloads JUCE 8 by itself.

### 2. Get the source code

1. On the GitHub page of this repository, click the green **Code** button, then **Download ZIP**.
2. Extract it to a short path with no spaces, for example **`C:\dev\blind`**.
   (Avoid OneDrive folders and very long paths.) The folder should directly contain `CMakeLists.txt`.

### 3. Build

1. Press the Windows key, type **x64 Native Tools Command Prompt for VS 2022** and open it.
2. Type these commands, pressing Enter after each one:

```bat
cd /d C:\dev\blind
```

```bat
cmake -B build -G "Visual Studio 17 2022" -A x64
```

The first time, this downloads JUCE (about 100 MB), so give it a few minutes. It should end with
`-- Build files have been written to: C:/dev/blind/build`.

```bat
cmake --build build --config Release
```

This compiles the plugin and takes 2 to 5 minutes. A few warnings are normal. It should finish without any `error` lines.

### 4. Where the plugin is

```
C:\dev\blind\build\Blind_artefacts\Release\VST3\Blind.vst3
```

`Blind.vst3` is a **folder** (a VST3 "bundle"). Copy the whole folder, not just the files inside it.

## Install the plugin

**With File Explorer:** copy the `Blind.vst3` folder and paste it into `C:\Program Files\Common Files\VST3`.
Windows will ask for administrator permission. Click **Continue**.

**Or from a command prompt:** right-click *x64 Native Tools Command Prompt for VS 2022* (or *Command Prompt*),
choose **Run as administrator**, then run:

```bat
xcopy /E /I /Y "C:\dev\blind\build\Blind_artefacts\Release\VST3\Blind.vst3" "C:\Program Files\Common Files\VST3\Blind.vst3"
```

If your DAW is open, close it before you copy a new version over an old one.

## Check that it works in your DAW

1. Open your DAW and rescan plugins if it doesn't do this automatically
   (e.g. Ableton: *Options › Preferences › Plug-ins › Rescan*. Reaper: *Options › Preferences › VST › Re-scan*.
   FL Studio: *Options › Manage plugins › Find more plugins*. Cubase picks it up on start-up.)
2. Insert **Blind** (by *Blind Audio*) on a stereo track with music playing.
3. Click **brightness ▲** a few times. The top end should open up, but the overall loudness should settle back
   to the same level within a second or two (that's gain match). Turn **gain match** off and it will get louder instead.
4. Click **wider ▼** six times: the track becomes mono. Double-click the **wider** box to reset it.
5. Turn on **details** to see the step values, what they mean, the gain-match correction and in/out loudness.
6. Save the project, close it, reopen it: all steps and the three switches should come back.
7. Write automation for a section (e.g. Brightness) and play it back. The arrows and bars follow the automation.

On a **mono** track, everything works except **wider**, which has no effect.

Note: the DAW's own automation lanes and generic parameter views will still show the step number (e.g. "+3").
That's drawn by the DAW, not by the plugin.

### Optional: validate with pluginval

Download *pluginval* for Windows from <https://github.com/Tracktion/pluginval/releases>, unzip it, and run:

```bat
pluginval.exe --strictness-level 5 --validate "C:\Program Files\Common Files\VST3\Blind.vst3"
```

It should end with `SUCCESS`. The GitHub build runs this check automatically.

---

## Customising

- **Plugin name shown in the window:** `kPluginDisplayName` in `Source/Params.h` (currently "PLUGIN NAME").
- **Name/company in the DAW's plugin list:** `PRODUCT_NAME` and `COMPANY_NAME` in `CMakeLists.txt`.
- **What a step does:** every number lives in the `tuning` namespace in `Source/Params.h`.

## Project layout

```
CMakeLists.txt              build script (downloads JUCE 8.0.15)
Source/Params.h             sections, tuning constants, Details text
Source/PluginProcessor.*    parameters, state saving, signal chain
Source/PluginEditor.*       window layout
Source/UI/                  hand-drawn arrows, label boxes, switches
Source/DSP/                 EQ, compressor/transient shaper, saturator, widener, gain match
Resources/                  Patrick Hand font (SIL Open Font License, see PatrickHand-OFL.txt)
```
