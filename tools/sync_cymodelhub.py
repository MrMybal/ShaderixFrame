"""Pin the MIT-only CyModelHub client from an immutable local Git revision."""
import argparse
import hashlib
import io
import json
import re
import subprocess
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VENDOR = ROOT / 'vendor/cymodelhub'
LOCK = ROOT / 'cymodelhub.lock.json'
FILES = ('CMakeLists.txt', 'LICENSE-MIT', 'LICENSE', 'README.md', 'VERSION.md',
         'docs/INTEGRATION.md', 'docs/INTEGRATION.fr.md', 'include/cymodelhub/client.hpp',
         'examples/client/ensure_model.cpp', 'src/client.cpp', 'src/platform.cpp',
         'src/platform.hpp', 'third_party/nlohmann/json.hpp', 'third_party/nlohmann/LICENSE.MIT')

def fingerprints():
    return {p.relative_to(VENDOR).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(VENDOR.rglob('*')) if p.is_file()}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--source', type=Path)
    parser.add_argument('--revision')
    args = parser.parse_args()
    if LOCK.exists():
        record = json.loads(LOCK.read_text(encoding='utf-8'))
        if fingerprints() != record['files']:
            raise SystemExit('Modified CyModelHub snapshot; preserve local changes before updating')
        if args.check:
            print('CyModelHub client ' + record['version'] + ' @ ' + record['revision'] + ': snapshot verified')
            return
        raise SystemExit('Snapshot already pinned; update explicitly after reviewing upstream changes')
    if args.check or not args.source or not re.fullmatch(r'[0-9a-f]{40}', args.revision or ''):
        parser.error('Provide --source and an exact --revision for the initial snapshot')
    if VENDOR.exists():
        raise SystemExit('Refusing to replace an unrecorded vendor directory')
    source = args.source.resolve()
    archive = subprocess.check_output(['git', '-c', 'safe.directory='+source.as_posix(),
        '-C', str(source), 'archive', '--format=zip', args.revision, *FILES])
    with zipfile.ZipFile(io.BytesIO(archive)) as zipped:
        if set(x.filename for x in zipped.infolist() if not x.is_dir()) != set(FILES):
            raise SystemExit('Incomplete client source archive')
        for name in FILES:
            target = VENDOR / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(zipped.read(name))
    version = re.search(r'project\(CyModelHub VERSION ([\d.]+)', (VENDOR/'CMakeLists.txt').read_text()).group(1)
    LOCK.write_text(json.dumps({'repository': 'https://github.com/MrMybal/CyModelHub',
        'revision': args.revision, 'version': version, 'scope': 'MIT client only',
        'files': fingerprints()}, indent=2)+'\n', encoding='utf-8')
    print('Pinned CyModelHub client ' + version + ' @ ' + args.revision)

if __name__ == '__main__':
    main()
