"""Capture the application's own gateway work, then parse the shared CyInsight trace."""
import os
from pathlib import Path
import subprocess
import sys
import uuid

gateway, reader = (Path(p).resolve() for p in sys.argv[1:3])
code = sys.argv[3] == '1'
work = gateway.parent / 'test-output' / ('trace-' + uuid.uuid4().hex)
work.mkdir(parents=True)
trace = work / 'gateway.cytrace'
env = dict(os.environ, SF_CYMCP_TRACE_FILE=str(trace))
flags = subprocess.CREATE_NO_WINDOW if sys.platform == 'win32' else 0
subprocess.run([str(gateway), *(['code'] if code else [])], cwd=work, env=env,
               creationflags=flags, check=True, timeout=60)
subprocess.run([str(reader), str(trace), '1' if code else '0'], cwd=work,
               creationflags=flags, check=True, timeout=20)
