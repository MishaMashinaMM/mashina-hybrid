import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {decodeSampleBank,encodeSampleBank,stageSample,emptySamples} from '../web/drums-sample-core.mjs';
import {DrumLibraryProtocol,RC} from '../web/emu/drums-library-protocol.mjs';
import {capture,currentRefs,renamed,KIND,crc32} from '../web/drums-library-core.mjs';
import {fullJSON,importFull,captureComplete,restoreComplete,encodeMSB,MSB_HEADER,MSB_SAMPLE_OFF} from '../web/drum-sampler-backup.mjs';
const CAP=490496, wasm=readFileSync('build/emu/felucca.wasm'),data=new Uint8Array(readFileSync('build/emu/starter-samples.bin'));
const slots=decodeSampleBank(data,CAP);
async function boot(image){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;e._initialize();e.web_nor_erase();
 const nor=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
 if(image)nor.set(image);else nor.set(data,0x71000);
 e.web_boot();let now=0;
 const p=new DrumLibraryProtocol(a=>{new Uint8Array(e.memory.buffer,e.web_ud_wire_in(),a.length).set(a);const n=e.web_ud_wire_call(a.length,++now,1);return new Uint8Array(e.memory.buffer,e.web_ud_wire_out(),n).slice();});
 assert.deepEqual((await p.connect()).sizes,[2892,1184,0]);
 assert.deepEqual(await p.sampleCapability(),{slots:32,writable:true,capacity:CAP});
 const validate=(k,d)=>{new Uint8Array(e.memory.buffer,e.web_ud_validate_buffer(),d.length).set(d);return !!e.web_ud_validate_record(k,d.length);};
 return {e,nor,p,validate};
}
let {e,nor,p,validate}=await boot();
assert.equal(e.web_ud_smp_slots(),32);
assert.equal(e.web_ud_library_read(0),0);
assert.equal(e.web_ud_track_ref(0),1);assert.equal(e.web_ud_track_ref(1),1);
assert.equal(e.web_ud_saved_rx(0),1);assert.equal(e.web_ud_saved_rx(1),2);
for(let i=1;i<8;i++)assert.equal(e.web_ud_library_read(i),3);
for(let i=0;i<32;i++){
 assert.equal(e.web_ud_smp_length(i),slots[i].pcm.length);
 assert.equal(e.web_ud_track_get(i>>4,i%16,0,3),i);
}
e.web_ud_init();
for(let i=0;i<32;i++){
 e.web_ud_panic();assert.equal(e.web_ud_hit_pad(i,100),1);
 let energy=0;for(let j=0;j<24;j++){e.web_ud_render(128);for(const v of new Float32Array(e.memory.buffer,e.web_out_l(),128))energy+=Math.abs(v);}
 assert.ok(energy>.1,'audible pad '+i);
}
e.web_ud_panic();
const before=await captureComplete(p,validate);
assert.deepEqual(currentRefs(before.kits.current),[0]);
assert.deepEqual(before.samples,data);
const desired=importFull(fullJSON(before.kits,before.samples),validate);
assert.deepEqual(desired.kits,before.kits);assert.deepEqual(desired.samples,before.samples);
desired.kits.kits[0]=renamed(KIND.KIT,desired.kits.kits[0],'SAMPLER TEST');
desired.samples=encodeSampleBank(stageSample(slots,31,{name:'USER FX',rate:8000,pcm:Int8Array.from([0,100,-100,0])}),CAP);
await assert.rejects(p.writeSampleBank(desired.samples,(before.fingerprint^1)>>>0),err=>err.code===RC.STALE);
const after=await restoreComplete(p,validate,before,desired);
assert.deepEqual(after.samples,desired.samples);assert.deepEqual(after.kits,desired.kits);
assert.equal(e.web_ud_smp_length(31),4);
const image=nor.slice();({e,nor,p,validate}=await boot(image));
assert.equal(e.web_ud_smp_length(31),4);
const rebooted=await capture(p,validate);assert.deepEqual(rebooted.kits[0],desired.kits.kits[0]);
// Model a same-version physical reflash. The validated loader clears both
// UDM1 markers and settings sectors before copying the new app/factory bank.
const flashed=nor.slice();flashed.fill(255,0x59000,0x93000);
flashed.set(data,0x71000);
for(const address of [0xD6000,0xD7000,0xFC000,0xFD000])flashed.fill(255,address,address+4096);
({e,nor,p,validate}=await boot(flashed));
assert.equal(e.web_ud_track_ref(0),1);assert.equal(e.web_ud_track_ref(1),1);
const clean=await captureComplete(p,validate);
assert.deepEqual(clean.samples,data);
assert.deepEqual(clean.kits,before.kits);
console.log('PASS: destructive same-version reflash resets saved kit, current performance and restores starter bank');
const replacement=await p.readSampleBank();
const empty=await p.writeSampleBank(encodeSampleBank(emptySamples(),CAP),replacement.fingerprint);
assert.equal(decodeSampleBank(empty.data,CAP).filter(Boolean).length,0);
const erased=nor.slice();({e,nor}=await boot(erased));assert.equal(e.web_ud_smp_length(31),0);
console.log('PASS: SMP4 browser protocol, two groups, 32 pads audible, backup and restore, slot 32 update and empty bank persist across boot');


