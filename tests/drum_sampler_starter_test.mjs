import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {decodeSampleBank,encodeSampleBank,SAMPLE_HEADER_BYTES} from '../web/drums-sample-core.mjs';
const CAP=490496,bank=new Uint8Array(readFileSync('build/emu/starter-samples.bin'));
const slots=decodeSampleBank(bank,CAP),json=JSON.parse(readFileSync('build/emu/starter-samples.json'));
assert.equal(SAMPLE_HEADER_BYTES,1024);
assert.ok(bank.length<=0x93000-0x71000);
assert.equal(slots.length,32);assert.equal(json.slots.length,32);
assert.equal(new Set(slots.map(s=>s.name)).size,32);
for(let i=0;i<32;i++){
 const s=slots[i];assert.equal(s.rate,11025);assert.equal(s.name,json.slots[i].name);
 assert.deepEqual(Buffer.from(s.pcm),Buffer.from(json.slots[i].pcm,'base64'));
 assert.ok(s.pcm.some(x=>x!==0));assert.equal(s.pcm.at(-1),0);
 if(i>=16)assert.notDeepEqual(s.pcm,slots[i-16].pcm);
}
assert.deepEqual(encodeSampleBank(slots,CAP),bank);
console.log('PASS: 32 distinct original samples, PCM and JSON match SMP4, fit factory region');
