"""Exercise access-profile migration and tokenless calls against real editor processes."""
import json
import os
from pathlib import Path
import subprocess
import sys
import time
import urllib.error
import urllib.request
import uuid
from gateway_client import parameters

exe, cli, probe = (Path(p).resolve() for p in sys.argv[1:4])
work = exe.parent / 'test-output/access-profiles' / uuid.uuid4().hex
work.mkdir(parents=True)
from native_env import isolate
isolate(work)
flags = subprocess.CREATE_NO_WINDOW if sys.platform == 'win32' else 0
environment = dict(os.environ, LOCALAPPDATA=str(work / 'local'))
if sys.platform != 'win32': environment['XDG_CONFIG_HOME'] = environment['LOCALAPPDATA']


def run(arguments, expected=0):
    result = subprocess.run([str(a) for a in arguments], capture_output=True, text=True,
                            encoding='utf-8', cwd=work, env=environment, creationflags=flags, timeout=30)
    assert result.returncode == expected, (result.returncode, result.stdout, result.stderr)
    return json.loads(result.stdout)


class Editor:
    def __init__(self, config, writes=False, default=False):
        self.descriptor = work / (uuid.uuid4().hex + '-instance.json')
        self.config = work / (uuid.uuid4().hex + '-config.json')
        self.config.write_text(json.dumps(config), encoding='utf-8')
        self.process = subprocess.Popen([str(exe), '--hidden', '--warp', '--mcp', '--mcp-http',
            '--mcp-info=' + str(self.descriptor),
            *([] if default else ['--automation-config=' + str(self.config)]),
            *(['--allow-changes'] if writes else [])], cwd=work, env=environment,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            text=True, encoding='utf-8', creationflags=flags)
        try:
            until = time.monotonic() + 20
            self.connection = None
            while self.process.poll() is None and time.monotonic() < until:
                try:
                    if self.descriptor.is_file():
                        self.connection = json.loads(self.descriptor.read_text('utf-8'))
                        break
                except (PermissionError, json.JSONDecodeError):
                    # Windows scanners may briefly hold the newly published private file.
                    pass
                time.sleep(.02)
            assert self.connection is not None, 'Real application did not publish a readable endpoint'
            self.base = self.connection['url']
            assert self.base.startswith('http://127.0.0.1:')
            self.session = None
            self.counter = 0
        except BaseException:
            self.close()
            raise

    def post(self, path, body, token=None, status=200, extra=None):
        headers = {'Content-Type': 'application/json', **(extra or {})}
        if token is not None:
            headers['Authorization'] = 'Bearer ' + token
        if self.session:
            headers['Mcp-Session-Id'] = self.session
        request = urllib.request.Request(self.base + path, data=json.dumps(body).encode(), headers=headers)
        try:
            with urllib.request.urlopen(request, timeout=10) as response:
                assert status == response.status
                self.session = response.headers.get('Mcp-Session-Id', self.session)
                return json.load(response)
        except urllib.error.HTTPError as error:
            assert error.code == status, (error.code, status)
            return json.load(error) if error.headers.get_content_type() == 'application/json' else None

    def rpc(self, method, params=None, token=None, status=200):
        self.counter += 1
        body = {'jsonrpc': '2.0', 'id': self.counter, 'method': method}
        if params is not None:
            body['params'] = params
        result = self.post('/mcp', body, token, status)
        if status != 200:
            return
        assert 'error' not in result, result
        return result['result']

    def call(self, name, args=None, token=None, error=None):
        result = self.rpc('tools/call', parameters(
            lambda method, params: self.rpc(method, params, token), name, args,
            self.connection.get('gateway', False)), token)
        if error:
            assert result.get('isError'), result
            detail = json.loads(result['content'][0]['text'])
            assert detail['code'] == error, detail
            return detail
        assert not result.get('isError'), result
        return result['structuredContent']

    def close(self):
        if self.process.poll() is None:
            self.process.stdin.close()
            try:
                assert self.process.wait(timeout=12) == 0
            finally:
                if self.process.poll() is None:
                    self.process.kill()
                    self.process.wait()
        if hasattr(self, 'connection'):
            assert not self.descriptor.exists(), 'Descriptor must be removed on normal shutdown'


initialize = {'protocolVersion': '2025-06-18', 'capabilities': {},
              'clientInfo': {'name': 'access-profile-test', 'version': '1'}}

