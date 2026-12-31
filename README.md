# VoxDaub

An open-source vocal effects plug-in you paint with. Capture a take, daub a colour over a
word, hear it change, then drag the result into your DAW — every effect comes out as its own
file, already lined up.

VoxDaub is a fork of [Bleu Vox](https://github.com/LlomenYT/bleu-vox) by
[skinboy.pro](https://skinboy.pro) (AGPL-3.0), which in turn grew out of their SauceVox FX
engine. The brushes, the paint-on-the-voice workflow and the stem export come from that project;
VoxDaub adds three brushes (Chop, Dirt, Doubler — eleven in total), a restyled identity,
cross-platform typography and a Windows build.

![VoxDaub](docs/voxdaub-paint.png)

## Download

- **Windows**: installer from [Releases](https://github.com/LittleJakub/voxdaub/releases) (installs a 64-bit VST3).
- **macOS 11+ (Apple Silicon + Intel)**: `.pkg` from Releases (VST3 + AU).

## How it works

1. Insert VoxDaub on a vocal track. The live signal passes through untouched (zero latency).
2. Press **Capture** and play the song in your DAW. Stopping the transport ends the take (up to 3 minutes).
3. Right-click (or click and hold) the take to open the brush wheel — or use keys `1`–`9`/`0`, or `[` `]` — then:
   - **drag** across the waveform to paint a stroke,
   - **click a word** to paint that whole word (automatic word detection),
   - **right-click over a stroke** to recolour it, or in empty space to pick another brush.
4. Every stroke keeps **its own parameters** (the panel below, "This stroke only"). With nothing
   selected, the panel edits the current brush's defaults. *Make default* copies a stroke's values back to the brush.
5. Drag a stroke's ends to resize it, its body to move it. Double-click hears it in context.
   **Play** runs the take with all effects from the cursor (click the ruler to move it).
6. **Drag out stems**: drag into the DAW one WAV per effect used, all the same length, starting on a
   bar line (the footer says *Drop stems at Bar N*). Click instead to save them in
   `Music/VoxDaub/Take …` (or `Documents/…` on Windows). *Drag stroke* exports just the selected stroke.

The dashed line under each stroke and its colour "shadow" show where the effect's audio really
lives (a backverb starts before the word, a throw rings after it).

## The brushes

| Brush | What it does | Parameters |
|---|---|---|
| Backverb | reverse-reverb swell that lands on the word | Length, Decay, Size, Tone, Sweep, Tail, Level |
| Stutter | beat-locked repeats leading into the word | Repeats, Rate, Gate, Fade In, Pan, Pitch, Level |
| Throw | echoes thrown off the end of the word (ping-pong + reverb) | Time, Feedback, Tone, Ping-pong, Reverb, Level |
| Abyss | deep, dark double (two voices) | Pitch, Detune, Drive, Tone, Width, Level |
| Halo | high harmony with shimmer | Interval, Detune, Shimmer, Width, Air, Level |
| Reverse | the word backwards (before / on / after) | Position, Reverb, Fade, Pan, Level |
| Radio | telephone band with drive, crush and hiss | Tone, Drive, Crush, Noise, Width, Level |
| Tape Stop | tape stop (or tape start) across the word | Mode, Curve, Reverb, Level |
| Chop | cuts the word on the beat grid (half / triplet / flip) | Rate, Mode, Fade, Level |
| Dirt | warm-to-filthy saturation with tone and bit crush | Drive, Tone, Crush, Level |
| Doubler | two extra takes, spread left and right | Detune, Delay, Width, Level |

### What's in the stems

- WAVs are **32-bit float** (never clip, whatever the Level knobs say) and never contain the
  original voice — your track already plays it.
- Radio, Tape Stop, Chop and Reverse in *On* mode **replace** the word. For those, an extra
  **VoxDaub Edit** stem is exported: the take with those words cut out, so you can use it in
  place of the original track.
- The **Out** knob in the header sets the level of all exported effects.

### Session

The take (24-bit FLAC), the strokes, per-brush values and the active brush are saved with the
DAW project. If the sample rate changes, the take and strokes are resampled. First open shows a
5-step tour; the `?` button replays it.

## Shortcuts

`1`–`9`, `0` brush · `[` `]` previous / next brush · `Space` play/stop · `Del` delete stroke ·
`Ctrl/Cmd Z` / `Shift Ctrl/Cmd Z` undo/redo · `Ctrl/Cmd D` duplicate · `+`/`−` zoom ·
`Ctrl/Cmd`+wheel or pinch = zoom · `Esc` closes the wheel.

## Build

Needs CMake ≥ 3.22 and JUCE 8 (submodule).

**Windows** (MSVC / Visual Studio 2022 Build Tools):

```sh
git clone --recurse-submodules https://github.com/LittleJakub/voxdaub.git
cd voxdaub
cmake -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Release --target VoxDaub_VST3
cmake --build build --config Release --target VoxDaubTests
```

The VST3 lands in `build/VoxDaub_artefacts/Release/VST3/VoxDaub.vst3`. Pass
`-DVOXDAUB_COPY_PLUGIN=ON` (elevated) to also copy it into the system VST3 folder.

**macOS**:

```sh
cmake -B build -G Xcode -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Release --target VoxDaub_VST3 VoxDaub_AU VoxDaub_Standalone
cmake --build build --config Release --target VoxDaubTests
./build/VoxDaubTests_artefacts/Release/VoxDaubTests /path/for/snapshots
```

`VoxDaubTests` renders every brush, exports stems, round-trips the session state and writes PNG
snapshots of the UI.

## Where to change things

| You want to change… | File |
|---|---|
| Brushes: list, colours, parameters, render | `Source/Effects.cpp` |
| DSP (FDN reverb, stutter, pitch, throw, radio, tape, chop, dirt) | `Source/DSP.cpp` |
| Capture, strokes, undo, preview, stems, state | `Source/PluginProcessor.cpp` |
| Canvas, ruler, minimap, brush wheel | `Source/Canvas.cpp` |
| Palette, fonts, pigment textures, glyphs, icons | `Source/Theme.cpp` |
| Layout, cards, inspector, buttons | `Source/PluginEditor.cpp` |

## Known limitations

- Abyss and Halo use a granular pitch shifter: they have character, but they are not a Melodyne-style corrector.
- Keyboard shortcuts only reach the plug-in when its window has focus in some DAWs (e.g. Logic).

## Licence

AGPL-3.0, same as the original Bleu Vox / SauceVox FX. See [`LICENSE`](LICENSE).
Original work © skinboy.pro; VoxDaub changes © its contributors.