// A complete MSB on USB uses the exact native transaction, no SysEx/browser
// transport for the actual restore. Test a maximum-size PCM pool, all kit
// slots including an erased former reference, MIDI routing and macro data.
({e,nor,p,validate}=await boot());
const original=await captureComplete(p,validate);
const usb=importFull(fullJSON(original.kits,original.samples),validate);
usb.kits.kits[7]=renamed(KIND.KIT,usb.kits.kits[0],'USB LIVE SET');
usb.kits.kits[0]=new Uint8Array(1184);
usb.kits.current[602]=usb.kits.current[1210]=8;
usb.kits.current[576]=usb.kits.current[1184]=9;
usb.kits.current[2440]=1;
// One valid global-level CC assignment; choose an allowed controller number.
let macro=false;
for(let cc=20;cc<120;cc++){
 usb.kits.current.set([cc,8,7,1,1,0,127],2441);
 if(validate(KIND.CURRENT,usb.kits.current)){macro=true;break;}
}
assert.ok(macro,'valid CC macro');
usb.samples=encodeSampleBank(stageSample(emptySamples(),31,{name:'FULL CAPACITY',rate:8000,pcm:new Int8Array(CAP).fill(63)}),CAP);
const msb=encodeMSB(usb,validate);
assert.equal(msb.length,e.web_ud_msb_capacity());
function loadMSB(bytes,fail=0xffffffff){
 new Uint8Array(e.memory.buffer,e.web_ud_msb_buffer(),bytes.length).set(bytes);
 return e.web_ud_msb_load(bytes.length,fail);
}
const untouched=nor.slice();
// Broken magic, payload checksums, lengths, semantic kit/current records,
// dangling current reference and source removal all reject without writes.
const broken=msb.slice();broken[0]^=1;assert.notEqual(loadMSB(broken),0);
assert.notEqual(loadMSB(msb.subarray(0,msb.length-1)),0);
broken.set(msb);broken[msb.length-1]^=1;assert.notEqual(loadMSB(broken),0);
broken.set(msb);broken[MSB_HEADER+2892+20]^=1;assert.notEqual(loadMSB(broken),0);
assert.notEqual(loadMSB(msb,msb.length-1),0);
function recalcCurrent(bytes){
 const d=new DataView(bytes.buffer);
 d.setUint32(24,crc32(bytes.subarray(MSB_HEADER,MSB_HEADER+2892)),true);
 d.setUint32(68,crc32(bytes.subarray(0,68)),true);
}
broken.set(msb);broken[MSB_HEADER+576]=17;recalcCurrent(broken);assert.notEqual(loadMSB(broken),0);
broken.set(msb);broken[MSB_HEADER+602]=broken[MSB_HEADER+1210]=1;recalcCurrent(broken);assert.notEqual(loadMSB(broken),0);
assert.deepEqual(nor,untouched,'invalid or unreadable backup made no NOR writes');
assert.equal(loadMSB(msb),0,'complete USB restore');
const usbLive=await captureComplete(p,validate);
assert.deepEqual(usbLive.kits,usb.kits);assert.deepEqual(usbLive.samples,usb.samples);
assert.equal(e.web_ud_saved_rx(0),9);assert.equal(e.web_ud_saved_rx(1),9);
assert.equal(e.web_ud_macro_state(0),1);
assert.equal(e.web_ud_smp_length(31),CAP);
assert.equal(e.web_ud_library_read(0),3);assert.equal(e.web_ud_library_read(7),0);
// Runtime restore must also have saved the exact current performance.
const restoredNOR=nor.slice();({e,nor,p,validate}=await boot(restoredNOR));
const persisted=await captureComplete(p,validate);
assert.deepEqual(persisted.kits,usb.kits);assert.deepEqual(persisted.samples,usb.samples);
assert.equal(e.web_ud_macro_state(0),1);
console.log('PASS: maximum-capacity MSB1 preflight rejects malformed/read-failed input with zero writes; complete runtime restore and automatic SAVE ALL persist kits, samples, current performance and CC macros');

