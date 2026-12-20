#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the isolated destructive DRUM SAMPLER hardware-test installer."""
import hashlib,json,os,shutil,subprocess
from render_sampler_manuals import render
from pathlib import Path
root=Path(__file__).resolve().parents[1]
out=root/"build/drum-sampler-device-installer"
fw=out/"firmware"
fw.mkdir(parents=True,exist_ok=True)
name="mashina-drum-sampler-0.1.fwsc"
raw=(root/"build"/name).read_bytes()
assert b"FELUCCA-LOADER-1" in raw
digest=hashlib.sha256(raw).hexdigest()
(fw/name).write_bytes(raw)
(fw/"manifest.json").write_text(json.dumps({"product":"FM-1_920","version":"v0.1","file":name,"sha256":digest,"commit":os.environ.get("GITHUB_SHA","local")},indent=2))
(fw/"SHA256SUMS").write_text(digest+"  "+name+"\n")
for f in ("LICENSE","LICENSING.md"): shutil.copy(root/f,fw/f)
shutil.copytree(root/"LICENSES",fw/"LICENSES",dirs_exist_ok=True)
shutil.copy(root/"build/drum-sampler-device-build.log",fw/"BUILD-LOG.txt")
for src,dst in (("drum-sampler-installer.html","index.html"),("drums-installer.css","drums-installer.css"),("drum-sampler-installer.mjs","drum-sampler-installer.mjs"),("drums-installer-progress.mjs","drums-installer-progress.mjs"),("fm1pkg.js","fm1pkg.mjs"),("fm1ota.js","fm1ota.mjs")):
    shutil.copy(root/"web"/src,out/dst)
for p in (out/"fm1pkg.mjs",out/"fm1ota.mjs"):
    p.write_text(p.read_text().replace("./fm1pkg.js","./fm1pkg.mjs").replace("./fm1ota.js","./fm1ota.mjs"))
shutil.copytree(root/"build/sampler-web-library",out/"web-library",dirs_exist_ok=True)
assert (out/"web-library/index.html").is_file()
assert (out/"web-library/felucca.wasm").is_file()
assert (out/"web-library/drum-sampler-backup.mjs").is_file()
render(out/"manual")
shutil.copytree(root/"build/emu",out/"emu",dirs_exist_ok=True)
for obsolete in ("unified.html", "unified-worklet.js"):
    (out/"emu"/obsolete).unlink(missing_ok=True)
assert (out/"emu/felucca.wasm").read_bytes()==(out/"web-library/felucca.wasm").read_bytes()
assert (out/"emu/starter-samples.bin").read_bytes()==(out/"web-library/starter-samples.bin").read_bytes()
shutil.copy(root/"docs/DRUM-SAMPLER-DEVELOPMENT.md",out/"DRUM-SAMPLER-DEVELOPMENT.md")
# Same parser, package geometry and identity checks used by the user installer.
subprocess.run(["node","--input-type=module","-e", """
import fs from 'node:fs';import assert from 'node:assert/strict';
import {Package,productOf,logicalImage} from './fm1pkg.mjs';
const raw=new Uint8Array(fs.readFileSync('firmware/mashina-drum-sampler-0.1.fwsc'));
const p=new Package(raw);assert.equal(productOf(raw),'FM-1_920');assert.equal(p.product,'FM-1_920');
assert.equal(p.flashSize,0x93000);assert.equal(p.app.size,0x54A90);assert.equal(p.appBase,0x4000);assert.equal(p.appOff,0x4120);
assert.ok(p.entries.some(e=>e.name==='ota.bin'));assert.equal(logicalImage(raw).length,raw.length-20);
console.log('PASS: DRUM SAMPLER FWSC identity, layout and OTA entry');
"""],cwd=out,check=True)
(out/"READ-ME-FIRST.txt").write_text("""MASHINA DRUM SAMPLER v0.1 — complete USB backup restore tested on FM1.
DESTRUCTIVE: Every install resets the sample bank, kits, current performance,
macros and settings. Back up using the matching Web Library BEFORE flashing.
There is no migration. Keep your original JSON backup and recovery firmware.
Before flashing, export an MSB on BACKUP and copy it to MASHINA-DRUM-SAMPLER
in the FAT32 USB stick root. After flashing, connect via powered OTG and use
GLO > USB STORAGE > OCT+, select MSB with PRESET and press OCT+ twice to
confirm. Wait for BACKUP VERIFIED; no reboot or SAVE ALL needed. Pairings
and system preferences are not restored. Keep USB and power connected.
Extract the entire archive. Run py -m http.server 8000 in the extracted folder.
Open http://localhost:8000 in Chrome or Edge. Connect exactly one FM1, allow
SysEx, acknowledge the warning and install. Do not disconnect USB or power.
Resume a stopped transfer with the SAME package only.
Verify FM-1_920 and MASHINA DRUM SAMPLER on boot; play all 32 starter pads.
Use two controllers on CH1/CH2; test same-channel mappings, macro learn,
source-specific note release, SAVE ALL/power-cycle, and sample-bank transfers.
60 is the adaptive DSP ceiling, not a measured hardware guarantee.
Use a compatible externally powered OTG adapter for FAT32 sticks, never a
computer while in USB host mode. See manual/index.html (six languages), Web Library guide and emu/index.html.
""",encoding="utf-8")
print("PASS: standalone destructive sampler installer, manifest and checksums")
