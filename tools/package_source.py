"""Package the committed application and exact JUCE dependency as corresponding source."""
import argparse
import hashlib
import json
import subprocess
import tempfile
import zipfile
from pathlib import Path
from release_version import release_version

ROOT = Path(__file__).resolve().parents[1]

def git(folder, *args):
    return subprocess.check_output(['git', '-c', 'safe.directory=' + folder.as_posix(), '-C', str(folder), *args])

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    dependency = parser.add_mutually_exclusive_group(required=True)
    dependency.add_argument('--juce-source', type=Path)
    dependency.add_argument('--juce-archive', type=Path,
                            help='Prior corresponding-source ZIP containing the locked JUCE and SOURCE-MANIFEST.json')
    parser.add_argument('--quickjs-source', type=Path, help='Exact QuickJS-NG source used for the embedded build')
    parser.add_argument('--insight-source', type=Path, help='Exact optional CyInsightLib source used for the build')
    args = parser.parse_args()
    juce = args.juce_source.resolve() if args.juce_source else None
    lock = json.loads((ROOT / 'release-worker.lock.json').read_text('utf-8'))
    if git(ROOT, 'status', '--porcelain').strip():
        raise SystemExit('Commit the reviewed source before packaging it.')
    if juce and git(juce, 'status', '--porcelain').strip():
        raise SystemExit('JUCE has local edits; use the locked unmodified checkout.')
    revision = git(ROOT, 'rev-parse', 'HEAD').decode().strip()
    previous = None
    if juce:
        juce_revision = git(juce, 'rev-parse', 'HEAD').decode().strip()
    else:
        previous = zipfile.ZipFile(args.juce_archive)
        previous_manifest = json.loads(previous.read('ShaderixFrame-source/SOURCE-MANIFEST.json'))
        juce_revision = previous_manifest['juce_commit']
    if juce_revision != lock['juce']['commit']:
        raise SystemExit('JUCE revision differs from the worker lock.')
    version = release_version()
    destination = ROOT / f'dist/ShaderixFrame-{version}-source.zip'
    manifest = {'version': version, 'application_commit': revision, 'juce_commit': juce_revision, 'files': [], 'excluded_unused_demo_configs': []}
    (ROOT / 'build/qa').mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='source-package-', dir=ROOT / 'build/qa') as temporary:
        with zipfile.ZipFile(destination, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as output:
            sources = [(ROOT, '')] + ([(juce, 'juce/')] if juce else [])
            for index, (folder, prefix) in enumerate(sources):
                archive = Path(temporary) / f'{index}.zip'
                git(folder, 'archive', '--format=zip', '--output=' + str(archive), 'HEAD')
                with zipfile.ZipFile(archive) as source:
                    for entry in source.infolist():
                        if entry.is_dir():
                            continue
                        name = prefix + entry.filename
                        if Path(name).is_absolute() or '..' in Path(name).parts:
                            raise SystemExit('Invalid source archive path')
                        if prefix and Path(entry.filename).name == 'google-services.json':
                            manifest['excluded_unused_demo_configs'].append(name)
                            continue
                        data = source.read(entry)
                        output.writestr('ShaderixFrame-source/' + name, data)
                        manifest['files'].append({'path': name, 'sha256': hashlib.sha256(data).hexdigest()})
            if previous:
                expected = {item['path']: item['sha256'] for item in previous_manifest['files']
                            if item['path'].startswith('juce/')}
                actual = {name.removeprefix('ShaderixFrame-source/'): name for name in previous.namelist()
                          if name.startswith('ShaderixFrame-source/juce/') and not name.endswith('/')}
                if not expected or set(expected) != set(actual):
                    raise SystemExit('JUCE archive entries differ from its source manifest.')
                for name in sorted(expected):
                    if Path(name).is_absolute() or '..' in Path(name).parts:
                        raise SystemExit('Invalid JUCE archive path')
                    data = previous.read(actual[name])
                    if hashlib.sha256(data).hexdigest() != expected[name]:
                        raise SystemExit('JUCE source fingerprint differs: ' + name)
                    output.writestr('ShaderixFrame-source/' + name, data)
                    manifest['files'].append({'path': name, 'sha256': expected[name]})
                manifest['excluded_unused_demo_configs'] = previous_manifest.get('excluded_unused_demo_configs', [])
                previous.close()
            for folder, prefix, reference in (
                (args.quickjs_source, 'quickjs', 'd7215b0ad3fc2c562e8317fd9bca058fd4863804'),
                (args.insight_source, 'cyinsightlib', 'bc844721f2c1be0d037cc506be4f7d0d921329a4')):
                if not folder:
                    continue
                folder = folder.resolve()
                if not (folder / 'CMakeLists.txt').is_file():
                    raise SystemExit('Missing dependency source: ' + prefix)
                manifest[prefix + '_reference_commit'] = reference
                if (folder / '.git').exists():
                    if git(folder, 'status', '--porcelain').strip() or git(folder, 'rev-parse', 'HEAD').decode().strip() != reference:
                        raise SystemExit('Use the exact clean pinned dependency: ' + prefix)
                    archive = Path(temporary) / (prefix + '.zip')
                    git(folder, 'archive', '--format=zip', '--output=' + str(archive), reference)
                    with zipfile.ZipFile(archive) as source:
                        members = [(e.filename, source.read(e)) for e in source.infolist() if not e.is_dir()]
                else:
                    members = []
                    for source in sorted(folder.rglob('*')):
                        relative = source.relative_to(folder)
                        if any(part in ('.git', 'build', 'out', 'node_modules', '__pycache__') for part in relative.parts):
                            continue
                        if source.is_symlink():
                            raise SystemExit('Dependency source symlink is not supported: ' + prefix)
                        if source.is_file():
                            members.append((relative.as_posix(), source.read_bytes()))
                for name, data in members:
                    if Path(name).is_absolute() or '..' in Path(name).parts:
                        raise SystemExit('Invalid dependency source path')
                    path = prefix + '/' + name
                    output.writestr('ShaderixFrame-source/' + path, data)
                    manifest['files'].append({'path': path, 'sha256': hashlib.sha256(data).hexdigest()})
            output.writestr('ShaderixFrame-source/SOURCE-MANIFEST.json', json.dumps(manifest, indent=2) + '\n')
    print(destination)
    print('Source files:', len(manifest['files']))

if __name__ == '__main__':
    main()
