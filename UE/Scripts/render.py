import os,time,sys,subprocess as sp,pathlib as pl
root=pl.Path(__file__).resolve().parents[2]
os.chdir(root)
lens={1:360,2:300,3:240,4:300,5:300,6:900,7:900,8:570,9:288,11:162,12:1200,13:1800,14:3600,15:2880,16:3600}
flags=sys.argv[1:]
quick='-test' in flags
width=next((int(w.split('=')[1]) for w in flags if w.startswith('-w=')),640 if quick else 3840)
game='-pack' in flags
pre=next((w.split('=')[1] for w in flags if w.startswith('-out=')),'review' if quick else 'takes')
length=next((int(w.split('=')[1]) for w in flags if w.startswith('-len=')),None)
keys=[int(w) for w in flags if w.isnumeric()] or list(lens)
view=None
if '-preview' in flags:
 try:
  from monitor import Viewer
  view=Viewer(len(keys))
 except Exception as e:print('Preview unavailable, continuing',e,flush=True)
for k in keys:
 folder=root/'work'/pre/str(k);folder.mkdir(parents=True,exist_ok=True)
 log=folder/'engine.log'
 checks=folder/'checks.txt'
 if k==0 and checks.exists():checks.unlink()
 cmd=[str(root/'delivery/Game/Windows/Campus.exe')] if game else [str(pl.Path(os.environ['UE_ROOT'])/'Engine/Binaries/Win64/UnrealEditor.exe'),str(root/'UE/Campus.uproject'),'-game']
 cmd+=['-windowed',f'-ResX={width}',f'-ResY={round(width*9/16)}','-NoSound','-NoTrace','-NoMessaging','-NoTextureStreaming','-ForceRes','-NoVSync','-NoScreenMessages','-NoSplash','-Unattended','-NoLoadingScreen','-nop4','-usefixedtimestep','-fps=60','-enablehighdpi',f'-FramesDir={folder}',f'-abslog={log}']
 for switch in ('-Settle','-ProbeGroups','-SweepTest','-LargeTest','-Stress','-Marathon','-UITest','-BasinTest','-MoveCheck','-WalkSegment','-WalkCheck','-DynamicDraw','-GrainPass','-CpuSpecks','-CpuMist','-Perf','-Detail'):
  if switch in flags:cmd.append(switch)
 if not game:cmd+=['-DisablePlugins=ModelContextProtocol']
 if '-window' not in flags:cmd+=['-RenderOffscreen']
 if '-dx11' in flags:cmd+=['-dx11']
 if k==0:cmd+=['-Audit']
 elif k==10:cmd+=['-ControlTest']
 else:cmd+=[f'-Lens={k}',f'-Length={length or lens[k]}']
 if quick:cmd+=['-Contact','-ExecCmds=r.Shadow.MaxCSMResolution 1024,r.Shadow.CSM.MaxCascades 2,r.AmbientOcclusionLevels 0,r.BloomQuality 2,r.ScreenPercentage 75']
 elif k in (14,15,16):cmd+=['-ExecCmds=r.Shadow.MaxCSMResolution 4096,r.Shadow.CSM.MaxCascades 4,r.AmbientOcclusionLevels 2,r.BloomQuality 3,r.ScreenPercentage 100,r.Tonemapper.Sharpen 0.32']
 else:cmd+=['-ExecCmds=r.Shadow.MaxCSMResolution 2048,r.Shadow.CSM.MaxCascades 3,r.AmbientOcclusionLevels 1,r.BloomQuality 3,r.ScreenPercentage 100,r.Tonemapper.Sharpen 0.38']
 start=time.time()
 print('UE 5.9 | camera',k,'|',width,'px, output',folder,flush=True)
 proc=sp.Popen(cmd);printed=0
 while proc.poll() is None:
  time.sleep(.24 if view and view.open else 2)
  files=list(folder.glob('*.jpg'))
  if view:
   try:view.tick(k,len(files),length or lens.get(k,1),files)
   except Exception as e:print('Preview closed',e,flush=True);view=None
  if time.time()-printed<3:continue
  printed=time.time()
  if files:print('Camera %02d  -  %d pictures  -  %.1f seconds'%(k,len(files),time.time()-start),flush=True)
 r=proc.wait()
 report=f'lens {k} exit {r} frames {len(list(folder.glob("*.jpg")))} elapsed {time.time()-start:.3f}'
 print(report,flush=True);(folder/'done.txt').write_text(report)
 if r:sys.exit(2)
 if k==0:
  review=checks.read_text('utf-8-sig') if checks.exists() else ''
  def require(marker):
   if marker not in review:sys.exit('Check failed or missing: '+marker+' in '+str(checks))
  if '-MoveCheck' in flags:require('MOVEMENT_FINISHED 46 / 46')
  if '-WalkCheck' in flags:
   require('WALK_FINISHED 20 / 20')
   if review.count('purged=1 rubble=1 physics=1')!=3:sys.exit('Invalid collection test')
  elif '-UITest' in flags:require('UI_FINISHED 24 / 24')
  elif '-ProbeGroups' in flags:require('COVERAGE groups=44 picked=44 clipped=44 structural=33 dynamic=33 reset=44')
  elif '-BasinTest' in flags:
   for marker in ['BASIN_END','SECOND depth=1 hotkey=1','RECOVER ground=1 flat=1 clean=1','SEPARATE auto=1 giant=0']:require(marker)
  elif '-Stress' in flags and '-Marathon' in flags:
   require('GLOBAL_CHECK stopped=1 stable=1 total=1620')
   require('STRESS_END restart=1 idle=1 clean=1')
 if k==10 and not game:
  report=log.read_text('utf-8-sig',errors='replace') if log.exists() else ''
  if 'INPUT_TESTS_FINISHED 19 / 19' not in report:sys.exit('Viewport input test incomplete')
 if k==15 and not length:
  expected={f'{j:05d}.jpg' for j in [*range(186,546),*range(1500,1740)] if not quick or j%24==0}
  for camera in ['A','B']:
   found={p.name for p in (folder/camera).glob('*.jpg')}
   if found!=expected:sys.exit(f'Missing camera frames for {camera}: {len(found)} of {len(expected)}')
 if not quick and k in lens and len(list(folder.glob('*.jpg')))!=(351 if '-WalkSegment' in flags and k==13 else length or lens[k]):sys.exit(3)


if view:view.close()
