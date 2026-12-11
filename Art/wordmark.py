"""Otter Rush lettering. All contours are editable in the Blender title scene."""
from pathlib import Path
import bpy,math
from mathutils import Matrix
root=Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=5
scene.cycles.use_denoising=False
scene.render.film_transparent=True
scene.render.resolution_x, scene.render.resolution_y=2048,1024
scene.render.image_settings.file_format='PNG'
scene.render.resolution_percentage=100
scene.view_settings.view_transform='Standard'
scene.render.filepath=str(root/'Saved/Wordmark.png')
bpy.ops.object.camera_add(location=(5,-4,600))
scene.camera=bpy.context.object
scene.camera.data.type='ORTHO'
scene.camera.data.ortho_scale=610
scene.camera.data.clip_end=1200

def color(c):
    return tuple((int(c[i:i+2],16)/255)**2.2 for i in (0,2,4))+(1,)
def material(name,stops,gloss=True):
    m=bpy.data.materials.new(name); m.diffuse_color=color(stops[-1][1])
    m.use_nodes=True; tree=m.node_tree; tree.nodes.clear()
    def node(t,x,y):
        n=tree.nodes.new('ShaderNode'+t); n.location=(x,y); return n
    def link(a,b): tree.links.new(a,b)
    tc=node('TexCoord',-970,260); xyz=node('SeparateXYZ',-760,260)
    link(tc.outputs['Generated'],xyz.inputs[0])
    ramp=node('ValToRGB',-520,260); link(xyz.outputs['Y'],ramp.inputs[0])
    e=ramp.color_ramp.elements
    for i,(pos,c) in enumerate(stops):
        p=e[i] if i<2 else e.new(pos)
        p.position=pos; p.color=color(c)
    fac=ramp.outputs[0]
    if gloss:
        norm=node('NewGeometry',-960,-60)
        dot=node('VectorMath',-755,-60); dot.operation='DOT_PRODUCT'
        dot.inputs[1].default_value=(-.34,.90,.24); link(norm.outputs['Normal'],dot.inputs[0])
        sp=node('ValToRGB',-520,-60); link(dot.outputs['Value'],sp.inputs[0])
        sp.color_ramp.elements[0].position=.34
        sp.color_ramp.elements[1].position=.86
        comb=node('MixRGB',-210,110);comb.blend_type='ADD';comb.inputs[0].default_value=.85
        link(fac,comb.inputs[1]);link(sp.outputs[0],comb.inputs[2]);fac=comb.outputs[0]
    emit=node('Emission',0,120);link(fac,emit.inputs[0])
    link(emit.outputs[0],node('OutputMaterial',230,120).inputs[0])
    return m
ice=material('Ice enamel',[(0,'40cfff'),(.25,'8aeaff'),(.47,'bdefff'),(.49,'f0ffff'),(.94,'ffffff'),(1,'a4f5ff')])
gold=material('Sunburst enamel',[(0,'ff9215'),(.24,'ffc413'),(.47,'ffd916'),(.49,'ffea54'),(.91,'fff677'),(1,'ffda33')])
deep=material('Abyss',[(0,'031142'),(1,'082559')],False)
aqua=material('Surf',[(0,'1262dc'),(.52,'06cdf4'),(1,'84ffff')],False)
orange=material('Copper',[(0,'f2391e'),(1,'ff7315')],False)
edge=material('Rim',[(0,'0377ee'),(.5,'41efff'),(1,'c5faff')],False)
# Paths use a 100 unit cap height. Each quadratic arc is sampled along its length.
O=[[(0,45),(0,61),(0,101,46,101),(93,101,93,59),(93,41),(93,-2,46,-2),(0,-2,0,39)],
   [(34,36),(34,24,46,24),(59,24,59,37),(59,64),(59,76,46,76),(34,76,34,63)]]
T=[[(0,100),(84,100),(84,71),(59,71),(59,0),(25,0),(25,71),(0,71)]]
E=[[(0,100),(76,100),(76,74),(33,74),(33,62),(69,62),(69,39),(33,39),(33,26),(77,26),(77,0),(0,0)]]
R=[[(0,100),(48,100),(88,100,88,68),(88,47,70,39),(92,0),(54,0),(38,32),(33,32),(33,0),(0,0)],
   [(33,55),(44,55),(55,55,55,66),(55,76,44,76),(33,76)]]
U=[[(0,100),(34,100),(34,39),(34,26,46,26),(58,26,58,39),(58,100),(92,100),(92,39),(92,-2,46,-2),(0,-2,0,39)]]
S=[[(80,93),(76,68),(59,75,41,75),(33,75,33,70),(33,66,52,62),(85,55,85,32),(85,-2,41,-2),(17,-2,0,6),(5,32),(21,24,41,24),(51,24,51,30),(51,33,33,37),(1,43,1,67),(1,101,44,101),(66,101,80,93)]]
H=[[(0,100),(34,100),(34,65),(59,65),(59,100),(93,100),(93,0),(59,0),(59,36),(34,36),(34,0),(0,0)]]
def glyph(name,path,x,y,scale,z,depth,mat,rise=0):
    c=bpy.data.curves.new(name,'CURVE'); c.dimensions='2D';c.fill_mode='BOTH'
    for outline in path:
        pts=[]
        for a in outline:
            if len(a)==2: pts.append(a)
            else:
                start=pts[-1]
                for n in range(1,13):
                    u=n/12
                    pts.append(tuple((1-u)**2*start[k]+2*u*(1-u)*a[k]+u*u*a[k+2] for k in (0,1)))
        if pts[0]==pts[-1]:pts.pop()
        spl=c.splines.new('POLY');spl.points.add(len(pts)-1);spl.use_cyclic_u=True
        for p,(a,b) in zip(spl.points,pts):
            p.co=(scale*(a+(b-50)*.185),scale*b,0,1)
    c.bevel_depth=depth;c.bevel_resolution=5;c.materials.append(mat)
    obj=bpy.data.objects.new(name,c);scene.collection.objects.link(obj)
    obj.matrix_world=Matrix.Rotation(.074,4,'Z') @ Matrix.Translation((x,y+rise,z))
for line,row,size,y,face,side in [
        ('OTTER',[(O,-222),(T,-119),(T,-29),(E,61),(R,144)],1.,9,ice,aqua),
        ('RUSH',[(R,-196),(U,-95),(S,3),(H,94)],1.12,-104,gold,orange)]:
    for j,(path,x) in enumerate(row):
        for k,(r,z,up,mat) in enumerate([(14,-53,-9,edge),(12,-37,-9,deep),(11,-22,0,deep),(2.7,-5,-5,side),(2,2,0,face)]):
            glyph(line[j]+' '+mat.name,path,x*size,y,size,z+j*.02+(6 if line=='RUSH' else 0),r,mat,up)
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/Wordmark.blend'))
bpy.ops.render.render(write_still=True)
