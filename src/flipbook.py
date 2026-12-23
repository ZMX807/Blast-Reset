"""Convert the raw output of the C++ volume baker to a UE source texture."""
from pathlib import Path
from PIL import Image
p=Path('work/roll.rgba')
t=Image.frombytes('RGBA',(2048,2048),p.read_bytes())
t.save('UE/Scripts/Roll.png',compress_level=7)
print('Saved texture')
