"""Read the application and package version from CMake metadata."""
import re
import json
import os
import subprocess
import tempfile
from pathlib import Path

def release_version():
    text = (Path(__file__).resolve().parents[1] / 'CMakeLists.txt').read_text('utf-8')
    base = re.search(r'project\(ShaderixFrame VERSION ([\d.]+)', text).group(1)
    suffix = re.search(r'set\(SF_VERSION_SUFFIX "([^"]*)"', text)
    return base + ('-' + suffix[1] if suffix and suffix[1] else '')


def verify_binary_version(application, expected):
    """Check the real SDK status result, not a filename or a source-side version guess."""
    with tempfile.TemporaryDirectory(prefix='shaderixframe-version-') as temporary:
        process = subprocess.run([str(Path(application).resolve() / ('ShaderixFrameCLI.exe' if os.name == 'nt' else 'ShaderixFrameCLI')), 'invoke', 'status', '--warp'],
            cwd=temporary, env=dict(os.environ, LOCALAPPDATA=temporary, XDG_CONFIG_HOME=temporary, XDG_DATA_HOME=temporary, XDG_CACHE_HOME=temporary, XDG_STATE_HOME=temporary), capture_output=True,
            text=True, encoding='utf-8', timeout=120,
            creationflags=subprocess.CREATE_NO_WINDOW if os.name == 'nt' else 0)
        if process.returncode or json.loads(process.stdout)['result']['version'] != expected:
            raise SystemExit('Application binary version does not match the release version ' + expected)
