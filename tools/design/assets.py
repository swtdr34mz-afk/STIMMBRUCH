"""Turns the renders into the plugin's pictures.   python3 assets.py RENDERDIR ../../res
Light is stored as the root of what it is, so the plugin only has to square it (ui/FxEditor.cpp)."""
import sys, os, random, math; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFilter
from grid import *
src,out=sys.argv[1:3]; PW,PH=2400,1312; k=PW/15; rng=np.random.default_rng(7); X=lambda x:(x+7.5)*k; Y=lambda y:(4.1-y)*k
def jpg(a,n,q=92): Image.fromarray((np.clip(a,0,1)*255+rng.random(a.shape)*.999).clip(0,255).astype('uint8')).save(f'{out}/{n}.jpg',quality=q,subsampling=0)
def exr(n,size):
    import bpy; i=bpy.data.images.load(f'{src}/{n}.exr'); w,h=i.size; a=np.empty(w*h*4,np.float32); i.pixels.foreach_get(a); a=np.nan_to_num(a.reshape(h,w,4)[::-1,:,:3]).clip(0,60)
    return (cv2.resize(a,size,interpolation=cv2.INTER_AREA if w>size[0] else cv2.INTER_CUBIC).clip(0) if (w,h)!=size else a).astype(np.float64)
def root(L,knee=.55): t=np.where(L>knee,knee+(1-knee)*(1-1/(1+(L-knee).clip(0)/(1-knee))),L); return np.sqrt(t.clip(0,1))
# ---- the plate: rendered, then lived with - dust and hair-thin scratches, only between the parts
for name in('easy','pro'):
    if not os.path.exists(f'{src}/{name}.png'): continue
    im=Image.open(f'{src}/{name}.png').convert('RGB').resize((PW,PH),Image.LANCZOS); random.seed(12)
    if os.path.exists(f'{src}/name.png'):       # the lettering from a finer picture; its edge runs out softly
        nm=Image.open(f'{src}/name.png').convert('RGB'); x0,y0,x1,y1=NAME; bw,bh=round((x1-x0)*k),round((y1-y0)*k); nm=nm.resize((bw,bh),Image.LANCZOS); m_=Image.new('L',(bw,bh),0); ImageDraw.Draw(m_).rectangle((10,10,bw-11,bh-11),fill=255); im.paste(nm,(round(X(x0)),round(Y(y1))),m_.filter(ImageFilter.GaussianBlur(4)))
    free=Image.new('L',(PW,PH),0); d=ImageDraw.Draw(free); d.rectangle((X(-7.1),Y(3.7),X(7.1),Y(-3.7)),fill=255)
    for x,y,r in wells(name=='pro'): q=ring(r)+.14; d.ellipse((X(x-q),Y(y+q),X(x+q),Y(y-q)),fill=0); d.rectangle((X(x)-.95*k,Y(y-.6),X(x)+.95*k,Y(y-1.3)),fill=0)
    d.rectangle((X(WIN[0]-.16),Y(WIN[3]+.16),X(WIN[2]+.16),Y(PY-.30)),fill=0); d.rectangle((X(-7),Y(3.62),X(-1.0),Y(2.98)),fill=0); d.rectangle((X(1.6),Y(3.62),X(6.8),Y(2.98)),fill=0); d.rectangle((X(4.7),Y(-3.15),PW,PH),fill=0); d.rectangle((X(3.9),Y(-.55),X(6.1),Y(-1.1)),fill=0)
    wear=Image.new('L',(PW,PH),0); d=ImageDraw.Draw(wear)
    for i in range(420): x,y=random.uniform(.03,.97)*PW,random.uniform(.05,.95)*PH; r=random.choice((.5,.5,.6,.8,1.1)); d.ellipse((x-r,y-r,x+r,y+r),fill=random.randint(40,130))
    for i in range(18): x,y=random.uniform(.05,.93)*PW,random.uniform(.08,.95)*PH; l,q=random.uniform(18,80),random.uniform(-.5,.5); d.line((x,y,x+l,y+q*l*.5),fill=random.randint(20,50),width=1)
    for i in range(16):      # a few hairs of dust, curled
        x,y,a=random.uniform(.05,.93)*PW,random.uniform(.08,.95)*PH,random.uniform(0,6.3); ps=[(x,y)]
        for j in range(random.randint(5,11)): a+=random.uniform(-.55,.55); x+=2.6*math.cos(a); y+=2.6*math.sin(a); ps.append((x,y))
        d.line(ps,fill=random.randint(35,75),width=1)
    m=np.asarray(wear.filter(ImageFilter.GaussianBlur(.55))).astype(float)/255*np.asarray(free.filter(ImageFilter.GaussianBlur(3))).astype(float)/255
    a=np.asarray(im).astype(float)/255; a=a+m[...,None]*np.array((.62,.66,.66))*.55*(1-a); jpg(a,f'panel_{name}',93)
for name in('easy','pro'):
    if os.path.exists(f'{src}/{name}_glow.exr'): jpg(root(exr(f'{name}_glow',(PW,PH))*np.array((.50,.40,.34))),f'light_{name}',90)
if os.path.exists(f'{src}/body.png'): Image.open(f'{src}/body.png').convert('RGBA').save(f'{out}/knob.png')
if os.path.exists(f'{src}/line95.png'):
    sh=Image.new('RGBA',(168*12,168*8),(0,0,0,0))
    for i in range(96): sh.paste(Image.open(f'{src}/line{i:02d}.png').convert('RGBA').resize((168,168)),(i%12*168,i//12*168))
    sh.save(f'{out}/lines.png')
if os.path.exists(f'{src}/tile.png'): Image.open(f'{src}/tile.png').convert('RGB').save(f'{out}/tile.jpg',quality=93,subsampling=0)
