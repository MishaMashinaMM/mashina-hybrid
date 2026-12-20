# MASHINA HYBRID — ready-made sample banks

These sample-only collections work with the v0.1-test1 firmware; no reflash is needed. They contain original synthetic sounds, not recordings. All 32 slots in each bank are signed 8-bit mono at 11.025 kHz, with a C3 (MIDI 48) reference pitch. The device's shared audio pool is 490,496 bytes.

| Bank | Sounds | PCM bytes |
| --- | --- | ---: |
| FACTORY.SMP | 32 short original starter sounds, 0.29–0.39 s | 122,600 |
| SUSTAINED.SMP | Slots 1–6: sine, triangle, saw, square, reed and organ, 4 s each. Slots 7–32 retain factory sounds. | 368,018 |
| INSTRUMENTS.SMP | 8 harmonic timbres × 4 playing styles: bass (0.90 s), keys (1.20 s), pads (2 s), plucks (0.65 s). | 418,944 |

## Recommended: Web Library over USB MIDI

1. Extract the HYBRID Web Library archive and serve its directory with `py -m http.server 8000` (Chrome or Edge, http://localhost:8000). If you already have the combined installer, use its Web Library link instead.
2. Connect a single HYBRID FM1 via USB data cable, allow MIDI/SysEx and connect.
3. Go to SAMPLES. Read FM1 and Save collection first if you want to preserve the current bank.
4. Under Ready-made sample banks, select the desired collection and press Stage selected bank. This is offline staging only; you can preview, rename, or edit before writing.
5. Stop external playback and release all keys. Click Write to FM1, confirm the bank replacement and wait for the verified readback. Keep the FM1 connected until completed.

The three separate SMP files from the bank archive may also be opened using Open collection (JSON / SMP) in the previous v0.1-test1 Web Library. This makes either workflow available without reflashing.

## USB stick alternative

Copy the `MASHINA-HYBRID` folder from this archive to the root of a FAT32 USB stick. Alternatively, stage a bank in Web Library and click Export USB sample bank to create BANK.SMP. Connect the stick via a compatible powered OTG adapter; on FM1 open GLO > USB STORAGE, then OCT+ to browse. Select the SMP file using PRESET and press OCT+ to load/confirm. Follow the screen prompts and wait for verification.

**Every bank replaces all 32 sample slots**, but instrument track settings and USER setups keep their existing slot assignments. Consequently, existing setups may sound different afterward. Back up important samples first. The bank files contain samples only; full musical backups use the separate .MSB format.

For sustained polyphony testing, assign samples 1–6 to the first six tracks (default mapping), root C3, and use the same MIDI channel on the instruments being layered. Use GATED mode. Disable effects and reduce levels to avoid summing/clipping. Four-second samples remain finite, and high notes will naturally be shorter at this stage.
