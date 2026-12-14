# Ringlet (proof of concept)

A stripped-down port of the Mutable Instruments Rings resonator as an MPC Sample Knob FX,
built with the MPC Plugin Builder SDK (v1.1). Untested on hardware: it builds for arm32/arm64
and passes the SDK host simulator and validator.

Knobs: Pitch, Structure, Brightness. SHIFT: Damping, Model, Mix.
Hidden (fixed on the MPC Sample): Position 50%, Polyphony 2.

The audio input is the exciter; strums come from Rings' own onset detector on the input.
No MIDI reaches Knob FX, so pitch comes from the knob.

Credits: Rings DSP and stmlib (c) Emilie Gillet, MIT licence (see src/rings, src/stmlib/LICENSE).
Only change to upstream DSP: kSampleRate 48000 -> 44100 in rings/dsp/dsp.h.
Build: python tools/build.py <path-to-Ringlet> from the SDK folder.
