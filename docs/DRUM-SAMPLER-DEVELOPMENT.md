# MASHINA DRUM SAMPLER — development history

The original development branch started from the hardware-tested MASHINA SEQUENCER v1.0 main at 8e7e5211583f97daeba2f8a7ffbe0a856bde5532. The tested checkpoint e2fd9e6e9efc0f9a6afe31c986d31ec16fbb92a8 was imported into the independent mashina-sampler repository. The stages below describe the historical work, not the current installation instructions. The original SEQUENCER site is unchanged.

## Stage 1: remove sequence transport and measure

Remove runtime pattern/song/LIVE launch and their cache, record store, SysEx commands, synchronization and MIDI OUT pages from the hardware application. Direct pad input, BT/TRS/USB MIDI receive, source-scoped panic, A/B layer sound processing, existing FX and EQ, USER kit storage, and USB sample loading remain. Preserve the storage and dual-core guard logic.

The former 24 pattern/song sectors at 0x59000..0x70FFF join the sample bank after the original 96 logical sectors; total 120 sectors, 491008 usable PCM bytes with the current 512-byte SMP3 header. Sample writes are authorized only in the sample transaction, and sequence write mode is denied. App boundary unchanged for initial measurement. Layout compatibility marker bumped to 13 (clean install). No installer is produced.

64 configurable MIDI CC macro rows, channel-specific, existing 7-byte row format for now; current-performance storage grows by 224 bytes, still inside its reserved A/B geometry. SAMPLE selector is now learnable, with the present sample-slot range. Existing sequencer backup is not a compatible performance record for this checkpoint.

## Subsequent stages

- Measure and shrink app partition only after the production-size link and RAM report; do not consume app/config or protected flash.
- Define the sampler-specific portable bank and kit encoding for 32 sample slots and 32 independent pads with A/B layers. Preserve sample format validation and consider the Q19.13 cursor limit when expanding beyond 128 sectors.
- Route two controllers simultaneously by independent MIDI channel/note mappings; map both 16-pad banks, make the local keyboard bank selectable. Retain choke groups and source-scoped panic; simultaneous voices are a separate measured limit.
- Extend macro addressing to all 32 pads/layers; 64 configurable macros total. Add sample selection, remote kit recall, pad selection, mute/solo and a fixed common CC map without collisions.
- Update Web Library, USB .SMP handling, starter kit, emulator, manuals and installer after layout/protocol tests pass. Test both cores at 320 MHz, two BLE controllers, external CCs and repeated storage transactions. Only then package a separate firmware/repo.

## Stage 2: two groups and 32-slot bank

SMP4: 1024-byte header and 490496 PCM bytes, 32 descriptors. UDK8 kit: two UDG1 groups, each containing 16 independently mapped A/B pads, in a paired USER record (1184 bytes in the final protocol); eight USER kits remain. Firmware defaults to separate group receive channels 1 and 2; group MIX/tuning/sends and macro addresses are separate. Both groups are validated before recalling a kit. Current performance format and layout compatibility bumped; old banks and kits cannot be loaded directly. SEL switches groups, REC opens macros. Web bank codec updated; full web UI, emulator, sample browser and pad overview still pending. No installable package yet.

## Stage 3: panel navigation

SEQ lists the 32 shared samples, six at a time. SELECT or PRESET selects a slot; PLAY starts/stops a dry audition using the normal voice budget, independent of pad mapping. Size, rate, duration, enabled layer uses in the current kit and total PCM use are displayed. LFO opens the 4×4 current group pad overview and toggles groups on repeat press; ALGORITHM switches the displayed layer, PRESET selects a pad. Active pads briefly highlight. SEL switches groups globally, retaining pad/layer selection and the current page. REC opens CC macros. No panel hardware verification yet.

## Stage 4: adaptive 60-voice pool

