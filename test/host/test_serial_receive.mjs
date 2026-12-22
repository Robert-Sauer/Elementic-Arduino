// Execute the actual V2/V3 receive-loop prefix, with real frame encoding/decoding.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {spawnSync} from 'node:child_process';
const root=fileURLToPath(new URL('../../',import.meta.url));
const source=fs.readFileSync(path.join(root,'src/serial.cpp'),'utf8');
const extract=name=>{const start=source.indexOf(`void ${name}(`);if(start<0)return '';const end=source.indexOf('\n}',start);if(end<0)throw Error('Missing function end: '+name);return source.slice(start,end+2)+'\n';};
const start=source.indexOf('void serialloop() {');
const end=source.indexOf('    // Protocol V1 (legacy): validate and parse S02 records.',start);
if(start<0||end<0)throw Error('Production receive-loop boundaries changed; review fixture extraction');
const receiver=extract('clearIncomingData')+extract('consumeIncomingData')+source.slice(start,end)+'}\n';
const ndk=path.join(process.env.LOCALAPPDATA||'','Android/Sdk/ndk');
const version=fs.readdirSync(ndk).sort((a,b)=>b.localeCompare(a,undefined,{numeric:true}))[0];
const compiler=process.env.ELEMENTIC_CXX||path.join(ndk,version,'toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'elementic-serial-receive-'));
fs.writeFileSync(path.join(dir,'receiver-under-test.inc'),receiver);
const checks=[];
for(const wire of [2,3]){
 const out=path.join(dir,`wire${wire}.wasm`);
 const args=['--target=wasm32','-std=c++11','-O1','-ffreestanding','-fno-builtin','-nostdlib','-Wl,--no-entry','-Wl,--export-all',`-DELEMENTIC_WIRE_PROTOCOL_VERSION=${wire}`,'-I'+dir,'-I'+path.join(root,'test/host/storage_assignment'),'-I'+path.join(root,'src'),'-I'+path.join(root,'include'),path.join(root,'test/host/serial_receive/test_main.cpp'),'-o',out];
 const built=spawnSync(compiler,args,{encoding:'utf8',windowsHide:true});if(built.status!==0)throw Error(built.stderr);
 const {instance}=await WebAssembly.instantiate(fs.readFileSync(out),{});
 for(const [name,run] of Object.entries(instance.exports))if(name.startsWith('test_'))checks.push({wire,name,result:run()});
}
console.log(JSON.stringify({artifact:dir,checks},null,2));if(checks.some(c=>c.result))process.exitCode=1;
