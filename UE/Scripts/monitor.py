"""Small visible viewer of the last complete frame from a UE game render."""
from pathlib import Path
from PIL import Image,ImageTk
import tkinter as tk
import time
class Viewer:
 def __init__(self,n):
  self.n=n;self.open=True;self.root=tk.Tk();self.start=time.time()
  r=self.root;r.title('爆裂重构    ·    UE 5.9   /   4K  60p')
  r.configure(bg='#101d27');r.resizable(False,False)
  self.label=tk.Label(r,text='正在准备镜头',font=('Microsoft YaHei UI',13,'bold'),bg='#101d27',fg='#e6f0ee',padx=19,pady=10)
  self.label.pack(anchor='w')
  self.panel=tk.Label(r,padx=0,pady=0,bd=0,bg='#0a1119');self.panel.pack()
  self.rail=tk.Canvas(r,width=960,height=5,bg='#344151',bd=0,highlightthickness=0)
  self.rail.pack();self.gauge=self.rail.create_rectangle(0,0,0,5,fill='#f5bd72',outline='')
  self.info=tk.Label(r,text='从游戏渲染帧取样    ·    关闭此窗口不会停止渲染',font=('Microsoft YaHei UI',11),bg='#101d27',fg='#aecccd',padx=19,pady=10)
  self.info.pack(anchor='w')
  r.protocol('WM_DELETE_WINDOW',self.close);self.last=None;r.update()
 def tick(self,k,l,total,arr):
  if not self.open:return
  self.label['text']=f'爆裂重构     /     镜头  {k:02d}   　   {l:04d}  /  {total:04d} 帧'
  if len(arr)>1:
   item=sorted(arr)[-2]
   if self.last!=item:
    try:
     with Image.open(item) as f:
      f.draft('RGB',(960,540))
      x=f.resize((960,540),Image.Resampling.LANCZOS)
      self.photo=ImageTk.PhotoImage(x)
     self.panel.configure(image=self.photo)
     self.last=item
    except (OSError,ValueError):pass
  self.rail.coords(self.gauge,0,0,960*l/max(total,1),5)
  self.info['text']=f'虚幻引擎 5.9     ·     3840 × 2160      60p      /      当前帧预览      ·      已用时  {int(time.time()-self.start)} 秒'
  self.root.update()
 def close(self):
  if self.open:
   self.open=False;self.root.destroy()
