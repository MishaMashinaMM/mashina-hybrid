#!/usr/bin/env python3
"""Assemble and validate a self-contained HYBRID hardware-test distribution."""
import hashlib, json, os, shutil, subprocess, sys
from pathlib import Path
import markdown
root=Path(__file__).resolve().parents[1]
out=root/"build/hybrid-device-installer"
if out.exists():
    shutil.rmtree(out)
fw=out/"firmware";fw.mkdir(parents=True)
name="mashina-hybrid-0.2-test1.fwsc"
raw=(root/"build"/name).read_bytes()
assert b"FELUCCA-LOADER-1" in raw
digest=hashlib.sha256(raw).hexdigest()
(fw/name).write_bytes(raw)
(fw/"manifest.json").write_text(json.dumps({"product":"FM-1_922","version":"v0.2-test1","file":name,"sha256":digest,"commit":os.environ.get("GITHUB_SHA","local")},indent=2))
(fw/"SHA256SUMS").write_text(digest+"  "+name+"\n")
for f in ("LICENSE","LICENSING.md"): shutil.copy(root/f,fw/f)
shutil.copytree(root/"LICENSES",fw/"LICENSES")
shutil.copy(root/"build/hybrid-device-build.log",fw/"BUILD-LOG.txt")
for src,dst in (("hybrid-installer.html","index.html"),("hybrid-installer.css","hybrid-installer.css"),("hybrid-installer.mjs","hybrid-installer.mjs"),("drums-installer-progress.mjs","drums-installer-progress.mjs"),("fm1pkg.js","fm1pkg.mjs"),("fm1ota.js","fm1ota.mjs")):
    shutil.copy(root/"web"/src,out/dst)
for p in (out/"fm1pkg.mjs",out/"fm1ota.mjs"):
    p.write_text(p.read_text().replace("./fm1pkg.js","./fm1pkg.mjs").replace("./fm1ota.js","./fm1ota.mjs"))
shutil.copytree(root/"build/hybrid-web-library",out/"web-library")
shutil.copytree(root/"build/emu",out/"emu")
for obsolete in ("unified.html","unified-worklet.js"): (out/"emu"/obsolete).unlink(missing_ok=True)
for name in ("felucca.wasm","starter-samples.bin","starter-samples.json"):
    assert (out/"emu"/name).read_bytes()==(out/"web-library"/name).read_bytes()
for name in ("index.html","drum-sampler-backup.mjs","drums-library-protocol.mjs","drums-library-validator.mjs","drums-library-midi.mjs","drums-library-samples.mjs","drums-library-banks.mjs","banks/SUSTAINED.SMP","banks/INSTRUMENTS.SMP"):
    assert (out/"web-library"/name).is_file(), name
guide=(root/"docs/HYBRID-HARDWARE-TEST.md").read_text()
(out/"HARDWARE-TEST.md").write_text(guide)
(out/"hardware-test.html").write_text('<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>HYBRID Hardware Test</title><link rel="stylesheet" href="hybrid-installer.css"><body><main><a href="./">Installer</a>'+markdown.markdown(guide,extensions=["tables"])+'</main></body></html>')
(out/"READ-ME-FIRST.txt").write_text("Destructive hardware-test firmware. Back up your current FM1 first.\nExtract all files; run py -m http.server 8000 in this directory, open http://localhost:8000 in Chrome or Edge.\nRead HARDWARE-TEST.md or hardware-test.html for the full test procedure.\n")
# Same parser and layout checks as the installer; compare the actual raw PCM
# with the emulator and Web Library artifacts, not just the generator output.
subprocess.run(["node","--input-type=module","-e",'''
import fs from 'node:fs';import assert from 'node:assert/strict';
import {Package,productOf,logicalImage} from './fm1pkg.mjs';
const raw=new Uint8Array(fs.readFileSync('firmware/mashina-hybrid-0.2-test1.fwsc'));
const p=new Package(raw);assert.equal(productOf(raw),'FM-1_922');assert.equal(p.product,'FM-1_922');
assert.equal(p.flashSize,0x93000);assert.equal(p.app.size,0x54A90);assert.equal(p.appBase,0x4000);assert.equal(p.appOff,0x4120);
assert.ok(p.entries.some(e=>e.name==='ota.bin'));const image=logicalImage(raw);assert.equal(image.length,raw.length-20);
const starter=fs.readFileSync('emu/starter-samples.bin');
assert.deepEqual(Buffer.from(image.subarray(p.flashEntry.dataOff+0x71000,p.flashEntry.dataOff+0x71000+starter.length)),starter);
console.log('PASS: HYBRID FWSC identity, OTA entry, geometry and identical factory PCM');
'''],cwd=out,check=True)
print("PASS: complete HYBRID hardware-test distribution")
