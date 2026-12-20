// SPDX-License-Identifier: GPL-3.0-only
import {backupJSON,importBackup,capture,applyChanges,planChanges,equal,crc32,validateSnapshot,currentRefs,SIZE,KIND,KIT_COUNT} from './drums-library-core.mjs';
import {SAMPLE_HEADER_BYTES,encodeSampleBank,decodeSampleBank} from './drums-sample-core.mjs';
const FORMAT='MASHINA-DRUM-SAMPLER-COMPLETE', CAP=490496;
const normalize=(data,capacity)=>encodeSampleBank(decodeSampleBank(data,capacity),capacity);
const same=(a,b)=>equal(a.current,b.current)&&a.kits.every((d,i)=>equal(d,b.kits[i]));
export function fullJSON(kits,samples){
 return {format:FORMAT,version:1,kits:backupJSON(kits),samples:{crc32:crc32(samples).toString(16).padStart(8,'0'),hex:Array.from(samples,b=>b.toString(16).padStart(2,'0')).join('')}};
}
export function importFull(j,validate,capacity=CAP){
 if(j?.format!==FORMAT||j.version!==1)throw Error('Not a complete DRUM SAMPLER backup');
 const k=importBackup(j.kits,validate),s=j.samples;
 if(typeof s?.hex!=='string'||s.hex.length<2*SAMPLE_HEADER_BYTES||s.hex.length>2*(SAMPLE_HEADER_BYTES+capacity)||s.hex.length%2||!/^[0-9a-f]+$/i.test(s.hex)||typeof s.crc32!=='string'||!/^[0-9a-f]{8}$/i.test(s.crc32))throw Error('Invalid backup sample data');
 const raw=Uint8Array.from(s.hex.match(/../g),x=>parseInt(x,16));
 if(crc32(raw)!==parseInt(s.crc32,16))throw Error('Backup sample checksum mismatch');
 return {kits:k,samples:normalize(raw,capacity)};
}
// MSB1 has a bounded binary header and the exact portable wire records.
 // No raw flash sectors, system settings or device-specific credentials.
