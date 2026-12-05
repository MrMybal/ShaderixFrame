"""Deploy optional CyMCPSDK runtime and notices from the tested build's manifest."""
import json
import shutil
from pathlib import Path


def copy_optional(build: Path, package: Path, windows=False):
    manifest = build / 'cymcp-features.json'
    if not manifest.is_file():
        raise SystemExit('Reconfigure the tested build to generate cymcp-features.json')
    features = json.loads(manifest.read_text('utf-8'))
    destination = package / 'licenses/cymcp'
    destination.mkdir(parents=True, exist_ok=True)
    for enabled, license_name in (('code_mode', 'QuickJS-NG-MIT.txt'), ('insight', 'CyInsightLib-MIT.txt')):
        if features[enabled]:
            shutil.copy2(build / 'licenses/cymcp' / license_name, destination / license_name)
    if windows and features['insight']:
        name = features['insight_runtime']
        if Path(name).name != name or not name.endswith('.dll'):
            raise SystemExit('Invalid shared CyInsight runtime name in build manifest')
        shutil.copy2(build / name, package / name)
    shutil.copy2(manifest, package / manifest.name)
