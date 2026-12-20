# MASHINA HYBRID v0.4-test1
Local keyboard layering hardware-test build — product ID **FM-1_924**, loader ota-FM-1_924.

## Install
- Before flashing, export a complete backup with the Web Library for the firmware currently on the FM1. Keep that backup and a known-good recovery package. HYBRID imports its own v0.2 HSB2 complete backups; other MASHINA firmware backup formats remain incompatible.
- This is destructive every time: it replaces musical data, global settings and pairings. There is no migration. Do not use a valuable unbacked-up device.
- Extract the **entire** installer archive. On Windows, open a terminal in the extracted directory and run `py -m http.server 8000`. Open http://localhost:8000 in Chrome or Edge. Do not double-click individual HTML files.
- Connect exactly one FM1 over a data USB cable; close any MIDI applications. Allow SysEx, acknowledge the warning and press Install. Keep power and USB connected until the installer confirms the identity.
- If interrupted, resume using the **same exact archive**. Do not substitute a package from another firmware.
- The build uses the proven sampler erase allowlist and a distinct HYBRID clean tag. Firmware, loader and emulator must agree on the format. This does not establish physical hardware performance.

## Initial smoke test
1. Verify the MASHINA HYBRID turquoise splash and USB MIDI port name. Play the panel keys; the default tracks use six of the 32 original pitched C3 samples.
2. Use SEL/PRESET to select each track, and OCT−/OCT+ to change the local keyboard octave. Check the chromatic interval. In forward/reverse mode a finite sample ends naturally; gated loop modes continue while a key is held.
3. Test MIDI channels 1–6 independently. On the ENV track page assign the same MIDI channel to several tracks, then play chords. Use ENV repeatedly to navigate track/mix/velocity/performance pages. LFO opens the six-track overview; press LFO again for the selected instrument’s LFO controls. SEQ browses samples; PLAY auditions.
4. Test GATED (key release ends a voice) and ONE SHOT (key release does not end a voice) on the track page. Test two notes held, then release just one. Change sample slot and ROOT; verify the expected pitch.
5. Test SAVE ALL and reboot. Confirm that the selected instrument setup and samples are still present.

## Built-in keyboard routing
Open GLO and turn SELECT to KEYBOARD. Turn K1 to choose:
- **SELECTED:** only the selected enabled track plays (default).
- **ALL:** all enabled tracks play each panel note, regardless of MIDI RX.
- **LINKED:** all enabled tracks with the same RX setting as the selected track play. ANY links only to other ANY tracks.
The highlighted track numbers show the active targets; the underline marks the selected track. PRESET changes the selected track. ALL and LINK appear in the instrument header on editing pages. Disabled tracks are excluded; each instrument retains its own sample, root, playback mode and effects. External USB, TRS and Bluetooth MIDI use their existing RX routing.
Hold two keys, release one, then change routing/track/octave while holding the second. The remaining key must release its original voices when lifted (one-shots continue normally). Each layered note requests one voice per enabled target, subject to the adaptive polyphony budget.
The mode is global: SAVE ALL and complete backups retain it; individual USER setups do not change it. Older HSB2 backups restore SELECTED.

## Editing sounds while playing
Press EDIT repeatedly (or turn SELECT) to navigate the five pages. PRESET selects a track without leaving the page.
- **Playback:** CLASSIC changes both pitch and length. STRETCH uses overlapping grains with independent pitch and transport. GRANULAR adds controllable grain scatter. Choose forward, reverse, loop or reverse loop, and crop using START/END.
- **Time/grain:** TIME 25–400% controls the duration relative to the cropped sample. Turning TIME away from 100% while in CLASSIC automatically selects STRETCH. Explicitly selecting CLASSIC resets TIME to 100%. The TIME page footer shows the active engine. Long gated loops continue until key release; use forward/reverse ONE SHOT to compare finite duration. Above 200%, TIME uses 5% steps. GRAIN 10–100 ms adjusts the window; SCATTER changes the random grain position in GRANULAR. Loop modes require GATED; otherwise they play once.
- **Envelope:** attack, decay and release in 10 ms steps; sustain in percent. Release 0 retains the short anti-click fade. Natural sample ends still end notes.
- **Filter:** off, low-pass or high-pass; cutoff and bipolar envelope amount. It is a smooth one-pole filter, not a resonant filter.
- **Cross mod:** select another track as a sample oscillator, choose AM (gain-compensated amplitude modulation), RM (ring modulation), PM (audio-rate carrier read-head phase modulation) or FOLD (nonlinear wavefolding of the carrier/source sum), and depth. Choosing a source with depth zero sets it to 100% so the change can be heard on the next note. MOD TUNE offsets the source by ±24 semitones; try 7 or 12 for distinct sidebands. Source drive makes quieter samples more effective. The selected source track contributes its assigned sample, crop, direction, root and pitch. It does not need to receive a note separately. The modulator loops over the cropped sample and is independent of the source track’s level/effects. This is audio-rate sample-on-sample synthesis, not a live post-FX cross-track audio bus.
- **LFO:** press LFO a second time to edit destination, wave/mode, rate and depth. Pitch modulation changes pitch without changing the transport in STRETCH/GRANULAR. Other destinations include level, pan, tone and effect sends.
These settings, including learned CC macros, are stored with performance/USER setups and included in the new complete backup. Sound parameter changes affect new notes (retrigger after changing TIME or modulation). Select sustained or textured banks for interesting results.

Try a normal musical workflow: assign a few instruments, create a layered patch, play a chord, change engine and grain settings, try gated looping, adjust the envelope and filter, assign an LFO and save. Compare the same note at C2, C3 and C4 using CLASSIC then STRETCH and GRANULAR.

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
4. Confirm samples, all eight USER slots, six instrument mappings, current performance, and CC macros. System preferences and pairing credentials are not in .MSB. The sample-only SMP4 format and v0.2 HSB2 complete backups are accepted. New sound settings (extended time, MOD TUNE, PM/FOLD) are not readable by the old v0.2 firmware. Older firmware will not restore the new keyboard mode.
5. When complete, reboot manually to confirm persistence.

## Display regression
Switch tracks with PRESET or SEL on EDIT, ENV, track FX and LFO pages. Track selection must update the title, old/new track badges and only changed control cards or sample labels (no full-screen clear). The emulator instrumentation verifies this across all those pages.

## Known scope
The stretch/granular algorithm is lightweight overlapping grains, not a phase vocoder; pitch-shifting and time stretching can produce audible grain artifacts, especially on transient material. Advanced modes have higher provisional weighted cost. Live post-FX cross-track audio routing, FM and recording/resampling are not yet implemented. Stage 5 retains HYG2/HYK2/HSB2 and HY/9. The new fields use previously unused bits and extended values, so v0.2 backups remain importable. SMP4 sample banks remain compatible. Hardware stability and actual polyphony need FM1 testing.
