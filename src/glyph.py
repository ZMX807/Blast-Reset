from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from pathlib import Path
import json
import os
fonts=Path(os.environ.get('WINDIR',r'C:\Windows'))/'Fonts'
options=[Path(os.environ['CAMPUS_FONT'])] if 'CAMPUS_FONT' in os.environ else [fonts/i for i in ['simkai.ttf','msyh.ttc','simsun.ttc']]
file=next((p for p in options if p.is_file()),None)
if file is None:raise SystemExit('CAMPUS_FONT must point to a CJK TrueType font.')
print('Generating sign outlines using',file.name)
f=TTFont(str(file),fontNumber=0);g=f.getGlyphSet();c=f.getBestCmap();o={}
for ch in set('为全人素养之达成生命境界提升东营市胜利第一中学图书馆艺术欢迎回家青春正当时求知体育国家富强民主文明和谐社会自由平等公正法治公民爱国敬业诚信友善食堂校训航向求实创新文明勤奋进取厚德博学润心泽行文化长廊胜利舰舵'):
 p=SVGPathPen(g);g[c[ord(ch)]].draw(p);o[ch]=p.getCommands()
Path('src/type.json').write_text(json.dumps([f['head'].unitsPerEm,o]))
