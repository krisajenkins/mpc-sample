# Rings on the MPC Sample: feasibility report

Dec 13, 2026 · @Kris Jenkins

## Verdict

> **Update, 14/12/2026:** Ringlet has now been tested on a real MPC Sample running firmware 1.4.0, and works with no problems found. The report below has been updated to match. On-device CPU use has not been measured yet.

**Feasible, and mostly done already.** A stripped-down Rings runs inside the MPC Sample's new plugin system as a Knob FX (an audio effect), not as a playable instrument. As a test I built a proof of concept called **Ringlet** with Akai's SDK. It cross-compiles for the MPC Sample (arm64) and passes the SDK's validator and host simulator with no failures. It has since been tested on a real MPC Sample (firmware 1.4.0) and works.

I found no existing Rings port for the MPC Sample. The nearest things are original-design resonator effects for the bigger MPCs, and paid or free Rings ports on desktop and iPad.

| Question | Answer |
| --- | --- |
| Can Rings' DSP run on the device? | Yes. The CPU is far more than Rings needs. |
| Does the SDK allow it? | Yes, as an effect only. The MPC Sample doesn't load instrument plugins. |
| Can it be played from the pads like a synth? | No. Effects get no MIDI, so pitch comes from a knob. |
| Licence OK? | Yes. Rings and stmlib are MIT; credit Emilie Gillet. |
| Already done by someone? | Not as of 13 Dec 2026. |
| Effort | Proof of concept: done. Hardware test: passed. Polished release: about 1–3 days. |

## The MPC Sample's plugin support

Firmware 1.4 (released 24 Nov 2026) added **Dev Enhancements (Beta)** in MIDI Config, which loads third-party effects built with inMusic's MIT-licensed **MPC Plugin Builder SDK** (v1.1 at the time of writing). The rules that matter for Rings:

- **Effects only.** Plugins appear at the bottom of the Knob FX (and Input FX) list. Instrument plugins load on the bigger MPCs but not on the Sample.
- **Six parameters.** Three on the knobs, three more while holding SHIFT, mapped in `plugin.json`. There is no plugin screen. Any other parameter is frozen at its default or program 0's value.
- **No MIDI to effects.** The host sends effects no notes at all, and MIDI a plugin sends out is thrown away. Transport (tempo and position) does reach effects.
- **Audio format.** 44.1 kHz fixed, 32-bit float, stereo in and out, processed in place, with blocks of 32–512 frames.
- **Format.** A Linux shared library using the VST 2.4 ABI, loaded in-process with no sandbox, so a crash takes the MPC down with it. Install by copying the folder to `VST2 Plugins` on the microSD card in SD Card Access mode.
- **Hardware.** Community sources report a Rockchip RK3566 (4× Cortex-A55 at 1.8 GHz), 2 GB RAM and a PREEMPT\_RT kernel. The SDK targets Cortex-A55 for 64-bit builds.

There are two repos, `mpc-plugin-builder-sdk` and `mpc-plugin-vibecode-sdk`. They share the same framework and tools; the vibecode one adds a Docker toolchain and firmware helper. Either works.

## Rings, technically

- About 3,500 lines of C++ DSP in `pichenettes/eurorack/rings/dsp`, plus a few files from `stmlib`. All MIT.
- Built for a 168 MHz Cortex-M4F (STM32F405) running at 48 kHz in 24-sample blocks, with up to 4-voice polyphony and six resonator models (Modal, Sympathetic, String, FM, Quantized Sympathetic, String + Reverb).
- Memory: a 64 KB reverb buffer and small lookup tables, so nothing to worry about.
- Every frequency constant derives from one `kSampleRate`, so moving to 44.1 kHz is a one-line change.
- Crucially for an effect, Rings already supports **audio input as the exciter**, with an **onset detector that strums on transients** in the input. That is exactly the Knob FX use case: drums or samples go in and ring the resonator.

## Proof of concept: Ringlet

What I built:

- Upstream Rings DSP and stmlib, unmodified apart from `kSampleRate` 48000 → 44100, compiled as one file into an SDK effect.
- Stereo in → mono sum → Rings' noise gate → onset strummer → `rings::Part` → odd/even strings out to L/R → dry/wet mix.
- Host blocks are split into 24-frame chunks, matching Rings' internal block size. This adds no extra latency.
- Knob map: **Pitch, Structure, Brightness**; with SHIFT: **Damping, Model, Mix**. Fixed: Position 50%, Polyphony 2.
- Three programs: Bell, Strings, Gong.

Results on my build machine:

| Check | Result |
| --- | --- |
| arm32 + arm64 build (Zig, glibc 2.27 symbols) | OK, 304 KB arm64 library |
| SDK validator (structure, uid, Knob FX mapping) | 0 errors, 0 warnings |
| Host simulator: blocks of 32/512, param sweep, state round-trip, in-place, silence | 19/19 pass |
| Desktop CPU per 128-frame block, all models, polyphony 1–4 | about 0.6–1.3% average, about 5% worst block |
| String + Reverb at polyphony 4 | one warning: tiny denormal values in the reverb tail during silence (easy fix) |

