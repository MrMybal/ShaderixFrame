"""Restore the pinned native Linux renderer/compiler and VST3 source dependency.

System development packages are installed separately; see docs/LINUX.md.
Never modifies another project's dependency checkout, starts CI, or installs Wine.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import urllib.request

ROOT=Path(__file__).resolve().parents[1]

def extract(archive,destination,strip_root=False):
    destination=destination.resolve();destination.mkdir(parents=True,exist_ok=True)
    with tarfile.open(archive) as source:
        for item in source.getmembers():
            name=item.name.split('/',1)[-1] if strip_root else item.name
            if strip_root and '/' not in item.name:continue
            target=(destination/name).resolve()
            if not target.is_relative_to(destination):raise ValueError('Archive path escapes dependency directory')
            if item.isdir():target.mkdir(parents=True,exist_ok=True)
            elif item.isfile():
                target.parent.mkdir(parents=True,exist_ok=True)
                with source.extractfile(item) as data,target.open('wb') as output:shutil.copyfileobj(data,output)
                target.chmod(item.mode&0o777)
                # Generated autotools files must keep their archive ordering/timestamps.
                # Otherwise make tries to invoke the archive author's aclocal version.
                os.utime(target,(item.mtime,item.mtime))
            elif item.issym():
                link=(target.parent/item.linkname).resolve()
                if not link.is_relative_to(destination):raise ValueError('Archive link escapes dependency directory')
                target.parent.mkdir(parents=True,exist_ok=True)
                if not target.exists() and not target.is_symlink():target.symlink_to(item.linkname)
            else:raise ValueError('Unexpected archive member: '+item.name)


def fetch(sources,name,url,expected):
    archive=sources/name
    if not archive.is_file():
        pending=archive.with_suffix(archive.suffix+'.pending')
        try:
            with urllib.request.urlopen(url,timeout=60) as response,pending.open('wb') as output:shutil.copyfileobj(response,output)
            if hashlib.sha256(pending.read_bytes()).hexdigest()!=expected:raise ValueError('Dependency checksum differs: '+name)
            pending.replace(archive)
        finally:pending.unlink(missing_ok=True)
    if hashlib.sha256(archive.read_bytes()).hexdigest()!=expected:raise ValueError('Cached dependency checksum differs: '+name)
    return archive


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--directory',type=Path,default=ROOT/'build/LinuxDeps');p.add_argument('--jobs',type=int,default=2);p.add_argument('--sources-only',action='store_true',help='Verify, extract and patch all sources without compiling');a=p.parse_args()
    if sys.platform!='linux':p.error('Run this helper inside the native Linux build environment')
    directory=a.directory.resolve();sources=directory/'source';prefix=directory/'prefix';sources.mkdir(parents=True,exist_ok=True);prefix.mkdir(exist_ok=True)
    lock=json.loads((ROOT/'linux-dependencies.lock.json').read_text())
    for name in ('vkd3d','juce'):
        entry=lock['dependencies'][name]
        archive=fetch(sources,name+'-'+entry['version']+('.tar.xz' if name=='vkd3d' else '.tar.gz'),entry['url'],entry['sha256'])
        extract(archive,sources)
    entry=lock['dependencies']['dxvk-native']
    archive=fetch(sources,'dxvk-2.6.1-source.tar.gz',entry['source_url'],entry['source_sha256'])
    extract(archive,sources)
    dxvk=sources/'dxvk-2.6.1'
    for module in entry['submodules']:
        archive=fetch(sources,'dxvk-'+module['name']+'.tar.gz',module['url'],module['sha256'])
        extract(archive,dxvk/module['path'],strip_root=True)
    patch=ROOT/entry['patch']
    if hashlib.sha256(patch.read_bytes()).hexdigest()!=entry['patch_sha256']:raise ValueError('Changed native DXVK patch')
    subprocess.run(['patch','-p1','-i',str(patch)],cwd=dxvk,check=True)
    compiler=sources/'vkd3d-2.2'
    entry=lock['dependencies']['vkd3d']
    patch=ROOT/entry['patch']
    if hashlib.sha256(patch.read_bytes()).hexdigest()!=entry['patch_sha256']:raise ValueError('Changed native vkd3d patch')
    subprocess.run(['patch','-p1','-i',str(patch)],cwd=compiler,check=True)
    if a.sources_only:
        print('Verified and patched native sources: '+str(sources));return
    build=directory/'dxvk-build'
    command=['meson','setup',str(build),str(dxvk),'--buildtype=release','--prefix='+str(prefix),'--libdir=lib',
             '-Denable_d3d8=false','-Denable_d3d9=false','-Denable_d3d10=false','-Dbuild_id=true']
    if (build/'build.ninja').exists():command.append('--reconfigure')
    subprocess.run(command,check=True)
    subprocess.run(['meson','compile','-C',str(build),'-j',str(max(1,a.jobs))],check=True)
    subprocess.run(['meson','install','-C',str(build)],check=True)
    subprocess.run([str(compiler/'configure'),'--prefix='+str(prefix),'--disable-tests','--disable-demos'],cwd=compiler,check=True)
    subprocess.run(['make','-j'+str(max(1,a.jobs))],cwd=compiler,check=True)
    subprocess.run(['make','install'],cwd=compiler,check=True)
    print('SF_LINUX_DEPS_ROOT='+str(prefix))
    print('SF_JUCE_SOURCE_DIR='+str(sources/'JUCE-91ad83ae34a81e0833b1a2b0866f54846370ae53'))

if __name__=='__main__':main()
