"""Bake UI text at high pixel density. No font file is distributed with the build."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import os
base=Path(__file__).resolve().parents[1]/'UE/Content/CampusData'
fonts=Path(os.environ.get('WINDIR','C:/Windows'))/'Fonts'
def font(f,s):return ImageFont.truetype(str(fonts/f),size=s)
bold=font('msyhbd.ttc',54);normal=font('msyh.ttc',53);mono=font('consolab.ttf',60)
words='''上帝视角|自由视角|空格|按住空格|Ctrl|G|返回全景|按住冲刺|跳跃|攀爬翻越|飞行|上升|下降|加速|调节速度|放大视野|返回空中|自由飞行|冲刺中|攀爬中|翻越中|Shift  冲刺|空格  跳跃 / 攀爬|V  返回|WASD  飞行|空格  上升|Ctrl  下降|Shift  加速|滚轮调速|G  返回|V|Shift|Home|Tab / Q|按键提示|视角灵敏度|按键指南|当前视角|自动淡出|常显|沙盘视角|第一人称|回到沙盘|切换视角|左键|右键|左拖|右拖|滚轮|切换模式|发射|旋转|平移|缩放|单次核弹|行走|按住奔跑|鼠标|转动视角|发射火箭弹|按住瞄准|切换范围|返回起点|左键发射|H  隐藏|WASD  移动|右键瞄准|V  沙盘|Esc  设置|火箭筒|炮弹|导弹|核弹|全图|范围|Tab|显卡优先|GPU+|自动平衡|GPU 飞屑|CPU 飞屑|电源策略|自动|保持画质|始终节能|电池|已接电|ECO|沙盘设置|显示|画质与物理|操作与声音|性能监测|设置|继续游戏|应用设置|恢复默认|退出游戏|保留设置|还原|确认退出|取消
画质预设|窗口模式|输出分辨率|渲染比例|帧率上限|垂直同步|动态性能调节|阴影精度|抗锯齿|烟火细节|物理碎片|环境光遮蔽|画面锐度|减弱闪光|水平旋转|镜头震动|音效音量
极简|节能|流畅|均衡|高画质|极致|自定义|窗口|无边框|全屏|桌面分辨率|不限|开启|关闭|低|中|高|很高|FXAA|TAA|TAA 高|精简|详细|标准|反向|轻微|正常|重置镜头|复原沙盘|聚焦|隐藏界面
显示设置已更改|退出当前游戏？|秒后恢复原设置|暂停中|已应用|沙盘|图形|物理|连续模式|全图轰炸|第|轮|停止|进度|暂停|恢复|全图循环|轮次|性能|默认|新设置|切换|画质|菜单|开始|设置已保存
FPS|1% LOW|CPU 游戏|CPU 渲染|GPU|帧耗时|物理更新|进程内存|动态碎片|落稳碎片|渲染|输出|帧时间|统计|活动物体|按 B 停止|B  停止|已开始|音量
F3|ESC|B|N|R|F|H|TAB|Q|WASD|HOME|V7|FRAME TIME|CAMPUS|CAMPUS  /  07|爆裂重构|BLAST  /  RESET|LIVE|PAUSED|MS|MB|ms|MB/s|GB|--|×|+|–|‹|›|•|ON|OFF|AUTO|GPU  /  CPU|左拖旋转|右拖平移|滚轮缩放|巨幕特效|炮弹 / 导弹 / 全图|按键速查|移动|镜头归位|全图循环开关|手动特效|范围|确认|退出|保存并继续|操作|帧率|最大值|秒|请确认显示设置|重置|实时监测|闸值|开启监测
'''
notes='''面向墙壁按住空格可攀爬，松开下落。按 G 返回之前的视角。|调整第一人称与自由视角的鼠标转向速度。|自动提示会在进入游戏或切换视角后淡出。|调整第一人称的鼠标转向速度。|切换视角会保留场景。按 Esc 可随时暂停并释放鼠标。|自动模式下断电时降低渲染和物理开销，接电后恢复。|选择一档作为起点，再微调各项参数。|无边框模式始终使用桌面分辨率。|更低的分辨率可减轻显卡负担。|只改变场景渲染精度，文字保持原分辨率。|限制帧率可以降低功耗和风扇噪声。|可减少画面撕裂，可能增加操作延迟。|显卡优先可在有余量时提高采样精度。节能时暂停增强。
低档减少阴影贴图尺寸与远处投影。|时间抗锯齿可减少细线和远景闪烁。|降低烟雾、火星和瞬时光照的开销。|限制同时模拟的碎片，落稳的碎片仍可交互。|增加墙角和物体接触处的阴影层次。|适度锐化可改善低渲染比例下的清晰度。|减弱瞬间亮光和云冠高光，适合连续模式。
使用 F3 快速显示或收起性能监测。|切换鼠标水平拖动方向。|降低或关闭冲击时的镜头抖动。|调整游戏中的所有效果音。|按下应用设置后保存。|窗口变化后，请在 15 秒内确认。|当前沙盘进度不会保存。|正在暂停游戏|鼠标滚轮调节 · 方向键选择 · 回车应用|尚未保存的更改将被放弃。|按 Esc 返回|鼠标滚轮调节  /  方向键选择  /  回车应用|窗口尺寸超出桌面时，系统可能自动缩小。|显示器不支持时，系统会使用相近的分辨率。'''
atlas=Image.new('RGBA',(4096,4096),(255,255,255,0));d=ImageDraw.Draw(atlas)
d.rounded_rectangle((2,2,129,129),radius=30,fill='white')
data=['@box\t2\t2\t128\t128']
x=0;y=134;seen=set()
def add(t,f,key=None):
 global x,y
 key=key or t
 if not key or key in seen:return
 seen.add(key)
 w=round(f.getlength(t))+10;h=76
 if x+w>=4095:x=0;y+=h+5
 assert y+h<4096
 data.append(f'{key}\t{x}\t{y}\t{w}\t{h}')
 d.text((x+w/2,y+h/2-2),t,font=f,fill='white',anchor='mm')
 x+=w+6
for s,f in ((words,bold),(notes,normal)):
 for l in s.splitlines():
  for t in l.split('|'):add(t,f)
for t in '0123456789.-%/×:+ ':add(t,mono,'#'+t)
y+=86
atlas.crop((0,0,4096,y)).save(base/'panel.png',compress_level=7)
(base/'panel.tsv').write_text('\n'.join(data),encoding='utf-8')
print('UI',len(data),'labels, 4096 x',y)
