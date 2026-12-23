"""Run the real-time QA route in a Development or Editor build. No player saves are touched."""
from pathlib import Path
import os,sys,subprocess as sp,argparse,time,re,json
p=argparse.ArgumentParser()
p.add_argument('--name',default='live')
p.add_argument('--windows',action='store_true',help='Use the packaged Development build')
p.add_argument('--ship',action='store_true',help='Benchmark the packaged Shipping game')
p.add_argument('--cap',type=int,choices=(0,30,45,60,72,90,120,144,165,240),default=0)
p.add_argument('--adaptive',action='store_true',help='Enable dynamic resolution and active piece adjustment')
p.add_argument('--width',type=int,default=1920)
p.add_argument('--grade',type=int,default=3)
p.add_argument('--seconds',type=int,default=30)
p.add_argument('--dx11',action='store_true')
p.add_argument('--extra',nargs='*',default=[])
a=p.parse_args()
if not re.fullmatch('[A-Za-z0-9_-]+',a.name):p.error('Use a simple folder name for outputs.')
if not 640<=a.width<=8192:p.error('Choose a width from 640 to 8192.')
root=Path(__file__).resolve().parents[2]
out=root/'work'/a.name
out.mkdir(exist_ok=True,parents=True)
log=out/'engine.log'
meter=out/'benchmark.txt'
if meter.exists():meter.unlink()
if a.ship:cmd=[root/'delivery/Game/Windows/Campus.exe']
elif a.windows:cmd=[root/'delivery/Game/Windows/Campus.exe']
else:
 engine=Path(os.environ['UE_ROOT'])
 project=root/'UE/Campus.uproject'
 cmd=[engine/'Engine/Binaries/Win64/UnrealEditor.exe',project,'-game','-DisablePlugins=ModelContextProtocol']
cmd+=['-Audit','-TimedRun','-Perf',f'-Grade={a.grade}',f'-Soak={a.seconds}','-NoSplash','-NoScreenMessages',
 '-NoTrace','-NoMessaging','-ForceRes','-windowed','-NoVSync','-NoSound','-enablehighdpi','-nop4','-Unattended','-NoLoadingScreen',
 f'-ResX={a.width}',f'-ResY={round(a.width*9/16)}',f'-FramesDir={out}',f'-abslog={log}']
if a.adaptive:cmd+=['-MeasureAdaptive']
cmd+=['-CapIndex='+str((30,45,60,72,90,120,144,165,240,0).index(a.cap))]
if a.dx11:cmd+=['-dx11']
cmd+=['-'+k for k in a.extra]
start=time.monotonic()
print('UE 5.9 real time comparison',a.name,flush=True)
proc=sp.Popen(list(map(str,cmd)),cwd=root)
last=0
while proc.poll() is None:
 time.sleep(.8)
 if meter.exists() or log.exists():
  rows=meter.read_text('utf-8-sig').splitlines() if meter.exists() else re.findall(r'LogTemp: Display: (LIVE .*)',log.read_text('utf8',errors='replace'))
  for s in rows[last:]:print(s,flush=True)
  last=len(rows)
if proc.returncode:sys.exit(proc.returncode)
data=meter.read_text('utf-8-sig') if meter.exists() else log.read_text('utf-8-sig',errors='replace')
if 'LIVE settled' not in data:sys.exit('Incomplete run. See '+str(log))
stats={k:{name:float(v) for name,v in re.findall(r'(\w+)=([-0-9.]+)',values)} for k,values in re.findall(r'LIVE (\w+) (.*)',data)}
(out/'metrics.json').write_text(json.dumps(stats,indent=2))
print('Measured in',round(time.monotonic()-start,1),'s',flush=True)
