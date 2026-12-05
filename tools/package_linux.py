"""Package a tested native Linux build, retaining version and documentation guards.

Bundles shared user-space libraries and FFmpeg. GPU drivers and the Linux desktop
remain operating-system prerequisites. No installed application is overwritten.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import shutil
import subprocess
import sys
import tempfile
from release_version import release_version, verify_binary_version
from cymcp_package import copy_optional
from juce_notices import dependency_notices

ROOT = Path(__file__).resolve().parents[1]


def documentation():
    """The exported reader can be generated/DOM-tested on a separate build host."""
    for file in ('provenance.json', 'sdk-provenance.json'):
        proof = json.loads((ROOT/'.CyDocBuild/api'/file).read_text('utf-8'))
        inputs = dict(proof.get('sources', {}))
        inputs[proof['source']] = proof['source_sha256']
        for name, expected in inputs.items():
            actual = hashlib.sha256((ROOT/name).read_bytes().replace(b'\r\n', b'\n')).hexdigest()
            if actual != expected:
                raise SystemExit('Refresh the guarded documentation before packaging: '+name)
    folder = ROOT/'Documentation'
    for name in ('Documentation.html', 'DocData/data.js', 'DocData/manifest.json', 'DocData/viewer-app.js'):
        if not (folder/name).is_file():
            raise SystemExit('Generate and validate the complete CyDoc reader before Linux packaging')
    manifest = json.loads((folder/'DocData/manifest.json').read_text('utf-8'))
    if {item['code'] for item in manifest['locales']} != {'en', 'fr'}:
        raise SystemExit('The complete English/French reader is required')
    return folder


def dependencies(binary):
    output = subprocess.check_output(['ldd', str(binary)], text=True)
    if 'not found' in output:
        raise SystemExit('Unresolved runtime dependency: '+str(binary)+'\n'+output)
    for line in output.splitlines():
        match = re.match(r'\s*(\S+) => (/\S+) ', line)
        if match:
            yield match[1], Path(match[2])


def copyrights(paths, package):
    notices = package/'licenses/linux'
    notices.mkdir(parents=True)
    records = []
    seen = set()
    for file in paths:
        owner = subprocess.run(['dpkg-query', '-S', str(file)], text=True, capture_output=True)
        if owner.returncode:
            continue
        name = owner.stdout.splitlines()[0].split(': ', 1)[0].split(':')[0]
        if name in seen:
            continue
        seen.add(name)
        version = subprocess.check_output(['dpkg-query', '-W', '-f=${Version}', name], text=True)
        source = Path('/usr/share/doc')/name/'copyright'
        if not source.is_file():
            raise SystemExit('Missing copyright notice for bundled system library '+name)
        shutil.copy2(source, notices/(name+'.copyright'))
        records.append({'package': name, 'version': version})
    (notices/'packages.json').write_text(json.dumps(records, indent=2)+'\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--archive-only', action='store_true')
    parser.add_argument('--build-dir', type=Path, default=ROOT/'build/LinuxRelease')
    parser.add_argument('--output-dir', type=Path, default=ROOT/'dist/linux')
    parser.add_argument('--version', default=release_version())
    args = parser.parse_args()
    if sys.platform != 'linux':
        parser.error('Run this packager in the native Linux environment')
    build, output = args.build_dir.resolve(), args.output_dir.resolve()
    verify_binary_version(build, args.version)
    reader = documentation()
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='package-linux-', dir=output) as temporary:
        package = Path(temporary)/'ShaderixFrame'
        package.mkdir()
        elf = []
        for name in ('ShaderixFrame', 'ShaderixFrameCLI', 'ShaderixFramePluginWorker',
                     'ShaderixFrameOfxWorker', 'CyDAWPluginWorker', 'native_gain.so', 'ofx_gain.ofx'):
            source = build/name
            if not source.is_file():
                raise SystemExit('Complete native build required: '+str(source))
            shutil.copy2(source, package/name)
            elf.append(package/name)
        copy_optional(build, package)
        (package/'bin').mkdir()
        for tool in ('ffmpeg', 'xclip', 'wl-copy', 'zenity'):
            path = shutil.which(tool)
            if not path:
                if tool == 'ffmpeg':
                    raise SystemExit('FFmpeg is required for Linux export packaging')
                continue
            target = package/'bin'/tool
            shutil.copy2(path, target)
            if target.read_bytes()[:4] == b'\x7fELF':
                elf.append(target)
        libraries = package/'lib'
        libraries.mkdir()
        # glibc, its dynamic loader, and GPU drivers belong to the operating system.
        baseline = {'libc.so.6', 'libm.so.6', 'libpthread.so.0', 'libdl.so.2',
                    'librt.so.1', 'libresolv.so.2', 'libanl.so.1', 'libutil.so.1'}
        system = [Path(shutil.which(tool)) for tool in ('ffmpeg','xclip','wl-copy','zenity') if shutil.which(tool)]
        collected = {}
        for binary in elf:
            for name, path in dependencies(binary):
                if name in baseline or name in collected:
                    continue
                collected[name] = path
        for name, source in collected.items():
            target = libraries/name
            shutil.copy2(source.resolve(), target)
            elf.append(target)
            system.append(source.resolve())
        for binary in elf:
            relative = '$ORIGIN' if binary.parent == libraries else '$ORIGIN/../lib' if binary.parent.name == 'bin' else '$ORIGIN/lib'
            subprocess.run(['patchelf', '--set-rpath', relative, str(binary)], check=True)
            # Ship runtime ELF data only. In particular vkd3d's DWARF records
            # contain the build host's absolute directory. Keep the original
            # build tree intact for debugging, and hash the stripped copies.
            subprocess.run(['strip', '--strip-unneeded', str(binary)], check=True)
        for binary in elf:
            list(dependencies(binary))
        for folder in ('shaders', 'plugins', 'examples', 'docs', 'sdk'):
            shutil.copytree(ROOT/folder, package/folder,
                            ignore=shutil.ignore_patterns('*VALIDATION*', 'SECURITY_QA*', 'IMPLEMENTATION*', '__pycache__', '*.pyc', '.env', '*.log'))
        # Reuse the native export installer: compatibility routes and retirement
        # of unchanged legacy files must match the Windows package. No Node run.
        runpy.run_path(str(ROOT/'.CyDocBuild/build.py'))['install_export'](package)
        for name in ('README.md', 'README.fr.md', 'CHANGELOG.md', 'LICENSE', 'NOTICE.md',
                     'upstream.lock.json', 'openfx.lock.json', 'release-worker.lock.json', 'cyui.lock.json',
                     'cymcp.lock.json', 'cymodelhub.lock.json', 'linux-dependencies.lock.json', 'imgui-sdl2.lock.json'):
            shutil.copy2(ROOT/name, package/name)
        for component, names in {
            'cydaw2': ('LICENSE',), 'imgui': ('LICENSE.txt',), 'imgui-sdl2': ('LICENSE.txt',),
            'juce-license': ('LICENSE.md',), 'openfx': ('LICENSE.md',),
            'cymodelhub': ('LICENSE-MIT', 'third_party/nlohmann/LICENSE.MIT'),
            'cyui': ('LICENSE', 'THIRD_PARTY_NOTICES.md', 'third_party/texteditor/LICENSE',
                     'third_party/lexilla/License.txt', 'third_party/scintilla/License.txt',
                     'third_party/SciTE-Properties-License.txt', 'third_party/md4c/LICENSE.md',
                     'third_party/jetbrains-mono/OFL.txt'),
            'cymcp': ('LICENSE', 'THIRD_PARTY_NOTICES.md', 'third_party/nlohmann/LICENSE.MIT',
                      'third_party/httplib/LICENSE', 'third_party/picosha2/LICENSE'),
            'linux-notices': ('DXVK-LICENSE',),
        }.items():
            for name in names:
                target = package/'licenses'/component/name
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(ROOT/'vendor'/component/name, target)
        shutil.copytree(ROOT/'.cyinstaller/notices', package/'licenses/cyinstaller')
        target = package/'licenses/cydoc/LICENSE'
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT/'.CyDocBuild/vendor/cydoc/LICENSE', target)
        cache=(build/'CMakeCache.txt').read_text()
        prefix=Path(re.search(r'^SF_LINUX_DEPS_ROOT:PATH=(.+)$',cache,re.M)[1])
        compiler=prefix.parent/'source/vkd3d-2.2'
        notice=package/'licenses/vkd3d'
        notice.mkdir(parents=True)
        shutil.copy2(compiler/'COPYING',notice/'COPYING')
        shutil.copy2(ROOT/'tools/patches/vkd3d-2.2-conditional-budget.patch',notice/'vkd3d-2.2-conditional-budget.patch')
        shutil.copy2(prefix.parent/'source/vkd3d-2.2.tar.xz',notice/'vkd3d-2.2-source.tar.xz')
        dxvk=prefix.parent/'source/dxvk-2.6.1'
        notice=package/'licenses/dxvk-native'
        notice.mkdir(parents=True)
        shutil.copy2(dxvk/'subprojects/libdisplay-info/LICENSE',notice/'libdisplay-info-LICENSE')
        copyrights(system, package)
        (package/'THIRD-PARTY-LICENSES.txt').write_text(dependency_notices(), encoding='utf-8')
        verify_binary_version(package, args.version)
        audit = {str(file.relative_to(package)): hashlib.sha256(file.read_bytes()).hexdigest()
                 for file in elf}
        (package/'linux-runtime.json').write_text(json.dumps({'version': args.version,
            'platform': 'linux-x64', 'build_glibc': os.confstr('CS_GNU_LIBC_VERSION'),
            'files': audit}, indent=2)+'\n')
        archive = shutil.make_archive(str(output/f'ShaderixFrame-{args.version}-linux-x64'),
                                      'zip', temporary, 'ShaderixFrame')
        if not args.archive_only:
            destination = output/'ShaderixFrame'
            if destination.exists():
                raise SystemExit('Refusing to overwrite an existing Linux package directory: '+str(destination))
            shutil.copytree(package, destination)
        print(archive)


if __name__ == '__main__':
    main()
