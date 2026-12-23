"""Check a generated model without requiring the engine or extra Python packages."""
from pathlib import Path
from argparse import ArgumentParser
import sys, struct, json
sys.dont_write_bytecode=True
from create import require, valid, verify
from xml.etree import ElementTree as ET

def check(path):
    obj=json.loads((path/'src/school-design.json').read_text(encoding='utf-8-sig'))
    valid(obj)
    require(ET.parse(path/'preview.svg').getroot().tag.endswith('svg'),'预览图缺失。')
    verify(path,obj)
    groups=json.loads((path/'work/groups.json').read_text(encoding='utf-8'))
    for name,expected in [('model',sum(v['tiles'] for v in groups.values())),('foliage',groups['grove']['tiles'])]:
        file=path/('UE/Content/CampusData/'+name+'.bin')
        with file.open('rb') as fh:
            size=struct.unpack('<I',fh.read(4))[0]
        require(size==expected and size>0 and file.stat().st_size>size*4,'模型分组与数据不一致 '+name)
        print(name,size,'entries')
    print('Verified model for',obj['name'])
    exe=path/'delivery/Game/Windows/Campus.exe'
    print('Launcher:',exe if exe.is_file() else 'not built')
if __name__=='__main__':
    parser=ArgumentParser(description=__doc__)
    parser.add_argument('project',type=Path)
    try:check(parser.parse_args().project.resolve())
    except (OSError, ValueError, KeyError, ET.ParseError, struct.error) as e:sys.exit(f'Error: {e}')
