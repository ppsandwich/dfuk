"""Package actual IDF output. No placeholder images are accepted."""
from pathlib import Path
import hashlib, json, shutil

ROOT = Path(__file__).resolve().parents[1]
FW = ROOT / 'firmware'

def sources():
    return sorted(p for p in FW.rglob('*') if p.is_file() and 'build' not in p.parts and 'tests' not in p.parts
                  and p.name not in ('sdkconfig', 'sdkconfig.old'))

def fingerprint():
    return hashlib.sha256(''.join(f'{p.relative_to(ROOT).as_posix()}:{hashlib.sha256(p.read_bytes()).hexdigest()}\n'
                                 for p in sources()).encode()).hexdigest()

if __name__ == '__main__':
    dest = ROOT / 'public/firmware'
    dest.mkdir(parents=True, exist_ok=True)
    app = FW / 'build/dfuk.bin'
    if not app.exists(): raise SystemExit('Build the ESP-IDF firmware first.')
    if max(p.stat().st_mtime for p in sources()) > app.stat().st_mtime:
        raise SystemExit('Firmware source is newer than its binary. Rebuild before packaging.')
    manifest = dict(schema=1, name='DFUk', version='0.1.0', board='spark-analyzer', chip='ESP32-C3',
                    flashSize='4MB', adapter='controlled-source-v1', validation='bench-test-required',
                    sourceSha256=fingerprint(), idf='5.5.2', files=[])
    for src, name, offset in [('bootloader/bootloader.bin','bootloader.bin',0),
                              ('partition_table/partition-table.bin','partitions.bin',0x8000),
                              ('dfuk.bin','dfuk.bin',0x10000)]:
        data = (FW / 'build' / src).read_bytes()
        if offset != 0x8000 and (data[0] != 0xe9 or int.from_bytes(data[12:14],'little') != 5):
            raise SystemExit(f'{src} is not an ESP32-C3 image')
        (dest/name).write_bytes(data)
        manifest['files'].append(dict(path=name, address=offset, size=len(data),
            sha256=hashlib.sha256(data).hexdigest(), md5=hashlib.md5(data).hexdigest()))
    merged = bytearray(b'\xff' * (0x10000 + len((dest/'dfuk.bin').read_bytes())))
    for f in manifest['files']:
        merged[f['address']:f['address']+f['size']] = (dest/f['path']).read_bytes()
    (dest/'dfuk-full.bin').write_bytes(merged)
    manifest['merged'] = dict(path='dfuk-full.bin', address=0, size=len(merged), sha256=hashlib.sha256(merged).hexdigest())
    (dest/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    for name in ['adapter.md','protocol.md','validation.md']:
        if (ROOT/'docs'/name).exists(): shutil.copyfile(ROOT/'docs'/name, ROOT/'public'/name)
    if (ROOT/'THIRD_PARTY_NOTICES.txt').exists(): shutil.copyfile(ROOT/'THIRD_PARTY_NOTICES.txt', ROOT/'public/THIRD_PARTY_NOTICES.txt')
    print(f'Packaged DFUk {manifest["version"]}: {len(merged):,} bytes; source {manifest["sourceSha256"][:12]}')
