# MASHINA DRUM SAMPLER — User manual
v0.1 · FM-1_920 · USB complete backup restoration verified on hardware.

## 1. Installation
**Every firmware installation is destructive, even reinstalling the same version.** The sample bank, eight kits, live performance, CC macros and global settings (including Bluetooth pairings) reset. Back up wanted data with the Web Library for your currently installed firmware. There is no backward compatibility or migration.

Open the Web Installer in Chrome or Edge over HTTPS (or localhost for the downloaded archive). Connect exactly one FM1 with a USB data cable, close other MIDI applications, allow MIDI/SysEx permission, complete the backup acknowledgment and press Install. Keep power and USB connected until completion. If interrupted, resume using the same package; for a different firmware's interrupted loader, finish its original package first. Boot identity should be FM-1_920. The first kit USER 001 contains 32 starter sounds; USER 002–008 are empty. Normal power-cycling does not erase saved data. Before flashing, save the complete JSON backup and export an .MSB (see section 7). After flashing, load the .MSB directly from USB to recover your musical setup; reconnect Bluetooth controllers and reconfigure any system preferences as needed.

## 2. Play and select sounds
G1 and G2 each have 16 pads; both groups reference the same 32 sample slots. Each pad has two independently enabled sample layers, A/B. The starter plays one layer per pad, G1 on MIDI CH1 and G2 on CH2, both using notes 36–51. Connect USB MIDI, TRS MIDI or up to two Bluetooth MIDI controllers. Configure the controller channels and notes to match the groups. Change group receive channels in GLO → MIXER. Both groups may use the same channel; overlapping note mappings can trigger both. Each saved kit holds both groups' pad/layer assignments.

| Control | Function |
|---|---|
| SEL | Switch G1/G2 without leaving the current page. |
| LFO | Show the selected group's 4×4 pad/sample-name grid; press again to switch group. |
| PRESET / ALGORITHM | Select pad / displayed A or B layer on pad pages. |
| SEQ / PLAY | Browse the shared samples with SELECT or PRESET; PLAY starts or stops dry audition. |
| ENV | Cycle PAD MAP, MIX, VELOCITY, PERFORMANCE; SELECT changes page, K1–K4 edit visible fields. |
| EDIT | Sample-specific sound editing. |
| FX | Pad sends and shared distortion, delay, reverb, chorus pages. |
| ARP | Humanization, hit alternation and layer bank modes. |
| GLO | Eight hardware pages: mixer, pad mixer, tuning, sends, EQ, system, Bluetooth and USB storage. SELECT changes pages. |
| REC | Open/close MIDI CC macros (outside SAVE). |
| SAVE | USER kit operations and separate SAVE ALL / LOAD ALL performance tools. |
| HOME | System menu; return to performance view. |
| GLO + OCT− | Panic (all notes off). |

On ENV → PAD MAP, K1 edits the MIDI note, K2 pad enable, K3 sample assignment. ENV → MIX sets layer enable, level, pan and pitch. VELOCITY controls the response range, curve and offset. PERFORMANCE contains choke, retrigger and related pad settings. Follow the on-screen labels for additional controls.

## 3. Samples
SEQ displays slot name, rate, duration, bytes and current-kit layer usage. PLAY auditions the sample without changing a pad assignment. Moving the browser selection or leaving the sample screen stops audition.

The 32 fixed slots share **490,496 bytes (479 KiB) of PCM8 audio**. Rates: 8, 11.025, 16, 22.05 and 32 kHz. At 11.025 kHz this is about 44.5 seconds of total mono audio; higher rates use more bytes per second. The starter bank uses 11.025 kHz. Kits reference slot numbers: changing a slot or replacing the entire bank changes every kit that references it.

## 4. MIDI CC macros
Up to 64 channel-specific mappings are available for supported pad/layer and global parameters. Open REC (independent of GLO), press OCT+, then send a CC from your controller. Navigate to the desired group, pad, layer and parameter page; turn the target knob to capture the destination. The macro page returns automatically on capture. PRESET selects a row; ALGORITHM enables/disables it, K1 selects continuous/toggle mode, K2/K3 set the low/high limits, and K4 reverses the response. OCT− starts deletion, OCT+ confirms (OCT− cancels). Use SAVE ALL to persist mappings. Do not confuse CC numbers with note numbers; a MIDI controller must send the correct message type and channel.

