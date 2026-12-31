# VoxDaub

<img align="right" width="110" src="docs/screenshots/logo.svg" alt="VoxDaub logo">

**Paint vocal effects onto any word — then drag them into your DAW as stems.**

VoxDaub is an open-source vocal effects plug-in for **Windows, macOS and Linux** (VST3; AU on macOS)
and a fork of [Bleu Vox](https://github.com/LlomenYT/bleu-vox) by [skinboy.pro](https://skinboy.pro).
Capture a vocal take, brush a colour over a word, hear it change, then drag the effect
straight back into your session — every effect comes out as its own file, already lined up.

![VoxDaub](docs/screenshots/v1.1.3/main.png)

![license AGPL-3.0](https://img.shields.io/badge/license-AGPL--3.0-blue)
![platforms Windows macOS Linux](https://img.shields.io/badge/platform-Windows%20%C2%B7%20macOS%20%C2%B7%20Linux-2ea44f)
![fork of Bleu Vox](https://img.shields.io/badge/fork%20of-Bleu%20Vox-e0457b)
[![latest release](https://img.shields.io/github/v/release/LittleJakub/VoxDaub?sort=semver&include_prereleases)](../../releases/latest)

## Contents

- [What's different in this fork](#whats-different-in-this-fork)
- [Install](#install)
  - [Windows](#windows) · [macOS](#macos) · [Linux (.deb)](#linux-deb)
- [How to use](#how-to-use)
- [The brushes (11)](#the-brushes-11)
- [Shortcuts](#shortcuts)
- [Build from source](#build-from-source)
- [Where to change things](#where-to-change-things)
- [Known limitations](#known-limitations)
- [Contributing](#contributing)
- [Changelog](#changelog)
- [Credits and licence](#credits-and-licence)

---

## What's different in this fork

VoxDaub keeps what makes Bleu Vox good — the paint-on-the-voice workflow, the zero-latency
pass-through, the per-stroke parameters and the aligned stem export — and rebuilds it around
**Windows VST3 users**:

- **Installers for all three desktop platforms.** Windows (`VoxDaub-<version>-win64-setup.exe`),
  macOS (`VoxDaub-<version>-macOS.pkg`, universal VST3 + AU) and Linux (`voxdaub_<version>_amd64.deb`);
  each includes the plug-in and a standalone app. Windows is the primary, FL Studio-tested target.
- **Three extra brushes** to complete the set: **Chop**, **Dirt** and **Doubler** — eleven in total.
- **Hear it with the beat.** The preview follows the host transport, so you can audition the
  painted take in time with the song in FL Studio.
- **Resizable vector window** — drag the corner from 840×532 up to 1920×1216; every element is drawn
  from the same vector design so it stays crisp at any size, and the last size is remembered.
- **One icon everywhere** — the VoxDaub mark (blue chip, white V, orange daub) is in the plug-in header,
  the executable/plug-in icon, the installer and `assets/icons/`.
- **An FL Studio-native vector look** — neutral dark-grey panels and hairline borders, FL-style orange action
  accents, a dark canvas with eleven clearly separated brush pigments, Segoe UI type at readable sizes, and
  the VoxDaub mark (blue chip, white V, orange daub).
- **Open and reproducible**: GitHub Actions builds the VST3, runs the offline test harness and
  packages the installer on every release.

---

## Install

Downloads are on the **[Releases page](../../releases/latest)**.

| System | Installer | Installs |
|---|---|---|
| Windows 10/11 (64-bit) | `VoxDaub-<version>-win64-setup.exe` | VST3 + standalone |
| macOS 11+ (Intel + Apple Silicon) | `VoxDaub-<version>-macOS.pkg` | VST3 + AU + standalone |
| Linux x86_64 (Ubuntu / Debian / Mint) | `voxdaub_<version>_amd64.deb` | VST3 + standalone + app-menu entry |

### Windows

1. Download **`VoxDaub-<version>-win64-setup.exe`** and run it (accept the admin prompt). It installs:
   - `C:\Program Files\Common Files\VST3\VoxDaub.vst3` — the plug-in (VST3, 64-bit)
   - `C:\Program Files\VoxDaub\VoxDaub.exe` — a standalone version to try it without a DAW
   - a Start-menu entry, the app icon and an uninstaller
2. In **FL Studio → Options → Manage plugins → Find more plugins** (or *Scan*) to pick up the new VST3.
3. Insert **VoxDaub** on a mixer effect slot of your vocal track — it is listed under
   **Effects → VST3 → manufacturer VoxDaub**.

**Manual install:** copy the `VoxDaub.vst3` folder into `C:\Program Files\Common Files\VST3\`.
**Uninstall:** *Add or remove programs → VoxDaub*.

### macOS

1. Download **`VoxDaub-<version>-macOS.pkg`** and double-click it.
2. The package installs:
   - `VoxDaub.vst3` → `/Library/Audio/Plug-Ins/VST3/`
   - `VoxDaub.component` → `/Library/Audio/Plug-Ins/Components/` (Audio Unit)
   - `VoxDaub.app` → `/Applications/` (standalone)
3. Rescan plug-ins in your host (FL Studio for macOS, Logic Pro, Ableton Live, REAPER, …) and pick
   **VoxDaub** — manufacturer *VoxDaub*.

> The `.pkg` is not notarised (no paid Apple Developer ID). If macOS blocks the first launch, allow it in
> **System Settings → Privacy & Security → Open Anyway**, or right-click the app → *Open*. If Gatekeeper
> still refuses: `xattr -dr com.apple.quarantine /Applications/VoxDaub.app`.
> You can also build it yourself — see [Build from source](#build-from-source).

### Linux (.deb)

For Ubuntu 22.04+ / Debian 12+ / Linux Mint 21+ on x86_64:

```sh
sudo apt install ./voxdaub_<version>_amd64.deb
```

This installs:

- `/usr/lib/vst3/VoxDaub.vst3` — the VST3 plug-in (copy the bundle to `~/.vst3/` to install it per-user instead)
- `/usr/bin/voxdaub` — the standalone app, with a **VoxDaub** app-menu entry and icon

Point your host at `/usr/lib/vst3` and rescan (REAPER, Ardour, Bitwig Studio, Carla, …). Runtime
dependencies (`libasound2`, `libfreetype6`, `libfontconfig1`, `libx11-6`, `libxext6`, `libgl1`) are declared
in the package and pulled in by `apt`. **Uninstall:** `sudo apt remove voxdaub`.

The `.deb` is built on Ubuntu, so it runs on Ubuntu 22.04 and newer (and matching Debian/Mint). For other
distributions use [Build from source](#build-from-source).

---

## How to use

### 1. Capture your vocal

Put VoxDaub on the insert where your vocal plays through (FL Studio: mixer effect slot → **VoxDaub**).
Press **Capture**, then start playback in your DAW. Stopping the transport ends the take.
Up to **3 minutes** can be captured; your live signal always passes through untouched.

![Empty state](docs/screenshots/v1.1.3/empty.png)

### 2. Pick a brush and paint the word

Once a take is on the canvas, **right-click** on it (or click and hold) to open the **brush wheel**.
Pick a colour, then:

- **drag along the waveform** to paint a stroke over any range,
- **click a word** to paint that whole word automatically — no need to cut it first,
- paint as many colours as you like on the same word; they layer.

![Brush wheel](docs/screenshots/v1.1.3/wheel.png)

Shortcuts: `1`–`9` and `0` pick the first ten brushes, `[` and `]` step through all eleven.

### 3. Shape the stroke

Select a stroke to edit **only that stroke**. Every stroke keeps its own parameters — here Chop
shows Rate, Mode, Fade and Level; with nothing selected the panel edits the current brush's
defaults, and **Make default** copies a stroke's values back to the brush.

- drag a stroke's **ends** to resize it, its **body** to move it
- **Delete** removes it, **Ctrl/Cmd+Z** undoes, **Ctrl/Cmd+D** duplicates
- double-click a stroke to hear it in context

![Chop stroke selected](docs/screenshots/v1.1.3/chop.png)

### 4. Hear it with the beat

Hit **Play** inside VoxDaub. While your DAW transport is running the preview follows the song's
timeline, so you hear the painted take **in time with the beat**; stopping the transport stops the
preview. With the transport stopped, **Play** simply auditions from the cursor.

### 5. Drag the stems out

Drag **Drag out stems** into your session (e.g. onto the FL Studio playlist). You get **one WAV per
effect you used** — all the same length, all starting on a bar line, so they line up instantly at the
same position. The footer tells you where: *Drop stems at Bar 32*.

- Click instead of dragging to save them in **`Music/VoxDaub/Take …`** (or `Documents/…`).
- **Drag stroke** exports only the selected stroke.
- WAVs are **32-bit float** and never contain the original voice — your track already plays it.
- Radio, Tape Stop, Chop and Reverse in *On* mode **replace** the word. For those a **VoxDaub Edit** stem
  is also exported: your take with those words cut out, ready to use in place of the original track.

![Brush defaults](docs/screenshots/v1.1.3/brushes.png)

### Resizing the window

VoxDaub's window is resizable like FL Studio's own vector plug-ins: drag the **bottom-right corner**
(the three-tick grip) anywhere between 840×532 and 1920×1216. The whole interface is drawn in vector
design coordinates and scaled, so it stays sharp at every size, and the last window size is remembered
the next time you open it.

---

## The brushes (11)

| Brush | What it does | Parameters |
|---|---|---|
| **Backverb** | reverse-reverb swell that lands right on the word | Length, Decay, Size, Tone, Sweep, Tail, Level |
| **Stutter** | beat-locked repeats leading into the word | Repeats, Rate, Gate, Fade In, Pan, Pitch, Level |
| **Throw** | echoes thrown off the end of the word (ping-pong + reverb) | Time, Feedback, Tone, Ping-pong, Reverb, Level |
| **Abyss** | deep, dark double (two voices under the vocal) | Pitch, Detune, Drive, Tone, Width, Level |
| **Halo** | high harmony with shimmer | Interval, Detune, Shimmer, Width, Air, Level |
| **Reverse** | the word backwards (before / on / after) | Position, Reverb, Fade, Pan, Level |
| **Radio** | telephone band with drive, crush and hiss | Tone, Drive, Crush, Noise, Width, Level |
| **Tape Stop** | tape stop (or tape start) across the word | Mode, Curve, Reverb, Level |
| **Chop** | cuts the word on the beat grid — Half, Triplet or Flip | Rate, Mode, Fade, Level |
| **Dirt** | warm-to-filthy saturation with tone and bit crush | Drive, Tone, Crush, Level |
| **Doubler** | two extra takes, spread left and right | Detune, Delay, Width, Level |

From the original Bleu Vox: Backverb, Stutter, Throw, Abyss (deep), Halo (high), Reverse, Radio
(phone), Tape Stop — plus the three new brushes above.

### Session

The take (24-bit FLAC), the strokes, per-brush values and the active brush are saved with the DAW project.
If the sample rate changes, the take and strokes are resampled. First open shows a 5-step tour; the `?`
button replays it.

![Tour](docs/screenshots/v1.1.3/tour.png)

---

## Shortcuts

| Key | Action |
|---|---|
| `1`–`9`, `0` | select brush 1–10 |
| `[` `]` | previous / next brush (covers all 11) |
| `Space` | play / stop preview |
| `Del` | delete selected stroke |
| `Ctrl/Cmd+D` | duplicate stroke |
| `Ctrl/Cmd+Z` / `Shift`+`Ctrl/Cmd+Z` | undo / redo |
| `+` / `−` | zoom |
| `Ctrl/Cmd` + wheel, or pinch | zoom |
| `Esc` | close wheel / deselect |

---

## Build from source

Works on **Windows**, **macOS** and **Linux** with **CMake ≥ 3.22** and a C++17 compiler. JUCE is
included as a git submodule.

```sh
git clone --recurse-submodules https://github.com/LittleJakub/VoxDaub.git
cd VoxDaub
```

### Windows

Needs **Visual Studio 2022 Build Tools** (C++ workload).

```powershell
cmake -B build -A x64 -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Release --target VoxDaub_VST3 VoxDaub_Standalone VoxDaubTests
```

- VST3: `build\VoxDaub_artefacts\Release\VST3\VoxDaub.vst3`
- Standalone: `build\VoxDaub_artefacts\Release\Standalone\VoxDaub.exe`
- Configure with `-DVOXDAUB_COPY_PLUGIN=ON` (elevated) to also copy the VST3 to the system folder.
- **Installer** (Inno Setup 6): copy the two artefacts into `packaging\windows\stage\` (VST3 folder +
  `Standalone\VoxDaub.exe`), then:

```powershell
ISCC.exe /DVERSION=1.1.3 packaging\windows\voxdaub.iss   # -> dist\VoxDaub-1.1.3-win64-setup.exe
```

### macOS

Needs the Xcode command line tools. The default build is universal (arm64 + x86_64).

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --target VoxDaub_VST3 VoxDaub_AU VoxDaub_Standalone VoxDaubTests
./packaging/build_pkg.sh          # -> dist/VoxDaub-1.1.3-macOS.pkg
```

Outputs: `build/VoxDaub_artefacts/Release/VST3/VoxDaub.vst3`,
`build/VoxDaub_artefacts/Release/AU/VoxDaub.component`,
`build/VoxDaub_artefacts/Release/Standalone/VoxDaub.app`.

### Linux

Needs g++ or clang and the JUCE development packages:

```sh
sudo apt install libasound2-dev libfreetype-dev libfontconfig1-dev libgl1-mesa-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev \
  libxrender-dev ninja-build
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --target VoxDaub_VST3 VoxDaub_Standalone VoxDaubTests
./packaging/linux/build_deb.sh build     # -> dist/voxdaub_1.1.3_amd64.deb
```

Outputs: `build/VoxDaub_artefacts/Release/VST3/VoxDaub.vst3` and
`build/VoxDaub_artefacts/Release/Standalone/VoxDaub`. To try the plug-in without installing, copy the
`VoxDaub.vst3` bundle into `~/.vst3/`.

### Tests and CI

**Tests** — renders every brush, exports stems, checks undo, session state and transport follow, and
writes PNG snapshots of the UI:

```sh
# Windows
build\VoxDaubTests_artefacts\Release\VoxDaubTests.exe snapshots
# macOS / Linux
./build/VoxDaubTests_artefacts/Release/VoxDaubTests snapshots
```

CI (`.github/workflows/build.yml`) builds and runs the tests on **Windows, macOS and Linux** for every push
and tag, builds the Windows installer, macOS `.pkg` and Linux `.deb`, and attaches them to release tags.

---

## Where to change things

| You want to change… | File |
|---|---|
| Brushes: list, colours, parameters, render | `Source/Effects.cpp` |
| DSP (reverb, stutter, pitch, throw, radio, tape, chop, dirt) | `Source/DSP.cpp` |
| Capture, strokes, undo, preview, stems, state | `Source/PluginProcessor.cpp` |
| Canvas, ruler, minimap, brush wheel | `Source/Canvas.cpp` |
| Palette, fonts, glyphs, icons | `Source/Theme.cpp` |
| Layout, cards, inspector, buttons | `Source/PluginEditor.cpp` |
| Installers / CI | `packaging/windows/voxdaub.iss`, `packaging/build_pkg.sh`, `packaging/linux/build_deb.sh`, `.github/workflows/build.yml` |

## Known limitations

- Abyss and Halo use a granular pitch shifter: they have character, but they are not a Melodyne-style corrector.
- Keyboard shortcuts only reach the plug-in when its window has focus in some DAWs.
- No AAX build yet (upstream Bleu Vox doesn't ship one either), and no 32-bit builds.
- The Linux `.deb` is x86_64 and built on Ubuntu 22.04+ (other distributions: build from source).

## Credits and licence

VoxDaub is a fork of [Bleu Vox](https://github.com/LlomenYT/bleu-vox) by
[skinboy.pro](https://skinboy.pro), which grew out of their [SauceVox FX](https://github.com/LlomenYT/saucevox-fx)
engine. Original work © skinboy.pro. VoxDaub changes © its contributors. Full list in [CREDITS.md](CREDITS.md).

Licensed under the **GNU Affero General Public License v3.0** — see [`LICENSE`](LICENSE).

## Contributing

Ideas, bug reports and pull requests are welcome:

- read [CONTRIBUTING.md](CONTRIBUTING.md) for the development setup, code style and commit conventions,
- follow the [Contributor Covenant](CODE_OF_CONDUCT.md) code of conduct,
- report security issues privately as described in [SECURITY.md](SECURITY.md),
- add entries to [CHANGELOG.md](CHANGELOG.md) under `[Unreleased]`.

## Changelog

See [CHANGELOG.md](CHANGELOG.md) — the format follows [Keep a Changelog](https://keepachangelog.com)
and the project uses [Semantic Versioning](https://semver.org).
