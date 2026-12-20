import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {decodeSampleBank,encodeSampleBank,stageSample} from '../web/drums-sample-core.mjs';
import {DrumLibraryProtocol} from '../web/emu/drums-library-protocol.mjs';
import {KIND,crc32,currentRefs} from '../web/drums-library-core.mjs';
import {captureComplete,fullJSON,importFull,encodeMSB,MSB_HEADER} from '../web/drum-sampler-backup.mjs';

const CAP=490496,wasm=readFileSync('build/emu/felucca.wasm'),starter=new Uint8Array(readFileSync('build/emu/starter-samples.bin'));
const slots=decodeSampleBank(starter,CAP);
assert.equal(slots.filter(Boolean).length,32);
async function boot(image){
 const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;e._initialize();e.web_nor_erase();
 const nor=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
 if(image)nor.set(image);else nor.set(starter,0x71000);
 e.web_boot();let now=0;
 const p=new DrumLibraryProtocol(a=>{
   new Uint8Array(e.memory.buffer,e.web_ud_wire_in(),a.length).set(a);
   const n=e.web_ud_wire_call(a.length,++now,1);
   return new Uint8Array(e.memory.buffer,e.web_ud_wire_out(),n).slice();
 });
 assert.deepEqual((await p.connect()).sizes,[2892,1184,0]);
 assert.deepEqual(await p.sampleCapability(),{slots:32,writable:true,capacity:CAP});
 const validate=(k,d)=>{new Uint8Array(e.memory.buffer,e.web_ud_validate_buffer(),d.length).set(d);return !!e.web_ud_validate_record(k,d.length);};
 return {e,nor,p,validate};
}
let {e,nor,p,validate}=await boot();
assert.equal(e.web_hybrid_tracks(),6);
assert.equal(e.web_hybrid_keyboard_mode(),0);
assert.equal(e.web_ud_smp_slots(),32);
for(let t=0;t<6;t++){
 assert.equal(e.web_hybrid_root(t),48);
 assert.equal(e.web_hybrid_rx(t),t+1);
 assert.equal(e.web_ud_track_get(0,t,0,3),t);
 assert.ok(e.web_ud_device_midi(1,0x90+t,48+t,100));
}
e.web_render(128);
for(let t=0;t<6;t++)assert.equal(e.web_ud_track_busy(t),1);
const energy=new Float32Array(e.memory.buffer,e.web_out_l(),128).reduce((a,b)=>a+Math.abs(b),0);
assert.ok(energy>0,'chromatic instruments produce audio');
assert.ok(e.web_ud_device_midi(1,0x90,55,100));
e.web_render(128);assert.equal(e.web_ud_track_busy(0),2);
e.web_ud_device_midi(1,0x80,48,0);
e.web_render(1024);
assert.equal(e.web_ud_track_busy(0),1);
assert.equal(e.web_ud_track_busy(1),1);
e.web_ud_device_midi(1,0x90,55,0);e.web_render(1024);
assert.equal(e.web_ud_track_busy(0),0);
e.web_ud_device_panic();e.web_render(1024);
assert.equal(e.web_ud_device_busy(),0);
console.log('PASS: firmware MIDI queue, six independent channels, polyphonic notes, Note Off and zero-velocity Note On');
assert.equal(e.web_ud_track_set(0,5,0,0,60),0);
assert.equal(e.web_ud_track_set(0,5,0,45,16),0);
assert.equal(e.web_ud_track_set(0,5,0,3,31),0);
const advanced=[[16,2],[17,3],[18,10],[19,80],[20,150],[21,50],[22,60],[24,4],[25,8],[26,85],[27,12],[28,1],[29,55],[30,-20],[31,4],[32,1],[33,55],[49,2],[50,6],[51,12],[52,42]];
for(const [f,v] of advanced)assert.equal(e.web_ud_track_set(0,5,0,f,v),0);
const before=await captureComplete(p,validate);
assert.deepEqual(currentRefs(before.kits.current),[0]);
assert.equal(String.fromCharCode(...before.kits.current.slice(0,4)),'HYG2');
assert.equal(String.fromCharCode(...before.kits.kits[0].slice(20,24)),'HYK2');
const usb=importFull(fullJSON(before.kits,before.samples),validate);
usb.samples=encodeSampleBank(stageSample(slots,31,{name:'USER WAVE',rate:11025,pcm:Int8Array.from([0,100,-100,0])}),CAP);
const msb=encodeMSB(usb,validate);
assert.equal(String.fromCharCode(...msb.slice(0,4)),'HSB2');
// Restore directly through the firmware's USB backup file transaction.
({e,nor,p,validate}=await boot());
const untouched=nor.slice();
function restore(b){
 new Uint8Array(e.memory.buffer,e.web_ud_msb_buffer(),b.length).set(b);
 return e.web_ud_msb_load(b.length,0xffffffff);
}
const old=msb.slice();old.set([77,83,66,49],0);new DataView(old.buffer).setUint32(68,crc32(old.subarray(0,68)),true);
assert.notEqual(restore(old),0);
const damaged=msb.slice();damaged[damaged.length-1]^=1;assert.notEqual(restore(damaged),0);
assert.deepEqual(nor,untouched,'bad backups must not write flash');
assert.equal(restore(msb),0);
assert.equal(e.web_hybrid_keyboard_mode(),0);
assert.equal(e.web_hybrid_root(5),60);assert.equal(e.web_hybrid_rx(5),16);
assert.equal(e.web_ud_track_get(0,5,0,3),31);assert.equal(e.web_ud_smp_length(31),4);
for(const [f,v] of advanced)assert.equal(e.web_ud_track_get(0,5,0,f),v);
const live=await captureComplete(p,validate);assert.deepEqual(live.kits,usb.kits);assert.deepEqual(live.samples,usb.samples);
const image=nor.slice();({e,nor,p,validate}=await boot(image));
const persisted=await captureComplete(p,validate);assert.deepEqual(persisted.kits,usb.kits);assert.deepEqual(persisted.samples,usb.samples);
console.log('PASS: v0.2-compatible HSB2 backup restores tracks, USER setups and sample bank; data survives reboot');
const extended=[[20,350],[32,3],[34,-17]];
for(const [f,v] of extended)assert.equal(e.web_ud_track_set(0,5,0,f,v),0);
const next=await captureComplete(p,validate);
const extendedMSB=encodeMSB(next,validate);
({e,nor,p,validate}=await boot());
assert.equal(restore(extendedMSB),0);
for(const [f,v] of [...advanced.filter(([f])=>!extended.some(([g])=>g===f)),...extended])assert.equal(e.web_ud_track_get(0,5,0,f),v);
const nextLive=await captureComplete(p,validate);assert.deepEqual(nextLive.kits,next.kits);assert.deepEqual(nextLive.samples,next.samples);
({e,nor,p,validate}=await boot(nor.slice()));
assert.deepEqual((await captureComplete(p,validate)).kits,next.kits);
console.log('PASS: extended time, modulation type and source tune survive complete USB restore and reboot');

