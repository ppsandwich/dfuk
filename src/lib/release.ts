export interface FirmwareFile { path: string; address: number; size: number; sha256: string; md5: string }
export interface Release {
  schema: 1; version: string; name: string; board: string; chip: string; flashSize: string;
  adapter: string; validation: string; sourceSha256: string; idf: string;
  files: FirmwareFile[]; merged: Omit<FirmwareFile, 'md5'>;
}
export interface PreparedFile extends FirmwareFile { data: Uint8Array }
const layout = [{path:'bootloader.bin', address:0, limit:0x8000},
  {path:'partitions.bin', address:0x8000, limit:0x1000}, {path:'dfuk.bin', address:0x10000, limit:0x200000}];
export function validateManifest(value: unknown): Release {
  if(!value || typeof value !== 'object') throw Error('The firmware manifest is missing.');
  const m=value as Release;
  if(m.schema!==1 || m.name!=='DFUk' || m.board!=='spark-analyzer' || m.chip!=='ESP32-C3' ||
     m.flashSize!=='4MB' || m.adapter!=='controlled-source-v1' || m.validation!=='bench-test-required' ||
     !/^\d+\.\d+\.\d+$/.test(m.version) || !/^[0-9a-f]{64}$/.test(m.sourceSha256) ||
     !Array.isArray(m.files) || m.files.length!==3) throw Error('This firmware release is not compatible with DFUk.');
  m.files.forEach((f,i) => {
    const l=layout[i];
    if(!f || f.path!==l.path || f.address!==l.address || !Number.isInteger(f.size) || f.size<=0 || f.size>l.limit ||
       !/^[0-9a-f]{64}$/.test(f.sha256) || !/^[0-9a-f]{32}$/.test(f.md5)) throw Error('Invalid firmware image layout.');
  });
  if(!m.merged || m.merged.path!=='dfuk-full.bin' || m.merged.address!==0 ||
     m.merged.size!==0x10000+m.files[2].size || !/^[0-9a-f]{64}$/.test(m.merged.sha256)) throw Error('Invalid full image.');
  return m;
}
export async function loadRelease(): Promise<Release> {
  const response=await fetch(`${import.meta.env.BASE_URL}firmware/manifest.json`,{cache:'no-store', signal:AbortSignal.timeout(15000)});
  if(!response.ok) throw Error(`Could not load firmware (${response.status}).`);
  return validateManifest(await response.json());
}
export async function prepareFiles(release: Release): Promise<PreparedFile[]> {
  validateManifest(release);
  return Promise.all(release.files.map(async f => {
    const response=await fetch(`${import.meta.env.BASE_URL}firmware/${f.path}`,{cache:'no-store', signal:AbortSignal.timeout(30000)});
    if(!response.ok) throw Error(`Could not download ${f.path}.`);
    const data=new Uint8Array(await response.arrayBuffer());
    const hash=Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256', data))).map(b=>b.toString(16).padStart(2,'0')).join('');
    if(data.length!==f.size || hash!==f.sha256) throw Error(`Integrity check failed for ${f.path}. Nothing has been erased.`);
    if(f.address!==0x8000 && (data[0]!==0xe9 || data[12]!==5 || data[13]!==0)) throw Error('Image is not for ESP32-C3.');
    return {...f,data};
  }));
}
