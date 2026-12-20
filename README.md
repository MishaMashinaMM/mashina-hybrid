# MASHINA HYBRID

Development repository for a polyphonic, chromatically playable sample-based synthesizer for the M-VAVE FM1.

**Status: source foundation only — not an installable HYBRID firmware.** The imported SAMPLER firmware, build tools, web components and reference documentation still describe DRUM SAMPLER. Do not flash an inherited sampler package as HYBRID.

## Foundation

Imported from [mashina-sampler main at 1302585](https://github.com/MishaMashinaMM/mashina-sampler/commit/1302585ad499fae2f287c9300814156835770a63), the hardware-confirmed USB complete-backup checkpoint. SAMPLER remains unchanged.

- Shared 32-slot sample pool and validated flash boundaries.
- USB FAT32 bank loading and complete musical backup restoration without restart.
- MIDI, CC macros, sample playback, DSP, emulator, installer and Web Library infrastructure.
- Existing native and WASM tests and original licensing/provenance.

## Development targets

1. Six independent chromatic instrument tracks sharing 32 sample slots; configurable root note, MIDI channel, levels, envelopes, and weighted polyphony.
2. Classic, duration-preserving stretch and granular playback.
3. Cross-track audio modulation: AM/RM, FM/PM, envelope-following and filter modulation.
4. Per-track/per-voice routing and algorithms.
5. Internal resampling into new slots.

USB complete backup/restore is part of Stage 1, including sample data, instrument configurations, modulation routing when implemented, current performance, CC macros and explicitly defined global settings. The inherited SAMPLER MSB currently excludes global settings and Bluetooth pairings. HYBRID should use its own validated storage/backup identity. Destructive clean installation only; preserve flash protection and do not add legacy migration.

Production firmware identity, data formats, UI and public distribution must be adapted and tested before any HYBRID package is published. The original SAMPLER CI is kept as reference and is not active in this repository.

[Original SAMPLER README](docs/SAMPLER-BASELINE-README.md) · [Original CI](docs/SAMPLER-BASELINE-CI.yml) · [License](LICENSE) · [Licensing and attribution](LICENSING.md)
