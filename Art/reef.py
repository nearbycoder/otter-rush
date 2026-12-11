"""Blender source for the Glasswater Cup. Run via Tools/art.sh."""
import bpy, os, math, random, struct, sys
from math import sin, cos, pi, tau, radians
from mathutils import Vector as V, Euler
from pathlib import Path
from functools import lru_cache
root=Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
random.seed(868)
scene=bpy.context.scene
scene.unit_settings.scale_length=.01
@lru_cache(None)
def rgb(hexcode):
    return tuple(((int(hexcode[i:i+2],16)/255+.055)/1.055)**2.4 for i in (0,2,4))

navy='102451'; white='fff9e6'; gold='ffbc23'; aqua='43fff1'
teams=[('086bf4','39ecff','081b45'),('f83e1b','ff9b24','55142c')]
objects={}
def new(name):
    global verts,faces,paint,gloss,smooth,label
    verts=[]; faces=[]; paint=[]; gloss=[]; smooth=[]; label=name
def pt(point,color,finish):
    verts.append(tuple(point)); paint.append((*rgb(color),1)); gloss.append(finish)
    return len(verts)-1
def face(indices,soft=True):
    faces.append(indices); smooth.append(soft)
def bake_shade(mesh):
    # Short hemisphere rays add soft contact shadows to the sculpted parts.
    from mathutils.bvhtree import BVHTree
    geo=BVHTree.FromPolygons(verts,faces)
    spokes=[]
    for j in range(20):
        t=j*2.39996
        z=(j+.5)/20
        spokes.append(V((cos(t)*math.sqrt(1-z*z),sin(t)*math.sqrt(1-z*z),z)))
    for v in mesh.vertices:
        n=v.normal
        if n.length<.1:continue
        q=n.to_track_quat('Z','Y')
        origin=v.co+n*.42
        occ=0
        for ray in spokes:
            pos,_,_,distance=geo.ray_cast(origin,q@ray,26)
            if pos is not None:occ+=1-distance/26
        strength=max(.25,1-.97*occ/len(spokes))
        paint[v.index]=tuple(f*strength for f in paint[v.index][:3])+(1,)
def finish():
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(verts,[],faces)
    mesh.polygons.foreach_set('use_smooth',smooth)
    mesh.update()
    if label.startswith(('Otter','Goal','Paw','Head','Foot')):bake_shade(mesh)
    c=mesh.color_attributes.new(name='Enamel',type='FLOAT_COLOR',domain='POINT')
    c.data.foreach_set('color',[f for col in paint for f in col])
    surface=mesh.attributes.new('Finish','FLOAT','POINT')
    surface.data.foreach_set('value',gloss)
    mesh.materials.append(enamel)
    ob=bpy.data.objects.new(label,mesh)
    scene.collection.objects.link(ob)
    objects[label]=ob
    return ob

enamel=bpy.data.materials.new('Glazed porcelain')
enamel.use_nodes=True
nodes=enamel.node_tree.nodes
a=nodes.new('ShaderNodeVertexColor'); a.layer_name='Enamel'; a.location=(-430,200)
enamel.node_tree.links.new(a.outputs[0],nodes.get('Principled BSDF').inputs[0])
nodes.get('Principled BSDF').inputs['Roughness'].default_value=.32

def ball(p,s,c,g=0,n=24,m=14,rot=(0,0,0),span=(0,tau),soft=True):
    mat=Euler(tuple(radians(x) for x in rot)).to_matrix()
    center=V(p); rows=[]
    for i in range(m+1):
        lat=pi*(i/m-.5)
        count=n if span==(0,tau) else n+1
        row=[]
        for j in range(count if i not in (0,m) else 1):
            t=span[0]+j/n*(span[1]-span[0])
            pos=(s[0]*cos(t)*cos(lat),s[1]*sin(t)*cos(lat),s[2]*sin(lat))
            row.append(pt(center+mat@V(pos),c,g))
        if len(row)==1:row*=count
        rows.append(row)
    for i in range(m):
        for j in range(n):
            k=(j+1)%count
            quad=[rows[i][j],rows[i][k],rows[i+1][k],rows[i+1][j]]
            face(list(dict.fromkeys(quad)),soft)

