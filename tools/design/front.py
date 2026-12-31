"""The front: a plate of black glazed stoneware that broke and was put together again with gold (kintsugi), in a frame of dark
bronze. The fracture runs through the name, the display and the big knob.
   python3 front.py OUTDIR PERCENT SAMPLES easy|pro [glow] [look]    glow: only what the lit guides throw; look: with knobs
   python3 front.py OUTDIR PERCENT SAMPLES body | line | tile        the knob, its line of gold in 96 places, the display's ground"""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
from grid import *
import numpy as np, shapely, shapely.ops as so
from shapely.geometry import Polygon, LineString, Point
from shapely import affinity
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); what=sys.argv[4]; glow='glow' in sys.argv; D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../fonts/')
C.reset(4); W,H=15.0,8.2; AMBER=(1.0,.43,.10); Z=.05
rng=np.random.default_rng(11)
# ------------------------------------------------------------------------------- what it is made of
def node(nt,t,**k):
    n=nt.nodes.new(t)
    for a,b in k.items():
        if a[0]=='_': n.inputs[a[1:].replace('_',' ')].default_value=b
        else: setattr(n,a,b)
    return n
def ceramic(name,seed=0.):
    """tenmoku: black iron glaze, deep and glassy, with fine oil spots, a net of hair-thin crackle and a surface that flowed"""
    m=bpy.data.materials.new(name); m.use_nodes=True; nt=m.node_tree; p=nt.nodes['Principled BSDF']; L=nt.links.new
    tc=node(nt,'ShaderNodeTexCoord'); mp=node(nt,'ShaderNodeMapping'); mp.inputs['Location'].default_value=(seed,seed*.7,0); L(tc.outputs['Object'],mp.inputs['Vector']); v=mp.outputs[0]
    cl=node(nt,'ShaderNodeTexNoise',_Scale=.42,_Detail=7.,_Roughness=.60); L(v,cl.inputs['Vector'])
    base=node(nt,'ShaderNodeValToRGB'); e=base.color_ramp.elements; e[0].position=.32; e[0].color=(.0035,.0058,.0070,1); e[1].position=.70; e[1].color=(.0115,.0168,.0185,1); L(cl.outputs['Fac'],base.inputs['Fac'])
    # oil spots: small bronze-silver islands, denser in clouds
    wo=node(nt,'ShaderNodeTexNoise',_Scale=9.,_Detail=3.); L(v,wo.inputs['Vector']); wa=node(nt,'ShaderNodeVectorMath',operation='MULTIPLY_ADD'); L(wo.outputs['Color'],wa.inputs[0]); wa.inputs[1].default_value=(.075,.075,.075); L(v,wa.inputs[2]); vo=node(nt,'ShaderNodeTexVoronoi',_Scale=17.,_Randomness=1.); L(wa.outputs[0],vo.inputs['Vector']); d2=node(nt,'ShaderNodeTexNoise',_Scale=1.1,_Detail=3.); L(v,d2.inputs['Vector'])
    size=node(nt,'ShaderNodeMapRange'); size.inputs[1].default_value=.40; size.inputs[2].default_value=.68; size.inputs[3].default_value=.02; size.inputs[4].default_value=.40; L(d2.outputs['Fac'],size.inputs['Value'])
    pick=node(nt,'ShaderNodeSeparateColor'); L(vo.outputs['Color'],pick.inputs[0]); mu=node(nt,'ShaderNodeMath',operation='MULTIPLY'); L(size.outputs[0],mu.inputs[0]); L(pick.outputs[0],mu.inputs[1])
    df=node(nt,'ShaderNodeMath',operation='SUBTRACT'); L(mu.outputs[0],df.inputs[0]); L(vo.outputs['Distance'],df.inputs[1]); sp=node(nt,'ShaderNodeMapRange'); sp.inputs[1].default_value=-.02; sp.inputs[2].default_value=.17; sp.inputs[4].default_value=.62; L(df.outputs[0],sp.inputs['Value'])
    mix=node(nt,'ShaderNodeMix',data_type='RGBA'); L(sp.outputs[0],mix.inputs['Factor']); L(base.outputs[0],mix.inputs[6]); mix.inputs[7].default_value=(.074,.058,.038,1)
    # crackle in the glaze
    wv=node(nt,'ShaderNodeTexNoise',_Scale=2.2,_Detail=4.); L(v,wv.inputs['Vector']); ad=node(nt,'ShaderNodeVectorMath',operation='MULTIPLY_ADD'); L(wv.outputs['Color'],ad.inputs[0]); ad.inputs[1].default_value=(.18,.18,.18); L(v,ad.inputs[2])
    cr=node(nt,'ShaderNodeTexVoronoi',feature='DISTANCE_TO_EDGE',_Scale=2.3); L(ad.outputs[0],cr.inputs['Vector']); ln=node(nt,'ShaderNodeMapRange'); ln.inputs[1].default_value=.0; ln.inputs[2].default_value=.010; ln.inputs[3].default_value=1; ln.inputs[4].default_value=0; L(cr.outputs['Distance'],ln.inputs['Value'])
    fade=node(nt,'ShaderNodeTexNoise',_Scale=.8,_Detail=2.); L(v,fade.inputs['Vector']); f2=node(nt,'ShaderNodeMapRange'); f2.inputs[1].default_value=.42; f2.inputs[2].default_value=.62; f2.inputs[4].default_value=.75; L(fade.outputs['Fac'],f2.inputs['Value'])
    lm=node(nt,'ShaderNodeMath',operation='MULTIPLY'); L(ln.outputs[0],lm.inputs[0]); L(f2.outputs[0],lm.inputs[1])
    mix2=node(nt,'ShaderNodeMix',data_type='RGBA'); L(lm.outputs[0],mix2.inputs['Factor']); L(mix.outputs[2],mix2.inputs[6]); mix2.inputs[7].default_value=(.052,.060,.060,1); L(mix2.outputs[2],p.inputs['Base Color'])
    # it flowed: long soft waves and pin holes
    fl=node(nt,'ShaderNodeTexNoise',_Scale=.55,_Detail=1.,_Roughness=.3); L(v,fl.inputs['Vector']); b1=node(nt,'ShaderNodeBump',_Strength=.26,_Distance=.06); L(fl.outputs['Fac'],b1.inputs['Height'])
    ph=node(nt,'ShaderNodeTexVoronoi',_Scale=7.); L(v,ph.inputs['Vector']); pm=node(nt,'ShaderNodeMapRange'); pm.inputs[1].default_value=.010; pm.inputs[2].default_value=.026; L(ph.outputs['Distance'],pm.inputs['Value'])
    b2=node(nt,'ShaderNodeBump',_Strength=.35,_Distance=.010); L(pm.outputs[0],b2.inputs['Height']); L(b1.outputs[0],b2.inputs['Normal'])
    gr=node(nt,'ShaderNodeTexNoise',_Scale=60.,_Detail=3.); L(v,gr.inputs['Vector']); b3=node(nt,'ShaderNodeBump',_Strength=.03,_Distance=.004); L(gr.outputs['Fac'],b3.inputs['Height']); L(b2.outputs[0],b3.inputs['Normal']); L(b3.outputs[0],p.inputs['Normal']); L(b2.outputs[0],p.inputs['Coat Normal'])
    r=node(nt,'ShaderNodeMapRange'); r.inputs[1].default_value=.3; r.inputs[2].default_value=.72; r.inputs[3].default_value=.22; r.inputs[4].default_value=.36; L(cl.outputs['Fac'],r.inputs['Value']); L(r.outputs[0],p.inputs['Roughness'])
    p.inputs['Coat Weight'].default_value=.9; rc=node(nt,'ShaderNodeMapRange'); rc.inputs[1].default_value=.35; rc.inputs[2].default_value=.70; rc.inputs[3].default_value=.04; rc.inputs[4].default_value=.12; L(d2.outputs['Fac'],rc.inputs['Value']); L(rc.outputs[0],p.inputs['Coat Roughness']); return m
