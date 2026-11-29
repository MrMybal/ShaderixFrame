"""Real portable menu/update acceptance on Windows or an isolated Linux Xvfb display.

Uses two locally compiled versions and the official engine. No receipt or application
result is fabricated. Reports and user fixtures stay in the explicit work directory.
"""
import argparse
import ctypes
import hashlib
import json
import os
from pathlib import Path
import signal
import subprocess
import time
import urllib.request
import zipfile


def read(path):
    try:
        return json.loads(path.read_text('utf-8'))
    except (OSError, ValueError):
        return {}


def wait(action, seconds=600):
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        value = action()
        if value:
            return value
        time.sleep(.15)
    raise AssertionError('Timed out waiting for the real portable application/updater')


class Client:
    def __init__(self, connection):
        self.url, self.session = connection['url'] + '/mcp', None
        self.rpc('initialize', {'protocolVersion': '2025-06-18', 'capabilities': {},
                               'clientInfo': {'name': 'portable-acceptance', 'version': '1'}})

    def rpc(self, method, params):
        headers = {'Content-Type': 'application/json'}
        if self.session:
            headers['Mcp-Session-Id'] = self.session
        request = urllib.request.Request(self.url, headers=headers, data=json.dumps(
            {'jsonrpc': '2.0', 'id': 1, 'method': method, 'params': params}).encode())
        with urllib.request.urlopen(request, timeout=30) as response:
            self.session = response.headers.get('Mcp-Session-Id', self.session)
            result = json.load(response)
        assert 'error' not in result, result
        return result['result']

    def call(self, name, arguments=None):
        result = self.rpc('tools/call', {'name': name, 'arguments': arguments or {}})
        assert not result.get('isError'), result
        return result['structuredContent']


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--releases', type=Path, required=True)
    parser.add_argument('--work', type=Path, required=True)
    parser.add_argument('--base', default='0.15.0-alpha.3')
    parser.add_argument('--next', default='0.15.0-alpha.4')
    args = parser.parse_args()
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    windows = os.name == 'nt'
    platform, extension = ('win-x64', '.exe') if windows else ('linux-x64', '')
    feed = args.releases.resolve()
    repo = feed / 'MrMybal/ShaderixFrame'
    old, new = (repo / ('v' + v) for v in (args.base, args.next))
    sandbox = work / 'sandbox'
    home = sandbox / 'home'
    env = dict(os.environ, CYI_SANDBOX=str(sandbox), CYI_RELEASES_DIR=str(feed),
               HOME=str(home), LOCALAPPDATA=str(sandbox / 'LocalAppData'),
               XDG_CONFIG_HOME=str(home / '.config'), XDG_DATA_HOME=str(home / '.local/share'),
               XDG_CACHE_HOME=str(home / '.cache'), XDG_STATE_HOME=str(home / '.local/state'),
               SF_FORCE_WARP='1', SDL_AUDIODRIVER='dummy')
    flags = subprocess.CREATE_NO_WINDOW if windows else 0
    children, logs, indirect = [], [], set()

    def run(command, code=0):
        result = subprocess.run(list(map(str, command)), cwd=work, env=env, capture_output=True,
                                text=True, timeout=600, creationflags=flags)
        assert result.returncode == code, (command[:3], result.returncode, result.stdout[-3000:], result.stderr[-2000:])
        return result

    def extract(archive, destination):
        destination.mkdir()
        with zipfile.ZipFile(archive) as package:
            for entry in package.infolist():
                target = (destination / entry.filename).resolve()
                assert target.is_relative_to(destination.resolve())
                package.extract(entry, destination)
                if not windows and not entry.is_dir():
                    target.chmod((entry.external_attr >> 16) & 0o777 or 0o644)

    if windows:
        from ctypes import wintypes
        user32 = ctypes.windll.user32
        user32.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
        user32.GetClientRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
        user32.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
        callback_type = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)

        def window(pid):
            found = []
            @callback_type
            def callback(hwnd, _):
                owner = wintypes.DWORD()
                user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
                if owner.value == pid:
                    rect = wintypes.RECT()
                    user32.GetClientRect(hwnd, ctypes.byref(rect))
                    if rect.right > 300 and rect.bottom > 200:
                        found.append((hwnd, rect.right, rect.bottom))
                return True
            user32.EnumWindows(callback, 0)
            return found[0] if found else None

        def close(pid):
            found = window(pid)
            if found:
                user32.PostMessageW(found[0], 0x10, 0, 0)

        def click(pid, button):
            hwnd, width, height = wait(lambda: window(pid))
            x, y = width - (70 if button == 'later' else 188), height - 20
            position = x | y << 16
            # Direct events to this test's own window; never move the desktop cursor.
            user32.PostMessageW(hwnd, 0x0007, 0, 0)
            user32.PostMessageW(hwnd, 0x200, 0, position)
            user32.PostMessageW(hwnd, 0x201, 1, position)
            time.sleep(.15)
            user32.PostMessageW(hwnd, 0x202, 0, position)
    else:
        def close(pid):
            os.kill(pid, signal.SIGTERM)

        def click(pid, button):
            result = run(['xdotool', 'search', '--onlyvisible', '--pid', str(pid)])
            identifier = result.stdout.splitlines()[-1]
            geometry = dict(line.split('=', 1) for line in run(
                ['xdotool', 'getwindowgeometry', '--shell', identifier]).stdout.splitlines())
            x = int(geometry['WIDTH']) - (70 if button == 'later' else 188)
            y = int(geometry['HEIGHT']) - 20
            run(['xdotool', 'mousemove', '--window', identifier, str(x), str(y), 'click', '1'])

    def update_window():
        pid = read(report).get('window_pid', 0)
        if not pid:
            return None
        if windows:
            return pid if window(pid) else None
        found = subprocess.run(['xdotool', 'search', '--onlyvisible', '--pid', str(pid)],
                               env=env, capture_output=True)
        return pid if found.returncode == 0 else None

    portable, second = work / 'portable initial', work / 'second copy'
    archive = old / f'ShaderixFrame-{args.base}-{platform}-portable.zip'
    extract(archive, portable)
    extract(archive, second)
    before_second = (second / '_cyinstall/state/receipt.json').read_bytes()
    # A normal installation with the same app.id must remain untouched too.
    setup = old / f'ShaderixFrame-{args.base}-{platform}-setup{extension if windows else ".run"}'
    run([setup, '--silent'])
    installed = (sandbox / 'LocalAppData/Programs' if windows else home / '.local/opt') / 'ShaderixFrame-CyInstaller'
    global_receipt = ((sandbox / 'LocalAppData/CyInstaller' if windows else home / '.local/share/cyinstaller')
                      / 'apps/mrmybal.shaderixframe/receipt.json')
    before_installed = global_receipt.read_bytes()
    other_executable = second / ('ShaderixFrame' + extension)
    installed_executable = installed / ('ShaderixFrame' + extension)
    before_other_binary = hashlib.sha256(other_executable.read_bytes()).hexdigest()
    before_installed_binary = hashlib.sha256(installed_executable.read_bytes()).hexdigest()
    moved = work / 'portable déplacé'
    portable.rename(moved)
    portable = moved
    engine = portable / ('_cyinstall/cyinstall' + extension)
    exe = portable / ('ShaderixFrame' + extension)
    state = portable / '_cyinstall/state'
    config, data = portable / 'UserData/config', portable / 'UserData/data'
    config.mkdir(parents=True, exist_ok=True)
    data.mkdir(parents=True, exist_ok=True)
    sentinel = data / 'personal.txt'
    sentinel.write_text('Portable user data — preserved', encoding='utf-8')
    preferences = config / 'ui-preferences.json'
    preferences.write_text('{"locale":"fr","theme":"mid-grey"}', encoding='utf-8')
    project = data / 'personal.sframe'
    report, descriptor = work / 'startup.json', work / 'instance.json'
    try:
        other_data = second / 'UserData/data'
        other_data.mkdir(parents=True, exist_ok=True)
        other_sentinel = other_data / 'keep-other-copy.txt'
        other_sentinel.write_text('Other portable data must stay here')
        other_report, other_info = work / 'other-startup.json', work / 'other-instance.json'
        other_log = (work / 'other-application.log').open('w')
        logs.append(other_log)
        other_process = subprocess.Popen([str(other_executable), '--hidden', '--warp', '--mcp-http',
            '--no-update-check', '--mcp-info=' + str(other_info), '--installer-report=' + str(other_report)],
            cwd=work, env=env, stdout=other_log, stderr=other_log, creationflags=flags)
        children.append(other_process)
        wait(lambda: read(other_report).get('confirmed'))
        other_client = Client(wait(lambda: read(other_info)))
        other_client.call('set_sequence', {'name': 'Other portable document'})
        other_client.call('save_project', {'path': str(other_data / 'other.sframe')})
        before_second = (second / '_cyinstall/state/receipt.json').read_bytes()
        assert (portable / ('CyInstallerUpdate' + extension)).is_file()
        assert read(portable / '_cyinstall/app-install.json')['install_dir'] == '.'
        run([exe, '--check-updates'], 100)
        damaged = new / f'ShaderixFrame-{args.next}-{platform}-portable-payload.zip'
        with damaged.open('r+b') as stream:
            first = stream.read(1)
            stream.seek(0)
            stream.write(b'X')
        try:
            run([engine, '--json', 'update', '--download-only'], 4)
        finally:
            with damaged.open('r+b') as stream:
                stream.write(first)
        log = (work / 'application.log').open('w')
        logs.append(log)
        process = subprocess.Popen([str(exe), '--hidden', '--warp', '--mcp-http', '--no-update-check',
            '--mcp-info=' + str(descriptor), '--installer-report=' + str(report)], cwd=work,
            env=env, stdout=log, stderr=log, creationflags=flags)
        children.append(process)
        wait(lambda: read(report).get('confirmed'))
        client = Client(wait(lambda: read(descriptor)))
        assert read(report)['portable']
        client.call('set_sequence', {'name': 'Portable document'})
        client.call('save_project', {'path': str(project)})
        client.call('ui_command', {'id': 'command/Check for Updates'})
        ui_pid = wait(update_window)
        indirect.add(ui_pid)
        time.sleep(2)
        close(ui_pid) if windows else click(ui_pid, 'later')
        wait(lambda: not read(report).get('busy'))
        assert process.poll() is None and read(state / 'receipt.json')['version'] == args.base
        client.call('set_sequence', {'name': 'Latest portable edit'})
        client.call('ui_command', {'id': 'command/Check for Updates'})
        ui_pid = wait(update_window)
        indirect.add(ui_pid)
        time.sleep(2)
        if windows:
            # Observe/cancel the actual app menu window on the inactive test
            # desktop, then apply through this copy's local engine. Physical
            # mouse input is intentionally unavailable on that desktop.
            close(ui_pid)
            wait(lambda: not read(report).get('busy'))
            updater_log = (work / 'updater.log').open('w')
            logs.append(updater_log)
            relaunch = subprocess.list2cmdline(['--hidden', '--warp', '--mcp-http', '--no-update-check',
                '--mcp-info=' + str(descriptor), '--installer-report=' + str(report), str(project)])
            updater = subprocess.Popen([str(engine), '--json', 'update', '--apply', '--wait-pid', str(process.pid),
                '--relaunch', '--relaunch-args', relaunch], cwd=work, env=env, stdout=updater_log,
                stderr=updater_log, creationflags=flags)
            children.append(updater)
        else:
            click(ui_pid, 'update')
        time.sleep(2)
        assert process.poll() is None, 'Unsaved document must block normal closure'
        client.call('save_project', {'path': str(project)})
        close(process.pid)
        assert process.wait(timeout=60) == 0
        current = wait(lambda: read(report).get('application_version') == args.next and read(report).get('confirmed') and read(report))
        assert current['updated_from'] == args.base
        connection = wait(lambda: read(descriptor).get('pid') != process.pid and read(descriptor))
        indirect.add(connection['pid'])
        current_client = Client(connection)
        # The adapter preserves the current document when it launches CyInstaller.
        assert current_client.call('status')['project']['name'] == 'Latest portable edit'
        assert read(preferences)['locale'] == 'fr' and sentinel.read_text('utf-8') == 'Portable user data — preserved'
        assert not (state / 'startup.json').exists()
        close(connection['pid'])
        wait(lambda: not descriptor.exists())
        if windows:
            assert updater.wait(timeout=600) == 0
        moved_again = work / 'portable moved again'
        def move_closed_copy():
            try:
                portable.rename(moved_again)
                return True
            except PermissionError:
                return False
        wait(move_closed_copy, seconds=30)
        portable = moved_again
        engine = portable / ('_cyinstall/cyinstall' + extension)
        run([engine, '--json', 'rollback'])
        assert read(portable / '_cyinstall/state/receipt.json')['version'] == args.base
        assert (portable / 'UserData/data/personal.txt').read_text('utf-8') == 'Portable user data — preserved'
        assert read(portable / 'UserData/data/personal.sframe')['name'] == 'Latest portable edit'
        assert (second / '_cyinstall/state/receipt.json').read_bytes() == before_second
        assert global_receipt.read_bytes() == before_installed
        assert other_process.poll() is None, 'Updating A must not close the running copy B'
        assert other_client.call('status')['project']['name'] == 'Other portable document'
        assert other_sentinel.read_text() == 'Other portable data must stay here'
        assert hashlib.sha256(other_executable.read_bytes()).hexdigest() == before_other_binary
        assert hashlib.sha256(installed_executable.read_bytes()).hexdigest() == before_installed_binary
        result = {'passed': True, 'platform': platform, 'menu_check_and_cancel': True,
                  'menu_accept': not windows, 'local_engine_update': True,
                  'two_moves': True, 'tampered_portable_payload_rejected': True,
                  'unsaved_work_saved': True, 'relaunch_and_confirm': True, 'rollback': True,
                  'other_portable_and_installed_copy_unchanged': True}
        (work / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
        print(json.dumps(result), flush=True)
    finally:
        for process in children:
            if process.poll() is None:
                close(process.pid)
                try:
                    process.wait(timeout=8)
                except subprocess.TimeoutExpired:
                    process.terminate()
                    process.wait(timeout=15)
        # Descriptor/report belong exclusively to this test, never enumerate or stop other apps.
        for pid in {read(descriptor).get('pid'), read(report).get('window_pid')} - {None, 0}:
            try:
                close(pid)
            except ProcessLookupError:
                pass
        for log in logs:
            log.close()
        run([installed / ('_cyinstall/cyinstall' + extension), '--json', '--yes', 'uninstall', '--clean'])


if __name__ == '__main__':
    main()