Adopted the successful 28/32/48/60-voice matrix from the polyphony probe (run 50492720359). The sampler defaults to an adaptive maximum of 60 layer voices and 4 independent fade slots, starts at 16, retains one-core/ECO limits and weighted FX accounting. On the 60-voice build, native admission tests reached 60 dry / 48 distortion / 40 distortion + three sends. Native split parity, high fade slots, source-scoped release, simulated core failure and coherent peak master-gain safety passed. No kit, sample or layout changes. Host tests do not establish a physical real-time voice count.


## Stage 5: sampler-specific starter and Web Library

The starter is a deterministic, original 32-sound PCM8 collection at 11.025 kHz, with alternate voices in slots 17–32. Both groups start with 16 direct A-layer assignments. The 137372 PCM bytes plus 1024-byte header fit within the original 34 factory sectors at 0x71000–0x92FFF. Replacing the starter can use all 490496 PCM bytes of the expanded sample pool.

The Web Library negotiates protocol 7 (2892-byte current performance, 1184-byte paired kit records) and SMP4. Older SEQUENCER files are deliberately incompatible. A complete sampler backup contains eight saved USER kits, current performance including CC macros, and the full shared sample bank. Restore is verified but not globally atomic; current performance is restored to RAM and must be persisted with SAVE ALL. USB import uses a FAT32 root folder named MASHINA-DRUM-SAMPLER, containing one or more freely named .SMP files.

The original branch-only web workflow built the same 60-voice DSP as the device, checks all 32 starter slots, tests browser transfers and complete backup/restore against WASM, and emits isolated preview artifacts if tests pass. At that stage the physical installer was not yet published.


## Stage 6: first destructive hardware-test installer

FM-1_920, v0.1. The package contains the exact tested 60-voice renderer, SMP4 factory bank and a dedicated clean-install loader. Every completed installation, including reinstalling the identical build, invalidates both sampler layout markers (0xD6000/0xD7000) and the two global settings sectors (0xFC000/0xFD000) after full package CRC/chip-key checks. The first boot then initializes the owned kit/current-performance sectors and seeds USER 001. No migration or preservation mode. Unreferenced bytes outside the active bank need not be physically erased; they are not restored or addressable as old samples. The protected flash head/key and non-owned storage remain outside the reset allowlist.

CI gates the standalone installer on linked firmware checks, native storage and destructive-loader simulations, plus the actual WASM wire/backup tests. The archive includes an English hardware-test manual and matching Web Library; no publication to the SEQUENCER site. Hardware polyphony, Bluetooth and USB operation must still be verified physically.


## MSB1 USB musical backup
Portable binary export of the existing complete JSON backup. The 72-byte little-endian header contains magic MSB1, version 1, current length 2892, kit stride 1184, kit count 8, SMP4 file length, current CRC32, eight kit CRC32s, SMP4 file CRC32, reserved zero, and header CRC32. Payload: current performance, eight kit records (including zero/empty records), then sequence-zero SMP4 bank. Maximum 503,956 bytes; no new flash partition. No raw physical addresses or pairing/settings records. A sequential validation pass checks geometry, record semantics, current kit references, sample metadata and full payload CRC. The second pass checks the header and each record again and uses the existing guarded SMP4 writer and A/B kit/current commits. The current state is applied and saved before success is displayed. Complete restore remains non-atomic across records; failure during writes may require reloading the backup. Device and WASM use the same restore implementation. Physical USB timing has not yet been benchmarked.

**Hardware confirmation — 20 December 2026:** the user exported a full MSB backup from the Web Library, copied it into the required USB folder, destructively installed the new firmware, and successfully restored the backup directly from the stick. The tested firmware is main commit `dd9f5af4329c3bf3639f601580ef0239e8fbe555`, with all five CI jobs and Pages deployment successful (run 50622454520). REC is independent of GLO; GLO has eight hardware pages and seven in the emulator. No changes to firmware or storage formats were needed for this documentation update.
