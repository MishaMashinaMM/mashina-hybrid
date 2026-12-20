# MASHINA HYBRID v0.1-test1
First experimental FM1 hardware build — product ID **FM-1_921**, loader ota-FM-1_921.

## Install
- Before flashing, export a complete backup with the Web Library for the firmware currently on the FM1. Keep that backup and a known-good recovery package. HYBRID does not import old firmware backups.
- This is destructive every time: it replaces musical data, global settings and pairings. There is no migration. Do not use a valuable unbacked-up device.
- Extract the **entire** installer archive. On Windows, open a terminal in the extracted directory and run `py -m http.server 8000`. Open http://localhost:8000 in Chrome or Edge. Do not double-click individual HTML files.
- Connect exactly one FM1 over a data USB cable; close any MIDI applications. Allow SysEx, acknowledge the warning and press Install. Keep power and USB connected until the installer confirms the identity.
- If interrupted, resume using the **same exact archive**. Do not substitute a package from another firmware.
- The build uses the proven sampler erase allowlist and a distinct HYBRID clean tag. Firmware, loader and emulator must agree on the format. This does not establish physical hardware performance.

## Initial smoke test
1. Verify the MASHINA HYBRID turquoise splash and USB MIDI port name. Play the panel keys; the default tracks use six of the 32 original pitched C3 samples.
2. Use SEL/PRESET to select each track, and OCT−/OCT+ to change the local keyboard octave. Check the chromatic interval. Long-pressing a note cannot extend a finite sample.
3. Test MIDI channels 1–6 independently. On the ENV track page assign the same MIDI channel to several tracks, then play chords. Use ENV repeatedly to navigate track/mix/velocity/performance pages. LFO opens the six-track overview. SEQ browses samples; PLAY auditions.
4. Test GATED (key release ends a voice) and ONE SHOT (key release does not end a voice) on the track page. Test two notes held, then release just one. Change sample slot and ROOT; verify the expected pitch.
5. Test SAVE ALL and reboot. Confirm that the selected instrument setup and samples are still present.

## Polyphony: report what you observe
Use GLO > SYSTEM to read CPU %, POLY (active voices / physical ceiling), and weighted work / available budget. K1 changes load mode; start with the full-performance mode. The adaptive 60-voice pool is a ceiling, not a measured guarantee.

In Web Library > SAMPLES, select Sustained test and stage the bank, then Write to FM1. The first six slots contain four-second steady C3 sounds. Assign those sounds (or one common slot for a controlled test) to the tracks in use, all on the same MIDI channel. Turn down levels to avoid clipping, turn off effects and EQ for the initial test. Play overlapping low/middle-register notes. Short factory sounds alone are not suitable for sustained-chord measurements.

| Active tracks on one channel | Held keys | Requested voices |
| --- | --- | --- |
| 1 | 4 / 8 / 12 | 4 / 8 / 12 |
| 2 | 4 / 6 / 8 | 8 / 12 / 16 |
| 4 | 2 / 3 / 4 / 6 | 8 / 12 / 16 / 24 |
| 6 | 2 / 3 / 4 / 6 | 12 / 18 / 24 / 36 |

Repeat each group several times, pause if there is crackling or persistent noise, and record the highest clean result, CPU and POLY. Repeat with typical FX. The governor may change its admission budget as it measures load. Notes can also finish naturally because samples are finite. The host tests cannot measure the real FM1's CPU or shared flash-cache performance.

## USB bank and complete backup
1. Open Web Library from the installer. Connect FM1 and read all data before editing. Export a JSON backup plus complete .MSB.
2. Copy .MSB to the FAT32 stick's root folder `MASHINA-HYBRID`. Sample-only BANK.SMP files use the same folder.
3. Connect the stick via a compatible powered OTG adapter. On FM1 select GLO > USB STORAGE, OCT+ to browse, PRESET to select .MSB, then OCT+ twice to confirm. Wait for BACKUP VERIFIED. Do not disconnect power or USB. The restore should not reboot.
4. Confirm samples, all eight USER slots, six instrument mappings, current performance, and CC macros. System preferences and pairing credentials are not in .MSB. The sample-only SMP4 format is portable, but old complete backups are not.
5. When complete, reboot manually to confirm persistence.

## Known scope
Classic variable-rate sample playback only. Pitch and duration are coupled. No granular playback, independent stretch, cross-synthesis or resampling in this build. Six logical tracks use the existing reserved sampler record geometry. Report the installer log and test observations before moving to the next DSP stage.