export const MSB_HEADER=72,MSB_SAMPLE_OFF=MSB_HEADER+SIZE[KIND.CURRENT]+KIT_COUNT*SIZE[KIND.KIT];
export function encodeMSB(complete,validate,capacity=CAP){
 const k=validateSnapshot(complete.kits,validate),samples=normalize(complete.samples,capacity);
 if(currentRefs(k.current).some(id=>k.kits[id]?.[0]!==1))throw Error('Current performance references an empty kit');
 const data=new Uint8Array(MSB_SAMPLE_OFF+samples.length),d=new DataView(data.buffer);
 data.set([77,83,66,49]); // MSB1
 const put=(p,v)=>d.setUint32(p,v,true);
 [1,SIZE[KIND.CURRENT],SIZE[KIND.KIT],KIT_COUNT,samples.length,crc32(k.current)].forEach((v,i)=>put(4+i*4,v));
 let pos=MSB_HEADER;data.set(k.current,pos);pos+=k.current.length;
 k.kits.forEach((r,i)=>{put(28+i*4,crc32(r));data.set(r,pos);pos+=r.length;});
 put(60,crc32(samples));put(68,crc32(data.subarray(0,68)));
 data.set(samples,pos);return data;
}
export async function captureComplete(p,validate,progress=()=>{}){
 const cap=await p.sampleCapability(),kits=await capture(p,validate,progress);
 const raw=await p.readSampleBank(progress);
 const samples=normalize(raw.data,cap.capacity),again=await capture(p,validate,progress);
 if(!same(kits,again))throw Error('Kits or performance changed during backup; read again');
 return {kits,samples,fingerprint:raw.fingerprint,capacity:cap.capacity};
}
export async function restoreComplete(p,validate,before,desired,progress=()=>{}){
 const a=await captureComplete(p,validate,progress);
 if(!same(a.kits,before.kits)||!equal(a.samples,before.samples)||a.fingerprint!==before.fingerprint)throw Error('FM1 changed after preflight; no writes performed');
 normalize(desired.samples,a.capacity);
 planChanges(a.kits,desired.kits,validate,{restoreCurrent:true});
 // Restore the saved kit records and current performance before overwriting audio.
 await applyChanges(p,a.kits,desired.kits,validate,{restoreCurrent:true,allowReferenced:true,progress});
 if(!equal(a.samples,desired.samples))await p.writeSampleBank(desired.samples,a.fingerprint,progress);
 const final=await captureComplete(p,validate,progress);
 if(!same(final.kits,desired.kits)||!equal(final.samples,desired.samples))throw Error('Complete restore verification mismatch; reconnect and inspect device');
 return final;
}
export function initSamplerBackup(bridge){
 const $=id=>document.getElementById(id);
 let full=null,sourceName='';
 const render=()=>{
  $('full-save').disabled=bridge.busy()||!bridge.connected();
  $('full-open').disabled=bridge.busy()||!bridge.ready();
  $('full-write').disabled=bridge.busy()||!bridge.connected()||!full;
  $('full-usb').disabled=bridge.busy()||!bridge.ready()||!full;
  $('full-info').textContent=full?sourceName+' · validated complete backup':'No complete backup selected.';
 };
 const act=(id,fn)=>{$(id).onclick=async()=>{try{await fn();}catch(e){bridge.error(e);}finally{render();}};};
 act('full-save',async()=>{
  if(bridge.kitPending()&&!(await bridge.question('Discard staged kits?','The backup reads actual FM1 data, not staged kit changes. Save your staged workspace first.','Read backup')))return;
  let json=null;
  await bridge.task('Read complete FM1 backup',async()=>{
   const a=await captureComplete(bridge.connection().protocol,bridge.validate(),bridge.progress);
   json=fullJSON(a.kits,a.samples);full={kits:a.kits,samples:a.samples};sourceName="FM1 backup";bridge.setWorkspace(a.kits,false);
  });
  if(json)bridge.download(json,'mashina-drum-sampler-complete.json');
 });
 act('full-open',async()=>{
  const f=await bridge.readFile();if(!f)return;
  full=importFull(f.json,bridge.validate());sourceName=f.name;
 });
 act('full-usb',async()=>{
  if(!full)throw Error('Read or open a complete backup first');
  const data=encodeMSB(full,bridge.validate());
  const name=sourceName.replace(/\.json$/i,'');
  bridge.downloadBinary(data,name==='FM1 backup'?'LIVE-SET.MSB':name+'.MSB');
 });
 act('full-write',async()=>{
  if(bridge.kitPending())throw Error('Write or discard the staged kit queue before complete restore');
  const desired=full;let before=null;
  await bridge.task('Read device before complete restore',async()=>{
   const a=await captureComplete(bridge.connection().protocol,bridge.validate(),bridge.progress);
   normalize(desired.samples,a.capacity);planChanges(a.kits,desired.kits,bridge.validate(),{restoreCurrent:true});before=a;
  });
  if(!before||!await bridge.question('Replace complete FM1 data?','All eight USER kits, current performance and the entire shared sample bank will be restored. Save a backup of the existing device first. Individual writes are verified but the full restore is not atomic; power loss can erase audio. Stop external playback, leave the device powered and do not operate controls.','Write complete backup'))return;
  await bridge.task('Write complete backup',async()=>{
   try{
    const a=await restoreComplete(bridge.connection().protocol,bridge.validate(),before,desired,bridge.progress);
    bridge.setWorkspace(a.kits,false);bridge.status('Backup restored and verified. Use SAVE ALL on FM1 to persist current performance. Read FM1 on the Samples tab to refresh staged audio.');
   }catch(e){bridge.disconnect('Restore stopped. Reconnect and inspect device before retrying.');throw e;}
  });
 });
 return {render,reset(){full=null;sourceName='';render();}};
}
