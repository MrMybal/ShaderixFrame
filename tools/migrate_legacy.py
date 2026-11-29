"""Copy known portable settings/recoveries into an existing CyInstaller installation; keep originals."""
import argparse
import json
import os
from pathlib import Path
import shutil


def migrate(source, installation):
    source, installation = Path(source).resolve(), Path(installation).resolve()
    record = json.loads((installation / '_cyinstall/app-install.json').read_text('utf-8'))
    portable = record.get('portable', False)
    if record.get('app_id') != 'mrmybal.shaderixframe':
        raise ValueError('Destination is not the managed ShaderixFrame installation')
    if portable:
        marker = json.loads((installation / '_cyinstall/portable.json').read_text('utf-8'))
        if record['install_dir'] != '.' or marker.get('portable_format') != 1 or marker.get('app_id') != record['app_id']:
            raise ValueError('Destination is not this managed portable')
        paths = []
        for name in ('config', 'data'):
            relative = Path(record['paths'][name])
            destination = (installation / relative).resolve()
            if relative.is_absolute() or '..' in relative.parts or not destination.is_relative_to(installation) or destination == installation:
                raise ValueError('Portable data path escapes the application')
            paths.append(destination)
        config, data = paths
    else:
        if Path(record['install_dir']).resolve() != installation:
            raise ValueError('Receipt belongs to a different installation')
        if os.name == 'nt':
            config, data = (Path(record['paths'][name]).resolve() for name in ('config', 'data'))
        else:
            config = Path(os.environ.get('XDG_CONFIG_HOME', str(Path.home()/'.config')))/'ShaderixFrame'
            data = Path(os.environ.get('XDG_DATA_HOME', str(Path.home()/'.local/share')))/'ShaderixFrame'
    targets = [('workspace.ini', config / 'workspace.ini'),
               ('workspace-panels.json', config / 'workspace-panels.json'),
               ('ui-preferences.json', config / 'ui-preferences.json'),
               ('keymap.json', config / 'keymap.json'), ('audio-output.json', config / 'audio-output.json'),
               ('recent-projects.json', config / 'recent-projects.json'),
               ('recovery', data / 'recovery')]
    copied = []
    for name, destination in targets:
        original = source / name
        if original.is_symlink(): raise ValueError('Legacy settings must not be symbolic links')
        candidates = original.rglob('*') if original.is_dir() else [original]
        for file in candidates:
            if file.is_symlink(): raise ValueError('Legacy settings must not contain symbolic links')
            if not file.is_file(): continue
            target = destination / file.relative_to(original) if original.is_dir() else destination
            if target.exists(): continue
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(file, target)
            copied.append(str(target))
    return copied


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, required=True)
    parser.add_argument('--installation', type=Path, required=True)
    args = parser.parse_args()
    print(json.dumps({'copied': migrate(args.source, args.installation), 'originals_preserved': True}))
