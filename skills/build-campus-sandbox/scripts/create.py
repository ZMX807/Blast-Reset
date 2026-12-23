"""Generate an original unpopulated game campus using a local Blast Reset template."""
from pathlib import Path, PurePosixPath
import argparse, json, re, shutil, sys, subprocess, tempfile
BASE=Path(__file__).resolve().parents[1]
ASSETS=BASE/'assets'
KEYS='main west north east hall annex rear middle art library gym westB westC northB northC eastB eastC middleB gymB'.split()
PALETTES={'harbor':'#a34c38','terra':'#97462e','jade':'#207461'}
def require(test,message):
    if not test:raise ValueError(message)
def caption(text):
    require(isinstance(text,str) and re.fullmatch(r'[0-9a-zA-Z\u4e00-\u9fff]{1,12}',text),'名称请用 1 至 12 个常用汉字、英文字母或数字。')
def valid(obj):
    require(isinstance(obj,dict) and set(obj)=={'name','seed','palette','trees','buildings'},'校园字段须为 name、seed、palette、trees、buildings。')
    caption(obj['name'])
    require(type(obj['seed']) is int and 0<=obj['seed']<2**32,'seed 须为 0 至 4294967295 的整数。')
    require(type(obj['trees']) is int and 12<=obj['trees']<=360,'trees 须为 12 至 360 的整数。')
    require(isinstance(obj['palette'],str) and obj['palette'] in PALETTES,'palette 可选 harbor、terra 或 jade。')
    buildings=obj['buildings']
    require(isinstance(buildings,list) and 1<=len(buildings)<=len(KEYS),'建筑数量须为 1 至 19。')
    used={}
    for i,o in enumerate(buildings):
        require(isinstance(o,dict) and set(o)=={'id','label','x','z','w','d','floors'},f'第 {i+1} 栋建筑字段有误。')
        k=o['id']
        require(k in KEYS and k not in used,f'第 {i+1} 栋 id 不支持或重复。')
        caption(o['label'])
        require(all(type(o[q]) is int for q in ['x','z','w','d','floors']),'位置、宽深与层数须为整数。')
        x,z,w,d=(o[q] for q in ['x','z','w','d'])
        require(28<=w<=165 and 16<=d<=95 and 1<=o['floors']<=8,k+' 的尺寸或层数超出范围。')
        require(x-w/2>=221 and x+w/2<=603 and z-d/2>=45 and z+d/2<=272,k+' 超出教学区，请让整栋楼位于 x 221~603、z 45~272。')
        for prior,b in used.items():
            require(abs(x-b['x'])>=(w+b['w'])/2+9 or abs(z-b['z'])>=(d+b['d'])/2+14,f'{prior} 与 {k} 过近，请留出步道。')
        used[k]=o
    require('main' in used,'请指定一栋 id 为 main 的主楼。')

def preview(d):
    parts=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 740 548" width="1110" height="822" font-family="Microsoft YaHei, sans-serif">',
           '<rect width="740" height="548" fill="#142935"/>',
           '<g transform="translate(40,44)"><rect x="18" y="31" width="619" height="402" rx="5" fill="#e8e2d2"/>',
           '<rect x="37" y="48" width="165" height="260" fill="#63966f"/><rect x="55" y="58" width="128" height="240" rx="64" stroke="#be674e" stroke-width="13" fill="#428363"/>',
           '<rect x="40" y="325" width="158" height="82" fill="#468697"/><path stroke="#efedda" d="M80 325V407M120 325V407M160 325V407M40 366H198"/>',
           '<path stroke="#b6af9e" stroke-width="10" d="M213 45V390M220 284H614"/>',
           '<path stroke="#7da46c" stroke-width="85" d="M227 344H337 M488 344H598"/>',
           '<path stroke="#fffdfa" stroke-width="43" d="M413 288V409"/>',
           '<path stroke="#cb8246" stroke-width="9" d="M365 407H461"/>',
           '<text x="413" y="380" fill="#252e36" font-size="10" text-anchor="middle">起点</text>']
    for b in d['buildings']:
        x,z,w,h=b['x'],b['z'],b['w'],b['d']
        size=min(10,(w-4)/len(b['label']))
        parts += [f'<rect x="{x-w/2}" y="{z-h/2}" width="{w}" height="{h}" rx="2" fill="{PALETTES[d["palette"]]}"/>',
                  f'<text x="{x}" y="{z+size*.35:.1f}" fill="#fff" font-size="{size}" text-anchor="middle">{b["label"]}</text>',
                  f'<text x="{x}" y="{z+h/2+10}" fill="#152b36" font-size="8" text-anchor="middle">{b["floors"]} F</text>']
    parts += ['</g>',f'<text x="58" y="47" fill="#fff" font-size="24">{d["name"]}</text>',
              f'<text x="679" y="46" text-anchor="end" fill="#ffce82" font-size="14">BLAST / RESET　 {len(d["buildings"])} 栋</text>',
              '<text x="58" y="510" font-size="14" fill="#c7dce8">美术布局预览　·　虚拟场景　·　无地理坐标</text></svg>']
    return '\n'.join(parts)

def find_project(given):
    options=[given] if given else [ASSETS/'template',BASE.parent.parent,Path.cwd()]
    for root in options:
        if (root/'build.py').is_file() and (root/'UE/Campus.uproject').is_file():return root.resolve()
    raise ValueError('未找到基础工程。请用 --project 指定 Blast-Reset 源码根目录，或使用完整的独立 Skill 包。')

