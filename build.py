"""Standalone build entry point. Run python build.py --help for targets."""
import argparse, hashlib, os, shutil, struct, subprocess, sys
from pathlib import Path

ROOT=Path(__file__).resolve().parent
os.chdir(ROOT)
DATA=ROOT/'UE/Content/CampusData'
PROJECT=ROOT/'UE/Campus.uproject'
WORK=ROOT/'work'
GAME=ROOT/'delivery'
WORK.mkdir(exist_ok=True)
GAME.mkdir(exist_ok=True)

def run(*cmd):
    print('>',*cmd,flush=True)
    subprocess.run([str(v) for v in cmd],check=True,cwd=ROOT)

def engine():
    places=[]
    for k in ('UE_ROOT','UE_5_9_ROOT'):
        if os.environ.get(k):places.append(Path(os.environ[k]))
    if sys.platform=='win32':
        import winreg
        try:
            with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE,r'SOFTWARE\EpicGames\Unreal Engine\5.9') as key:
                places.append(Path(winreg.QueryValueEx(key,'InstalledDirectory')[0]))
        except OSError:pass
        places.append(Path(os.environ.get('ProgramFiles','C:/Program Files'))/'Epic Games/UE_5.9')
    for p in places:
        if (p/'Engine/Build/BatchFiles/Build.bat').exists():return p/'Engine'
    raise SystemExit('Set UE_ROOT to the directory containing Engine, e.g. an Unreal Engine 5.9 installation.')

def node(cmd=None):
    binary=shutil.which('node')
    if not binary:raise SystemExit('Install Node.js 22.12 or newer.')
    npm=shutil.which('npm.cmd' if sys.platform=='win32' else 'npm')
    if not npm:raise SystemExit('npm was not found.')
    if not (ROOT/'node_modules/three/package.json').is_file():
        run(npm,'ci','--ignore-scripts','--no-fund','--no-audit')
    if cmd:run(binary,'--max-old-space-size=8192',cmd)

def model():
    node()
    run(sys.executable,'-X','utf8','src/glyph.py')
    node('src/ueexport.js')
    path=DATA/'model.bin'
    with path.open('rb') as fh:
        count=struct.unpack('<I',fh.read(4))[0]
        if count<44:raise SystemExit('Model header is incomplete.')
        fh.seek(0)
        print('Model',count,'nodes, SHA256',hashlib.file_digest(fh,'sha256').hexdigest())

    low=DATA/'foliage.bin'
    with low.open('rb') as fh:
        count=struct.unpack('<I',fh.read(4))[0]
        if not count:raise SystemExit('Foliage header is incomplete.')
        fh.seek(0)
        print('Foliage',count,'batches, SHA256',hashlib.file_digest(fh,'sha256').hexdigest())

def editor():
    run(engine()/'Build/BatchFiles/Build.bat','CampusEditor','Win64','Development',
        '-Project='+str(PROJECT),'-WaitMutex','-NoHotReloadFromIDE')

def textures():
    run(engine()/'Binaries/Win64/UnrealEditor-Cmd.exe',PROJECT,'-run=pythonscript',
        '-script='+str(ROOT/'UE/Scripts/textures.py'),'-unattended','-nop4',
        '-NoSplash','-AllowCommandletRendering','-stdout','-abslog='+str(WORK/'textures.log'))
    log=(WORK/'textures.log').read_text('utf8',errors='ignore')
    if 'CAMPUS_TEXTURES_READY' not in log:raise SystemExit('Asset import incomplete. See work/textures.log.')

def package(config):
    run(engine()/'Build/BatchFiles/RunUAT.bat','BuildCookRun','-project='+str(PROJECT),
        '-target=Campus','-noP4','-utf8output','-unattended','-NoCompileEditor',
        '-NeverCookEditorContent','-build','-cook','-map=/Engine/Maps/Entry','-targetplatform=Win64',
        '-clientconfig='+config,'-stage','-pak','-archive','-archivedirectory='+str(GAME/'Game'),'-nodebuginfo','-prereqs')
    if not (GAME/'Game/Windows/Campus.exe').is_file():raise SystemExit('Missing packaged executable.')
    for launcher in (ROOT/'launchers').glob('*.cmd'):shutil.copyfile(launcher,GAME/launcher.name)
    print('Ready:',GAME)

def blend():
    if not (ROOT/'src/type.json').is_file():run(sys.executable,'src/glyph.py')
    node('src/export.js')
    tool=os.environ.get('BLENDER') or shutil.which('blender')
    if not tool:raise SystemExit('Set BLENDER to the full path of the Blender 5.3 executable.')
    run(tool,'-b','--factory-startup','--python-exit-code','3','--python','src/blend.py')

if __name__=='__main__':
    args=argparse.ArgumentParser()
    args.add_argument('target',nargs='?',default='prepare',choices=['model','prepare','package','editor','textures','blend'])
    args.add_argument('--development',action='store_true',help='Use a Development build for QA instead of Shipping.')
    opt=args.parse_args()
    if opt.target=='blend':blend()
    if opt.target in ('model','prepare','package'):model()
    if opt.target in ('editor','prepare','package'):editor()
    if opt.target in ('textures','prepare','package'):textures()
    if opt.target=='package':package('Development' if opt.development else 'Shipping')
