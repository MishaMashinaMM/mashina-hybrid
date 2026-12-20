/* SPDX-License-Identifier: GPL-3.0-only */
import {productOf,logicalImage,sha256hex,Package} from './fm1pkg.mjs';
import {Updater} from './fm1ota.mjs';
import {makeWriteProgress} from './drums-installer-progress.mjs';
const $=id=>document.getElementById(id);
let verified=null,busy=false,manifest=null;
const warning='Every installation resets the sample bank, USER setups, current performance, macros, and global settings. No migration. Back up first. Resume only with this exact firmware package.';
const label=()=>{$('install').disabled=!verified||busy||!$('ack').checked;};
const log=s=>{$('log').textContent+=s+'\n';};
const status=s=>{$('status').textContent=s;};
$('copy-report').onclick=async()=>{const report='MASHINA HYBRID installer report\nDate: '+new Date().toISOString()+'\nBuild: '+(manifest?.commit||'unknown')+'\nBrowser: '+navigator.userAgent+'\nStatus: '+$('status').textContent+'\nLog:\n'+$('log').textContent;
 try{await navigator.clipboard.writeText(report);$('copy-state').textContent='Copied';}catch{$('report-box').hidden=false;$('report-box').value=report;$('report-box').select();}};
$('ack').onchange=label;label();status('Verifying package…');
try{
 const manifestResponse=await fetch('./firmware/manifest.json',{cache:'no-store'});if(!manifestResponse.ok)throw Error('Manifest download failed');
 const meta=await manifestResponse.json();
 manifest=meta;$('release-stamp').textContent='v0.3-test1 · MASHINA HYBRID · BUILD '+String(meta.commit).slice(0,7);
 if(meta.version!=='v0.3-test1'||meta.product!=='FM-1_923'||meta.file!=='mashina-hybrid-0.3-test1.fwsc')throw Error('Unexpected manifest');
 const resp=await fetch('./firmware/'+meta.file,{cache:'no-store'});if(!resp.ok)throw Error('Package download failed');
 const raw=new Uint8Array(await resp.arrayBuffer());
 if(await sha256hex(raw)!==meta.sha256||productOf(raw)!==meta.product)throw Error('Package integrity or identity check failed');
 const pkg=new Package(raw);
 if(pkg.product!==meta.product||pkg.flashSize!==0x93000||pkg.appBase!==0x4000||pkg.appOff!==0x4120||pkg.app.size!==0x54A90||!pkg.entries.some(e=>e.name==='ota.bin'))throw Error('Unexpected firmware package layout');
 verified={image:logicalImage(raw),product:meta.product,flashOffset:pkg.flashEntry.dataOff,flashSize:pkg.flashSize,appBase:pkg.appBase};
 log('Verified '+meta.file+'\nSHA-256: '+meta.sha256+'\nSource: '+meta.commit);
 status('Ready');label();
}catch(e){status(String(e));}
$('install').onclick=async()=>{
 if(!verified||busy||!$('ack').checked)return;
 if(!confirm(warning))return;
 busy=true;label();$('ack').disabled=true;$('bar').removeAttribute('value');
 try{
  const access=await navigator.requestMIDIAccess({sysex:true});
  const up=new Updater(access,log,{refresh:()=>navigator.requestMIDIAccess({sysex:true}),expectedLoader:'ota-FM-1_923'});
  const writeProgress=makeWriteProgress(verified.flashOffset,verified.flashSize,verified.appBase);
  const step=(key,n='',addr,len)=>{
   if(key==='write'){
    const percent=writeProgress(addr,len);
    $('bar').value=percent;status('write '+n+' ('+percent+'%)');
   }else{
    if(key==='reboot')$('bar').value=99;
    status(key+' '+n);
    if(key!=='verify')log(key+' '+n);
   }
  };
  const ota=await up.find(id=>id.model==='ota-FM-1');
  if(ota){ota.link.close();if(ota.id.text!=='ota-FM-1_923')throw Error('FM1 is running another firmware’s update loader. Finish that interrupted installation with its original package before installing HYBRID.');if(!(await up.resume(verified.image,step,verified.product)))throw Error('Resume stopped');}
  else await up.install(verified.image,verified.product,step);
  $('bar').value=100;status('Installation complete. Verify boot and sound on FM1.');log('Verified device identity: '+verified.product);
 }catch(e){status(String(e));log(String(e)+'\nResume only with this exact firmware package.');}
 finally{busy=false;$('ack').disabled=false;if(!$('bar').hasAttribute('value'))$('bar').value=0;label();}
};

