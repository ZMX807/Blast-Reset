"""Build the boot screen and multi-resolution Windows icon from vector shapes."""
import math,os
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

root=Path(__file__).resolve().parents[1]
fonts=Path(os.environ.get('WINDIR','C:/Windows'))/'Fonts'
def ui(face,size):return ImageFont.truetype(str(fonts/face),size*3)
S=3
W,H=900,488
im=Image.new('RGB',(W*S,H*S),'#0d111a')
g=ImageDraw.Draw(im)
cream='#fff3d9'; ember='#ff7932';peach='#ffc486';silver='#c9c6c2'
def point(x,y):return round(x*S),round(y*S)
def line(x,y,x1,y1,col,width=1):g.line((point(x,y),point(x1,y1)),col,round(width*S))
def poly(pts,col):g.polygon([point(*p)for p in pts],col)
def text(x,y,label,size,col,face='msyhbd.ttc',spacing=0):
 font=ui(face,size)
 for c in label:
  g.text(point(x,y),c,font=font,fill=col,anchor='lm')
  x+=font.getlength(c)/S+spacing
def bolt(x,y,h,brush,sc):
 for k,col in [(1.,'#ff6421'),(.705,'#ffac48'),(.421,'#fff0ba')]:
  pts=[(.168,-.5),(-.184,.051),(-.033,.026),(-.194,.505),(.174,-.087),(.028,-.05)]
  brush.polygon([(int((x+dx*k*h)*sc),int((y+dy*k*h)*sc))for dx,dy in pts],col)
for j in range(H):
 t=(H-j)/H
 line(0,j,W,j,(int(12+7*t),int(15+6*t),int(22+8*t)),1.1)
for j in range(614,0,-1):
 a=1-j/614
 x,y=701,213
 col=(int(12+88*a**2),int(15+17*a),int(22+2*a))
 if j<420:g.ellipse((point(x-j,y-j),point(x+j,y+j)),fill=col)
poly([(0,0),(528,0),(421,488),(0,488)],'#0d111a')
for i in range(13):
 line(542+i*38,0,435+i*38,488,'#47282a',.7)
for j,r in enumerate([108,141,145,161,188,205,249,311]):
 g.arc((point(691-r,229-r),point(691+r,229+r)),10-j*7,314-j*4,'#8c4932' if j==2 else '#6a392d',width=2)
for a in range(0,360,4):
 if 50<a<79 or 260<a<295:continue
 def radial(r):
  return (692+r*math.cos(a*math.pi/180),229+r*math.sin(a*math.pi/180))
 line(*radial(167 if a%20==0 else 175),*radial(182),ember if a%20==0 else '#ad663f',1.6 if a%20==0 else .8)
for x,y,w in [(526,227,110),(496,238,105),(524,250,89),(769,177,100),(784,189,133),(798,201,83)]:
 line(x,y,x+w,y-8,ember,1.65)
bolt(691,229,329,g,S)
for i in range(3):
 a=48+i*13;poly([(a+8,46),(a+16,46),(a+9,67),(a,67)],ember)
text(108,56,'BLAST  /  RESET',17,peach,'arialbd.ttf',3)
text(41,162,'爆裂',87,cream,spacing=5)
text(225,162,'重构',87,ember,spacing=5)
line(48,250,407,250,'#4a4445',.75)
for yy,key,txt in [(292,'V','第一人称'),(334,'G','自由飞行'),(376,'ESC','暂停和设置')]:
 text(49,yy,key,18,peach,'arialbd.ttf',1)
 text(123,yy,txt,18,silver,'msyh.ttc',1)
text(48,444,'正在加载场景',17,cream,spacing=2)
for j,c in enumerate([ember,'#a55027','#673425']):line(185+j*12,447,190+j*12,447,c,5)
text(714,445,'UE 5.9   /   WIN64',12,peach,'arialbd.ttf',1.7)
f=root/'UE/Content/Splash/Splash.bmp';f.parent.mkdir(exist_ok=True,parents=True)
im.resize((W,H),Image.Resampling.LANCZOS).save(f)
icon=Image.new('RGBA',(768,768))
pen=ImageDraw.Draw(icon)
pen.rounded_rectangle((9,9,758,758),radius=163,fill='#11151d',outline='#6d3825',width=16)
bolt(128,128,212,pen,3)
for x,y in [(46,126),(157,114)]:
 for j in range(2):pen.line(((x*3,y*3+j*34),((x+46)*3,y*3-10+j*34)),fill=ember,width=13-j*6)
ico=root/'UE/Build/Windows/Application.ico';ico.parent.mkdir(exist_ok=True,parents=True)
icon.save(ico,format='ICO',sizes=[(v,v)for v in(16,24,32,40,48,64,128,256)])
print('Boot screen and icon ready.')
