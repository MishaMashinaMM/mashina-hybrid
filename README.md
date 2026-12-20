# MASHINA HYBRID

Development repository for a polyphonic, chromatically playable sample-based synthesizer for the M-VAVE FM1.

**Status: Stage 5 local keyboard layering hardware-test branch.** The opt-in HYBRID engine has six chromatic tracks, a turquoise UI, a 32-sample C3 starter, an independent portable backup identity, and a destructive-only test installer (FM-1_924). CLASSIC/STRETCH/GRANULAR playback, independent 25–400% time control, reverse and gated loops, cropping, ADSR, envelope-modulated low/high-pass filtering, per-track LFO and stronger sample-on-sample AM/RM/PM/FOLD with independent modulator tuning. Track selection uses changed-region rendering. GLO > KEYBOARD selects SELECTED, ALL, or LINKED for the panel keys; external MIDI routing is unchanged. The global keyboard mode is included in SAVE ALL and complete HSB2 backups. Complete USB backup restoration was verified by the user on v0.2; this build retains HSB2 and imports those backups. Actual CPU load and the new sound modes still need hardware testing. See [hardware test instructions](docs/HYBRID-HARDWARE-TEST.md) and [Stage 1 development notes](docs/HYBRID-STAGE1.md).

## Foundation

Imported from [mashina-sampler main at 1302585](https://github.com/MishaMashinaMM/mashina-sampler/commit/1302585ad499fae2f287c9300814156835770a63), the hardware-confirmed USB complete-backup checkpoint. SAMPLER remains unchanged.

- Shared 32-slot sample pool and validated flash boundaries.
- USB FAT32 bank loading and complete musical backup restoration without restart.
- MIDI, CC macros, sample playback, DSP, emulator, installer and Web Library infrastructure.
- Existing native and WASM tests and original licensing/provenance.

## Ready-made Web Library sample banks

The Samples tab has a bank picker for Factory (32 short sounds), Sustained test (first six slots have 4-second tones) and Instrument textures (32 new bass, key, pad and pluck samples). All are original signed PCM8 samples at 11.025 kHz, rooted at C3. Stage, audition and write directly over USB MIDI, or export an SMP bank. No firmware change or reflash is needed for these collections. [Bank details and loading instructions](docs/HYBRID-SAMPLE-BANKS.md).

## Development targets

1. Six independent chromatic instrument tracks sharing 32 sample slots; configurable root note, MIDI channel, levels, gate, velocity range, FX sends and weighted polyphony. ADSR expansion and real-time measurements remain pending.
2. Classic, duration-preserving stretch and granular playback.
3. Cross-track audio modulation: AM/RM, FM/PM, envelope-following and filter modulation.
4. Per-track/per-voice routing and algorithms.
5. Internal resampling into new slots.

USB complete backup/restore is part of Stage 1, including sample data, instrument configurations, modulation routing when implemented, current performance, CC macros and explicitly defined global settings. The inherited SAMPLER MSB currently excludes global settings and Bluetooth pairings. HYBRID should use its own validated storage/backup identity. Destructive clean installation only; preserve flash protection and do not add legacy migration.

Stage 2 builds an isolated installer, emulator and Web Library in Actions artifacts; no public Pages deployment or stable release until physical hardware confirmation. The original SAMPLER CI is kept as a reference.

[Original SAMPLER README](docs/SAMPLER-BASELINE-README.md) · [Original CI](docs/SAMPLER-BASELINE-CI.yml) · [License](LICENSE) · [Licensing and attribution](LICENSING.md)
