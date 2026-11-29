"""Exercise real GitHub-mode Linux setups and the application in an isolated XDG sandbox.
Run under xvfb-run with the locally generated QA release feed, never a real profile.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import signal
import subprocess
import time
import urllib.request
import zipfile

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--engine',type=Path,required=True)
p.add_argument('--releases',type=Path,required=True)
p.add_argument('--work',type=Path,required=True)
p.add_argument('--base',default='0.15.0-alpha.3')
p.add_argument('--next',default='0.15.0-alpha.4')
a=p.parse_args()
assert os.name=='posix'
work=a.work.resolve();work.mkdir(parents=True,exist_ok=False)
sandbox=work/'sandbox';home=sandbox/'home'
env=dict(os.environ,CYI_SANDBOX=str(sandbox),CYI_RELEASES_DIR=str(a.releases.resolve()),HOME=str(home),
         XDG_CONFIG_HOME=str(home/'.config'),XDG_DATA_HOME=str(home/'.local/share'),
         XDG_CACHE_HOME=str(home/'.cache'),XDG_STATE_HOME=str(home/'.local/state'),
         SDL_AUDIODRIVER='dummy',SF_FORCE_WARP='1')
base,next_version=a.base,a.next
repo=a.releases.resolve()/'MrMybal/ShaderixFrame'
old,new=repo/('v'+base),repo/('v'+next_version)
install=home/'.local/opt/ShaderixFrame-CyInstaller'
state=home/'.local/share/cyinstaller/apps/mrmybal.shaderixframe'
exe=install/'ShaderixFrame';engine=install/'_cyinstall/cyinstall'
children=[];indirect=[];handles=[]

def read(path):
 try:return json.loads(path.read_text())
 except (OSError,ValueError):return {}

def wait(condition,seconds=75):
 deadline=time.monotonic()+seconds
 while time.monotonic()<deadline:
  value=condition()
  if value:return value
  time.sleep(.1)
 raise AssertionError('Timed out waiting for the isolated application/installer')

def run(command,code=0,seconds=600):
 label='command-'+str(len(list(work.glob('command-*.stdout'))))
 stdout,stderr=work/(label+'.stdout'),work/(label+'.stderr')
 with stdout.open('w') as out,stderr.open('w') as err:
  process=subprocess.Popen(list(map(str,command)),cwd=work,env=env,stdout=out,stderr=err)
  children.append(process);result_code=process.wait(timeout=seconds)
 output=stdout.read_text(errors='replace');errors=stderr.read_text(errors='replace')
 assert result_code==code,(command[:3],result_code,output[-4000:],errors[-2000:])
 events=[]
 for line in output.splitlines():
  try:
   event=json.loads(line)
   if event.get('type')=='result':events.append(event)
  except (ValueError,AttributeError):pass
 return events[-1] if events else {}

def spawn(command,label):
 log=(work/(label+'.log')).open('w');handles.append(log)
 process=subprocess.Popen(list(map(str,command)),cwd=work,env=env,stdout=log,stderr=log)
 children.append(process);return process

class Client:
 def __init__(self,connection):
  self.url=connection['url'];self.session=None
  self.rpc('initialize',{'protocolVersion':'2025-06-18','capabilities':{},'clientInfo':{'name':'linux-installer-qa','version':'1'}})
 def rpc(self,method,params):
  headers={'Content-Type':'application/json'}
  if self.session:headers['Mcp-Session-Id']=self.session
  request=urllib.request.Request(self.url+'/mcp',headers=headers,data=json.dumps({'jsonrpc':'2.0','id':1,'method':method,'params':params}).encode())
  with urllib.request.urlopen(request,timeout=20) as response:
   self.session=response.headers.get('Mcp-Session-Id',self.session);result=json.load(response)
  assert 'error' not in result,result
  return result['result']
 def call(self,name,arguments=None):
  result=self.rpc('tools/call',{'name':name,'arguments':arguments or {}})
  assert not result.get('isError'),result
  return result['structuredContent']

def start(version,label):
 descriptor=work/(label+'-instance.json');report=work/(label+'-startup.json')
 process=spawn([exe,'--hidden','--warp','--mcp-http','--no-update-check','--mcp-info='+str(descriptor),'--installer-report='+str(report)],label)
 wait(lambda:read(report).get('confirmed') and read(report).get('application_version')==version)
 connection=wait(lambda:read(descriptor))
 assert not connection.get('requiresToken',False)
 client=Client(connection)
 with urllib.request.urlopen(client.url+'/.well-known/cymcp') as response:announcement=json.load(response)
 assert announcement['requiresToken'] is False and announcement['path']=='/mcp',announcement
 assert 'tools' not in announcement and 'token' not in announcement
 assert len(client.rpc('tools/list',{})['tools'])==186
 return process,client

try:
 for folder in (old,new):
  for line in (folder/'SHA256SUMS.txt').read_text().splitlines():
   digest,name=line.split('  ',1);assert hashlib.sha256((folder/name).read_bytes()).hexdigest()==digest
  with zipfile.ZipFile(folder/('ShaderixFrame-'+folder.name[1:]+'-linux-x64.zip')) as z:
   assert 'ShaderixFrame' in z.namelist()
   assert not any('publisher.key' in n or n.startswith('_cyinstall/') for n in z.namelist())
 setup=old/('ShaderixFrame-'+base+'-linux-x64-setup.run')
 run([setup,'--silent'])
 assert exe.stat().st_mode&0o111 and engine.is_file() and read(state/'receipt.json')['version']==base
 record=read(install/'_cyinstall/app-install.json');config=home/'.config/ShaderixFrame'
 config.mkdir(parents=True,exist_ok=True);sentinel=config/'linux-qa-user.json';sentinel.write_text('{"preserved":42}')
 personal=work/'personal.sframe'
 process,client=start(base,'before-update')
 client.call('new_project',{'name':'Linux installer validation','width':320,'height':180,'duration':.2})
 client.call('add_generator',{'duration':.2})
 client.call('render_frame',{'path':str(work/'installed-render.png'),'time':.1})
 client.call('save_project',{'path':str(personal)})
 assert (work/'installed-render.png').read_bytes().startswith(b'\x89PNG')
 assert not (new/'update.json.sig').exists()
 assert read(new/'cyinstaller.json')['signing']=={'mode':'github'}
 assert run([exe,'--check-updates'],100)['latest_version']==next_version
 payload=new/('ShaderixFrame-'+next_version+'-linux-x64.zip')
 with payload.open('r+b') as stream:
  first=stream.read(1);stream.seek(0);stream.write(b'X')
 try:run([engine,'--json','update','--download-only'],4)
 finally:
  with payload.open('r+b') as stream:stream.write(first)
 run([engine,'--json','update','--download-only'],102)
 client.call('set_sequence',{'name':'Unsaved Linux work'})
 updated_report=work/'updated-startup.json';updated_descriptor=work/'updated-instance.json'
 relaunch=subprocess.list2cmdline(['--hidden','--warp','--mcp-http','--no-update-check','--installer-report='+str(updated_report),'--mcp-info='+str(updated_descriptor),str(personal)])
 updater=spawn([engine,'--json','update','--apply','--wait-pid',str(process.pid),'--relaunch','--relaunch-args',relaunch],'updater')
 time.sleep(.5);process.send_signal(signal.SIGTERM);time.sleep(1)
 assert process.poll() is None and read(state/'receipt.json')['version']==base,'Unsaved work must block normal closure'
 client.call('save_project',{'path':str(personal)})
 process.send_signal(signal.SIGTERM);assert process.wait(timeout=35)==0
 assert updater.wait(timeout=600)==0
 report=wait(lambda:read(updated_report).get('confirmed') and read(updated_report));assert report['application_version']==next_version and report['updated_from']==base,report
 connection=wait(lambda:read(updated_descriptor));indirect.append(connection['pid']);client=Client(connection)
 assert client.call('status')['project']['name']=='Unsaved Linux work'
 os.kill(connection['pid'],signal.SIGTERM);wait(lambda:not updated_descriptor.exists())
 assert read(sentinel)['preserved']==42 and not (state/'startup.json').exists()
 print('GitHub-mode install, tokenless MCP, business render, unsaved protection, update/relaunch/confirm passed',flush=True)
 run([engine,'--json','rollback']);assert read(state/'receipt.json')['version']==base
 run([engine,'--json','update','--apply']);assert read(state/'receipt.json')['version']==next_version
 for _ in range(3):run([engine,'--json','startup'])
 report=work/'rollback-handoff.json'
 rollback_descriptor=work/'rollback-instance.json'
 relay=spawn([exe,'--hidden','--warp','--no-update-check','--mcp-http','--mcp-info='+str(rollback_descriptor),'--installer-report='+str(report)],'rollback-handoff')
 handoff=wait(lambda:read(report).get('rollback_exit') and read(report));assert handoff['startup_code']==103 and not handoff['confirmed']
 assert relay.wait(timeout=30)==0
 ui_pid=handoff['window_pid'];indirect.append(ui_pid)
 time.sleep(2)
 window=subprocess.check_output(['xdotool','search','--onlyvisible','--pid',str(ui_pid)],env=env,text=True).splitlines()[-1]
 geometry=dict(line.split('=',1) for line in subprocess.check_output(['xdotool','getwindowgeometry','--shell',window],env=env,text=True).splitlines())
 run(['xdotool','mousemove','--window',window,str(int(geometry['WIDTH'])-188),str(int(geometry['HEIGHT'])-20),'click','1'])
 wait(lambda:read(state/'receipt.json').get('version')==base,seconds=600)
 wait(lambda:read(report).get('confirmed') and read(report).get('application_version')==base)
 rollback_app=read(rollback_descriptor)['pid'];indirect.append(rollback_app)
 os.kill(rollback_app,signal.SIGTERM);wait(lambda:not rollback_descriptor.exists())
 os.kill(ui_pid,signal.SIGTERM)
 print('Explicit rollback and real application code 103 handoff + rollback UI passed',flush=True)
 victim=install/'shaders/aurora.hlsl'
 if not victim.is_file():victim=next((install/'shaders').glob('*.hlsl'))
 original=victim.read_bytes();victim.write_bytes(b'QA damaged file')
 run([engine,'--json','repair']);assert victim.read_bytes()==original
 run([engine,'--json','--yes','uninstall','--clean','--keep','config,data'])
 assert not exe.exists() and sentinel.is_file() and personal.is_file()
 # Drive the real setup GUI through its own screenshot/autopilot mode, in a fresh sandbox.
 ui_sandbox=work/'gui-sandbox';env['CYI_SANDBOX']=str(ui_sandbox)
 run([new/('ShaderixFrame-'+next_version+'-linux-x64-setup.run'),'--capture-dir',work/'setup-shots'],seconds=240)
 ui_install=ui_sandbox/'home/.local/opt/ShaderixFrame-CyInstaller'
 assert (ui_install/'ShaderixFrame').is_file() and list((work/'setup-shots').glob('*.png'))
 run([ui_install/'_cyinstall/cyinstall','--json','--yes','uninstall','--clean'])
 result={'passed':True,'platform':'linux-x64','base':base,'next':next_version,'github_cycle':True,'mcp_free':True,'real_business_render':True,'unsaved_work_preserved':True,'rollback_103_ui':True,'repair':True,'gui_setup':True,'uninstall':True}
 (work/'result.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result),flush=True)
finally:
 for pid in indirect:
  try:
   cmd=Path('/proc/'+str(pid)+'/cmdline').read_bytes()
   if str(install).encode() in cmd:os.kill(pid,signal.SIGTERM)
  except (OSError,ProcessLookupError):pass
 for child in children:
  if child.poll() is None:
   child.terminate()
   try:child.wait(timeout=8)
   except subprocess.TimeoutExpired:child.kill();child.wait()
 for handle in handles:handle.close()
