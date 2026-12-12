"""Optional regeneration of the title matte. Pass Cormorant Garamond Regular as a TTF path."""
from pathlib import Path
Path("assets").mkdir(exist_ok=True)
from PIL import Image, ImageDraw, ImageFont
import numpy as np,sys
from math import cos,sin,pi
im=Image.new('L',(3840,2160))
d=ImageDraw.Draw(im)
def cap(txt,size,y,between):
    font=ImageFont.truetype(sys.argv[1],size)
    w=[font.getlength(c) for c in txt]
    x=(3840-sum(w)-(len(txt)-1)*between)/2
    for a,c in zip(w,txt):
        d.text((x,y),c,fill=249,font=font,anchor='ls',stroke_width=1)
        x+=a+between
cap('STANDING',139,966,86)
cap('OVATION',383,1338,25)
x,y=1920,618
for i in range(96):
    a=i*pi/48
    r=116 if i%4 else 184
    if i%2:r=92
    def pt(s,w=0):return (x+1.42*s*cos(a)+w*sin(a),y+.716*s*sin(a)-w*cos(a))
    d.polygon([pt(74,-2.6),pt(r),pt(74,2.6)],fill=172)
for k in [1,-1]:
    d.line([(x+a,y+k*42*(1-(abs(a)/90)**1.78)) for a in range(-90,91)],fill=225,width=5)
    d.ellipse((x-39,y-39,x+39,y+39),outline=249,width=6)
    d.ellipse((x-19,y-19,x+19,y+19),fill=240)
    d.ellipse((x-12,y-16,x-4,y-8),fill=0)
    d.line((x+k*994,919,x+k*1493,919),fill=160,width=3)
    d.polygon([(x+k*942,919),(x+k*964,909),(x+k*986,919),(x+k*964,929)],fill=242)
im.resize((2560,1440),Image.Resampling.LANCZOS).save('assets/type.png')
