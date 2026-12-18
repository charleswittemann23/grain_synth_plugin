# Granular Instrument

Granular Instrument is a JUCE VST3 that plays one sample as overlapping Hann-windowed grains. Load a WAV or AIFF, drag the two lower waveform handles to set the region, then click or drag in the waveform to place the amber Position marker. Play MIDI notes from a DAW track or MIDI keyboard. Double-click a knob to reset it, or edit the value beneath it. The Base Key menu shows both the note name and MIDI number.


## Outstanding To-Do
- troubleshoot macox | windows compatibility
- incorporate position based sequencer
- incorporate musician feedback as necessary for additional tooling.

## Install the macOS build

The supplied Release bundle targets Apple Silicon and macOS 12 or newer. Extract the VST3 archive and copy **Granular Instrument.vst3** into the per-user VST3 folder, `~/Library/Audio/Plug-Ins/VST3`, then rescan plug-ins in a native Apple Silicon VST3 host. The build uses a local ad hoc signature.

## Build from source

Use Xcode with the macOS SDK and JUCE 8.0.12. The project expects `JUCE/modules` next to `GranularInstrument.jucer`. Download the macOS archive from the [JUCE 8.0.12 release](https://github.com/juce-framework/JUCE/releases/tag/8.0.12), then put the extracted `JUCE` folder here. You can also link an existing JUCE 8.0.12 checkout, or run this from the directory containing `GranularInstrument.jucer`:

```sh
git clone --depth 1 --branch 8.0.12 https://github.com/juce-framework/JUCE.git JUCE
```

Open `GranularInstrument.jucer` in Projucer. Use **Save Project and Open in IDE** to regenerate the macOS exporter and open Xcode. You can also open the supplied `Builds/MacOSX/Granular Instrument.xcodeproj` directly. Edit C++ under `Source` and make changes to project settings or file membership in Projucer so they carry over when you regenerate the exporter.

In Xcode, select **Granular Instrument - VST3** and use **Product → Build**. The built VST3 is under `Builds/MacOSX/build/Debug` or `Builds/MacOSX/build/Release`, depending on the scheme configuration. To build Release from the command line:

```sh
xcodebuild -project 'Builds/MacOSX/Granular Instrument.xcodeproj' \
  -scheme 'Granular Instrument - VST3' -configuration Release \
  -derivedDataPath "$PWD/.build" ARCHS=arm64 CODE_SIGN_IDENTITY=- build
```

Find the bundle in `Builds/MacOSX/build/Release`. The exporter leaves plug-in installation to you. JUCE is available under its own licensing terms.

## Parameters and engine

| Stable ID | Parameter | Range | Default |
| --- | --- | --- | --- |
| `size` | Size | 5–500 ms at the Base Key with Tune at zero | 80 ms |
| `density` | Density | 1–80 grains per second per held note | 18 Hz |
| `position` | Position | 0–100% of the selected region | 35% |
| `tune` | Tune | −24 to +24 semitones | 0 st |
| `scatter` | Position Scatter | 0–100% | 0% |
| `timingScatter` | Timing Scatter | 0–100% | 0% |
| `space` | Space | 0–100% | 35% |
| `baseKey` | Base Key | MIDI 0–127 | C4 / 60 |
| `regionStart` | Region Start | 0–100% of the file | 0% |
| `regionEnd` | Region End | 0–100% of the file | 100% |

All nine values support host automation. A grain’s read increment combines the source-to-host sample-rate ratio with MIDI and Tune transposition. Transposing an octave up doubles its read speed and halves its lifetime, subject to a playback safety range of 2–500 ms and a transposition range of ±60 semitones. The Hann window reaches zero at either end. Grain settings are captured at launch. The renderer clamps at the last frame of the captured selection and uses at least two adjacent frames if automation collapses the selection. Crossed automation boundaries are treated in ascending order.

The engine allows 16 voices, 32 grains per voice, and 192 grains per instance. It steals the oldest released voice first, then the oldest held voice. Note-off and all-notes-off let existing grains finish. All-sounds-off stops the channel’s grains, with a short decay to avoid a click. Timing Scatter varies launch intervals by up to ±38%. Position Scatter varies starting positions by up to ±45% of the selected region. With Timing Scatter at 0%, Density sets even launch intervals regardless of Position Scatter. The two controls use independent, repeatable random sequences per note. Space pans mono grains with equal-power gains. Stereo grains preserve their source image at 0%, then shift their center and increase the side signal as Space rises. For more than two input channels, alternating source channels are averaged into left and right.

WAV and AIFF decoding supports up to 60 seconds, 1–8 source channels, and rates from 1 to 384 kHz, with separate 128 MiB limits on the encoded file and decoded float buffer. Invalid replacements leave the current sample available. The worker performs decoding, waveform generation, publication, and reclamation. Audio borrows the immutable asset for a single block, while the editor uses its own waveform cache and activity snapshots. Dust starts when the instrument renders a grain, including grains that end before the next editor update. The editor shows **Reduced motion** when macOS pauses the animation.

## Embedded state

The plug-in writes a single binary state block. Versions 1 and 2 contain a 36-byte header followed by UTF-8 APVTS XML, the UTF-8 display filename, and the exact original file bytes. Version 2 saves the two Scatter controls separately. When opening a version 1 project, the original Scatter amount is copied to both controls. The original `scatter` parameter ID now controls Position Scatter, so previous automation for that ID applies to Position Scatter. The header contains, in order:

1. Four literal bytes `GRAI`.
2. Four 32-bit little-endian integers for the schema version, XML byte count, filename byte count, and payload byte count.
3. One IEEE-754 binary64 little-endian sample rate.
4. Two 32-bit little-endian integers for frame and channel counts.

The encoded payload keeps the source file’s original format, byte order, and channel layout. The XML includes the normalized selection through Region Start and Region End. An empty sample has zero filename/payload lengths and zero sample metadata. An invalid container leaves the current state and sample available. If a valid container cannot decode its embedded asset, the restored parameters stay in effect and the previous sample remains available. With no previous sample, the instance stays silent. A valid state with no sample clears the current one. DAW project and host-managed preset portability depend on the host preserving the plug-in’s state block.

## Verification

The Release bundle was built on Apple Silicon with Xcode, generated a VST3 instrument manifest, and passed macOS code-signature verification. Loading the final bundle and saving a project in a DAW have been confirmed to be successful.
