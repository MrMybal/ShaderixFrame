"""Test real same-version repackaging without changing application binaries.

Run on an invisible Windows test desktop or under Linux Xvfb. Every installation,
registry entry and profile uses CyInstaller's sandbox; never reuse a real profile.
"""
import argparse
import base64
import ctypes
import hashlib
import json
import os
from pathlib import Path
import shlex
import signal
import subprocess
import time
import zipfile
from cyinstaller_portable_smoke import Client, read, wait


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--releases', type=Path, required=True)
    parser.add_argument('--original', type=Path, required=True)
    parser.add_argument('--work', type=Path, required=True)
    parser.add_argument('--case', action='append', choices=('default', 'custom', 'existing-suffixed', 'previous-version'))
    parser.add_argument('--older-setup', type=Path, help='Isolated GitHub-mode setup made from genuine older validated binaries')
    parser.add_argument('--older-version', default='0.15.0-alpha.3')
    parser.add_argument('--older-folder', default='ShaderixFrame-CyInstaller')
    args = parser.parse_args()
    assert Path(args.older_folder).name == args.older_folder and args.older_folder not in ('.', '..')
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    windows = os.name == 'nt'
    platform, suffix = ('win-x64', '.exe') if windows else ('linux-x64', '')
    extension = '.exe' if windows else '.run'
    version = '0.15.0-alpha.4'
    release = args.releases.resolve() / 'MrMybal/ShaderixFrame' / ('v' + version)
    setup = release / f'ShaderixFrame-{version}-{platform}-setup{extension}'
    original_setup = args.original.resolve() / setup.name
    metadata = read(release / 'update.json')
    assert metadata['version'] == version and metadata['signing'] == {'mode': 'github'}
    manifest = read(release / 'cyinstaller.json')
    assert manifest['app']['name'] == 'ShaderixFrame'
    assert manifest['app']['id'] == 'mrmybal.shaderixframe'
    assert manifest['install']['allow_custom_dir'] is True and 'default_dir' not in manifest['install']
    flags = subprocess.CREATE_NO_WINDOW if windows else 0
    results = []

    if windows:
        from ctypes import wintypes
        user = ctypes.windll.user32
        user.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
        user.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
        callback_type = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)

        def close(pid):
            @callback_type
            def callback(hwnd, _):
                owner = wintypes.DWORD()
                user.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
                if owner.value == pid:
                    user.PostMessageW(hwnd, 0x10, 0, 0)
                return True
            user.EnumWindows(callback, 0)
    else:
        def close(pid):
            os.kill(pid, signal.SIGTERM)

    for label in args.case or ('default', 'custom', 'existing-suffixed'):
        if label == 'previous-version': assert args.older_setup and args.older_setup.is_file()
        expected_version = args.older_version if label == 'previous-version' else version
        case = work / label
        case.mkdir()
        sandbox = case / 'sandbox'
        home = sandbox / 'home'
        env = dict(os.environ, CYI_SANDBOX=str(sandbox), CYI_RELEASES_DIR=str(args.releases.resolve()),
                   LOCALAPPDATA=str(sandbox / 'LocalAppData'), HOME=str(home),
                   XDG_CONFIG_HOME=str(home / '.config'), XDG_DATA_HOME=str(home / '.local/share'),
                   XDG_CACHE_HOME=str(home / '.cache'), XDG_STATE_HOME=str(home / '.local/state'),
                   SF_FORCE_WARP='1', SDL_AUDIODRIVER='dummy')
        parent = sandbox / 'LocalAppData/Programs' if windows else home / '.local/opt'
        default = parent / 'ShaderixFrame'
        install = (case / 'emplacement choisi/ShaderixFrame' if label == 'custom' else
                   parent / args.older_folder if label == 'previous-version' else
                   parent / 'ShaderixFrame-CyInstaller' if label == 'existing-suffixed' else default)
        state = ((sandbox / 'LocalAppData/CyInstaller' if windows else home / '.local/share/cyinstaller')
                 / 'apps/mrmybal.shaderixframe')
        config = sandbox / 'LocalAppData/ShaderixFrame' if windows else home / '.config/ShaderixFrame'
        data = config / 'data' if windows else home / '.local/share/ShaderixFrame'
        children, handles = [], []

        def run(command, code=0):
            stdout = case / ('command-' + str(len(list(case.glob('command-*.log')))) + '.log')
            with stdout.open('w', encoding='utf-8') as output:
                child = subprocess.Popen(list(map(str, command)), cwd=case, env=env,
                    stdout=output, stderr=output, creationflags=flags)
                children.append(child)
                result = child.wait(timeout=600)
            assert result == code, (command[:3], result, stdout.read_text('utf-8', errors='replace')[-2500:])
            events = []
            for line in stdout.read_text('utf-8', errors='replace').splitlines():
                try:
                    event = json.loads(line)
                    if event.get('type') == 'result': events.append(event)
                except ValueError: pass
            return events[-1] if events else {}

        def engine():
            return install / ('_cyinstall/cyinstall' + suffix)

        def start(label, project=None):
            info, report = case / (label + '-info.json'), case / (label + '-startup.json')
            options = ['--hidden', '--warp', '--no-update-check', '--mcp-http',
                       '--mcp-info=' + str(info), '--installer-report=' + str(report)]
            if project: options.append(str(project))
            log = (case / (label + '.log')).open('w')
            handles.append(log)
            child = subprocess.Popen([str(install / ('ShaderixFrame' + suffix)), *options],
                cwd=case, env=env, stdout=log, stderr=log, creationflags=flags)
            children.append(child)
            wait(lambda: read(report).get('confirmed'))
            assert read(report)['application_version'] == expected_version
            assert Path(read(report)['config']).resolve() == config.resolve()
            connection = wait(lambda: read(info))
            return child, info, Client(connection)

        def stop(child, info):
            close(child.pid)
            assert child.wait(timeout=60) == 0
            wait(lambda: not info.exists())

        def integrations():
            record = read(install / '_cyinstall/app-install.json')
            receipt = read(state / 'receipt.json')
            assert Path(record['install_dir']).resolve() == install.resolve()
            assert Path(receipt['install_dir']).resolve() == install.resolve()
            assert receipt['app_id'] == 'mrmybal.shaderixframe' and receipt['signing'] == {'mode': 'github'}
            assert receipt['name'] == 'ShaderixFrame'
            if windows:
                import winreg
                key_name = r'Software\CyInstaller-Sandbox\HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\mrmybal.shaderixframe'
                with winreg.OpenKey(winreg.HKEY_CURRENT_USER, key_name, 0, winreg.KEY_READ | winreg.KEY_WOW64_64KEY) as key:
                    assert winreg.QueryValueEx(key, 'DisplayName')[0] == 'ShaderixFrame'
                    assert Path(winreg.QueryValueEx(key, 'InstallLocation')[0]).resolve() == install.resolve()
                link = sandbox / 'StartMenu/ShaderixFrame.lnk'
                assert link.is_file()
                expression = "$ProgressPreference='SilentlyContinue';[Console]::OutputEncoding=[Text.UTF8Encoding]::new($false);$s=(New-Object -ComObject WScript.Shell).CreateShortcut('" + str(link).replace("'", "''") + "');$s.TargetPath"
                encoded = base64.b64encode(expression.encode('utf-16le')).decode()
                target = subprocess.check_output(['powershell.exe', '-NoProfile', '-NonInteractive', '-EncodedCommand', encoded], env=env, text=True, encoding='utf-8', creationflags=flags).strip()
                assert Path(target).resolve() == (install / 'ShaderixFrame.exe').resolve()
            else:
                link = home / '.local/share/applications/ShaderixFrame.desktop'
                fields = dict(line.split('=', 1) for line in link.read_text().splitlines() if '=' in line)
                assert fields['Name'] == 'ShaderixFrame'
                assert shlex.split(fields['Exec'])[0] == str(install / 'ShaderixFrame')

        try:
            command = [original_setup if label == 'existing-suffixed' else setup, '--silent']
            if label == 'previous-version': command[0] = args.older_setup.resolve()
            if label == 'custom': command += ['--dir', install]
            run(command)
            assert (install / ('ShaderixFrame' + suffix)).is_file()
            assert not default.exists() if install != default else default.is_dir()
            integrations()
            config.mkdir(parents=True, exist_ok=True)
            data.mkdir(parents=True, exist_ok=True)
            preferences = config / 'ui-preferences.json'
            preferences.write_text('{"locale":"fr","theme":"mid-grey"}')
            sentinel = data / 'personal.txt'
            sentinel.write_text('Keep my data')
            project = data / 'personal.sframe'
            child, info, client = start('before')
            client.call('set_sequence', {'name': 'Packaging correction document'})
            client.call('save_project', {'path': str(project)})
            stop(child, info)
            binary_hash = hashlib.sha256((install / ('ShaderixFrame' + suffix)).read_bytes()).hexdigest()
            original_receipt = (state / 'receipt.json').read_bytes()
            update = run([engine(), '--json', 'update', '--apply'])
            if label == 'previous-version':
                assert update['status'] == 'ok' and update['previous_version'] == args.older_version
                expected_version = version
                assert read(state / 'receipt.json')['version'] == version
            else:
                assert update['status'] == 'up_to_date' and update['version'] == version
                assert (state / 'receipt.json').read_bytes() == original_receipt
            installed_release = args.original.resolve() if label == 'existing-suffixed' else release
            package = installed_release / f'ShaderixFrame-{version}-{platform}.zip'
            with package.open('rb') as stream:
                package_hash = hashlib.file_digest(stream, 'sha256').hexdigest()
            run([engine(), '--json', 'repair', '--full', '--payload', package, '--sha256', package_hash])
            integrations()
            if label != 'previous-version':
                assert hashlib.sha256((install / ('ShaderixFrame' + suffix)).read_bytes()).hexdigest() == binary_hash
            with zipfile.ZipFile(release / f'ShaderixFrame-{version}-{platform}.zip') as zipped:
                assert hashlib.sha256((install / ('ShaderixFrame' + suffix)).read_bytes()).digest() == hashlib.sha256(zipped.read('ShaderixFrame' + suffix)).digest()
            assert sentinel.read_text() == 'Keep my data' and read(preferences)['locale'] == 'fr'
            if label in ('existing-suffixed', 'previous-version') and install != default: assert not default.exists()
            child, info, client = start('after', project)
            assert client.call('status')['project']['name'] == 'Packaging correction document'
            stop(child, info)
            run([engine(), '--json', '--yes', 'uninstall', '--clean', '--keep', 'config,data'])
            assert not (install / ('ShaderixFrame' + suffix)).exists()
            assert project.is_file() and sentinel.is_file() and preferences.is_file()
            if label == 'existing-suffixed':
                # Only the official uninstall/install sequence changes this path.
                install = default
                run([setup, '--silent'])
                integrations()
                child, info, client = start('relocated', project)
                assert client.call('status')['project']['name'] == 'Packaging correction document'
                stop(child, info)
                assert read(preferences)['locale'] == 'fr' and sentinel.is_file()
                run([engine(), '--json', '--yes', 'uninstall', '--clean', '--keep', 'config,data'])
            results.append({'case': label, 'passed': True, 'same_version_update_preserves_receipt': label != 'previous-version',
                            'older_version_update_applied': label == 'previous-version',
                            'data_preserved': True, 'target_binary_matches_validated_release': True,
                            'same_version_native_binary_unchanged': label != 'previous-version',
                            'verified_full_repair': True,
                            'names_and_shortcuts': True})
            print('Passed:', platform, label, flush=True)
        finally:
            for child in children:
                if child.poll() is None:
                    close(child.pid)
                    try: child.wait(timeout=15)
                    except subprocess.TimeoutExpired: child.terminate(); child.wait(timeout=15)
            for handle in handles: handle.close()
    result = {'passed': True, 'platform': platform, 'version': version, 'cases': results}
    (work / 'result.json').write_text(json.dumps(result, indent=2))
    print(json.dumps(result), flush=True)


if __name__ == '__main__':
    main()