// Exercise real panel navigation and LCD instrumentation (not a source-code proxy).
({e,nor,p,validate}=await boot());
const frames=(n=3)=>{for(let i=0;i<n;i++)e.web_render(1024);};
const button=b=>{e.web_buttons(1<<b);frames();e.web_buttons(0);frames();};
frames(120);
const EDIT=4,ENV=2,LFO=3,FX=0,SEL=1,PRESET=2;
const switchTrack=(label,limit=57600,viaButton=false)=>{
 const track=e.web_ud_ui_state(3),clears=e.web_screen_metrics(0),pixels=e.web_screen_metrics(1);
 if(viaButton)button(SEL);else{e.web_enc(PRESET,1);frames();}
 assert.equal(e.web_ud_ui_state(3),(track+1)%6,label+' selected next track');
 assert.equal(e.web_screen_metrics(0),clears,label+' no full screen clear');
 const sent=e.web_screen_metrics(1)-pixels;
 assert.ok(sent>0&&sent<limit,label+' partial regions only: '+sent);
 console.log('PASS: '+label+' switched with '+sent+' LCD pixels, no full clear');
};
button(EDIT);
for(let i=0;i<5;i++){if(i)button(EDIT);switchTrack('EDIT '+(i+1),20000);}
button(ENV);for(let i=0;i<4;i++){if(i)button(ENV);switchTrack('ENV '+(i+1));}
button(FX);switchTrack('track FX',20000,true);
button(LFO);switchTrack('track overview');
button(LFO);switchTrack('track LFO',20000);


