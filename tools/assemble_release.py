"""Merge locally generated CyInstaller platforms and verify every published reference."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import shutil
import zipfile


ROOT = Path(__file__).resolve().parents[1]


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def reference(directory, value):
    name = value['file']
    assert Path(name).name == name and ':' not in name and '\\' not in name, name
    path = directory / name
    assert path.is_file() and path.stat().st_size == value['size'], name
    assert digest(path) == value['sha256'], name
    return path


def archive_check(path, platform, portable=False, payload=False, version=None):
    with zipfile.ZipFile(path) as package:
        entries = package.namelist()
        assert len(entries) == len(set(entries)), path.name
        for name in entries:
            parts = PurePosixPath(name).parts
            assert not name.startswith('/') and '..' not in parts and ':' not in name and '\\' not in name, name
            assert not any(p in ('.git', '.CyDocBuild', 'node_modules', '__pycache__') for p in parts), name
            assert not any(s in name for s in ('VALIDATION_', 'LINUX_VALIDATION', 'SECURITY_QA', 'publisher.key', '.pdb', '.env')), name
        suffix = '.exe' if platform == 'win-x64' else ''
        assert not any(name.startswith('docs/manual/pages/') or name in ('docs/manual/book.json', 'help/manifest.json') for name in entries)
        assert 'ShaderixFrame' + suffix in entries
        for name in ('LICENSE', 'NOTICE.md', 'CHANGELOG.md', 'licenses/cyinstaller/LICENSE',
                     'Documentation/Documentation.html', 'Documentation/DocData/media-graph.js', 'help/index.html'):
            assert name in entries, name
        manual = json.loads(package.read('Documentation/DocData/manifest.json'))
        assert manual['version'] == version
        pages = {locale: {p['id'] for p in manual['pages'] if p['locale'] == locale} for locale in ('en', 'fr')}
        assert pages['en'] == pages['fr'] and len(pages['en']) >= 247
        assert all(p.get('kind') != 'source' for p in manual['pages'])
        if portable:
            record = json.loads(package.read('_cyinstall/app-install.json'))
            marker = json.loads(package.read('_cyinstall/portable.json'))
            receipt = json.loads(package.read('_cyinstall/state/receipt.json'))
            assert record['portable'] and record['install_dir'] == '.'
            assert record['app_id'] == marker['app_id'] == receipt['app_id'] == 'mrmybal.shaderixframe'
            assert marker['portable_format'] == 1
            assert receipt['version'] == version
            assert all(record['paths'][key] == 'UserData/' + key for key in ('config', 'data', 'cache', 'logs'))
            assert 'CyInstallerUpdate' + suffix in entries
            assert '_cyinstall/cyinstall' + suffix in entries
            lock = json.loads((ROOT / ('.cyinstaller/engine.lock.json' if platform == 'win-x64' else '.cyinstaller/engine-linux.lock.json')).read_text())
            for name, expected in lock['files'].items():
                assert hashlib.sha256(package.read('_cyinstall/' + name)).hexdigest() == expected
            assert hashlib.sha256(package.read('CyInstallerUpdate' + suffix)).hexdigest() == lock['files']['cyinstall-ui' + suffix]
        elif payload:
            assert not any(name.startswith('_cyinstall/') for name in entries)


def verify(directory, both=True):
    update = json.loads((directory / 'update.json').read_text('utf-8'))
    assert update['app_id'] == 'mrmybal.shaderixframe' and update['channel'] == 'beta'
    assert update['release_url'].endswith('/v' + update['version'])
    manifest = json.loads(reference(directory, update['manifest']).read_text('utf-8'))
    assert manifest['signing'] == {'mode': 'github'}
    assert manifest['app']['name'] == 'ShaderixFrame'
    assert manifest['install']['allow_custom_dir'] is True
    assert manifest['install'].get('default_dir') in (None, '{programs}/{app.name}', '{programs}/ShaderixFrame')
    assert update['signing'] == {'mode': 'github'}
    assert manifest['source']['github'] == 'MrMybal/ShaderixFrame'
    assert not manifest['linux_packages']['deb']['apt']['enabled']
    assert not (directory / 'update.json.sig').exists()
    if both:
        assert set(update['assets']) == {'win-x64', 'linux-x64'}
    for platform, assets in update['assets'].items():
        assert {'payload', 'portable_payload', 'portable', 'setup', 'engine'} <= set(assets), platform
        for value in assets.values():
            reference(directory, value)
        for kind in ('payload', 'portable_payload', 'portable'):
            archive_check(directory / assets[kind]['file'], platform,
                          portable=kind == 'portable', payload=kind != 'portable', version=update['version'])
        lock = json.loads((ROOT / ('.cyinstaller/engine.lock.json' if platform == 'win-x64' else '.cyinstaller/engine-linux.lock.json')).read_text())
        with zipfile.ZipFile(directory / assets['engine']['file']) as engine:
            for name, expected in lock['files'].items():
                assert hashlib.sha256(engine.read(name)).hexdigest() == expected, name
        if platform == 'linux-x64':
            assert 'deb' in assets
    sums = {}
    for line in (directory / 'SHA256SUMS.txt').read_text('utf-8').splitlines():
        expected, name = line.split('  ', 1)
        assert name not in sums and Path(name).name == name
        assert digest(directory / name) == expected, name
        sums[name] = expected
    assert set(sums) == {p.name for p in directory.iterdir() if p.is_file() and p.name != 'SHA256SUMS.txt'}
    print('Verified', update['version'], ', '.join(update['assets']), len(sums), 'assets; GitHub mode, references, engines and bilingual manuals')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--platform', type=Path, action='append', default=[])
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--extra', type=Path, action='append', default=[])
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args()
    output = args.out.resolve()
    if args.verify_only:
        verify(output)
        return
    assert len(args.platform) == 2 and not output.exists(), 'Use a new destination for the reviewed release'
    updates = []
    for directory in args.platform:
        verify(directory, both=False)
        updates.append(json.loads((directory / 'update.json').read_text()))
    first, second = updates
    for key in ('app_id', 'version', 'channel', 'schema_version', 'release_url', 'manifest', 'engine'):
        assert first[key] == second[key], key
    assert not set(first['assets']) & set(second['assets'])
    output.mkdir(parents=True)
    for directory in args.platform:
        for source in directory.iterdir():
            if not source.is_file() or source.name in ('update.json', 'SHA256SUMS.txt'):
                continue
            destination = output / source.name
            if destination.exists():
                assert digest(source) == digest(destination), source.name
            else:
                shutil.copy2(source, destination)
    first['assets'].update(second['assets'])
    first['released_at'] = max(first['released_at'], second['released_at'])
    (output / 'update.json').write_text(json.dumps(first, indent=2, ensure_ascii=False) + '\n', encoding='utf-8', newline='\n')
    for extra in args.extra:
        assert not (output / extra.name).exists()
        shutil.copy2(extra, output / extra.name)
    sums = ''.join(digest(path) + '  ' + path.name + '\n' for path in sorted(output.iterdir())
                   if path.is_file() and path.name != 'SHA256SUMS.txt')
    (output / 'SHA256SUMS.txt').write_text(sums, encoding='utf-8', newline='\n')
    verify(output)


if __name__ == '__main__':
    main()
