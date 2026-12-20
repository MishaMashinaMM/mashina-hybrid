# MASHINA DRUM SAMPLER
**32-pad live sample firmware for the M-VAVE FM1.**

[Website](https://mishamashinamm.github.io/mashina-sampler/) · [Web Installer](https://mishamashinamm.github.io/mashina-sampler/webapp/installer/) · [Web Library](https://mishamashinamm.github.io/mashina-sampler/web-library/) · [Web Emulator](https://mishamashinamm.github.io/mashina-sampler/emu/) · [User manuals](https://mishamashinamm.github.io/mashina-sampler/manual/) · [Builds](https://github.com/MishaMashinaMM/mashina-sampler/actions)

## Features

- 32 shared samples in 479 KiB (490,496 PCM8 bytes); supported rates: 8, 11.025, 16, 22.05, 32 kHz. Starter bank: 32 original sounds at 11.025 kHz.
- G1/G2: two independent 16-pad groups with A/B sample layers, per-pad MIDI notes and separate or identical receive channels.
- Eight paired USER kits, 64 assignable MIDI CC macros, live mixer, tuning, humanization and FX.
- SEL switches group; LFO shows its sample-name grid; SEQ browses samples, PLAY auditions, REC opens CC macros (separate from GLO).
- USB and TRS MIDI, up to two Bluetooth MIDI controllers, FAT32 USB SMP4 bank loading and MSB1 complete musical backup restore without restarting.
- Adaptive ceiling of 60 sounding sample layers plus four fade slots. Native tests reached 60 dry, 48 with distortion, 40 with distortion and all sends. **Not a physical real-time polyphony guarantee.**
- Dedicated Web Library manages saved kits, samples, current performance and complete musical backups, including offline .MSB export for USB restore.
- No patterns, songs or internal sequencer.
- Shared red-orange accent (`#F2420C`) across the firmware display, Web Emulator, Web Installer and Web Library.

## Install v0.1
**Destructive flashing only.** Every install replaces the sample bank and resets kits, current performance, CC macros and global settings (including Bluetooth pairings). Back up using the Web Library matching your installed firmware. No compatibility or migration. Rebooting normally does not equal reflashing.

Open the [Web Installer](https://mishamashinamm.github.io/mashina-sampler/webapp/installer/) in Chrome or Edge over HTTPS, connect one FM1 by USB, allow SysEx and acknowledge the destructive-install warning. Keep USB and power connected. If interrupted, resume only with the exact same package. Device identity: `FM-1_920`.

For an offline install, download the latest successful **mashina-drum-sampler-web-installer** Actions artifact, extract everything, run `py -m http.server 8000`, then open http://localhost:8000. The archive includes the corresponding Web Library, emulator and manuals.

**Hardware-confirmed:** the complete backup → destructive firmware update → USB .MSB restore workflow was successfully tested on an FM1 on 20 December 2026. Real-time polyphony, Bluetooth stability and USB-stick compatibility can vary with the setup.

## USB complete backup and offline setup switching

1. In Web Library → BACKUP, read and save a complete backup (JSON), then choose **Export USB Backup (.MSB)**.
2. Copy the MSB to `MASHINA-DRUM-SAMPLER` in the root of a FAT32 USB stick. Keep the original JSON separately.
3. After flashing, or between performances, connect the stick through a compatible powered OTG adapter. On FM1 open GLO → USB STORAGE, press OCT+, select the MSB with PRESET, press OCT+ to load and again to confirm.
4. Wait for **BACKUP VERIFIED**. All eight kits, current performance, CC macros and the sample bank are restored and saved automatically, without restarting or a separate SAVE ALL.

Multiple distinctly named MSB files can share a stick; each is a complete musical setup. No computer or phone is needed to load them. Stop playing before switching. An SMP file replaces only samples and is not required for MSB restore. Global settings and Bluetooth pairings are not backed up; reconnect/reconfigure them after destructive flashing as needed. Keep power and USB connected during restore; interruption during writes may leave partial state.

## User manuals
[English](docs/MASHINA_MANUAL.md) · [Español](docs/MASHINA_MANUAL.es.md) · [日本語](docs/MASHINA_MANUAL.ja.md) · [Русский](docs/MASHINA_MANUAL.ru.md) · [Српски](docs/MASHINA_MANUAL.sr.md) · [हिन्दी](docs/MASHINA_MANUAL.hi.md)

[Build instructions](BUILDING.md) · [Development and flash map](docs/DRUM-SAMPLER-DEVELOPMENT.md) · [Polyphony results](docs/DRUM-SAMPLER-POLYPHONY.md)

## Provenance and license
Imported from the tested [MASHINA SEQUENCER sampler branch](https://github.com/MishaMashinaMM/mashina-sequencer/tree/e2fd9e6e9efc0f9a6afe31c986d31ec16fbb92a8) into this independent repository. Earlier Sequencer and upstream documents retained for development history are not current sampler manuals. The original repository is unchanged.

Based on [MASHINA DRUMS](https://github.com/MishaMashinaMM/mashina-drums-fw), [JIANT](https://github.com/juanjiant-bit/JIANT) and [Felucca](https://github.com/hugelton/Felucca). GPL-3.0; see [LICENSE](LICENSE), [LICENSING.md](LICENSING.md), and original source notices.