def pipe(points,r,c,g=0,n=10,loop=False):
    points=list(map(V,points)); rows=[]
    if isinstance(r,(int,float)):r=[r]*len(points)
    old=None
    for j,p in enumerate(points):
        t=(points[(j+1)%len(points) if loop else min(j+1,len(points)-1)]-points[j-1 if loop else max(j-1,0)]).normalized()
        if old is None: old=t.orthogonal().normalized()
        y=t.cross(old).normalized()
        x=y.cross(t).normalized()
        old=x
        rows.append([pt(p+(x*cos(tau*i/n)+y*sin(tau*i/n))*r[j],c,g) for i in range(n)])
    for j in range(len(points) if loop else len(points)-1):
        a,b=rows[j],rows[(j+1)%len(points)]
        for i in range(n): face([a[i-1],a[i],b[i],b[i-1]])
    if not loop:
        face(rows[0][::-1],False);face(rows[-1],False)

def arc(R,z,lo=0,hi=tau,N=72,offset=(0,0)):
    return [(offset[0]+R*cos(lo+(hi-lo)*i/N),offset[1]+R*sin(lo+(hi-lo)*i/N),z) for i in range(N+1)]
def hoop(x,y,z,rx,ry,r,c,g=1):
    pipe([(x+rx*cos(i*tau/48),y+ry*sin(i*tau/48),z) for i in range(48)],r,c,g,12,True)
def strip(r1,r2,z1,z2,lo,hi,c,g=0,N=40):
    pairs=[]
    for i in range(N+1):
        theta=lo+i/N*(hi-lo)
        pairs.append([pt((r*cos(theta),r*sin(theta),z),c,g) for r,z in ((r1,z1),(r2,z2))])
    for a,b in zip(pairs,pairs[1:]):face([a[0],b[0],b[1],a[1]])
