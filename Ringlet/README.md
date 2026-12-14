# Ringlet

A port of the Mutable Instruments Rings resonator to the **Akai MPC Sample**, as a Knob FX.

Feed it drums or samples and they ring a tuned modal, string or FM resonator. Rings' own onset detector listens to the incoming audio and strums the resonator on each transient, so the input is the exciter.

**Status:** tested on an MPC Sample running the latest firmware as of 14/12/2026, with no problems found. It also passes the SDK's validator and host simulator. A crash in a plugin restarts the MPC, so try new versions on a scratch project first.

## Install

1. Update the MPC Sample to firmware 1.4 or later.
2. In MIDI Config, turn on **Dev Enhancements (Beta)** and **Custom Plug-In Support**.
3. Put the MPC in SD Card Access mode and copy the `Kris Jenkins - VST - Ringlet` folder into `VST2 Plugins` on the microSD card.
4. Ringlet appears at the bottom of the Knob FX (and Input FX) list.

## Controls

| Knob | Normal     | With SHIFT |
| ---- | ---------- | ---------- |
| 1    | Pitch      | Damping    |
| 2    | Structure  | Model      |
| 3    | Brightness | Mix        |

- **Pitch:** the resonator's note, in semitones (MIDI 24–84). Knob FX get no MIDI, so this is a tuned drone rather than a playable voice.
- **Model:** Modal, Sympathetic, String, FM, Quantized Sympathetic, String + Reverb.
- **Fixed:** Position 50%, Polyphony 2.

Programs: **Bell**, **Strings**, **Gong**.

## Differences from the module

- No V/OCT or MIDI pitch: pitch comes from the knob.
- No strum input: strums come from onsets in the incoming audio.
- No internal exciter: the audio input is the exciter.
- Only six knobs, so Position, Polyphony, chord and FM are fixed.
- Runs at 44.1 kHz, so reverb and chorus times are about 9% longer than on the module.

## Credits

Rings DSP and stmlib by Emilie Gillet, MIT licence. The only change to the upstream DSP is `kSampleRate` 48000 → 44100 in `rings/dsp/dsp.h`.

Ringlet is not affiliated with or endorsed by Mutable Instruments.

Source: https://github.com/krisajenkins/mpc-sample
