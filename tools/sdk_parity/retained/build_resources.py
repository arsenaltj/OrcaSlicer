"""Native thermal build helpers. OS/process reads only until an explicit caller GO."""
from pathlib import Path
import json,subprocess,datetime,re,hashlib,time
HEAVY={'cl.exe','clang.exe','clang++.exe','gcc.exe','g++.exe','cc1.exe','cc1plus.exe','ninja.exe','msbuild.exe','cmake.exe','link.exe','lld.exe','lld-link.exe','ld.lld.exe','java.exe','javaw.exe','javac.exe','kotlinc.exe','dart.exe','dartvm.exe','dartaotruntime.exe','flutter_tester.exe','frontend_server_aot.exe','apksigner.exe','jarsigner.exe','go.exe','rustc.exe','cargo.exe','emulator.exe','qemu-system-x86_64.exe','qemu-system-aarch64.exe','orca_slicing_runner.exe','orca_model_runner.exe'}
BUILD_IMAGES={'cl.exe','clang.exe','clang++.exe','ninja.exe','msbuild.exe','cmake.exe','link.exe','lld.exe','lld-link.exe','ld.lld.exe'}
def now():return datetime.datetime.now(datetime.timezone.utc).isoformat()
def sha(p):
 h=hashlib.sha256()
 with Path(p).open('rb') as f:
  for b in iter(lambda:f.read(4*1024**2),b''):h.update(b)
 return h.hexdigest()
def sample():
 code="@{freeKiB=(Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory;processes=@(Get-CimInstance Win32_Process | Select-Object ProcessId,ParentProcessId,Name,CreationDate,CommandLine)} | ConvertTo-Json -Depth 4"
 x=json.loads(subprocess.check_output(['powershell','-NoProfile','-Command',code],encoding='utf8'));x['utc']=now();return x
def identity(p):return (p['ProcessId'],p['CreationDate'],p.get('CommandLine'))
def rank(p):
 text=p.get('CreationDate','');m=re.fullmatch(r'/Date\((\d+)(?:[+-]\d+)?\)/',text)
 try:return int(m[1])/1000 if m else datetime.datetime.fromisoformat(text.replace('Z','+00:00')).timestamp()
 except (ValueError,TypeError):return None
def sdk(p):
 n=p['Name'].lower();c=p.get('CommandLine') or ''
 return n.startswith(('orca_','smart_slice_')) or (n in {'python.exe','pythonw.exe'} and any(x in c for x in ['public_three_plan.py','run_private_job.py','plate_process_public_test.py','three_mf_component_world_test.py','color_bridge_native_test.py','private_color_bound.py','private_pe_bound.py','material_variant_native_test.py','ordinary_material_execution_test.py']))
def heavy(p):return p['Name'].lower() in HEAVY or sdk(p)
def gate(rows,save):
 for _ in range(2):
  x=sample();x['heavy']=[p for p in x['processes'] if heavy(p)];rows.append(x);save();assert x['freeKiB']>=8.5*1024**2 and not x['heavy'],x['heavy'];time.sleep(1)
def checkpoint(current,nextstep,event='checkpoint'):
 return subprocess.run(['node','D:/Codex/control/scripts/task-manager.cjs','update','--id','task-20261124-v102-desktop-sdk-sync','--role','dev','--conversation','latest_desktop_impact','--role-status','in_progress','--current',current,'--next',nextstep,'--validation','Thermal normal single-worker evidence; no GLB/held/device/consumer operations','--event',event],capture_output=True).returncode