// REC is a standalone overlay: GLO never visits it, even at the end of
// SELECT travel, and learning a GLO destination returns to REC.
({e,nor,p,validate}=await boot());
const frames=(n=3)=>{for(let i=0;i<n;i++)e.web_render(1024);};
const button=(b)=>{e.web_buttons(1<<b);frames();e.web_buttons(0);frames();};
const encoder=(role,n)=>{e.web_enc(role,n);frames();};
const GLO=5, SEQ=9, REC=11, OCTUP=13, SELECT=0, K2=4;
frames(120); // finish the splash so the real panel input loop is running
button(GLO);
assert.equal(e.web_ud_glo_state(0,0,0),0);
encoder(SELECT,30);
assert.equal(e.web_ud_glo_state(0,0,0),6,'last emulator GLO page is Bluetooth');
assert.equal(e.web_ud_macro_state(1),0,'GLO does not open CC macros');
encoder(SELECT,1);
assert.equal(e.web_ud_glo_state(0,0,0),6);
assert.equal(e.web_ud_macro_state(1),0);
button(SEQ);
const browserPage=e.web_ud_ui_state(0);
button(REC);
assert.equal(e.web_ud_macro_state(1),1);
assert.equal(e.web_ud_ui_state(0),browserPage,'REC preserves underlying page');
encoder(SELECT,-1);
assert.equal(e.web_ud_macro_state(1),1,'SELECT cannot leave REC for GLO');
assert.equal(e.web_ud_glo_state(0,0,0),6,'REC does not change remembered GLO page');
button(REC);
assert.equal(e.web_ud_macro_state(1),0);
assert.equal(e.web_ud_ui_state(0),browserPage);
button(REC);
button(GLO);
assert.equal(e.web_ud_macro_state(1),0);
assert.equal(e.web_ud_glo_state(0,0,0),6);
encoder(SELECT,-30);
assert.equal(e.web_ud_glo_state(0,0,0),0);
button(REC);
button(OCTUP);
assert.equal(e.web_ud_macro_state(2),1);
assert.equal(e.web_midi(0xb0,usb.kits.current[2441],64),1);
frames();
assert.equal(e.web_ud_macro_state(2),2,'CC learn is awaiting destination');
assert.equal(e.web_ud_macro_state(1),0);
button(GLO);
encoder(K2,1);
assert.equal(e.web_ud_macro_state(0),1,'GLO target learned');
assert.equal(e.web_ud_macro_state(1),1,'target capture reopens REC');
assert.equal(e.web_ud_macro_state(2),0);
button(REC);
assert.equal(e.web_ud_macro_state(1),0);
assert.equal(e.web_ud_glo_state(0,0,0),0);
console.log('PASS: dedicated REC macro menu, seven emulator GLO pages, return to previous screen and GLO MIDI CC learn');
