from pathlib import Path
import os,struct
import numpy as np
from PIL import Image, ImageDraw, ImageFont
base=Path("UE/Content/CampusData")
def save(im):
 w,h=im.size;f.write(struct.pack('<ii',w,h));f.write(im.tobytes('raw','BGRA'))
def font(s,bold=False):
 return ImageFont.truetype(str(Path(os.environ.get('WINDIR','C:/Windows'))/'Fonts')+'/'+('msyhbd.ttc' if bold else 'msyh.ttc'),round(s))
def panel(w,h):
 im=Image.new('RGBA',(w,h))
 dr=ImageDraw.Draw(im)
 dr.rounded_rectangle((0,0,w-1,h-1),round(h*.24),fill=(12,22,28,224),outline=(228,237,234,100),width=1)
 return im,dr
with (base/'overlay.bin').open('wb') as f:
 for s in [.72,.89,1.09,1.39,1.82,2.48]:
  f1=font(17*s,True);f2=font(19*s)
  labels=[('左键','发射'),('拖动','旋转'),('右拖','平移'),('滚轮','缩放'),('B','全图开关'),('N','核弹'),('F','聚焦'),('R','复原'),('H','界面'),('Esc','设置')]
  widths=[(round(f1.getlength(a)+20*s),round(f2.getlength(b))) for a,b in labels]
  w=round(sum(a+b+33*s for a,b in widths)+16*s);h=round(62*s)
  im,d=panel(w,h);x=20*s
  for j,((a,b),(u,v)) in enumerate(zip(labels,widths)):
   d.rounded_rectangle((round(x),round(h*.5-16*s),round(x+u),round(h*.5+16*s)),round(5*s), fill=('#ffbd76' if not j else '#314551'))
   d.text((round(x+u*.5),h//2-1),a,font=f1,anchor='mm',fill='#17222a' if not j else '#fff6eb')
   x+=u+8*s;d.text((round(x),h//2-1),b,font=f2,anchor='lm',fill='#f3f6f7');x+=v+25*s
  save(im)


  for mode in range(3):
   im,d=panel(round(482*s),round(64*s))
   col=['#90ebd3','#ffbf78','#ff9479'][mode]
   d.rounded_rectangle((round(13*s),round(12*s),round(72*s),round(51*s)),round(7*s),fill=col)
   d.text((round(42*s),round(30*s)),'Tab',font=font(21*s,True),anchor='mm',fill='#152229')
   d.text((round(87*s),round(30*s)),['炮弹   /   局部','导弹   /   范围','全图   /   循环'][mode],font=font(22*s,True),anchor='lm',fill=col)
   d.line((round(252*s),round(17*s),round(252*s),round(48*s)),fill='#687681',width=1)
   d.text((round(286*s),round(30*s)),'范围',font=font(17*s),anchor='mm',fill='#ecf3f3')
   for i in range(3):
    d.text((round((325+30.35*i)*s),round(29*s)),str(i+1),font=font(18*s,True),anchor='mm',fill='#f5f4eb')
   d.text((round(439*s),round(30*s)),'切换',font=font(16*s),anchor='mm',fill='#c9d4dc')
   save(im)