## 5. Kits and performance storage
SAVE → USER: PRESET or K1 selects slot 001–008; K2 selects LOAD, K3 ERASE, K4 SAVE; OCT+ confirms. For occupied slots heed the overwrite/erase confirmation. In the name dialog, SELECT/ALGORITHM moves the cursor; PRESET or K knobs change the character. OCT+ confirms, OCT− cancels. A kit contains the settings of both groups, not copies of the shared samples.

Turn SELECT on SAVE to the performance tools page. K1 selects SAVE ALL and K2 LOAD ALL; OCT+ confirms. These persist/recall current performance, including group channels, mixer and macros. Release all held notes and stop external playback during save/load. Test persistence with a normal restart, not another destructive flash.

## 6. Web Library
Use Chrome/Edge with MIDI SysEx permission, USB data connection and the matching DRUM SAMPLER Library. Android Chrome needs a phone supporting USB host/OTG; keep the browser visible and phone awake. Bluetooth is for MIDI playing, not sample-bank transfer.

- **USER:** manage eight paired kits. Read the device first. Import/export compatible kit JSON collections; staged changes do not reach FM1 until written.
- **SAMPLES:** read FM1, import audio, select conversion rate and fill the fixed slots. Save a JSON collection or export a complete USB .SMP bank (SMP4). A write replaces the entire bank; export the old collection before replacing it.
- **BACKUP:** Read and save complete backup combines the eight kits, live performance/CC macros and audio. Hardware Bluetooth pairings and system preferences are not part of this musical backup. Open a matching backup then write it to the device. Individual writes are verified, but full restore is not globally atomic. Use SAVE ALL after restoring live performance to RAM.

## 7. USB-stick banks and complete backups
Export the complete SMP4 bank in the Library. Format the stick as FAT32, put one or more freely named .SMP files in the root folder `MASHINA-DRUM-SAMPLER`. Use a compatible externally powered OTG adapter. Open GLO → USB STORAGE and press OCT+ to enter host mode; follow the display for selecting/loading the bank. OCT− exits host mode. Never attach a computer while the FM1 is in USB host mode. Old SMP3 banks and SEQUENCER backups are incompatible.

For a complete setup, open BACKUP in the Web Library, read/save a complete backup or open an existing DRUM SAMPLER JSON backup, then choose **Export USB Backup (.MSB)**. No device connection is needed to convert an existing backup. Copy the .MSB to `MASHINA-DRUM-SAMPLER` in the FAT32 root; .SMP files are optional. Keep the JSON separately. You can carry several distinctly named MSB backups on one stick and load a different complete musical setup between performances. The USB browser prefixes each name with SMP (samples only) or MSB (all eight kits, shared samples, current performance and CC macros). Select the MSB with PRESET, press OCT+, and confirm the replacement. Stop external playback and release all keys. Wait for BACKUP VERIFIED: the firmware checks the whole file before writing, verifies the writes and automatically saves the current performance. No restart or separate SAVE ALL is required. Bluetooth pairings and other system preferences remain unchanged. Keep power and the stick connected until completion; a failed restore after writes begin can leave partial data. Retry from the same valid backup. The regular RESTORE LAST preference still governs what loads at a later normal boot.

## 8. Polyphony and emulator
The adaptive ceiling is 60 sounding **layer voices**, plus four short fade tails. A dual-layer hit can use two voices. The native DSP admission tests reached 60 dry, 48 with distortion and 40 with distortion and all sends. These are not measured physical audio limits. Test 2 cores at 320 MHz with Bluetooth enabled: both controllers, same-channel maps, overlapping long samples, CC movements, effects, note release from each source and saving/loading.

The Web Emulator runs the sampler firmware in your browser using WASM and simulated flash. Switch on, operate the on-screen FM1 controls and use the MIDI input panel. Bluetooth simulation does not establish real radio links. Emulator backups are browser-state backups, not Library backups of physical FM1 units. The complete USB backup/flash/restore workflow has been confirmed on a physical FM1. Test real-time audio capacity, Bluetooth stability and USB-stick compatibility with your own setup.
