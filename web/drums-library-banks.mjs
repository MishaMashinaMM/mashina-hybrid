// SPDX-License-Identifier: GPL-3.0-only
// The offline bank picker shares the same checksum and capacity validation as
// user-imported SMP files. Loading a collection never writes to the device.
import {decodeSampleBank,SAMPLE_HEADER_BYTES} from './drums-sample-core.mjs';
export const BUILTIN_BANKS=Object.freeze({
  factory:Object.freeze({label:'Factory',url:'starter-samples.bin'}),
  sustained:Object.freeze({label:'Sustained test',url:'banks/SUSTAINED.SMP'}),
  instruments:Object.freeze({label:'Instrument textures',url:'banks/INSTRUMENTS.SMP'})
});
export async function loadBuiltinBank(id,capacity,fetcher=fetch){
  if(!Object.hasOwn(BUILTIN_BANKS,id))throw Error('Unknown sample bank');
  const bank=BUILTIN_BANKS[id],response=await fetcher(bank.url,{cache:'no-cache'});
  if(!response.ok)throw Error(bank.label+' sample bank unavailable: '+response.status);
  const data=new Uint8Array(await response.arrayBuffer());
  if(data.length<SAMPLE_HEADER_BYTES||data.length>SAMPLE_HEADER_BYTES+capacity)throw Error(bank.label+' exceeds current sample bank capacity');
  const slots=decodeSampleBank(data,capacity);
  if(slots.some(s=>s===null))throw Error(bank.label+' bank is incomplete');
  return slots;
}
