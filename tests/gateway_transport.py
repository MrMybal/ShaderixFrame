"""Exercise the real console application's native MCP gateway and embedded chain."""
import json
import os
from pathlib import Path
import subprocess
import sys
import uuid
from native_env import isolate

exe = Path(sys.argv[1]).resolve()
compiled_code = sys.argv[2] == '1'
work = exe.parent / 'test-output' / ('gateway-transport-' + uuid.uuid4().hex)
work.mkdir(parents=True)
isolate(work)
flags = subprocess.CREATE_NO_WINDOW if sys.platform == 'win32' else 0

for code in ([False, True] if compiled_code else [False]):
    config = work / ('code-' + str(code) + '.json')
    guide = work / 'guide.md'
    guide.write_text('Transport guide sentinel', encoding='utf-8')
    config.write_text(json.dumps({'access_profile': 'protected', 'code_mode': code,
        'private_directory': str(work / 'private'), 'documentation': {'enabled': True, 'entries': [
            {'id': 'guide', 'title': 'Agent guide', 'uri': 'shaderixframe://documentation/guide',
             'kind': 'ai', 'format': 'markdown', 'local_file': 'guide.md'}]}}), encoding='utf-8')
    process = subprocess.Popen([str(exe), 'mcp', '--compact', '--allow-changes',
        '--automation-config=' + str(config)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
        stderr=subprocess.PIPE, text=True, encoding='utf-8', cwd=work, creationflags=flags)
    counter = 0
    def rpc(method, params=None):
        global counter
        counter += 1
        message = {'jsonrpc': '2.0', 'id': counter, 'method': method}
        if params is not None:
            message['params'] = params
        process.stdin.write(json.dumps(message) + '\n')
        process.stdin.flush()
        response = json.loads(process.stdout.readline())
        assert 'error' not in response and response['id'] == counter, response
        return response['result']
    def call(name, arguments):
        response = rpc('tools/call', {'name': name, 'arguments': arguments})
        assert not response.get('isError'), response
        return response['structuredContent']
    try:
        rpc('initialize', {'protocolVersion': '2025-06-18', 'capabilities': {},
            'clientInfo': {'name': 'gateway-transport-test', 'version': '1'}})
        assert len(rpc('tools/list')['tools']) == (6 if code else 5)
        groups = call('cy_tools_search', {'view': 'categories'})
        assert groups['total_functions'] == 163
        assert call('cy_tools_describe', {'name': 'project.status'})['inputSchema']['type'] == 'object'
        docs = call('cy_tools_search', {'view': 'documentation', 'kind': 'ai'})
        assert docs['documentation'][0]['readable']
        assert 'Transport guide sentinel' in str(call('cy_resources_read', {'uri': docs['documentation'][0]['uri']}))
        call('cy_tools_call', {'name': 'project.set_sequence', 'arguments': {'name': 'MCP gateway edit'}})
        assert call('cy_tools_call', {'name': 'project.status'})['project']['name'] == 'MCP gateway edit'
        grep = {'text': 'name', 'limit': 1, 'context_lines': 1}
        page = call('cy_tools_call', {'name': 'project.status', 'grep': grep})
        assert len(page['matches']) == 1 and page.get('nextCursor')
        follow = call('cy_resources_grep', dict(grep, uri=page['resource']['uri'], cursor=page['nextCursor']))
        assert follow['matches'][0]['line'] > page['matches'][0]['line']
        if code:
            result = call('cy_tools_execute', {'code': "await tools.call('project.set_sequence',{name:input.name}); const s=await tools.call('project.status',{}); return {name:s.project.name};", 'input': {'name': 'MCP embedded chain'}})
            assert result == {'calls': 2, 'result': {'name': 'MCP embedded chain'}}, result
    finally:
        process.stdin.close()
        try:
            assert process.wait(timeout=30) == 0, process.stderr.read()
        finally:
            if process.poll() is None:
                process.kill()
                process.wait()
    print('Native MCP gateway transport: code_mode=' + str(code) + ' passed')