def box(p,s,c,g=0,rot=(0,0,0)):
    mat=Euler(tuple(radians(x) for x in rot)).to_matrix()
    start=len(verts)
    for z in (-1,1):
        for x,y in ((-1,-1),(1,-1),(1,1),(-1,1)):
            pt(V(p)+mat@V((x*s[0],y*s[1],z*s[2])),c,g)
    for q in [(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]:face([start+k for k in q],False)
def star(p,size,color,g=0):
    points=[]
    for i in range(10):
        t=i*pi/5; r=size*(.49 if i%2 else 1)
        points.append(pt((p[0],p[1]+sin(t)*r,p[2]+cos(t)*r),color,g))
    face(points,False)

exec((root/'Art/racers.py').read_text())

new('Lagoon')
prev=None
for i in range(114):
    radius=1+i*31
    ring=[pt((radius*cos(tau*j/256),radius*sin(tau*j/256),0),white,0) for j in range(256)]
    if prev:
        for j in range(256):face([prev[j-1],ring[j-1],ring[j],prev[j]])
    prev=ring
box((0,0,-.16),(2,2,.1),white)
finish()
new('Horizon')
ball((0,0,0),(14500,14500,14500),white,n=80,m=40)
finish()

exec((root/'Art/stands.py').read_text())

# Grandstands use a local radius. Unreal instances each section around the bank.
for k,(team,trim,ink) in enumerate(teams):
    new('Tribune'+str(k))
    lo=-pi/16; hi=-lo
    strip(1688,1688,-90,91,lo,hi,'0e152c')
    strip(1688,1830,90,90,lo,hi,'1d2c44')
    for level in range(9):
        r=1810+level*86; z=128+level*53
        strip(r,r,z-64,z,lo,hi,'101a32')
        strip(r,r+88,z,z,lo,hi,'1a2542')
        pipe(arc(r,z,lo,hi,16),2.1,'192547',0,6)
    # Steel gantry, tier ribbon boards and banks of individually lensed floodlights.
    for z,r,col in [(592,24,'0a1322'),(608,9,team),(621,3,trim)]:
        pipe(arc(2560,z,lo,hi,20),r,col,2 if r<=9 else 7)
    for j in range(4):
        t=lo+(hi-lo)*(j+.5)/4
        x,y=2480*cos(t),2480*sin(t)
        pipe([(x,y,595),(x,y,815)],7,'121a35',7,7)
        box((x,y,785),(12,98,44),'182542',7,(0,0,math.degrees(t)))
        for dx in (-75,-47,-19,19,47,75):
            for dz in (-22,7,31):
                ball((x-17*cos(t)-dx*sin(t),y-17*sin(t)+dx*cos(t),785+dz),(9,10,9),'e1faff',10,6,4)
    for z in (42,344):
        R=1686 if z<100 else 2083
        strip(R,R,z-34,z+32,lo,hi,ink,11,30)
        for zz in (-35,33):pipe(arc(R-2,z+zz,lo,hi,25),2.8,trim,2,6)
        for j in range(6):
            th=lo+(hi-lo)*(j+.5)/6
            x,y=(R-4)*cos(th),(R-4)*sin(th)
            d=1 if k else -1
            pipe([(x,y+d*20,z-17),(x-3,y,z),(x,y+d*20,z+17)],5,trim,2,6)
    finish()
    new('Rail'+str(k))
    for z,r,c in [(5,43,ink),(40,30,team),(65,9,'122345'),(75,3,trim)]:
        pipe(arc(1688,z,lo,hi,22),r,c,1,10)
    for i in range(10):
        t=lo+(hi-lo)*(i+.5)/10
        R=1652
        box((R*cos(t),R*sin(t),25),(6,16,8),trim if i%2 else white,2,(0,0,math.degrees(t)))
    finish()
    new('Goal'+str(k))
    # Deep pocket, back mesh and a double illuminated frame.
    for d in [-1,1]:
        pipe([(0,438*d,0),(166,370*d,0),(166,370*d,253),(0,438*d,346)],13,ink,1)
        for i in range(6):
            zz=25+47*i
            pipe([(7,438*d,zz*1.21),(166,370*d,zz*.92)],2.2,trim,0,6)
        ball((0,438*d,9),(59,59,37),team,1)
        hoop(0,438*d,20,54,54,5,trim)
    for i in range(-8,9):
        y=i*44
        pipe([(167,y,-10),(167,y,253),(0,y*1.17,346)],2.25,trim,0,6)
    for i in range(7):pipe([(166,-373,i*41),(166,373,i*41)],2.4,trim,0,6)
    frame=[(0,-438,-8),(0,-438,265)]
    frame += [(0,-357-81*cos(j*pi/16),265+81*sin(j*pi/16)) for j in range(1,9)]
    frame += [(0,357+81*sin(j*pi/16),265+81*cos(j*pi/16)) for j in range(9)]
    frame.append((0,438,-8))
    pipe(frame,31,ink,1,16)
    pipe([(x-11,y,z) for x,y,z in frame],26,team,1,16)
    pipe([(x-34,y,z) for x,y,z in frame],8,trim,2)
    for d in (-1,1):
        for z in (60,86,242,268):pipe([(-8,438*d,z),(-8,438*d,z+10)],33,white,1,16)
        for y in (190,285,380):
            pipe([(-3,(y+25)*d,359),(-3,y*d,379),(-3,(y+25)*d,399)],8,trim,2)
    ball((0,0,374),(32,97,69),ink,7)
    ball((-22,0,374),(24,80,64),team,1)
    for j in (-1,0,1):
        pipe([(-49,j*29-11,350),(-49,j*29+11,398)],7,white,2,10)
    finish()

# 68 m shell. These profiles are the same circular arcs as the simulation.
R=3400; H=440; S=R-H
def shell_profile():
    for j in range(17):
        u=pi*j/32
        yield S+H*sin(u),H*(1-cos(u))
    for j in range(1,49):
        u=pi*j/96
        yield max(.05,R*cos(u)),H+R*sin(u)
profile=list(shell_profile())
new('Glass')
for j,((r1,z1),(r2,z2)) in enumerate(zip(profile,profile[1:])):
    for k in range(2):
        gap=.2 if j<18 else 0
        strip(r1,r2,z1,z2,k*pi+gap,(k+1)*pi-gap,white,0,N=104)
finish()
new('Canopy')
# Ribs sit just behind the transparent surface. The swimmer travels along the inside.
for j in range(20):
    t=(j+.5)*tau/20
    pts=[((r+12)*cos(t),(r+12)*sin(t),z+8) for r,z in profile[0 if j not in (0,9,10,19) else 19:-5]]
    pipe(pts,9,'679ec2',1,8)
    pipe([(x*.996,y*.996,z-4) for x,y,z in pts],3.8,'b3f9ff',2,7)
for j in (16,27,37,47,57):
    r,z=profile[j]
    pipe(arc(r+8,z+9,N=176)[:-1],7,'80d5fa',1,8,True)
    pipe(arc(r,z,N=176)[:-1],2,'defbff',2,6,True)
for j in range(16):
    t=tau*(j+.5)/16
    for i in range(4):
        a=.16+i*.30
        x,y,z=3400*cos(a)*cos(t),3400*cos(a)*sin(t),440+3400*sin(a)
        ball((x,y,z),(22,22,22),'ffffff',2,8,6)
pipe(arc(580,3800,N=96)[:-1],35,navy,1,12,True)
pipe(arc(580,3770,N=96)[:-1],16,aqua,2,12,True)
finish()
new('Coast')
strip(2190,3100,-28,-35,0,tau,'42374f',0,152)
strip(3100,10800,-36,-90,0,tau,'063361',0,152)
for j in range(120):
    r=random.uniform(3200,7000); t=random.random()*tau
    pipe(arc(r,-11,t,t+random.uniform(.012,.058),5),random.uniform(4,13),'1984b1',0,5)
finish()
new('Atoll')
for i in range(26):
    t=i*tau/26
    x,y=5500*cos(t),5500*sin(t)
    z=random.uniform(430,1600)
    ball((x,y,-215),(880,1080,z+180),'111538',4,10,8,soft=False)
    ball((x,y,z*.64),(670,760,z*.43),'233460',4,10,7,soft=False)
    z=random.uniform(1370,3250)
    for j in range(4):
        ball((x*1.54+random.uniform(-780,780),y*1.54+random.uniform(-780,780),z+random.uniform(-200,200)),(960,850,random.uniform(330,740)),'392c60',4,14,9)
finish()
new('Drop')
ball((0,0,0),(1,1,1.32),'c7ffff',5,9,6)
finish()
new('Wake')
pipe([(-74,0,0),(-40,0,0),(0,0,0),(29,0,0),(54,0,0)],[.2,2,3.2,2.3,.3],'75faff',2,7)
finish()
new('Ripple')
pipe(arc(100,0,N=48)[:-1],1.44,'c4ffff',5,6,True)
finish()
new('Confetti')
box((0,0,0),(4,9,1),gold,2)
finish()
new('Petal')
box((0,0,0),(8,5,1),'fd4179',2)
finish()
new('Foam')
ball((0,0,0),(1,1,1),'f3ffff',5,8,5)
finish()

# Keep every mesh editable, arranged on the Blender stage. Runtime poses use local coordinates.
for key,ob in objects.items():
    if key.startswith(('Otter','Tail','Paw','Foot','Head')):
        idx=int(key[-1])
        ob.location=(-350,(idx-1.5)*315,0)
        if key.startswith('Tail'): ob.location+=V((-93,0,-2))
        if key.startswith('Head'): ob.location+=V((53,0,83))
        if key.startswith('Foot'): ob.location+=V((-77,25,3))
        if key.startswith('Paw'): ob.location+=V((8,48,14))
    elif key.startswith('Goal'):
        ob.location.x=-3200 if key[-1]=='0' else 3200
        ob.scale=(1.36,1.427,1.517)
        if key[-1]=='0':ob.rotation_euler.z=pi
    elif key.startswith(('Tribune','Rail')):
        ob.rotation_euler.z=pi/8*(int(key[-1])+1)
        ob.scale=(2.18,2.18,2.4) if key.startswith('Tribune') else (2.09,2.09,1.6)
    elif key=='Atoll':ob.scale=(1.7,1.7,1.7)
    elif key=='Coast':ob.scale=(2.18,2.18,1)
    elif key.startswith('Fan'):ob.location=(650,52*(int(key[3:])-5.5),20)
    elif key=='Starball':ob.location.z=151;ob.scale=(1.521,)*3
    elif key in ('Horizon','Glass','Drop','Ripple','Confetti','Petal','Foam'):ob.hide_set(True)
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        sp=area.spaces.active
        sp.shading.color_type='VERTEX'
        sp.clip_end=30000
        sp.region_3d.view_distance=1040
        sp.region_3d.view_location=(-250,0,77)
        sp.region_3d.view_rotation=Euler((1.25,0,pi*.55)).to_quaternion()
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Glasswater.blend'),compress=True)
exec((root/'Art/export.py').read_text())