// Actual built-in panel keys, via the firmware keyboard scan and GLO knobs.
({e,nor,p,validate}=await boot());
frames(120);
const GLO=5,SELECT=0,K1=3;
button(GLO);e.web_enc(SELECT,2);frames(); // EQ -> SYSTEM -> KEYBOARD
assert.equal(e.web_hybrid_keyboard_mode(),0);
assert.equal(e.web_hybrid_keyboard_targets(),1);
e.web_enc(K1,1);frames();
assert.equal(e.web_hybrid_keyboard_mode(),1);
assert.equal(e.web_hybrid_keyboard_targets(),63);
e.web_keys(1);e.web_render(128);
for(let t=0;t<6;t++)assert.equal(e.web_ud_track_busy(t),1,'ALL first key');
e.web_keys(0);e.web_render(1024);
assert.equal(e.web_ud_device_busy(),0);
// The emulator runs the single-core admission path (8 voices); the host
// renderer test exercises 12+ voices. Keep the panel chord below its cap.
for(let t=3;t<6;t++)assert.equal(e.web_ud_track_set(0,t,0,11,0),0);
assert.equal(e.web_hybrid_keyboard_targets(),7);
e.web_keys(1);e.web_render(128);
e.web_keys(1|8);e.web_render(128);
assert.equal(e.web_ud_device_busy(),6);
for(let t=0;t<6;t++)assert.equal(e.web_ud_track_busy(t),t<3?2:0,'ALL chord');
e.web_keys(8);e.web_render(1024);
for(let t=0;t<6;t++)assert.equal(e.web_ud_track_busy(t),t<3?1:0,'release one layered key');
e.web_keys(0);e.web_render(1024);
assert.equal(e.web_ud_device_busy(),0);
for(let t=3;t<6;t++)assert.equal(e.web_ud_track_set(0,t,0,11,1),0);
assert.equal(e.web_hybrid_keyboard_targets(),63);
// External routing unchanged even in ALL mode.
e.web_ud_device_midi(1,0x92,48,100);e.web_render(128);
assert.equal(e.web_ud_device_busy(),1);assert.equal(e.web_ud_track_busy(2),1);
e.web_ud_device_panic();e.web_render(1024);
assert.equal(e.web_ud_track_set(0,2,0,45,1),0);
assert.equal(e.web_ud_track_set(0,4,0,45,1),0);
e.web_enc(K1,1);frames();
assert.equal(e.web_hybrid_keyboard_mode(),2);
assert.equal(e.web_hybrid_keyboard_targets(),21);
e.web_keys(1);e.web_render(128);
for(let t=0;t<6;t++)assert.equal(e.web_ud_track_busy(t),t%2===0?1:0,'LINKED');
const clears=e.web_screen_metrics(0);
e.web_enc(PRESET,1);frames(1); // select CH2 while holding the linked note
assert.equal(e.web_hybrid_keyboard_targets(),2);
assert.equal(e.web_screen_metrics(0),clears,'KEYBOARD selection does not clear screen');
e.web_keys(0);e.web_render(1024);
assert.equal(e.web_ud_device_busy(),0,'release original routes after selection change');
const keysBackup=await captureComplete(p,validate);
const keysMSB=encodeMSB(keysBackup,validate);
({e,nor,p,validate}=await boot());
assert.equal(e.web_hybrid_keyboard_mode(),0);
assert.equal(restore(keysMSB),0);
assert.equal(e.web_hybrid_keyboard_mode(),2);
assert.deepEqual((await captureComplete(p,validate)).kits,keysBackup.kits);
({e,nor,p,validate}=await boot(nor.slice()));
assert.equal(e.web_hybrid_keyboard_mode(),2);
console.log('PASS: GLO keyboard modes, physical layered chords and release, external MIDI independence, HSB2 restore and reboot');
