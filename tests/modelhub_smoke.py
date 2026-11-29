"""Real private CyModelHub service, client adapter, shared engine path and GUI chat."""
import ctypes
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import time
import urllib.request
import uuid

exe, helper, service = map(lambda x: Path(x).resolve(), sys.argv[1:4])
work = exe.parent/'test-output'/('modelhub-'+uuid.uuid4().hex)
work.mkdir(parents=True)
from native_env import isolate
isolate(work)
engine = Path(__file__).with_name('modelhub_engine_fixture.py').resolve()
environment = os.environ.copy()
for name, relative in {'CYMODELHUB_DATA':'hub-data', 'HF_HOME':'hf', 'HF_HUB_CACHE':'hf/hub',
                       'HUGGINGFACE_HUB_CACHE':'hf/hub', 'OLLAMA_MODELS':'ollama',
                       'USERPROFILE':'home', 'HOME':'home', 'LOCALAPPDATA':'local',
                       'LMSTUDIO_HOME':'lmstudio'}.items():
    environment[name] = str(work/relative)
    (work/relative).mkdir(parents=True, exist_ok=True)
for name in ('HF_TOKEN', 'HUGGING_FACE_HUB_TOKEN', 'OPENAI_API_KEY', 'ANTHROPIC_API_KEY'):
    environment.pop(name, None)
environment['CYMODELHUB_SERVICE'] = str(service)
flags = subprocess.CREATE_NO_WINDOW if sys.platform == "win32" else 0

def fixture(mode, *extra, check=True):
    result = subprocess.run([str(helper), mode, str(service), environment['CYMODELHUB_DATA'], str(work), *map(str, extra)],
                          cwd=work, env=environment, capture_output=True, text=True, encoding='utf-8',
                          timeout=60, creationflags=flags)
    if check:
        assert result.returncode == 0, result.stderr + result.stdout
    return result

def wait(predicate, seconds=15):
    deadline = time.monotonic()+seconds
    while time.monotonic()<deadline:
        value = predicate()
        if value:
            return value
        time.sleep(.025)
    raise AssertionError('Application did not reach the expected state')

def normal_close(process):
    if process.poll() is not None:
        return
    if sys.platform != 'win32':
        import signal
        process.send_signal(signal.SIGTERM)
        return
    user = ctypes.WinDLL('user32', use_last_error=True)
    enum_type = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_ssize_t)
    user.EnumWindows.argtypes = [enum_type, ctypes.c_ssize_t]
    user.GetWindowThreadProcessId.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_ulong)]
    user.GetWindowTextW.argtypes = [ctypes.c_void_p, ctypes.c_wchar_p, ctypes.c_int]
    user.PostMessageW.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_size_t, ctypes.c_ssize_t]
    @enum_type
    def each(hwnd, _):
        pid = ctypes.c_ulong()
        user.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
        title = ctypes.create_unicode_buffer(512)
        user.GetWindowTextW(hwnd, title, len(title))
        if pid.value == process.pid and title.value.startswith('ShaderixFrame'):
            user.PostMessageW(hwnd, 0x10, 0, 0)
        return True
    user.EnumWindows(each, 0)

class App:
    def __init__(self, unavailable=False):
        self.root = work/('unavailable-app' if unavailable else 'gui')
        self.root.mkdir()
        self.info = self.root/'instance.json'
        settings = {'access_profile':'free', 'custom_setting':42, 'private_directory':str(self.root/'private'),
                    'modelhub':{'service_executable':str(service), 'engine_executable':sys.executable,
                                'engine_arguments':[str(engine), '--fixture-audit', str(work/'gui-engine-audit.json')]}}
        env = environment.copy()
        if unavailable:
            env['CYMODELHUB_DATA'] = str(work/'unavailable-data')
            env['CYMODELHUB_SERVICE'] = str(work/'missing-service.exe')
            settings['modelhub']['service_executable'] = env['CYMODELHUB_SERVICE']
        self.config = self.root/'automation.json'
        self.config.write_text(json.dumps(settings), encoding='utf-8')
        self.process = subprocess.Popen([str(exe), '--hidden', '--warp', '--assistant', '--no-update-check',
            '--mcp-http', '--mcp-info='+str(self.info), '--automation-config='+str(self.config)],
            cwd=exe.parent, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, creationflags=flags)
        wait(lambda: self.info.is_file() or self.process.poll() is not None)
        assert self.info.is_file(), self.process.stderr.read().decode(errors='replace')
        self.connection = json.loads(self.info.read_text()); self.session = None; self.counter = 0
        self.rpc('initialize', {'protocolVersion':'2025-06-18','capabilities':{},
                                'clientInfo':{'name':'shared-model-test','version':'1'}})
        self.call('ui_panel', {'panel':'Assistant','visible':True,'focus':True})
    def rpc(self, method, params=None):
        self.counter += 1
        body = {'jsonrpc':'2.0','id':self.counter,'method':method,'params':params or {}}
        headers = {'Content-Type':'application/json'}
        if self.connection.get('token'):
            headers['Authorization'] = 'Bearer '+self.connection['token']
        if self.session:
            headers['Mcp-Session-Id'] = self.session
        request = urllib.request.Request(self.connection['url']+'/mcp', data=json.dumps(body).encode(), headers=headers)
        with urllib.request.urlopen(request, timeout=20) as response:
            self.session = response.headers.get('Mcp-Session-Id', self.session)
            data = json.load(response)
        assert 'error' not in data, data
        return data['result']
    def call(self, name, arguments=None):
        result = self.rpc('tools/call', {'name':name,'arguments':arguments or {}})
        assert not result.get('isError'), result
        return result['structuredContent']
    def item(self, query, window='Shared models (CyModelHub)', enabled=False):
        return wait(lambda: next((x for x in self.call('get_ui_items', {'window':window,'query':query})['items']
                                 if not enabled or not x['disabled']), None))
    def input(self, **arguments):
        job = self.call('ui_input', arguments)['job']
        result = wait(lambda: (x if (x:=self.call('get_ui_input',{'job':job}))['state'] in ('completed','failed','cancelled') else None))
        assert result['state']=='completed', result
    def click(self, query, window='Shared models (CyModelHub)'):
        self.input(action='click', item=self.item(query, window, enabled=True)['id'])
    def close(self):
        if self.process.poll() is None:
            normal_close(self.process)
            try:
                self.process.wait(timeout=12)
            except subprocess.TimeoutExpired:
                self.process.kill(); self.process.wait(timeout=5)
                raise AssertionError('Normal application closure did not finish')
        assert self.process.returncode == 0, self.process.stderr.read().decode(errors='replace')