def template_files(project):
    for rel in (ASSETS/'template-files.txt').read_text('utf-8-sig').splitlines():
        key=PurePosixPath(rel)
        require(rel and '\\' not in rel and ':' not in rel and not key.is_absolute() and '..' not in key.parts,'模板清单路径无效。')
        target=project/key
        require(target.is_file() and target.resolve().is_relative_to(project) and not target.is_symlink(),'模板文件缺失或越界 '+rel)
        yield rel,target

def blender_template(path,d):
    content=path.read_text(encoding='utf-8-sig')
    o=next(x for x in d['buildings'] if x['id']=='main')
    x,z=o['x'],o['z']+o['d']/2
    y=round(o['floors']*4.4*.62,2)
    labels={b['id']:b['label'] for b in d['buildings']}
    content=content.replace('for file in sorted(INPUT.glob',f'LABELS.update({labels!r})\nfor file in sorted(INPUT.glob')
    content=content.replace('依据 DJI 校园影像重建，比例和立面细节为视觉估算。','根据 school-design.json 生成的虚构美术场景。')
    content=content.replace('胜利舰 · 黑色舵轮','装饰').replace('爆裂重构  ·  校园模型','爆裂重构  ·  '+d['name'])
    shots=[('01  全景',(615,564,982),(328,4,232),45,815),('02  平面',(328,1010,232.05),(328,0,232),45,795),
           ('03  校门',(429,16,461),(413,7,406),39),('04  主楼入口',(x+16,y+3,z+44),(x,y,z),35),
           ('05  教学区',(556,156,382),(404,9,164),33),('06  双廊',(413,3.1,379),(413,3,290),28),
           ('07  田径场',(204,113,272),(120,2,171),33),('08  主楼屋顶',(x+42,y+48,z+33),(x,y,z-12),39),
           ('09  球场',(208,60,434),(120,1,366),35),('10  反向全景',(142,365,-371),(325,3,217),30)]
    start=content.index('shots = [')
    end=content.index('scene.timeline_markers.clear()',start)
    path.write_text(content[:start]+'shots = '+repr(shots)+'\n'+content[end:],encoding='utf-8')

def generate(project,out,d):
    require(not out.exists() and not out.is_symlink(),'目标目录已经存在。请使用新的目录名称，原文件不会改动。')
    files=list(template_files(project))
    out.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='campus_',dir=out.parent) as folder:
        new=Path(folder)/'project'
        for rel,path in files:
            dest=new/rel
            dest.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(path,dest)
        for original,target in [('layout.js','campus.js'),('glyph.py','glyph.py')]:
            shutil.copyfile(ASSETS/original,new/'src'/target)
        (new/'src/school-design.json').write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
        (new/'preview.svg').write_text(preview(d),encoding='utf-8')
        blender_template(new/'src/blend.py',d)
        (new/'README.md').write_text('# '+d['name']+' · 爆裂重构\n\n虚构的游戏场景。预览见 [布局图](preview.svg)。\n\n'
            '在本目录执行 python -m pip install -r requirements.txt，再用 python build.py package 生成 Windows 版。'
            '需要 Python 3.11+、Node.js 22.12+、UE 5.9 与匹配的 C++ 工具链。设置 UE_ROOT 指向含 Engine 的目录。'
            '导出 Blender 和 GLB 时指定 BLENDER 路径，执行 python build.py blend。\n\n'
            '双击 delivery/启动游戏.cmd 运行。详见 [操作说明](docs/PLAY.md) 和 [第三方说明](THIRD_PARTY.md)。\n',encoding='utf-8')
        require(not out.exists(),'目标目录已被占用。')
        new.rename(out)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--out',required=True,type=Path)
    p.add_argument('--project',type=Path)
    g=p.add_mutually_exclusive_group()
    g.add_argument('--preset',choices=['courtyard','terrace'],default='courtyard')
    g.add_argument('--spec',type=Path)
    p.add_argument('--name')
    p.add_argument('--palette',choices=sorted(PALETTES))
    p.add_argument('--seed',type=int)
    p.add_argument('--build',choices=['none','model','package','blend'],default='none')
    a=p.parse_args()
    spec=a.spec or ASSETS/(a.preset+'.json')
    require(spec.stat().st_size<65536,'配置文件应小于 64 KiB。')
    obj=json.loads(spec.read_text(encoding='utf-8-sig'))
    require(isinstance(obj,dict),'配置文件顶层应是 JSON 对象。')
    for key in ['name','palette','seed']:
        v=getattr(a,key)
        if v is not None:obj[key]=v
    valid(obj)
    path=a.out.absolute()
    generate(find_project(a.project),path,obj)
    print('Project:',path,'\nLayout:',path/'preview.svg',flush=True)
    if a.build!='none':
        subprocess.run([sys.executable,'-X','utf8','build.py',a.build],cwd=path,check=True)
        if a.build in ['model','package']:
            verify(path,obj)
def verify(path,obj):
    groups=json.loads((path/'work/groups.json').read_text(encoding='utf-8'))
    require('base' in groups and 'grove' in groups,'缺少基座或植被。')
    for b in obj['buildings']:
        group=groups[b['id']]
        require(group['walls']>0 and group['floors']>0,'缺少墙体或楼板 '+b['id'])
    print('Verified:',len(obj['buildings']),'buildings with separate wall and floor pieces.')
if __name__=='__main__':
    try:main()
    except (ValueError, OSError, KeyError, subprocess.CalledProcessError) as e:sys.exit(f'Error: {e}')