def goldm(name,rough=.20):
    m=mat(name,(1.0,.56,.17),rough,1,.10,26,rvar=.08); return m
def brushed(name,col,rough,sx=.35,sy=60,b=.16,rv=.10):
    m=mat(name,col,rough,1,rvar=0,aniso=.5); nt=m.node_tree; p=nt.nodes['Principled BSDF']; L=nt.links.new; tc=node(nt,'ShaderNodeTexCoord'); mp=node(nt,'ShaderNodeMapping'); mp.inputs['Scale'].default_value=(sx,sy,1); L(tc.outputs['Object'],mp.inputs['Vector'])
    n=node(nt,'ShaderNodeTexNoise',_Scale=3.,_Detail=8.); L(mp.outputs[0],n.inputs['Vector']); bp=node(nt,'ShaderNodeBump',_Strength=b,_Distance=.004); L(n.outputs['Fac'],bp.inputs['Height']); L(bp.outputs[0],p.inputs['Normal'])
    c=node(nt,'ShaderNodeTexNoise',_Scale=.55,_Detail=6.,_Roughness=.62); L(tc.outputs['Object'],c.inputs['Vector']); r=node(nt,'ShaderNodeMapRange'); r.inputs[1].default_value=.30; r.inputs[2].default_value=.72; r.inputs[3].default_value=rough-rv; r.inputs[4].default_value=rough+rv; L(c.outputs['Fac'],r.inputs['Value']); L(r.outputs[0],p.inputs['Roughness']); return m
