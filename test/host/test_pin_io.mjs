// Execute real input.cpp/output.cpp with recorded Arduino calls, no hardware.
// Uses an existing Clang + wasm-ld toolchain; no downloads or native C++ runtime.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {spawnSync} from 'node:child_process';

const root = fileURLToPath(new URL('../../', import.meta.url));
const override = process.argv.find(arg => arg.startsWith('--source-root='));
const sourceRoot = override ? path.resolve(override.slice('--source-root='.length)) : root;
const fixture = path.join(root, 'test/host/pin_io');
let compiler = process.env.ELEMENTIC_CXX;
if (!compiler && process.platform === 'win32') {
  const ndk = path.join(process.env.LOCALAPPDATA || '', 'Android/Sdk/ndk');
  if (fs.existsSync(ndk)) {
    for (const version of fs.readdirSync(ndk).sort((a,b) => b.localeCompare(a, undefined, {numeric:true}))) {
      const bin = path.join(ndk, version, 'toolchains/llvm/prebuilt/windows-x86_64/bin');
      if (fs.existsSync(path.join(bin, 'wasm-ld.exe'))) { compiler = path.join(bin, 'clang++.exe'); break; }
    }
  }
}
compiler ||= 'clang++';
const temporary = fs.mkdtempSync(path.join(os.tmpdir(), 'elementic-pin-io-'));
const binary = path.join(temporary, 'pin-io.wasm');
const command = ['--target=wasm32', '-std=c++11', '-O1', '-ffreestanding', '-fno-builtin',
  '-nostdlib', '-Wl,--no-entry', '-Wl,--export-all', '-I'+fixture,
  '-I'+path.join(sourceRoot, 'src'), '-I'+path.join(root,'include'), path.join(fixture, 'test_main.cpp'), '-o', binary];
const compiled = spawnSync(compiler, command, {encoding:'utf8', windowsHide:true});
if (compiled.error || compiled.status !== 0) {
  throw Error('Pin-I/O fixture did not compile. Set ELEMENTIC_CXX to existing Clang with wasm-ld.\n'+
    (compiled.error?.message || compiled.stderr));
}
const {instance} = await WebAssembly.instantiate(fs.readFileSync(binary), {});
const results = Object.entries(instance.exports).filter(([name]) => name.startsWith('test_'))
  .map(([name,run]) => ({name, result:run()}));
console.log(JSON.stringify({sourceRoot, compiler, artifact:binary, checks:results,
  assignedTrace:instance.exports.assigned_trace() >>> 0}, null, 2));
process.exitCode = results.some(check => check.result !== 0) ? 1 : 0;
