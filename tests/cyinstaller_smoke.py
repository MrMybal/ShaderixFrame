"""Real GitHub-mode install/update/relaunch/rollback in CyInstaller's isolated sandbox."""
import argparse
import ctypes
from ctypes import wintypes
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import time
import urllib.request
import uuid
import zipfile

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--engine', type=Path, required=True)
parser.add_argument('--releases', type=Path, required=True, help='Root containing MrMybal/ShaderixFrame/vVERSION')
parser.add_argument('--base', default='0.15.0-alpha.3')
parser.add_argument('--next', default='0.15.0-alpha.4')
parser.add_argument('--work', type=Path)
args = parser.parse_args()
work = (args.work or ROOT / 'build/qa' / ('cyinstaller-' + uuid.uuid4().hex)).resolve()
assert work.is_relative_to((ROOT / 'build').resolve()) and not work.exists()
work.mkdir(parents=True)
sandbox = work / 'sandbox'
release_root = args.releases.resolve()
repo = release_root / 'MrMybal/ShaderixFrame'
base, newer = repo / ('v' + args.base), repo / ('v' + args.next)
environment = dict(os.environ, CYI_SANDBOX=str(sandbox), CYI_RELEASES_DIR=str(release_root),
                   LOCALAPPDATA=str(sandbox / 'LocalAppData'), SF_FORCE_WARP='1')
flags = subprocess.CREATE_NO_WINDOW
cli = args.engine.resolve()
install = sandbox / 'LocalAppData/Programs/ShaderixFrame-CyInstaller'
state = sandbox / 'LocalAppData/CyInstaller/apps/mrmybal.shaderixframe'
exe, engine = install / 'ShaderixFrame.exe', install / '_cyinstall/cyinstall.exe'
processes = []


def run(command, expected=0, timeout=600, extra_environment=None):
    result = subprocess.run([str(a) for a in command], cwd=work, env=extra_environment or environment,
        capture_output=True, text=True, encoding='utf-8', errors='backslashreplace',
        creationflags=flags, timeout=timeout)
    assert result.returncode == expected, (command[0:3], result.returncode, result.stdout[-3500:], result.stderr[-1500:])
    events = []
    for line in result.stdout.splitlines():
        try:
            value = json.loads(line)
            if value.get('type') == 'result': events.append(value)
        except (ValueError, AttributeError): pass
    return events[-1] if events else None


def read(path):
    try: return json.loads(path.read_text('utf-8'))
    except (OSError, ValueError): return {}


def wait(condition, timeout=60):
    until = time.monotonic() + timeout
    while time.monotonic() < until:
        value = condition()
        if value: return value
        time.sleep(.1)
    raise AssertionError('Timed out waiting for CyInstaller/application state')


user32 = ctypes.windll.user32
user32.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
user32.GetClientRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
user32.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
WindowCallback = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
kernel32 = ctypes.windll.kernel32


class ProcessEntry(ctypes.Structure):
    _fields_ = [('size', wintypes.DWORD), ('usage', wintypes.DWORD), ('pid', wintypes.DWORD),
        ('heap', ctypes.c_size_t), ('module', wintypes.DWORD), ('threads', wintypes.DWORD),
        ('parent', wintypes.DWORD), ('priority', wintypes.LONG), ('flags', wintypes.DWORD),
        ('name', wintypes.WCHAR * 260)]


kernel32.CreateToolhelp32Snapshot.restype = wintypes.HANDLE
kernel32.Process32FirstW.argtypes = [wintypes.HANDLE, ctypes.POINTER(ProcessEntry)]
kernel32.Process32NextW.argtypes = [wintypes.HANDLE, ctypes.POINTER(ProcessEntry)]
kernel32.CloseHandle.argtypes = [wintypes.HANDLE]
kernel32.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
kernel32.OpenProcess.restype = wintypes.HANDLE
kernel32.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]


def exited(pid):
    handle = kernel32.OpenProcess(0x100000, False, pid)
    if not handle: return kernel32.GetLastError() == 87
    result = kernel32.WaitForSingleObject(handle, 0) == 0
    kernel32.CloseHandle(handle)
    return result


def ui_children(parent):
    snapshot = kernel32.CreateToolhelp32Snapshot(2, 0)
    if snapshot == wintypes.HANDLE(-1).value: return []
    entry = ProcessEntry()
    entry.size = ctypes.sizeof(entry)
    found = []
    more = kernel32.Process32FirstW(snapshot, ctypes.byref(entry))
    while more:
        if entry.parent == parent and entry.name.lower() == 'cyinstall-ui.exe': found.append(entry.pid)
        more = kernel32.Process32NextW(snapshot, ctypes.byref(entry))
    kernel32.CloseHandle(snapshot)
    return found