app = None
try:
    prepared = json.loads(fixture('prepare').stdout)
    entry = Path(prepared['entry']); original = hashlib.sha256(entry.read_bytes()).hexdigest()
    core = fixture('test', sys.executable, engine)
    assert json.loads(core.stdout)['passed'], core.stdout
    print('Client: connection, resolve, absent/unavailable, strict ready entry, read-only path, chat and service lifetime passed', flush=True)
    app = App()
    app.click('CyModelHub', 'Assistant')
    app.click('ShaderixFrame shared fixture')
    assert app.item('##hub-path')['inputable']
    app.click('Use selected GGUF')
    audit = wait(lambda: json.loads((work/'gui-engine-audit.json').read_text()) if (work/'gui-engine-audit.json').is_file() else None)
    assert Path(audit['model']).samefile(entry) and audit['sha256']==original
    app.call('ui_panel', {'panel':'Assistant','visible':True,'focus':True})
    app.click('Assistant settings', 'Assistant')
    composer = wait(lambda: next((x for x in app.call('get_ui_items', {'window':'Assistant','query':'##input'})['items']
                                  if x['inputable'] and not x['disabled']), None))
    app.input(action='text', item=composer['id'], text='Use the shared model.', submit=True)
    wait(lambda: json.loads((work/'gui-engine-audit.json').read_text())['chat_requests'] >= 1)
    app.click('Assistant settings', 'Assistant')
    app.click('Disconnect', 'Assistant')
    app.click('Reconnect', 'Assistant')
    app.click('Assistant settings', 'Assistant')
    composer = wait(lambda: next((x for x in app.call('get_ui_items', {'window':'Assistant','query':'##input'})['items']
                                  if x['inputable'] and not x['disabled']), None))
    app.input(action='text', item=composer['id'], text='Reconnect to the shared model.', submit=True)
    wait(lambda: json.loads((work/'gui-engine-audit.json').read_text())['chat_requests'] >= 2)
    app.input(action='text', item=app.item('##hub-search')['id'], text='model-absent-47c036')
    app.click('Refresh catalogue')
    wait(lambda: not app.call('get_ui_items', {'window':'Shared models (CyModelHub)','query':'ShaderixFrame shared fixture'})['items']
         and app.item('Use selected GGUF')['disabled'])
    app.close(); app = None
    fixture('alive')  # passive: must not restart a service accidentally stopped by the application
    assert hashlib.sha256(entry.read_bytes()).hexdigest()==original
    print('Real GUI: catalogue selection, direct shared entry, chat/reconnection, missing-model search and normal closure passed', flush=True)
    app = App(unavailable=True)
    app.click('CyModelHub', 'Assistant')
    app.item('Open official CyModelHub setup')
    app.close(); app = None
    result = {'passed':True,'work':str(work),'real_service':True,'real_gui':True,'synthetic_weights':True,
              'direct_shared_path':True,'missing_model':True,'unavailable_service':True,'service_survived_app_close':True}
    (work/'result.json').write_text(json.dumps(result,indent=2), encoding='utf-8')
    print(json.dumps(result), flush=True)
finally:
    try:
        if app is not None:
            app.close()
    finally:
        fixture('stop', check=False)  # only the test's explicitly selected private profile
