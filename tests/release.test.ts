import {describe,it,expect,vi,afterEach} from 'vitest';
import {validateManifest,prepareFiles} from '../src/lib/release';
import {readFileSync} from 'node:fs';
const fixture=()=>JSON.parse(readFileSync(new URL('../public/firmware/manifest.json',import.meta.url),'utf8'));
afterEach(()=>vi.unstubAllGlobals());
describe('firmware validation',()=>{
  it('accepts the actual packaged release',()=>expect(validateManifest(fixture()).chip).toBe('ESP32-C3'));
  it.each(['chip','board','adapter','flashSize','validation'])('rejects a different %s',field=>{
    const m=fixture();m[field]='unexpected';expect(()=>validateManifest(m)).toThrow();
  });
  it('rejects paths outside the fixed firmware directory',()=>{
    const m=fixture();m.files[0].path='https://example.com/firmware.bin';expect(()=>validateManifest(m)).toThrow();
  });
  it('rejects overlapping or out-of-bounds images',()=>{
    const m=fixture();m.files[0].size=0x9000;expect(()=>validateManifest(m)).toThrow();
    m.files[0].size=100;m.files[1].address=0x100;expect(()=>validateManifest(m)).toThrow();
  });
  it('checks the real binaries against their hashes',async()=>{
    vi.stubGlobal('fetch',vi.fn(async(url:string)=>new Response(readFileSync(new URL('../public'+url,import.meta.url)))));
    const files=await prepareFiles(fixture());expect(files).toHaveLength(3);expect(files[2].data[0]).toBe(0xe9);
  });
  it('rejects corrupted bytes before connecting',async()=>{
    vi.stubGlobal('fetch',vi.fn(async()=>new Response(new Uint8Array([0,1,2]))));
    await expect(prepareFiles(fixture())).rejects.toThrow('Integrity check failed');
  });
  it('reports missing release files',async()=>{
    vi.stubGlobal('fetch',vi.fn(async()=>new Response(null,{status:404})));
    await expect(prepareFiles(fixture())).rejects.toThrow('Could not download');
  });
});
