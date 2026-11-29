"""Generate a complete GitHub-mode CyInstaller release locally without a signing key."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile
from release_version import release_version, verify_binary_version

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path, help='Platform manifest; defaults to the native platform')
    parser.add_argument('--engine', type=Path, default=os.environ.get('CYINSTALLER_CLI'))
    parser.add_argument('--build-dir', type=Path, default=ROOT / 'build/Release')
    parser.add_argument('--app-dir', type=Path, help='Complete prepared payload, without _cyinstall')
    parser.add_argument('--version', default=release_version())
    parser.add_argument('--out', type=Path)
    parser.add_argument('--previous', type=Path)
    parser.add_argument('--no-websetup', action='store_true')
    parser.add_argument('--sign-command', help='Optional real Authenticode signing command understood by CyInstaller')
    args = parser.parse_args()
    linux = sys.platform == 'linux'
    engine_name = 'cyinstall' if linux else 'cyinstall.exe'
    ui_name = 'cyinstall-ui' if linux else 'cyinstall-ui.exe'
    platform = 'linux-x64' if linux else 'win-x64'
    engine = (args.engine or ROOT.parent / ('CyInstaller/build/bin/cyinstall' if linux else 'CyInstaller/build/bin/Release/cyinstall.exe')).resolve()
    if not engine.is_file() or not engine.with_name(ui_name).is_file():
        parser.error('Supply a trusted native CyInstaller CLI with its matching UI beside it')
    engine_lock = json.loads((ROOT / ('.cyinstaller/engine-linux.lock.json' if linux else '.cyinstaller/engine.lock.json')).read_text('utf-8'))
    for name, expected in engine_lock['files'].items():
        if hashlib.sha256(engine.with_name(name).read_bytes()).hexdigest() != expected:
            parser.error('Engine differs from .cyinstaller/engine.lock.json; review and pin the trusted replacement first')
    output = (args.out or ROOT / 'dist/cyinstaller' / ('v' + args.version)).resolve()
    manifest = (args.manifest or ROOT / '.cyinstaller/cyinstaller.json').resolve()
    policy = json.loads(manifest.read_text('utf-8'))
    installation = policy.get('install', {})
    if policy.get('app', {}).get('name') != 'ShaderixFrame':
        parser.error('Keep the real application display name: ShaderixFrame')
    if installation.get('allow_custom_dir') is not True:
        parser.error('ShaderixFrame setups must allow a user-selected installation directory')
    if installation.get('default_dir') not in (None, '{programs}/{app.name}', '{programs}/ShaderixFrame'):
        parser.error('Keep the per-user parent and the ShaderixFrame folder; omit default_dir to use engine defaults')
    if policy.get('signing') != {'mode': 'github'}:
        parser.error('This distribution explicitly requires signing.mode=github with no publisher key')
    # Do not let an unrelated publisher's environment inject signing into this release.
    engine_environment = {key: value for key, value in os.environ.items()
                          if key not in ('CYINSTALLER_SIGNING_KEY', 'CYINSTALLER_SIGNING_KEY_FILE',
                                         'CYINSTALLER_ROTATE_FROM_KEY')}
    subprocess.run([str(engine), 'manifest', 'validate', str(manifest)], check=True, env=engine_environment)
    staging = ROOT / 'build/cyinstaller-staging'
    staging.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='release-', dir=staging) as temporary:
        if args.app_dir:
            payload = args.app_dir.resolve()
        else:
            subprocess.run([sys.executable, str(ROOT / 'tools/package.py'), '--archive-only',
                            '--build-dir', str(args.build_dir.resolve()), '--output-dir', temporary,
                            '--version', args.version], check=True)
            archive = Path(temporary) / (f'ShaderixFrame-{args.version}-'+('linux-x64.zip' if linux else 'windows-x64.zip'))
            with zipfile.ZipFile(archive) as zipped:
                for entry in zipped.infolist():
                    target = (Path(temporary) / entry.filename).resolve()
                    if not target.is_relative_to(Path(temporary).resolve()):
                        raise SystemExit('Unsafe application archive path')
                zipped.extractall(temporary)
            if linux:
                for entry in zipped.infolist():
                    target = Path(temporary) / entry.filename
                    if target.is_file(): target.chmod((entry.external_attr >> 16) & 0o777 or 0o644)
            payload = Path(temporary) / 'ShaderixFrame'
        verify_binary_version(payload, args.version)
        if linux:
            audit=json.loads((payload/'linux-runtime.json').read_text('utf-8'))
            if audit['version']!=args.version:
                raise SystemExit('Linux runtime inventory version differs from the payload version')
            for name,expected in audit['files'].items():
                file=(payload/name).resolve()
                if not file.is_relative_to(payload.resolve()) or hashlib.sha256(file.read_bytes()).hexdigest()!=expected:
                    raise SystemExit('Linux runtime inventory differs from payload: '+name)
        command = [str(engine), '--json', 'release', '--manifest', str(manifest),
                   '--changelog', str(ROOT / 'CHANGELOG.md'), '--app-dir', str(payload),
                   '--version', args.version, '--out', str(output)]
        if args.previous: command += ['--previous', str(args.previous.resolve())]
        # Explicitly retain the beta channel in the online setup.
        command += ['--no-websetup']
        if args.sign_command: command += ['--sign-command', args.sign_command]
        subprocess.run(command, check=True, env=engine_environment)
        if not args.no_websetup:
            engine_directory = Path(temporary) / 'release-engine'
            engine_directory.mkdir()
            with zipfile.ZipFile(output / ('cyinstall-' + platform + '.zip')) as zipped:
                for name in (engine_name, ui_name):
                    (engine_directory / name).write_bytes(zipped.read(name))
                    if linux: (engine_directory / name).chmod(0o755)
            channel = json.loads(manifest.read_text('utf-8'))['update']['default_channel']
            websetup = output / ('ShaderixFrame-' + platform + '-websetup' + ('.run' if linux else '.exe'))
            subprocess.run([str(engine_directory / engine_name), '--json', 'pack', '--online',
                '--manifest', str(manifest), '--version', args.version, '--channel', channel,
                '--out', str(websetup)], check=True, env=engine_environment)
            if args.sign_command:
                # Same explicitly supplied Authenticode command contract as CyInstaller release.
                subprocess.run(args.sign_command.replace('{file}', '"' + str(websetup) + '"'),
                               shell=True, check=True)
            sums = ''.join(hashlib.sha256(path.read_bytes()).hexdigest() + '  ' + path.name + '\n'
                           for path in sorted(output.iterdir()) if path.is_file() and path.name != 'SHA256SUMS.txt')
            (output / 'SHA256SUMS.txt').write_text(sums, encoding='utf-8', newline='\n')
        if (output / 'update.json.sig').exists():
            raise SystemExit('GitHub-mode releases must not claim an Ed25519 signature')
        update = json.loads((output / 'update.json').read_text('utf-8'))
        for name in ('payload', 'portable_payload', 'portable'):
            if name not in update['assets'][platform]:
                raise SystemExit('Missing required release asset: ' + name)
    print('CyInstaller release:', output)


if __name__ == '__main__':
    main()
