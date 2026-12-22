// Run actual timer and lifecycle code with a controlled 32-bit millisecond clock.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {spawnSync} from 'node:child_process';
const root=fileURLToPath(new URL('../../',import.meta.url));
const override=process.argv.find(a=>a.startsWith('--source-root='));
const sourceRoot=override?path.resolve(override.slice(14)):root;
const source=fs.readFileSync(path.join(sourceRoot,'src/Elementic.cpp'),'utf8');
const header=fs.readFileSync(path.join(sourceRoot,'include/Elementic.h'),'utf8');
const extract=name=>{const start=source.indexOf(`void ${name}() {`),end=source.indexOf('\n}',start);if(start<0||end<0)throw Error('Missing production function '+name);return source.slice(start,end+2)+'\n';};
const start=source.indexOf('  if (DeleteOutput>0){'),end=source.indexOf('  if (DeleteInput>0){',start);
if(start<0||end<0)throw Error('Production deletion boundaries changed');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'elementic-signal-timer-'));
fs.writeFileSync(path.join(dir,'lifecycle-under-test.inc'),extract('SetOutputsSafe')+extract('ClearRuntimeConfiguration')+'void deleteRequestedOutput(){\n'+source.slice(start,end)+'}\n');
const ndk=path.join(process.env.LOCALAPPDATA||'','Android/Sdk/ndk');
const version=fs.readdirSync(ndk).sort((a,b)=>b.localeCompare(a,undefined,{numeric:true}))[0];
const compiler=process.env.ELEMENTIC_CXX||path.join(ndk,version,'toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe');
const checks=[];
for(const assignment of [0,1]){
 const wasm=path.join(dir,`timer-${assignment}.wasm`);
 const args=['--target=wasm32','-std=c++11','-O1','-ffreestanding','-fno-builtin','-nostdlib','-Wl,--no-entry','-Wl,--export-all',`-DELEMENTIC_PIN_ASSIGNMENT_VERSION=${assignment}`,'-I'+dir,'-I'+path.join(root,'test/host/pin_io'),'-I'+path.join(sourceRoot,'src'),'-I'+path.join(root,'include'),path.join(root,'test/host/signal_timer/test_main.cpp'),'-o',wasm];
 const built=spawnSync(compiler,args,{encoding:'utf8',windowsHide:true});if(built.status!==0)throw Error(built.stderr);
 const {instance}=await WebAssembly.instantiate(fs.readFileSync(wasm),{});
 for(const [name,run] of Object.entries(instance.exports))if(name.startsWith('test_'))checks.push({assignment,name,result:run()});
}
// Catch a production/fixture type mismatch, which hid the former AVR overflow.
checks.push({name:'production_countdown_is_unsigned16_in_header_and_definition',result:+(!/extern uint16_t OutputSignalCountdown\[/.test(header)||!/uint16_t\s+OutputSignalCountdown\[/.test(source))});
checks.push({name:'production_timestamp_is_unsigned32_in_header_and_definition',result:+(!/extern uint32_t OutputSignalLastTickMs\[/.test(header)||!/uint32_t\s+OutputSignalLastTickMs\[/.test(source))});
console.log(JSON.stringify({artifact:dir,checks},null,2));
if(checks.some(c=>c.result))process.exitCode=1;