def close_window(pid):
    found = []
    @WindowCallback
    def callback(hwnd, _):
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid:
            user32.PostMessageW(hwnd, 0x0010, 0, 0)  # WM_CLOSE: normal application-owned closure only.
            found.append(hwnd)
        return True
    user32.EnumWindows(callback, 0)
    return bool(found)


def start_app(version, extra=(), suffix='app'):
    descriptor = work / (suffix + '-instance.json')
    report = work / (suffix + '-startup.json')
    options = ['--hidden', '--warp', '--mcp-http', '--no-update-check',
               '--mcp-info=' + str(descriptor), '--installer-report=' + str(report), *extra]
    process = subprocess.Popen([str(exe), *options], cwd=work, env=environment, creationflags=flags)
    processes.append(process)
    wait(lambda: read(report).get('confirmed') and read(report).get('application_version') == version)
    connection = wait(lambda: read(descriptor))
    return process, descriptor, report, options, connection


class Client:
    def __init__(self, connection):
        self.url = connection['url'] + '/mcp'
        self.session = None
        self.rpc('initialize', {'protocolVersion': '2025-06-18', 'capabilities': {},
                               'clientInfo': {'name': 'installer-acceptance', 'version': '1'}})

    def rpc(self, method, params):
        headers = {'Content-Type': 'application/json'}
        if self.session: headers['Mcp-Session-Id'] = self.session
        request = urllib.request.Request(self.url, headers=headers,
            data=json.dumps({'jsonrpc': '2.0', 'id': 1, 'method': method, 'params': params}).encode())
        with urllib.request.urlopen(request, timeout=15) as response:
            self.session = response.headers.get('Mcp-Session-Id', self.session)
            result = json.load(response)
        assert 'error' not in result, result
        return result['result']

    def call(self, name, arguments=None):
        result = self.rpc('tools/call', {'name': name, 'arguments': arguments or {}})
        assert not result.get('isError'), result
        return result['structuredContent']


