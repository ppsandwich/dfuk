"""Create a standalone Vercel source bundle, including the built firmware."""
from pathlib import Path
import hashlib
import zipfile

root = Path(__file__).resolve().parents[1]
output = root / 'artifacts'
output.mkdir(exist_ok=True)
archive = output / 'DFUk-vercel.zip'
files = ['.gitignore', '.vercelignore', '.nvmrc', 'vercel.json', 'package.json',
         'package-lock.json', 'index.html', 'tsconfig.json', 'vite.config.ts',
         'playwright.config.ts', 'README.md', 'THIRD_PARTY_NOTICES.txt']
for directory in ['src', 'public', 'firmware', 'scripts', 'docs', 'tests']:
    for path in sorted((root / directory).rglob('*')):
        relative = path.relative_to(root)
        if not path.is_file() or path.is_symlink():
            continue
        if any(part in ('build', '__pycache__') for part in relative.parts):
            continue
        if path.name in ('sdkconfig', 'sdkconfig.old') or path.name.startswith('.env'):
            continue
        files.append(relative.as_posix())
with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED) as bundle:
    for name in sorted(files):
        bundle.write(root / name, 'DFUk/' + name)
digest = hashlib.sha256(archive.read_bytes()).hexdigest()
(output / 'DFUk-vercel.zip.sha256').write_text(f'{digest}  {archive.name}\n')
print(f'Created {archive} ({archive.stat().st_size:,} bytes, {len(files)} files)')
print(f'SHA-256: {digest}')