frame=brushed('frame',(.105,.092,.076),.30); edge=mat('edge',(.34,.29,.23),.17,1,.02,60,rvar=.05); dark=mat('dark',(.005,.006,.006),.55,.3,.05,90); clay=mat('clay',(.050,.030,.020),.85,0,.4,30)
gold=goldm('gold'); goldS=goldm('goldS',.26); steel=mat('steel',(.50,.47,.42),.20,1,.03,50,rvar=.05); track=turned('track',(.040,.040,.038),.38,.6,60); well=turned('well',(.046,.046,.044),.42,.5,80); glyph=mat('glyph',(.004,.005,.005),.7)
ink=mat('ink',(.46,.45,.41),.55,.1,rvar=0); letter=mat('letter',(.66,.64,.60),.30,1,rvar=0)
pane=mat('pane',(.0006,.0008,.0008),.9,0,rvar=0); pane.node_tree.nodes['Principled BSDF'].inputs['Specular IOR Level'].default_value=0
guide=mat('guide',(.060,.032,.012),.14,0,rvar=0,coat=1,emit=AMBER if glow else None,es=3.0)
fonts={}
def text(t,x,y,z,size,font,m,al='LEFT',sp=1.0,ext=0,bev=0):
    f=fonts.setdefault(font,bpy.data.fonts.load(os.path.abspath(D+font+'.ttf'))); c=bpy.data.curves.new('t','FONT'); c.body=t; c.font=f; c.size=size; c.align_x=al; c.align_y='BOTTOM_BASELINE'; c.space_character=sp; c.extrude=ext; c.bevel_depth=bev; c.bevel_resolution=3
    o=bpy.data.objects.new('t',c); C.sc.collection.objects.link(o); o.location=(x,y,z); c.materials.append(m); bpy.context.view_layer.update(); return o
