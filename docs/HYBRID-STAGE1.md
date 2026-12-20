# HYBRID Stage 1 — development checkpoint

Build flag: `MASHINA_HYBRID=1` with the existing SAMPLER-only renderer.
The flag is intentionally off in inherited baseline builds so no SAMPLER
installer can silently acquire HYBRID behavior. The inherited physical
installer is blocked if this flag is enabled. This checkpoint is a
development branch with an emulator, native tests, and Web Library tests;
not a flashable release.

## Six instruments, one sample pool

- Track 1–6 default to MIDI channels 1–6; any channel or omni can be assigned.
- Root note defaults to MIDI 48 (C3); all tracks use the same 32-slot PCM8
  pool. The starter is 32 original pitched C3 samples at 11.025 kHz.
- GATED releases an individual played note with the existing de-click fade;
  ONE SHOT plays the complete sample, ignoring individual note releases.
- Sample, level, pan, pitch offset, velocity range/curve, onset offset and
  FX sends are independently stored for each logical instrument.
- All 27 panel keys are chromatic on the selected track; SEL/PRESET changes
  track, ENV edits settings, LFO displays the six-track overview, OCT±
  transposes the local keyboard. SEQ browses/auditions the sample pool.
- Same MIDI channel layers multiple tracks. MIDI Note Off and velocity-zero
  Note On release only the matching source/channel/note.
- Existing adaptive voice governor and 32-slot bank ownership remain.
  Real-time FM1 polyphony has not been measured.

## Storage and USB

The six records occupy the first six existing validated instrument records.
The unused record space remains reserved during this checkpoint; the sample
bank's 490,496-byte capacity and 120-sector boundaries are unchanged.
HYBRID uses distinct HYG1/HYK1 performance/USER record markers, layout
compatibility 15, SysEx capability HY/8 and HSB1 complete USB backup header.
SMP4 audio-bank files retain their portable sample-only format.

The Web Library exports a complete HYBRID JSON backup and .MSB file.
Use FAT32 folder `MASHINA-HYBRID`; the existing guarded two-pass transaction
preflights the entire backup, applies and saves the current performance,
eight USER setups, CC macros, and all samples without a restart. Same as
SAMPLER, hardware preferences and Bluetooth pairing credentials are not
included. A power interruption during actual writes can leave partial data.

## Not implemented in this checkpoint

Independent pitch/time preservation, granular playback, ADSR/filter
expansion, cross-synthesis, resampling, new hardware package identity,
hardware measurements and public site deployment. No installer is published.
