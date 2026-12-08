import {readFile, readdir} from 'node:fs/promises';
import {createHash} from 'node:crypto';
import {fileURLToPath} from 'node:url';
import {resolve, relative} from 'node:path';
const root = fileURLToPath(new URL('../', import.meta.url));
const digest = data => createHash('sha256').update(data).digest('hex');
async function walk(dir) {
  const results = await Promise.all((await readdir(dir, {withFileTypes:true})).filter(e =>
    !['build','tests','sdkconfig','sdkconfig.old'].includes(e.name)).map(e => e.isDirectory() ? walk(resolve(dir,e.name)) : resolve(dir,e.name)));
  return results.flat().sort();
}
const entries = await Promise.all((await walk(resolve(root,'firmware'))).map(async p => `${relative(root,p)}:${digest(await readFile(p))}\n`));
const manifest = JSON.parse(await readFile(resolve(root,'public/firmware/manifest.json'),'utf8'));
if(manifest.sourceSha256 !== digest(entries.join(''))) throw Error('Firmware sources changed. Run npm run firmware:build.');
for(const f of [...manifest.files,manifest.merged]) {
  const bytes=await readFile(resolve(root,'public/firmware',f.path));
  if(bytes.length!==f.size || digest(bytes)!==f.sha256) throw Error(`Firmware integrity failed: ${f.path}`);
}
console.log('Firmware source fingerprint and all packaged binary hashes match.');