# ------------------------------------------------------------------------------- shapes
def cutrect(x0,y0,x1,y1,c,tl=0,tr=0,bl=0,br=0): return [(x0+(bl or c),y0),(x1-(br or c),y0),(x1,y0+(br or c)),(x1,y1-(tr or c)),(x1-(tr or c),y1),(x0+(tl or c),y1),(x0,y1-(tl or c)),(x0,y0+(bl or c))]
def circ(x,y,r,n=160): return [(x+r*math.cos(2*math.pi*i/n),y+r*math.sin(2*math.pi*i/n)) for i in range(n)]
def caps(x0,x1,y,h,n=20): r=h/2; return [(x1-r+r*math.cos(a),y+r*math.sin(a)) for a in np.linspace(-math.pi/2,math.pi/2,n)]+[(x0+r+r*math.cos(a),y+r*math.sin(a)) for a in np.linspace(math.pi/2,3*math.pi/2,n)]
def slab(outer,holes,z0,z1,m,r=.03,seg=5):
    cu=bpy.data.curves.new('s','CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'
    for ps in [outer]+holes:
        sp=cu.splines.new('POLY'); sp.points.add(len(ps)-1); sp.use_cyclic_u=True
        for p,q in zip(sp.points,ps): p.co=(q[0],q[1],0,1)
    cu.extrude=(z1-z0)/2-r; cu.bevel_depth=r; cu.bevel_resolution=seg; cu.offset=-r
    o=bpy.data.objects.new('slab',cu); C.sc.collection.objects.link(o); o.location.z=(z0+z1)/2; cu.materials.append(m); return o
def jag(ps,rough=.055,least=.05,seed=0):
    """a fracture: broken lines within broken lines"""
    r=np.random.default_rng(seed); ps=[np.array(p,float) for p in ps]
    while True:
        q=[ps[0]]; more=False
        for a,b in zip(ps,ps[1:]):
            d=b-a; l=np.hypot(*d)
            if l>least*2: more=True; n=np.array((-d[1],d[0]))/l; q.append(a+d*r.uniform(.38,.62)+n*r.normal(0,rough)*l**.9)
            q.append(b)
        ps=q
        if not more: return [tuple(p) for p in ps]
def ribbon(ps,w,z,m,seed,fade=(0,0)):
    """gold laid into a fracture with a brush: never the same width, a little higher in its middle, thick where it stopped"""
    r=np.random.default_rng(seed); ln=LineString(ps); L=ln.length; n=max(8,int(L/.014)); s=np.linspace(0,L,n)
    def nz(f,a): k=np.arange(int(L*f)+4); v=r.normal(0,1,len(k)); return a*np.interp(s*f,k,v)
    pt=np.array([ln.interpolate(q).coords[0] for q in s]); k=np.ones(3)/3
    for i in range(2): pt[1:-1]=(pt[:-2]+pt[1:-1]*2+pt[2:])/4
    t=np.gradient(pt,axis=0); t/=np.hypot(*t.T)[:,None]+1e-9; nn=np.stack((-t[:,1],t[:,0]),1)
    a=np.clip(w*(1+nz(1.2,.28)+nz(5,.20)+nz(16,.10)),w*.35,w*2.0); b=np.clip(w*(1+nz(1.2,.28)+nz(5,.20)+nz(16,.10)),w*.35,w*2.0)
    e=np.ones(n)
    if fade[0]: e*=np.clip(s/fade[0],.02,1)**.6
    if fade[1]: e*=np.clip((L-s)/fade[1],.02,1)**.6
    a*=e; b*=e; u=np.linspace(-1,1,11); h=(1-np.abs(u)**2.4)**.75; hh=(.020+.010*nz(3,.5)+.006*nz(12,.6)).clip(.010,.034)*(.4+.6*e)
    V=[];F=[]
    for i in range(n):
        for j,q in enumerate(u): o=q*(b[i] if q>0 else a[i]); V.append((*(pt[i]+nn[i]*o),z+h[j]*hh[i]-(.03 if abs(q)==1 else 0)))
    for i in range(n-1):
        for j in range(10): p=i*11+j; F.append((p,p+1,p+12,p+11))
    me=bpy.data.meshes.new('gold'); me.from_pydata(V,[],F); me.update(); o=link(me,'gold',m,smooth=True); return o
def seg(cx,cy,a,r0,r1,w,z,m): r=(r0+r1)/2; box(cx+r*math.sin(a),cy+r*math.cos(a),z,w,r1-r0,.05,m,.012,(0,0,-a))
def screw(x,y,a):
    link(lathe([(.150,-.10),(.150,.0),(.142,.012),(.118,.012),(.112,-.02)],edge,48),'s',None,(x,y,.075)); link(lathe([(.108,-.06),(.108,.015),(.095,.030),(.004,.034)],steel,48),'s',None,(x,y,.05)); box(x,y,.084,.165,.024,.014,glyph,0,(0,0,a))
SW=math.radians(135)
def panel(pro):
    ks=wells(pro); x0,y0,x1,y1=WIN
    slab(cutrect(-7.6,-4.2,7.6,4.2,.02),[],-.60,-.42,dark,.01)
    slab(cutrect(-7.47,-4.07,7.47,4.07,.14,tr=.40,bl=.40),[cutrect(-7.25,-3.85,7.25,3.85,.13,tr=.39,bl=.39)],-.35,.15,frame,.045)
    outer=Polygon(cutrect(-7.31,-3.91,7.31,3.91,.16,tr=.42,bl=.42)); winp=cutrect(x0-.07,y0-.07,x1+.07,y1+.07,.10,tl=.14,tr=.36,bl=.36,br=.14)
    holes=[circ(x,y,ring(r)+.065) for x,y,r in ks]+[winp]+[caps(a-.01,a+w+.01,PY,PH+.02) for a,w in PILLS]+[caps(a-.01,b+.01,HY,.42) for a,b in HEAD]+[circ(x,y,.195,64) for x,y in DOTS]
    holes=[Polygon(h) for h in holes]; hu=so.unary_union(holes)
    way=dict(CRACKS) if pro else dict(CRACKS,H=[(-7.45,-1.62),(-7.02,-1.30),(-6.55,-1.21),(-5.70,-1.165),(-5.10,-1.12),(-4.97,-.80),(-5.02,-.50),(-4.80,-.10)])   # the four knobs are bigger: past them, not over them
    cr={k:jag(v,seed=i*7+3) for i,(k,v) in enumerate(way.items())}
    net=so.unary_union([outer.exterior]+[h.exterior for h in holes]+[LineString(c) for c in cr.values()])
    shards=[p for p in so.polygonize(net) if not hu.contains(p.representative_point()) and outer.contains(p.representative_point())]
    print('shards',len(shards),[round(p.area,2) for p in shards])
    for i,p in enumerate(sorted(shards,key=lambda p:-p.area)):
        q=p.buffer(-.007,join_style=2); q=max(q.geoms,key=lambda g:g.area) if q.geom_type!='Polygon' else q
        if q.area<.02: continue
        q=q.simplify(.002); cx,cy=p.representative_point().coords[0]; o=slab([(a-cx,b-cy) for a,b in q.exterior.coords[:-1]],[[(a-cx,b-cy) for a,b in h.coords[:-1]] for h in q.interiors],-.30,Z,ceramic(f'glaze{i}',i*3.7),.011,3)
        o.location.x=cx; o.location.y=cy; k=.0035 if i else .0012; o.rotation_euler=(rng.uniform(-k,k),rng.uniform(-k,k),0)
    slab(cutrect(-7.3,-3.9,7.3,3.9,.2,tr=.42,bl=.42),[list(h.exterior.coords)[:-1] for h in ([g for g in hu.geoms] if hu.geom_type!='Polygon' else [hu])],-.31,-.05,goldS,.004)
    for i,(k,c) in enumerate(cr.items()):
        ln=LineString(c).intersection(outer).difference(hu)
        for g in (ln.geoms if ln.geom_type!='LineString' else [ln]):
            if g.length>.06: ribbon(list(g.coords),{'A':.030,'B':.026,'C':.030,'D':.027,'E':.032,'H':.022}[k],Z-.004,gold,i*13+5)
    # small ones that never went all the way: only a hair of gold, running out
    for i,ps in enumerate(([(-4.95,3.72),(-4.55,3.66),(-4.05,3.72)],[(2.92,-.95),(2.45,-1.12),(1.92,-1.22)] if pro else None,[(-.96,-1.85),(-.55,-1.55),(-.05,-1.33)] if not pro else [(-1.22,-1.42),(-.75,-1.25),(-.10,-1.20)],[(6.86,-.02),(6.80,-.55),(6.95,-1.05)],[(-7.02,-1.30),(-6.98,-1.75),(-7.10,-2.30)])):
        if ps: ribbon(jag(ps,.06,.05,i+90),.011,Z-.010,gold,i+70,(0,LineString(ps).length*.7))
    for x,y,a in ((-6.93,3.53,.5),(6.93,3.27,1.9),(-6.93,-3.27,2.7),(6.93,-3.53,.9)): screw(x,y,a)
    # the display's rim: two steps of dark bronze, a thin bright lip, the black pane
    a=dict(tl=.12,tr=.34,bl=.34,br=.12); g=lambda e: cutrect(x0-e,y0-e,x1+e,y1+e,.10,**{k:v+e*.41 for k,v in a.items()})
    slab(g(.085),[g(.018)],-.20,.115,frame,.022); slab(g(.022),[g(-.022)],-.22,.080,edge,.010); slab(g(-.018),[g(-.060)],-.24,.030,dark,.008); slab(g(-.02),[],-.34,-.10,pane,.004)
    for p0,p1 in PILLS: slab(caps(p0-.022,p0+p1+.022,PY,PH+.045,24),[caps(p0+.020,p0+p1-.020,PY,PH-.040,24)],-.10,.070,edge,.012); slab(caps(p0,p0+p1,PY,PH,24),[],-.16,-.045,pane,.01)
    for p0,p1 in HEAD: slab(caps(p0-.022,p1+.022,HY,.445,24),[caps(p0+.020,p1-.020,HY,.360,24)],-.10,.070,edge,.012); slab(caps(p0,p1,HY,.40,24),[],-.16,-.045,pane,.01)
    for x,y in DOTS: slab(circ(x,y,.2075,64),[circ(x,y,.1675,64)],-.10,.070,edge,.012); slab(circ(x,y,.185,64),[],-.16,-.045,pane,.01)
    # the name: raised, and broken where the plate is
    size=.560; x=-6.56
    for i,ch in enumerate('STIMMBRUCH'):
        o=text(ch,x,HY,.080,size,'ChakraPetch-Bold',letter,ext=.028,bev=.009); bb=o.bound_box; y_0=min(v[1] for v in bb); y_1=max(v[1] for v in bb); o.location.y=HY-(y_0+y_1)/2-(.030 if i>4 else -.006); o.rotation_euler[2]=-.012 if i>4 else .004; x+=o.dimensions.x+(.080 if i!=4 else .185)
    text('VOICE TUNER',x+.17,HY-.195,Z+.0045,.235,'ChakraPetch-SemiBold',ink,sp=1.06,ext=.0015)
    for x,y,r in ks:
        r0,r1=r*1.27,ring(r); link(lathe([(r1+.072,-.12),(r1+.072,.055),(r1+.060,.070),(r1+.044,.070),(r1+.034,.040),(r1+.030,-.055)],edge,200),'w',None,(x,y,0)); link(lathe([(r1+.034,-.058),(r0-.016,-.058),(r0-.030,-.022),(r*1.04,-.024),(.004,-.030)],well,200),'w',None,(x,y,0))
        n=25 if r<1 else 41
        for i in range(n): seg(x,y,-SW+2*SW*i/(n-1),r0+.006,r1-.006,2*SW*(r0+r1)*.5/n*.66,-.030,guide)
def knob(R=.74,line=True,body=True):
    """a potter's knob: a cap of the same black glaze, held by a fluted ring of dark bronze, one line of gold laid in"""
    e=bpy.data.objects.new('k',None); C.sc.collection.objects.link(e); grip=mat('grip',(.17,.145,.115),.28,1,.05,60,rvar=.05); cap=ceramic('cap',9.1); sc_=cap.node_tree
    if not body: o=laid(R); o.parent=e; return e
    fl=lambda t,h:(.013*(.5+.5*math.cos(2*math.pi*t*72)) if .10<h<.40 else 0)
    link(lathe([(R*1.0,.0),(R*1.0,.05),(R*.985,.07),(R*.965,.075)],edge,160),'k',None,par=e); link(lathe([(R*.955,.05),(R*.965,.12),(R*.965,.36),(R*.95,.405),(R*.92,.425)],grip,576,flute=fl),'k',None,par=e)
    link(lathe([(R*.925,.40),(R*.905,.436),(R*.880,.446),(R*.858,.440),(R*.850,.410)],edge,200),'k',None,par=e)
    link(lathe([(R*.852,.395),(R*.845,.418),(R*.815,.436),(R*.60,.452),(R*.30,.460),(.004,.462)],cap,200),'k',None,par=e)
    if line: laid(R).parent=e
    return e
def laid(R): return ribbon([(0,R*.815),(R*.012,R*.56),(-R*.010,R*.20)],.024*R/.74,.436,gold,3,(0,.10))
def lights():
    world((.030,.036,.040),.20); w,h=750,410; yy,xx=np.mgrid[0:h,0:w].astype(float); im=np.zeros((h,w,3))+np.array((.0040,.0050,.0056))
    def soft(cx,cy,rx,ry,rot,c,k,p=2):
        u=((xx-cx)*math.cos(rot)+(yy-cy)*math.sin(rot))/rx; v=(-(xx-cx)*math.sin(rot)+(yy-cy)*math.cos(rot))/ry; im[:]+=np.exp(-(np.abs(u)**p+np.abs(v)**p))[...,None]*np.array(c)*k
    soft(120,60,290,105,-.35,(.72,.92,1),.046); soft(470,110,300,34,-.42,(.74,.92,1),.020); soft(640,350,200,90,.3,(1,.60,.30),.050); soft(330,390,420,50,0,(1,.80,.55),.008); soft(20,300,60,200,0,(.8,.95,1),.030)
    win=np.zeros((h,w)); 
    for a,b in ((95,150),(158,213)):
        for c,d in ((40,120),(128,215)): win[c:d,a:b]=1
    import cv2; M=cv2.getRotationMatrix2D((150,130),-14,1.0); win=cv2.GaussianBlur(cv2.warpAffine(win,M,(w,h)),(0,0),5); im+=win[...,None]*np.array((.70,.90,1))*.050
    bi=bpy.data.images.new('sky',w,h,float_buffer=True,alpha=False); px=np.ones((h,w,4),np.float32); px[...,:3]=im[::-1]; bi.pixels.foreach_set(px.ravel()); bi.pack()
    m=bpy.data.materials.new('sky'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); ti=nt.nodes.new('ShaderNodeTexImage'); ti.image=bi; ti.extension='EXTEND'; e=nt.nodes.new('ShaderNodeEmission'); e.inputs[1].default_value=15; o_=nt.nodes.new('ShaderNodeOutputMaterial'); tc=nt.nodes.new('ShaderNodeTexCoord'); nt.links.new(tc.outputs['UV'],ti.inputs[0]); nt.links.new(ti.outputs[0],e.inputs[0]); nt.links.new(e.outputs[0],o_.inputs[0])
    X,Y=W*.95,H*1.0; me=bpy.data.meshes.new('sky'); me.from_pydata([(-X,-Y,0),(X,-Y,0),(X,Y,0),(-X,Y,0)],[],[(0,1,2,3)]); uv=me.uv_layers.new(); [setattr(uv.data[i],'uv',c) for i,c in enumerate(((0,0),(1,0),(1,1),(0,1)))]; sk=link(me,'sky',m,(0,0,22)); sk.visible_diffuse=False; sk.visible_shadow=False; sk.visible_camera=False
    area((-7,8,8),(-2,0,0),4,2.2,430,(.84,.95,1)); area((-13,1,4.5),(-3,0,0),2,7,240,(.78,.94,1)); area((9,-6,5),(3,-1,0),2.5,3,190,(1,.70,.40)); area((0,12,6),(0,0,0),13,1.3,240,(.84,.96,1)); area((0,-12,5),(0,0,0),12,1,80,(1,.92,.82)); area((12,5,4),(3,0,0),1.2,6,180,(.78,.9,1))
def camera(x,y,w,h,ppu):
    c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=max(w,h); o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; o.location=(x,y,20); r=C.sc.render; r.resolution_x=round(w*ppu); r.resolution_y=round(h*ppu); r.resolution_percentage=pct
C.sc.view_settings.exposure=.35
if what in('easy','pro'):
    panel(what=='pro'); camera(0,0,W,H,160)
    if 'look' in sys.argv:
        for i,(x,y,r) in enumerate(wells(what=='pro')): e=knob(r); e.location=(x,y,-.02); e.rotation_euler[2]=math.radians(135-270*((.31,.5,.62,.8,.5,.4,.7,.62)[i]))
    if glow: world((0,0,0),0); C.sc.view_settings.look='None'; C.sc.view_settings.view_transform='Standard'; C.sc.view_settings.exposure=0; C.sc.render.image_settings.file_format='OPEN_EXR'; C.sc.render.image_settings.color_depth='16'
    else: lights()
    b=[a for a in sys.argv if a.startswith('crop=')]
    if b: v=list(map(float,b[0][5:].split(','))); r=C.sc.render; r.use_border=r.use_crop_to_border=True; r.border_min_x,r.border_min_y,r.border_max_x,r.border_max_y=(v[0]+7.5)/15,(v[1]+4.1)/8.2,(v[2]+7.5)/15,(v[3]+4.1)/8.2
    go(f"{out}/{what}{'_crop' if b else ''}{'_glow.exr' if glow else '.png'}",spp)
elif what=='body':     # the knob without its line: whatever way it is turned, the light on it stays
    o=box(0,0,-.05,30,30,.1,mat('floor',(.02,.02,.02),.5,rvar=0),0); o.is_shadow_catcher=True; C.sc.render.film_transparent=True; C.sc.render.image_settings.color_mode='RGBA'
    knob(BIG[2],False); lights(); w=2.2/.74*BIG[2]; camera(0,0,w,w,900/w); go(f'{out}/body.png',spp)
elif what=='line':     # the line of gold in 96 places, each picture round its own middle
    C.sc.render.film_transparent=True; C.sc.render.image_settings.color_mode='RGBA'; R=BIG[2]; e=knob(R,body=False); lights(); w=.76*R; camera(0,0,w,w,168/w)
    for k in range(96):
        a=math.radians(135-270*k/95); e.rotation_euler[2]=a; c=C.sc.camera; c.location=(-.508*R*math.sin(a),.508*R*math.cos(a),20); go(f'{out}/line{k:02d}.png',spp)
elif what=='tile':     # the display's ground: the same glaze under glass
    x0,y0,x1,y1=WIN; slab([(-9,-5),(9,-5),(9,5),(-9,5)],[],-.3,.05,ceramic('tile',31.),.01); lights(); w,h=x1-x0-.10,y1-y0-.10; camera((x0+x1)/2,(y0+y1)/2,w,h,160); go(f'{out}/tile.png',spp)
