"""Only extract outline data for this design's captions."""
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from pathlib import Path
import os, json

design=json.loads(Path('src/school-design.json').read_text(encoding='utf-8'))
letters=set(design['name']+''.join(b['label'] for b in design['buildings']))
root=Path(os.environ.get('WINDIR',r'C:\Windows'))/'Fonts'
available=[root/n for n in ('msyh.ttc','simkai.ttf','simsun.ttc')]
if 'CAMPUS_FONT' in os.environ:available=[Path(os.environ['CAMPUS_FONT'])]
for file in available:
    if not file.is_file():continue
    font=TTFont(str(file),fontNumber=0)
    cmap=font.getBestCmap() or {}
    if all(ord(ch) in cmap for ch in letters) and 'glyf' in font:break
    font.close()
else:
    raise SystemExit('请用 CAMPUS_FONT 指定支持校名和楼名的 TrueType 中文字体。')
glyphs=font.getGlyphSet()
out={}
for ch in sorted(letters):
    pen=SVGPathPen(glyphs)
    glyphs[cmap[ord(ch)]].draw(pen)
    out[ch]=pen.getCommands()
Path('src/type.json').write_text(json.dumps([font['head'].unitsPerEm,out]),encoding='utf-8')
font.close()