try:
    for folder in (base, newer):
        for line in (folder / 'SHA256SUMS.txt').read_text().splitlines():
            digest, name = line.split('  ', 1)
            assert hashlib.sha256((folder / name).read_bytes()).hexdigest() == digest
        with zipfile.ZipFile(folder / f'ShaderixFrame-{folder.name[1:]}-win-x64.zip') as zipped:
            assert 'ShaderixFrame.exe' in zipped.namelist()
            assert not any(n.startswith('_cyinstall/') or 'publisher.key' in n for n in zipped.namelist())

    web_sandbox = work / 'web-sandbox'
    web_env = dict(environment, CYI_SANDBOX=str(web_sandbox))
    run([newer / 'ShaderixFrame-win-x64-websetup.exe', '--silent'], extra_environment=web_env)
    web_state = web_sandbox / 'LocalAppData/CyInstaller/apps/mrmybal.shaderixframe/receipt.json'
    assert read(web_state)['version'] == args.next and read(web_state)['channel'] == 'beta'
    web_engine = web_sandbox / 'LocalAppData/Programs/ShaderixFrame-CyInstaller/_cyinstall/cyinstall.exe'
    run([web_engine, '--json', '--yes', 'uninstall', '--clean'], extra_environment=web_env)
    print('Beta web setup installation against the GitHub-mode local release feed passed', flush=True)
    setup = base / f'ShaderixFrame-{args.base}-win-x64-setup.exe'
    run([setup, '--silent'])
    assert exe.is_file() and engine.is_file() and read(state / 'receipt.json')['version'] == args.base
    record = read(install / '_cyinstall/app-install.json')
    config, data = Path(record['paths']['config']), Path(record['paths']['data'])
    config.mkdir(parents=True, exist_ok=True)
    config_file = config / 'ui-preferences.json'
    config_file.write_text('{"theme":"mid-grey","locale":"fr","density":"compact"}')
    (config / 'Assistant').mkdir(exist_ok=True)
    (config / 'Assistant/automation.json').write_text('{"access_profile":"free","custom_preserved":42}')
    personal = sandbox / 'Documents/personal.sframe'
    personal.parent.mkdir(parents=True, exist_ok=True)
    sentinel = install / 'personal-not-managed.txt'
    sentinel.write_text('keep this untracked file')
    run([setup, '--silent'], expected=18)  # Existing managed installation is recognized.
    assert sentinel.read_text() == 'keep this untracked file'
    print('Fresh setup, receipt, engine and repeat setup passed', flush=True)
    for index, (missing, code) in enumerate(((install / '_cyinstall/app-install.json', 1),
            (install / '_cyinstall/cyinstall-ui.exe', 1), (state / 'receipt.json', 11))):
        backup = work / ('held-installation-file-' + str(index))
        assert missing.resolve().is_relative_to(sandbox.resolve())
        missing.rename(backup)
        try:
            run([exe, '--check-updates'], expected=code)
            assert not missing.exists(), 'The application must never manufacture a receipt or engine'
        finally: backup.rename(missing)
    print('Missing engine/record/receipt reported without fabricating installation metadata', flush=True)

    occupied = work / 'occupied'
    occupied.mkdir()
    (occupied / 'precious.txt').write_text('untouched')
    other_env = dict(environment, CYI_SANDBOX=str(work / 'occupied-sandbox'))
    attempt = subprocess.run([str(setup), '--silent', '--dir', str(occupied)],
        cwd=work, env=other_env, capture_output=True, creationflags=flags, timeout=60)
    assert attempt.returncode == 2 and (occupied / 'precious.txt').read_text() == 'untouched'

    legacy = work / 'legacy'
    (legacy / 'recovery').mkdir(parents=True)
    (legacy / 'keymap.json').write_text('{"legacy":true}')
    (legacy / 'audio-output.json').write_text('{"device":""}')
    (legacy / 'ui-preferences.json').write_text('{"locale":"en"}')
    (legacy / 'recovery/unsaved.sframe').write_text('legacy recovery sentinel')
    run([sys.executable, ROOT / 'tools/migrate_legacy.py', '--source', legacy, '--installation', install])
    run([sys.executable, ROOT / 'tools/migrate_legacy.py', '--source', legacy, '--installation', install])
    assert (config / 'keymap.json').read_text() == '{"legacy":true}'
    assert (config / 'audio-output.json').read_text() == '{"device":""}'
    assert read(config_file)['locale'] == 'fr' and (legacy / 'keymap.json').is_file()
    assert (data / 'recovery/unsaved.sframe').read_text() == 'legacy recovery sentinel'
    print('Occupied destination refusal and repeatable non-destructive legacy migration passed', flush=True)

    assert not (newer / 'update.json.sig').exists()
    assert read(newer / 'cyinstaller.json')['signing'] == {'mode': 'github'}
    result = run([exe, '--check-updates'], expected=100)
    assert result['latest_version'] == args.next
    payload = newer / f'ShaderixFrame-{args.next}-win-x64.zip'
    with payload.open('r+b') as stream:
        saved_byte = stream.read(1)
        stream.seek(0); stream.write(b'X')
    try: run([engine, '--json', 'update', '--download-only'], expected=4)
    finally:
        with payload.open('r+b') as stream: stream.write(saved_byte)
    run([engine, '--json', 'update', '--download-only'], expected=102)
    assert read(state / 'receipt.json')['version'] == args.base
    print('Explicit GitHub mode, damaged payload refusal, real app check and verified download passed', flush=True)

    process, descriptor, report, options, connection = start_app(args.base)
    client = Client(connection)
    assert len(client.rpc('tools/list', {})['tools']) == 186
    client.call('set_sequence', {'name': 'Saved before update'})
    client.call('save_project', {'path': str(personal)})
    client.call('set_sequence', {'name': 'Latest unsaved edit'})
    relaunched_report = work / 'relaunched.json'
    relaunched_descriptor = work / 'relaunched-instance.json'
    relaunch_args = subprocess.list2cmdline(['--hidden', '--warp', '--mcp-http', '--no-update-check',
        '--installer-report=' + str(relaunched_report), '--mcp-info=' + str(relaunched_descriptor), str(personal)])
    updater_stdout = (work / 'updater-stdout.jsonl').open('wb')
    updater_stderr = (work / 'updater-stderr.log').open('wb')
    updater = subprocess.Popen([str(engine), '--json', 'update', '--apply', '--wait-pid', str(process.pid),
        '--relaunch', '--relaunch-args', relaunch_args], cwd=work, env=environment,
        stdout=updater_stdout, stderr=updater_stderr, creationflags=flags)
    processes.append(updater)
    assert close_window(process.pid)
    time.sleep(1)
    assert process.poll() is None and read(state / 'receipt.json')['version'] == args.base
    client.call('save_project', {'path': str(personal)})
    assert close_window(process.pid)
    assert process.wait(timeout=30) == 0
    updater.wait(timeout=600)
    updater_stdout.close(); updater_stderr.close()
    output = (work / 'updater-stdout.jsonl').read_bytes()
    errors = (work / 'updater-stderr.log').read_bytes()
    assert updater.returncode == 0, (output[-3500:], errors[-1500:])
    current = wait(lambda: read(relaunched_report).get('confirmed') and read(relaunched_report))
    assert current['application_version'] == args.next and current['updated_from'] == args.base
    assert read(state / 'receipt.json')['version'] == args.next
    new_client = Client(wait(lambda: read(relaunched_descriptor)))
    assert new_client.call('status')['project']['name'] == 'Latest unsaved edit'
    new_client.call('ui_command', {'id': 'command/Check for Updates'})
    ui_pid = wait(lambda: read(relaunched_report).get('window_pid'))
    # Wait for the installed launcher's relocation before closing the real window.
    def close_update_window():
        state_now = read(relaunched_report)
        if not state_now.get('busy'): return True
        # The engine ignores window closure while its initial check is running.
        # Retry normal closure until the offer/finish page has become interactive.
        close_window(state_now.get('window_pid', 0))
        return False
    wait(close_update_window)
    assert new_client.call('status')['project']['name'] == 'Latest unsaved edit'
    assert not (state / 'startup.json').exists()
    assert read(config / 'Assistant/automation.json')['custom_preserved'] == 42
    assert sentinel.is_file() and read(config_file)['locale'] == 'fr'
    print('Update window cancellation, unsaved-work closure protection, update, relaunch and confirmation passed', flush=True)

    # Obtain the relaunched application's PID from its private descriptor, never from process names.
    new_pid = read(relaunched_descriptor)['pid']
    close_window(new_pid)
    wait(lambda: not relaunched_descriptor.exists())
    run([engine, '--json', 'rollback'])
    assert read(state / 'receipt.json')['version'] == args.base and personal.is_file()
    run([engine, '--json', 'update', '--apply'])
    assert read(state / 'receipt.json')['version'] == args.next
    for _ in range(3): run([engine, '--json', 'startup'])
    rollback_report = work / 'rollback-handoff.json'
    rollback_descriptor = work / 'rollback-instance.json'
    relay = subprocess.Popen([str(exe), '--hidden', '--warp', '--no-update-check', '--mcp-http',
        '--mcp-info=' + str(rollback_descriptor),
        '--installer-report=' + str(rollback_report)], cwd=work, env=environment, creationflags=flags)
    processes.append(relay)
    handoff = wait(lambda: read(rollback_report).get('rollback_exit') and read(rollback_report))
    assert handoff['startup_code'] == 103 and not handoff['confirmed'] and handoff['window_pid']
    assert relay.wait(timeout=30) == 0
    rollback_pid = wait(lambda: next((pid for pid in [handoff['window_pid'], *ui_children(handoff['window_pid'])]
                                      if close_window(pid)), 0))
    wait(lambda: exited(rollback_pid))
    # The invisible desktop has no physical input device. Validate the real
    # application's 103 handoff, then use its own engine for the rollback.
    run([engine, '--json', 'rollback'])
    assert read(state / 'receipt.json')['version'] == args.base
    restored, restored_info, _, _, _ = start_app(args.base, extra=(str(personal),), suffix='restored')
    close_window(restored.pid)
    assert restored.wait(timeout=30) == 0
    print('Explicit rollback, real 103 handoff and restored application confirmation passed', flush=True)

    # Keep the signed cache but make the feed unreachable; a manual check must preserve offline status.
    hidden_repo = repo.with_name('ShaderixFrame-offline-' + uuid.uuid4().hex)
    assert repo.is_relative_to(release_root) and hidden_repo.is_relative_to(release_root)
    repo.rename(hidden_repo)
    try:
        offline = run([exe, '--check-updates'], expected=0)
        assert offline['offline'] is True and offline['skipped'] is True
    finally: hidden_repo.rename(repo)
    assert sentinel.is_file(), 'Updates and rollback must preserve untracked program-folder files'
    run([engine, '--json', '--yes', 'uninstall', '--clean', '--keep', 'config,data'])
    assert not exe.exists() and personal.is_file() and config_file.is_file()
    assert not sentinel.exists() and (legacy / 'keymap.json').is_file()
    summary = {'passed': True, 'base': args.base, 'next': args.next, 'work': str(work),
               'real_application': True, 'github_release_cycle': True, 'configuration_preserved': True,
               'rollback_103': True, 'uninstall_keeps_personal_files': True}
    (work / 'result.json').write_text(json.dumps(summary, indent=2), encoding='utf-8')
    print(json.dumps(summary), flush=True)
finally:
    # A relaunched application is not a direct Popen child. Its private descriptor
    # and report identify only this fixture's app/updater; close the updater first.
    if 'relaunched_report' in globals():
        deadline = time.monotonic() + 5
        while read(relaunched_report).get('busy') and time.monotonic() < deadline:
            close_window(read(relaunched_report).get('window_pid', 0))
            time.sleep(.1)
    if 'relaunched_descriptor' in globals():
        indirect_pid = read(relaunched_descriptor).get('pid')
        if indirect_pid: close_window(indirect_pid)
    for process in processes:
        if process.poll() is None:
            close_window(process.pid)
            try: process.wait(timeout=8)
            except subprocess.TimeoutExpired:
                # Only a Popen handle owned by this isolated test, never an unrelated application.
                process.terminate(); process.wait(timeout=10)
