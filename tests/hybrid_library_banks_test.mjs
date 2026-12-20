/* Check the exact browser loader, encoded bank bytes and actual firmware
 * WebMIDI protocol, not a parallel model of the sample store. */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {join} from 'node:path';
import {BUILTIN_BANKS,loadBuiltinBank} from '../web/drums-library-banks.mjs';
import {decodeSampleBank,encodeSampleBank,sampleBudget} from '../web/drums-sample-core.mjs';
import {DrumLibraryProtocol} from '../web/emu/drums-library-protocol.mjs';
const CAP=490496,base=process.argv[2]||'build/hybrid-web-library';
const bytes=id=>new Uint8Array(readFileSync(join(base,BUILTIN_BANKS[id].url)));
const fetcher=async url=>({ok:true,arrayBuffer:async()=>new Uint8Array(readFileSync(join(base,url))).buffer});
let seen=new Set();
const banks={};
for(const id of Object.keys(BUILTIN_BANKS)){
 const data=bytes(id),slots=await loadBuiltinBank(id,CAP,fetcher);
 const b=sampleBudget(slots,CAP);
 assert.equal(b.count,32);
 assert.ok(b.fits);
 assert.deepEqual(encodeSampleBank(slots,CAP),data,'exact browser SMP round trip');
 for(const s of slots){
  assert.equal(s.rate,11025);
  assert.equal(s.pcm[0],0);
  assert.equal(s.pcm.at(-1),0);
  assert.ok(s.pcm.some(x=>Math.abs(x)>10));
 }
 assert.equal(new Set(slots.map(s=>s.name)).size,32);
 banks[id]=slots;
 assert.ok(!seen.has(b.used));seen.add(b.used);
 console.log('PASS:',id,b.used,'PCM bytes, 32 nonempty pitched samples, exact SMP round trip');
}
assert.equal(sampleBudget(banks.factory,CAP).used,122600);
for(let i=0;i<6;i++){
 const s=banks.sustained[i];
 assert.equal(s.pcm.length,44100);
 // Check sustained energy near its end, not merely the length.
 const mid=s.pcm.subarray(32000,35000);
 assert.ok(mid.reduce((a,x)=>a+Math.abs(x),0)/mid.length>10);
 // C3 period at 11.025 kHz is approximately 84.28 sample frames.
 let err=0,energy=0;
 for(let j=2000;j<4000;j++){err+=Math.abs(s.pcm[j]-s.pcm[j+84]);energy+=Math.abs(s.pcm[j]);}
 assert.ok(err/energy<.12,'C3 period retained');
}
for(let i=6;i<32;i++)assert.deepEqual(banks.sustained[i],banks.factory[i]);
assert.ok(banks.instruments.filter(s=>s.name.endsWith(' PAD')).every(s=>s.pcm.length===22050));
await assert.rejects(loadBuiltinBank('sustained',1000,fetcher),/capacity/);
await assert.rejects(loadBuiltinBank('missing',CAP,()=>{throw Error('must not fetch')}),/Unknown/);
await assert.rejects(loadBuiltinBank('factory',CAP,async()=>({ok:false,status:404})),/404/);
const broken=bytes('instruments');broken[broken.length-1]^=1;
await assert.rejects(loadBuiltinBank('instruments',CAP,async()=>({ok:true,arrayBuffer:async()=>broken.buffer})),/checksum/);
console.log('PASS: all bank lengths, C3 sustains, capacity guard, missing/corrupt file rejection');
// Optional physical-firmware WASM regression: both new banks transfer using
// the same protocol as the real Web Library and survive a cold boot.
if(process.argv.includes('--wasm')){
 const wasm=readFileSync(join(base,'felucca.wasm'));
 async function boot(image){
  const {instance}=await WebAssembly.instantiate(wasm,{}),e=instance.exports;
  e._initialize();e.web_nor_erase();
  const nor=new Uint8Array(e.memory.buffer,e.web_nor(),e.web_nor_size());
  if(image)nor.set(image);else nor.set(bytes('factory'),0x71000);
  e.web_boot();let now=0;
  const p=new DrumLibraryProtocol(a=>{
   new Uint8Array(e.memory.buffer,e.web_ud_wire_in(),a.length).set(a);
   const n=e.web_ud_wire_call(a.length,++now,1);
   return new Uint8Array(e.memory.buffer,e.web_ud_wire_out(),n).slice();
  });
  assert.equal((await p.connect()).ready,true);
  assert.deepEqual(await p.sampleCapability(),{slots:32,writable:true,capacity:CAP});
  return {e,nor,p};
 }
 let {e,nor,p}=await boot();
 for(const id of ['sustained','instruments','factory']){
  const old=await p.readSampleBank();
  const result=await p.writeSampleBank(bytes(id),old.fingerprint);
  assert.deepEqual(decodeSampleBank(result.data,CAP),banks[id]);
  for(let i=0;i<32;i++)assert.equal(e.web_ud_smp_length(i),banks[id][i].pcm.length);
  for(let t=0;t<6;t++){
   assert.equal(e.web_hybrid_root(t),48);
   assert.equal(e.web_hybrid_rx(t),t+1);
   assert.equal(e.web_ud_track_get(0,t,0,3),t);
  }
  if(id==='sustained'){
   assert.ok(e.web_ud_device_midi(1,0x90,48,100));
   for(let i=0;i<32;i++)e.web_render(1024);
   assert.equal(e.web_ud_track_busy(0),1,'sustained sample still playing');
   e.web_ud_device_midi(1,0x80,48,0);e.web_render(1024);
   assert.equal(e.web_ud_track_busy(0),0);
  }
  ({e,nor,p}=await boot(nor.slice()));
  assert.deepEqual(decodeSampleBank((await p.readSampleBank()).data,CAP),banks[id]);
  console.log('PASS: real HYBRID wire import, note routing retained, cold boot persistence:',id);
 }
}
