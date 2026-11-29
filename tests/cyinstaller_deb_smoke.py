"""Real local APT install/update/rollback in a WSL test host with no prior app.

Run as root under xvfb-run. Refuses an existing package, program directory or
receipt, and purges only the package this test creates. User profiles are isolated.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import pwd
import signal
import shutil
import subprocess
import time
from cyinstaller_portable_smoke import Client, read, wait


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--releases', type=Path, required=True)
    parser.add_argument('--work', type=Path, required=True)
    parser.add_argument('--user', required=True, help='Unprivileged test account already on this host')
    parser.add_argument('--base', default='0.15.0-alpha.3')
    parser.add_argument('--next', default='0.15.0-alpha.4')
    args = parser.parse_args()
    assert os.name == 'posix' and os.geteuid() == 0 and os.environ.get('DISPLAY')
    install = Path('/opt/mrmybal.shaderixframe')
    state = Path('/var/lib/cyinstaller/apps/mrmybal.shaderixframe')
    prior = subprocess.run(['dpkg-query', '-W', '-f=${Status}', 'shaderixframe'], capture_output=True)
    assert prior.returncode != 0, 'Never replace an existing Debian package, including residual configuration'
    assert not install.exists() and not state.exists(), 'Never reuse an existing program directory or receipt'
    account = pwd.getpwnam(args.user)
    assert account.pw_uid != 0
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=False)
    home = work / 'root-home'
    feed = args.releases.resolve()
    repo = feed / 'MrMybal/ShaderixFrame'
    old, new = (repo / ('v' + v) for v in (args.base, args.next))
    env = dict(os.environ, HOME=str(home), XDG_CONFIG_HOME=str(home / '.config'),
               XDG_DATA_HOME=str(home / '.local/share'), XDG_CACHE_HOME=str(home / '.cache'),
               XDG_STATE_HOME=str(home / '.local/state'), CYI_RELEASES_DIR=str(feed),
               SF_FORCE_WARP='1', SDL_AUDIODRIVER='dummy', DEBIAN_FRONTEND='noninteractive')
    env.pop('CYI_SANDBOX', None)
    for variable in ('SUDO_UID', 'SUDO_GID', 'SUDO_USER', 'PKEXEC_UID'):
        env.pop(variable, None)
    engine, exe = install / '_cyinstall/cyinstall', install / 'ShaderixFrame'
    children, handles = [], []
    created = False

    def sources():
        files = [Path('/etc/apt/sources.list'), *Path('/etc/apt/sources.list.d').glob('*')]
        return {str(p): hashlib.sha256(p.read_bytes()).hexdigest() for p in files if p.is_file()}

    original_sources = sources()

    def run(command, code=0, seconds=600, environment=None):
        result = subprocess.run(list(map(str, command)), cwd=work, env=environment or env,
                                capture_output=True, text=True, timeout=seconds)
        assert result.returncode == code, (command[:3], result.returncode, result.stdout[-3500:], result.stderr[-2000:])
        return result

    def spawn(command, label):
        log = (work / (label + '.log')).open('w')
        handles.append(log)
        process = subprocess.Popen(list(map(str, command)), cwd=work, env=env, stdout=log, stderr=log)
        children.append(process)
        return process

    descriptor, report = work / 'instance.json', work / 'startup.json'
    try:
        created = True
        run(['apt-get', 'install', '-y', '--no-install-recommends',
             old / f'ShaderixFrame-{args.base}-linux-x64.deb'])
        record = read(install / '_cyinstall/app-install.json')
        assert record['package']['type'] == 'deb' and not record['paths'], record
        process = spawn([exe, '--hidden', '--warp', '--mcp-http', '--no-update-check',
                         '--mcp-info=' + str(descriptor), '--installer-report=' + str(report)], 'before-update')
        wait(lambda: read(report).get('confirmed'))
        assert read(report)['config'] == str(home / '.config/ShaderixFrame')
        client = Client(wait(lambda: read(descriptor)))
        client.call('set_sequence', {'name': 'Debian document'})
        project = home / '.local/share/ShaderixFrame/personal.sframe'
        project.parent.mkdir(parents=True, exist_ok=True)
        client.call('save_project', {'path': str(project)})
        sentinel = home / '.config/ShaderixFrame/keep.json'
        sentinel.write_text('{"preserved":42}')
        # Native Debian operations deliberately reject CYI_SANDBOX. Prepare
        # the protected offline cache from the locally verified release feed;
        # the unmodified engine rechecks its metadata and package before APT.
        cache = state / 'cache'
        cache.mkdir(exist_ok=True)
        for folder, version in ((old, args.base), (new, args.next)):
            metadata = read(folder / 'update.json')
            version_cache = cache / 'debian-releases' / version
            version_cache.mkdir(parents=True)
            shutil.copy2(folder / 'update.json', version_cache / 'update.json')
            shutil.copy2(folder / 'cyinstaller.json', cache / ('cyinstaller-' + version + '.json'))
            asset = metadata['assets']['linux-x64']['deb']
            package = folder / asset['file']
            assert package.stat().st_size == asset['size'] and hashlib.sha256(package.read_bytes()).hexdigest() == asset['sha256']
            shutil.copy2(package, cache / package.name)
            (cache / (package.name + '.verified')).write_text(asset['sha256'])
        shutil.copy2(new / 'update.json', cache / 'update.json')
        damaged = cache / f'ShaderixFrame-{args.next}-linux-x64.deb'
        with damaged.open('r+b') as stream:
            first = stream.read(1)
            stream.seek(0)
            stream.write(b'X')
        try:
            run([engine, '--json', 'update', '--apply'], 4)
        finally:
            with damaged.open('r+b') as stream:
                stream.write(first)
        client.call('set_sequence', {'name': 'Saved Debian edit'})
        client.call('save_project', {'path': str(project)})
        updated_report, updated_info = work / 'updated.json', work / 'updated-instance.json'
        arguments = subprocess.list2cmdline(['--hidden', '--warp', '--mcp-http', '--no-update-check',
            '--installer-report=' + str(updated_report), '--mcp-info=' + str(updated_info), str(project)])
        updater = spawn([engine, '--json', 'update', '--apply', '--wait-pid', str(process.pid),
                         '--relaunch', '--relaunch-args', arguments], 'deb-updater')
        process.send_signal(signal.SIGTERM)
        assert process.wait(timeout=60) == 0 and updater.wait(timeout=600) == 0
        updated = wait(lambda: read(updated_report).get('confirmed') and read(updated_report))
        assert updated['application_version'] == args.next and updated['updated_from'] == args.base, updated
        connection = wait(lambda: read(updated_info))
        assert Client(connection).call('status')['project']['name'] == 'Saved Debian edit'
        os.kill(connection['pid'], signal.SIGTERM)
        wait(lambda: not updated_info.exists())
        assert read(sentinel)['preserved'] == 42
        run([engine, '--json', 'rollback'])
        assert read(state / 'receipt.json')['version'] == args.base and read(sentinel)['preserved'] == 42
        # A normal user can start/confirm this machine installation and writes only XDG data.
        user_home = work / 'normal-user'
        user_home.mkdir()
        os.chown(user_home, account.pw_uid, account.pw_gid)
        user_report, user_shot = user_home / 'startup.json', user_home / 'editor.png'
        user_env = dict(env, HOME=str(user_home), XDG_CONFIG_HOME=str(user_home / '.config'),
                        XDG_DATA_HOME=str(user_home / '.local/share'), XDG_CACHE_HOME=str(user_home / '.cache'),
                        XDG_STATE_HOME=str(user_home / '.local/state'))
        # Let the user's own Xvfb create its cookie instead of inheriting root's cookie.
        user_env.pop('XAUTHORITY', None)
        user_prefix = ['runuser', '-u', args.user, '--', 'env'] + [key + '=' + user_env[key] for key in
            ('HOME', 'XDG_CONFIG_HOME', 'XDG_DATA_HOME', 'XDG_CACHE_HOME', 'XDG_STATE_HOME',
             'CYI_RELEASES_DIR', 'SF_FORCE_WARP', 'SDL_AUDIODRIVER')]
        run([*user_prefix, 'xvfb-run', '-a', exe, '--hidden', '--warp',
             '--no-update-check', '--installer-report=' + str(user_report), '--ui-snapshot=' + str(user_shot)],
            environment=user_env)
        assert read(user_report)['confirmed'] and read(user_report)['config'] == str(user_home / '.config/ShaderixFrame')
        assert user_shot.is_file() and sources() == original_sources
        result = {'passed': True, 'native_apt_install': True, 'verified_cached_deb_update': True,
                  'tampered_deb_rejected': True, 'relaunch_and_confirm': True, 'rollback': True,
                  'normal_user_startup': True, 'xdg_data_preserved': True, 'apt_sources_unchanged': True}
        (work / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
        print(json.dumps(result), flush=True)
    finally:
        for path in (descriptor, work / 'updated-instance.json'):
            pid = read(path).get('pid')
            if pid:
                try:
                    if Path('/proc/' + str(pid) + '/exe').resolve() == exe:
                        os.kill(pid, signal.SIGTERM)
                except (OSError, ProcessLookupError):
                    pass
        for child in children:
            if child.poll() is None:
                child.terminate()
                try:
                    child.wait(timeout=15)
                except subprocess.TimeoutExpired:
                    child.kill()
                    child.wait()
        for handle in handles:
            handle.close()
        if created:
            run(['apt-get', 'purge', '-y', 'shaderixframe'])
            assert not exe.exists() and sources() == original_sources


if __name__ == '__main__':
    main()