# No configuration and legacy configurations with no explicit choice both migrate to Free.
for default, config in ((True, {}), (False, {'compact': False}),
                        (False, {'access_profile': 'free'}), (False, {'access_profile': 'token_only'}),
                        (False, {'access_profile': 'local_controlled'}), (False, {'access_profile': 'protected'})):
    app = Editor(config, default=default)
    try:
        profile = config.get('access_profile', 'free')
        assert app.connection['access_profile'] == profile
        secured = profile in ('token_only', 'protected')
        controlled = profile in ('local_controlled', 'protected')
        token = app.connection.get('token')
        assert bool(token) == secured
        # Identity is public even in token profiles, without leaking tools or credentials.
        for credential in (None, 'invalid-test-token'):
            headers = {} if credential is None else {'Authorization': 'Bearer ' + credential}
            request = urllib.request.Request(app.base + '/.well-known/cymcp', headers=headers)
            with urllib.request.urlopen(request, timeout=10) as response:
                assert response.status == 200
                assert response.headers['Cache-Control'] == 'no-store'
                advertisement = json.load(response)
            assert advertisement == {'protocol': 'mcp', 'path': '/mcp', 'name': 'ShaderixFrame',
                                     'version': '0.8.0', 'requiresToken': secured}, advertisement
        for headers in ({'Host': 'untrusted.example'}, {'Origin': 'https://untrusted.example'}):
            request = urllib.request.Request(app.base + '/.well-known/cymcp', headers=headers)
            try:
                urllib.request.urlopen(request, timeout=10)
                raise AssertionError('Public identity must retain Host/Origin checks')
            except urllib.error.HTTPError as error:
                assert error.code == 403
        found = run([probe, app.base + '/mcp'])
        assert found['name'] == 'ShaderixFrame' and found['version'] == advertisement['version'], found
        assert found['status'] == ('authentication_required' if secured else 'active'), found
        if secured:
            assert found['advertised'], found
        hub = os.environ.get('SF_CYMCP_HUB')
        if hub:
            inventory = run([hub, '--list', '--workspace', work])
            rows = [row for row in inventory['servers']
                    if row.get('connection', {}).get('url') == app.base + '/mcp']
            assert len(rows) == 1, 'CyMCPHub did not discover the editor listener'
            row = rows[0]
            assert row['status'] == ('authentication_required' if secured else 'verified'), row
            assert row['serverName'] == 'ShaderixFrame' and row['serverVersion'] == '0.8.0', row
        if secured:
            app.rpc('initialize', initialize, status=401)
            app.rpc('initialize', initialize, token='invalid-test-token', status=401)
            app.post('/v1', {'method': 'describe'}, status=401)
            run([cli, 'invoke', 'status', '--connect=' + app.base], 4)
        identity = app.rpc('initialize', initialize, token)['serverInfo']
        assert identity == {'name': advertisement['name'], 'version': advertisement['version']}, identity
        # The separate MCP handler rejects SDK envelopes; /v1 retains the active profile's rights.
        app.post('/mcp', {'method': 'describe'}, token, status=400)
        sdk = app.post('/v1', {'method': 'invoke', 'name': 'set_sequence',
                             'arguments': {'name': 'SDK profile edit'}}, token,
                       status=403 if controlled else 200)
        if controlled:
            assert sdk['error']['code'] == 'AccessDenied', sdk
        else:
            assert sdk['ok'], sdk
            assert app.call('status', token=token)['project']['name'] == 'SDK profile edit'
        tools = app.rpc('tools/list', token=token)['tools']
        expected_tools = 5 + int(app.connection.get('code_mode', False)) if app.connection.get('gateway') else 186
        assert len(tools) == expected_tools
        if app.connection.get('gateway'):
            groups = app.call('cy_tools_search', {'view': 'categories'}, token)
            assert groups['total_functions'] == 186
        if secured:
            app.rpc('tools/list', status=401)
            app.rpc('tools/call', {'name': 'set_sequence', 'arguments': {'name': 'Unauthenticated'}}, status=401)
        assert app.call('status', token=token)['ok']
        assert len(run([cli, 'list', '--connect=' + str(app.descriptor)])['operations']) == expected_tools
        if controlled:
            app.call('set_sequence', {'name': 'Forbidden'}, token, error='AccessDenied')
            app.call('ui_workspace', {'mode': 'audio'}, token, error='AccessDenied')
            run([cli, 'invoke', 'set_sequence', '--json={"name":"Forbidden"}',
                 '--connect=' + str(app.descriptor)], 3)
        else:
            # Neither a write flag nor a second confirmation is supplied.
            app.call('set_sequence', {'name': 'Address-only edit'}, token)
            assert app.call('status', token=token)['project']['name'] == 'Address-only edit'
            app.call('set_sequence', {'width': 'invalid'}, token, error='InvalidParameters')
            assert app.call('status', token=token)['project']['name'] == 'Address-only edit'
            app.call('new_project', {'name': 'No extra confirmation'}, token)
            assert app.call('status', token=token)['project']['name'] == 'No extra confirmation'
            app.call('ui_workspace', {'mode': 'audio'}, token)
            assert app.call('get_ui_state', token=token)['mode'] == 'audio'
            if default:
                clip = app.call('add_generator', {'duration': 2}, token)['clip']
                app.call('ui_clip_editor', {'action': 'open', 'clip': clip}, token)
                app.call('ui_clip_invoke', {'workspace': [clip], 'operation': 'set_sequence',
                         'arguments': {'name': 'Free nested draft'}}, token)
                app.call('ui_clip_invoke', {'workspace': [clip], 'operation': 'new_project',
                         'arguments': {'name': 'Free nested replacement'}}, token)
                assert app.call('get_ui_clip_project', {'workspace': [clip]}, token)['project']['name'] == 'Free nested replacement'
                app.call('ui_clip_editor', {'action': 'reload'}, token)
            target = str(app.descriptor) if secured else app.base + '/mcp'
            run([cli, 'invoke', 'set_sequence', '--json={"name":"CLI address edit"}', '--connect=' + target])
            assert app.call('status', token=token)['project']['name'] == 'CLI address edit'
            # The simultaneous stdio client sees the same live state.
            for request in ({'jsonrpc':'2.0','id':91,'method':'initialize','params':initialize},
                            {'jsonrpc':'2.0','id':92,'method':'tools/call','params':{'name':'status','arguments':{}}}):
                app.process.stdin.write(json.dumps(request) + '\n')
                app.process.stdin.flush()
                response = json.loads(app.process.stdout.readline())
            assert response['result']['structuredContent']['project']['name'] == 'CLI address edit'
            app.post('/v1', {'method': 'describe'}, token, status=403, extra={'Origin': 'https://untrusted.example'})
    finally:
        app.close()

