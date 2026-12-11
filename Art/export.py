# Also runs against the edited .blend without regenerating the models.
import bpy,struct
from pathlib import Path
root=Path(bpy.data.filepath).resolve().parents[1]
(root/'Saved').mkdir(exist_ok=True)
meshes=sorted([ob for ob in bpy.context.scene.objects if ob.type=='MESH'],key=lambda ob:ob.name)
with (root/'Saved/Reef.bin').open('wb') as out:
    out.write(struct.pack('<i',len(meshes)))
    for ob in meshes:
        mesh=ob.data
        mesh.calc_loop_triangles()
        color=mesh.color_attributes['Enamel'].data
        ids=mesh.attributes['Finish'].data
        unique={}; data=[]; faces=[]
        for tri in mesh.loop_triangles:
            vertices=[]
            for loop in tri.loops:
                vi=mesh.loops[loop].vertex_index
                normal=mesh.corner_normals[loop].vector
                k=(vi,tuple(normal))
                if k not in unique:
                    unique[k]=len(data)
                    data.append((*mesh.vertices[vi].co,*normal,*color[vi].color[:3],ids[vi].value))
                vertices.append(unique[k])
            if len(set(vertices))==3:faces.append(vertices)
        out.write(struct.pack('<48sii',ob.name.encode(),len(data),len(faces)))
        for vertex in data:out.write(struct.pack('<10f',*vertex))
        for tri in faces:out.write(struct.pack('<3i',*tri))
        print(ob.name,len(data),len(faces))
