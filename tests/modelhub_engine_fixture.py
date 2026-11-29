"""Test-only llama-server protocol fixture: opens a synthetic shared file in rb mode."""
import argparse
import hashlib
import http.server
import json
import os
import traceback
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('--fixture-audit', type=Path, required=True)
parser.add_argument('--model', type=Path, required=True)
parser.add_argument('--host', required=True)
parser.add_argument('--port', type=int, required=True)
parser.add_argument('--api-key-file', type=Path, required=True)
args, _ = parser.parse_known_args()
with args.model.open('rb') as stream:
    digest = hashlib.sha256(stream.read()).hexdigest()
audit = {'model': str(args.model), 'sha256': digest, 'pid': os.getpid(), 'chat_requests': 0}
def write_audit():
    temporary = args.fixture_audit.with_suffix('.pending')
    temporary.write_text(json.dumps(audit), encoding='utf-8')
    temporary.replace(args.fixture_audit)
write_audit()
key = args.api_key_file.read_text()

class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass
    def authorized(self):
        if self.headers.get('Authorization') != 'Bearer ' + key:
            self.send_error(401)
            return False
        return True
    def do_GET(self):
        if not self.authorized():
            return
        body = json.dumps({'data': [{'id': 'fixture-shared-model'}]}).encode()
        self.send_response(200)
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)
    def do_POST(self):
        if not self.authorized():
            return
        body = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        assert body['model'] == 'fixture-shared-model', body
        audit['chat_requests'] += 1
        write_audit()
        text = 'Shared fixture response.'
        self.send_response(200)
        self.send_header('Content-Type', 'text/event-stream')
        self.send_header('Connection', 'close')
        self.end_headers()
        for delta, finish in (({'content': text}, None), ({}, 'stop')):
            event = {'choices': [{'index': 0, 'delta': delta, 'finish_reason': finish}]}
            self.wfile.write(('data: ' + json.dumps(event) + '\n\n').encode())
        self.wfile.write(b'data: [DONE]\n\n')
        self.wfile.flush()

class Server(http.server.ThreadingHTTPServer):
    def handle_error(self, request, client_address):
        audit['fixture_error'] = traceback.format_exc()
        write_audit()

Server((args.host, args.port), Handler).serve_forever()