# An explicit Protected selection still admits writes when the instance owner enables them.
app = Editor({'access_profile': 'protected'}, writes=True)
try:
    token = app.connection['token']
    app.rpc('initialize', initialize, token)
    app.call('set_sequence', {'name': 'Protected authorized edit'}, token)
    app.call('new_project', token=token, error='ConfirmationRequired')
finally:
    app.close()

# A profile saved in the default per-user configuration is also an explicit choice.
settings = work / 'local/ShaderixFrame/Assistant/automation.json'
settings.parent.mkdir(parents=True, exist_ok=True)
settings.write_text('{"access_profile":"protected"}', encoding='utf-8')
app = Editor({}, default=True)
try:
    assert app.connection['access_profile'] == 'protected'
    app.rpc('initialize', initialize, status=401)
    token = app.connection['token']
    app.rpc('initialize', initialize, token)
    app.call('set_sequence', {'name': 'Denied'}, token, error='AccessDenied')
finally:
    app.close()
    settings.unlink()

# Both standalone CLI entry points share Free, while explicit controlled profiles retain refusals.
saved = work / 'free-cli.sframe'
run([cli, 'invoke', 'set_sequence', '--json={"name":"Free standalone"}', '--save=' + str(saved), '--warp'])
assert json.loads(saved.read_text('utf-8'))['name'] == 'Free standalone'
run([exe, '--cli', 'invoke', 'set_sequence', '--json={"name":"GUI CLI Free"}', '--warp'])
for profile in ('local_controlled', 'protected'):
    run([cli, 'invoke', 'set_sequence', '--json={"name":"Denied"}', '--mcp-profile=' + profile, '--warp'], 3)
run([cli, 'invoke', 'set_sequence', '--json={"width":"invalid"}', '--warp'], 2)
run([cli, 'list', '--mcp-profile=typo'], 2)
print('Real editor: public identity, SDK probe, all four profiles, Free defaults/migration, address-only HTTP/CLI, SDK /v1 rights, shared stdio state, validation, controlled permissions and Protected authentication passed')
print('CyMCPHub port discovery: ' + ('passed for all profiles' if os.environ.get('SF_CYMCP_HUB') else 'not requested (set SF_CYMCP_HUB to its executable)'))