**CPU on the device (estimate, not measured).** The SDK says to expect the MPC to be 10–40× slower than a laptop, which would put Ringlet at roughly 6–50% of a block at the very worst. The more useful reference is that Rings runs in real time on a 168 MHz microcontroller, and a 1.8 GHz Cortex-A55 core is many times faster than that. Expect a single-digit percentage of one core. Firmware 1.4's system resource monitor will confirm it on the hardware.

The build zip and source zip are attached in the chat.

## What a Knob FX version loses

| Rings feature | On the MPC Sample |
| --- | --- |
| V/OCT and MIDI pitch | **Lost.** Pitch is a knob, so it's a drone or tuned resonator rather than a melodic voice. |
| Strum input | Replaced by onset detection on the incoming audio, which works well on drums. |
| Internal exciter (noise burst) | Not useful without triggers; the input is the exciter. |
| Chords / Sympathetic tunings | Kept, but fixed unless one of the six knobs goes to Chord. |
| Position, Polyphony, FM, CV modulation | Only six knobs, so most of these are fixed. |
| "Disastrous Peace" easter egg (string synth) | Needs notes, so it's left out. |

### Ways to recover pitch control

1. **Scale-quantized Pitch knob.** Snap to a key and scale so turning it stays musical.
2. **Follow the input's pitch.** Track the pitch of the incoming audio (as Pitch Snap does), so a melodic sample rings at its own notes.
3. **Key/chord listening.** Like Groundswell's Conch: hear the key and ring in-key chords.
4. **Tempo-locked strums.** Use the transport to strum on 8ths or 16ths instead of, or alongside, onsets.

## Has anyone already done it?

I checked the Sample Mods Knob FX catalog (about 90 entries), the awesome-mpc-sample list, and a GitHub search across repos and code. **No Rings port for the MPC Sample or the other MPCs turned up.** Closest relatives:

- **Conch** (Groundswell): an effect for the bigger MPCs with tuned sympathetic resonators ringing at the detected key or chord. It's an original design, not Rings code, and doesn't appear to ship a Knob FX mapping.
- **Grit** (GreasyCratez): an instrument for the bigger MPCs whose modal resonator follows Rings' method, written from scratch. It doesn't run on the Sample.
- **SweetRes** (in "MPC Custom VST"): a tuned resonant filter Knob FX, not physical modelling.
- **MPC Plaits**: a VST2 instrument for the bigger MPCs, so Mutable code has already been carried onto the platform.
- Off the MPC: Softube's licensed Rings, Annulus (free desktop plugin), RingsFX (iPad AUv3, works as an effect) and STRIKE (Max for Live). None of them target the MPC.

The SDK only became public in late November, so this could change soon. If you want to be first, it's worth moving quickly.

## Risks and caveats

- **Hardware testing so far.** Tested on an MPC Sample running firmware 1.4.0 with no problems found, but that's one unit and one session. A plugin crash restarts the MPC, so try new versions on a scratch project first.
- **Beta platform.** Both the SDK and firmware are labelled beta, and the plugin ABI or knob behaviour could change.
- **Input level and onset threshold.** Rings was tuned for Eurorack levels. A hidden input-gain stage, and possibly a sensitivity knob, will probably be needed.
- **44.1 kHz retune.** Pitches are correct, but reverb and chorus times come out about 9% longer than on the module. That's barely audible, and can be fixed by scaling the delay constants if wanted.
- **Naming.** The code is MIT, but don't call the product "Rings" or "Mutable Instruments". Use your own name and credit Emilie Gillet in the README.
- **Knob FX scope.** It processes only lit pads (or Input FX), and SHIFT+B3 Flatten can render the result into a sample, which is handy for resampling resonant hits.

## Recommended next steps

1. ~~Copy the Ringlet folder to `VST2 Plugins` on the Sample's microSD, turn on Dev Enhancements and Custom Plug-In Support, and test it on a drum loop.~~ Done 14/12/2026: works on firmware 1.4.0. Still to do: check the resource monitor.
2. Decide the six knobs. A suggested final map: Pitch (scale-quantized), Structure, Brightness | Damping, Model, Mix, with Position and Polyphony fixed.
3. Add input gain or onset sensitivity, fix the denormal flush, and decide on pitch-follow vs. a fixed pitch.
4. Rename it, write the README and credits, and publish it to GitHub and Sample Mods.

## Sources

- inMusic, MPC Plugin Builder SDK (GitHub, v1.1): README, docs/knob-fx.md, docs/supported-devices.md, docs/host-contract.md
- Akai, MPC Sample 1.4.0 Release Notes and User Guide v1.4.0
- Emilie Gillet, pichenettes/eurorack (rings, stmlib)
- awesome-mpc-sample (GitHub), Sample Mods catalog, Groundswell MPC plugins, GreasyCratez/Grit
- Press: The FADER, DJ Mag, Sound On Sound, MATRIXSYNTH coverage of firmware 1.4
