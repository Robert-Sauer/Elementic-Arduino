import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {spawnSync} from 'node:child_process';
const root=fileURLToPath(new URL('../../',import.meta.url));
const ndk=path.join(process.env.LOCALAPPDATA||'','Android/Sdk/ndk');
const version=fs.readdirSync(ndk).sort((a,b)=>b.localeCompare(a,undefined,{numeric:true}))[0];
const compiler=process.env.ELEMENTIC_CXX||path.join(ndk,version,'toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'elementic-a2-storage-')),out=path.join(dir,'storage.wasm');
// AVR-like byte durability with RP2040-like GPIO0 capabilities; this is a fault
// model, NOT certification of flash-sector EEPROM emulation on an RP2040.
const args=['--target=wasm32','-std=c++11','-O1','-ffreestanding','-fno-builtin','-nostdlib','-Wl,--no-entry','-Wl,--export-all','-D__AVR__','-DARDUINO_ARCH_RP2040','-DNUM_DIGITAL_PINS=256','-I'+path.join(root,'test/host/storage_assignment'),'-I'+path.join(root,'src'),'-I'+path.join(root,'include'),path.join(root,'test/host/storage_assignment/test_main.cpp'),'-o',out];
const built=spawnSync(compiler,args,{encoding:'utf8',windowsHide:true});if(built.status!==0)throw Error(built.stderr);
const {instance}=await WebAssembly.instantiate(fs.readFileSync(out),{});
const checks=Object.entries(instance.exports).filter(([n])=>n.startsWith('test_')).map(([name,run])=>({name,result:run()}));
const vectors=JSON.parse(fs.readFileSync(path.join(root,'test/fixtures/pin_assignment/vectors.json'),'utf8'));
for(const row of vectors.wire_frames){const length=instance.exports.golden_frame(row.version);const actual=Buffer.from(instance.exports.memory.buffer,instance.exports.golden_buffer(),length).toString('hex');checks.push({name:'shared_wire_v'+row.version,result:actual===row.frame_hex?0:1});}
console.log(JSON.stringify({artifact:out,checks},null,2));if(checks.some(c=>c.result))process.exitCode=1;
