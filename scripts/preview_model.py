"""Assemble a DSL-evaluated Fairlanes model as independent Blender objects."""
import argparse
import json
import math
from pathlib import Path
import sys

import bpy


def xyz(point):
    # Game +Y up, +Z forward -> Blender +Z up, -Y forward.
    x, y, z = point
    return (x, -z, y)


def material_for(part, tinted):
    material = bpy.data.materials.new(part["id"])
    if material.node_tree is None:
        material.use_nodes = True
    nodes = material.node_tree.nodes
    links = material.node_tree.links
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = 0.8
    image = nodes.new("ShaderNodeTexImage")
    image.image = bpy.data.images.load(part["png"], check_existing=True)
    image.image.colorspace_settings.name = "Non-Color"
    image.extension = "EXTEND" if part["texture"] else "REPEAT"
    image.location = (-420, 0)
    uv = nodes.new("ShaderNodeTexCoord")
    uv.location = (-850, 0)
    mapping = nodes.new("ShaderNodeVectorMath")
    mapping.operation = "MULTIPLY_ADD"
    mapping.location = (-630, 0)
    mapping.inputs[1].default_value = (1, -1, 1)
    mapping.inputs[2].default_value = (0, 1, 0)
    links.new(uv.outputs["UV"], mapping.inputs[0])
    links.new(mapping.outputs[0], image.inputs["Vector"])
    multiply = nodes.new("ShaderNodeMixRGB")
    multiply.blend_type = "MULTIPLY"
    multiply.inputs[0].default_value = 1
    multiply.inputs[2].default_value = (*part["tint"], 1) if tinted else (1, 1, 1, 1)
    links.new(image.outputs["Color"], multiply.inputs[1])
    links.new(multiply.outputs[0], bsdf.inputs["Base Color"])
    nodes.active = image
    return material


def primitive(part):
    # Match the runtime's box bottom anchor and oval radius semantics.
    vertices, faces, uvs = [], [], []

    def triangle(a, b, c, ua, ub, uc):
        ab = tuple(b[i] - a[i] for i in range(3))
        ac = tuple(c[i] - a[i] for i in range(3))
        cross = (ab[1]*ac[2]-ab[2]*ac[1], ab[2]*ac[0]-ab[0]*ac[2],
                 ab[0]*ac[1]-ab[1]*ac[0])
        if sum(v*v for v in cross) < 1e-8:
            return
        index = len(vertices)
        vertices.extend(map(xyz, (a, b, c)))
        faces.append((index, index+1, index+2))
        uvs.extend((ua, ub, uc))

    def quad(a, b, c, d, repeat=1):
        triangle(a, b, c, (0, 0), (repeat, 0), (repeat, repeat))
        triangle(a, c, d, (0, 0), (repeat, repeat), (0, repeat))

    sx, sy, sz = part["size"]
    if part["shape"] == "box":
        l, r, b, t, n, f = -sx/2, sx/2, 0, sy, -sz/2, sz/2
        quad((r,b,n),(l,b,n),(l,t,n),(r,t,n))
        quad((l,b,f),(r,b,f),(r,t,f),(l,t,f))
        quad((l,b,n),(l,b,f),(l,t,f),(l,t,n))
        quad((r,b,f),(r,b,n),(r,t,n),(r,t,f))
        quad((l,t,f),(r,t,f),(r,t,n),(l,t,n))
        quad((l,b,n),(r,b,n),(r,b,f),(l,b,f))
    elif part["shape"] == "plane":
        quad((-sx/2,0,sz/2),(sx/2,0,sz/2),(sx/2,0,-sz/2),(-sx/2,0,-sz/2),part["repeat"])
    elif part["shape"] == "oval":
        def point(u, v):
            theta, phi = u*2*math.pi, v*math.pi
            return (sx*math.sin(phi)*math.cos(theta), sy*math.cos(phi),
                    sz*math.sin(phi)*math.sin(theta))
        for j in range(12):
            for i in range(24):
                u, un, v, vn = i/24, (i+1)/24, j/12, (j+1)/12
                a, b, c, d = point(u,v), point(un,v), point(un,vn), point(u,vn)
                triangle(a,b,c,(u,v),(un,v),(un,vn))
                triangle(a,c,d,(u,v),(un,vn),(u,vn))
    else:
        raise ValueError(f"Unknown primitive {part['shape']}")
    mesh = bpy.data.meshes.new(part["id"])
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    uv_layer = mesh.uv_layers.new()
    for loop in mesh.loops:
        uv_layer.data[loop.index].uv = uvs[loop.vertex_index]
    obj = bpy.data.objects.new(part["id"], mesh)
    bpy.context.collection.objects.link(obj)
    return obj


def assemble(manifest):
    bpy.context.preferences.view.show_splash = False
    for obj in list(bpy.context.scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    root = bpy.data.objects.new(manifest["name"], None)
    bpy.context.collection.objects.link(root)
    objects = []
    for part in manifest["parts"]:
        if part["obj"]:
            bpy.ops.object.select_all(action="DESELECT")
            result = bpy.ops.wm.obj_import(filepath=part["obj"], forward_axis="NEGATIVE_Z", up_axis="Y")
            imported = [o for o in bpy.context.selected_objects if o.type == "MESH"]
            if "FINISHED" not in result or len(imported) != 1:
                raise RuntimeError(f"Expected one mesh from {part['obj']}")
            obj = imported[0]
            sx, sy, sz = part["size"]
            obj.scale = (sx, sz, sy)
        else:
            obj = primitive(part)
        obj.name = part["id"]
        obj.parent = root
        obj.location = xyz(part["at"])
        obj["fairlanes_texture"] = part["png"]
        obj["fairlanes_explicit_texture"] = part["explicit"]
        obj.data.materials.clear()
        obj.data.materials.append(material_for(part, manifest["tint"]))
        for polygon in obj.data.polygons:
            polygon.material_index = 0
        objects.append(obj)
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    if objects:
        bpy.context.view_layer.objects.active = objects[0]
    print(f"Fairlanes model loaded: {manifest['name']} ({len(objects)} parts)", flush=True)


def frame():
    for window in bpy.context.window_manager.windows:
        for area in window.screen.areas:
            if area.type == "VIEW_3D":
                area.spaces.active.shading.type = "MATERIAL"
                region = next((r for r in area.regions if r.type == "WINDOW"), None)
                if region:
                    with bpy.context.temp_override(window=window, area=area, region=region):
                        bpy.ops.view3d.view_selected(use_all_regions=False)
    return None


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("manifest", type=Path)
args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
data = json.loads(args.manifest.read_text())
if data["schema"] != 1:
    raise ValueError("Unsupported assembly manifest")
assemble(data)
if not bpy.app.background:
    bpy.app.timers.register(frame, first_interval=0.5)
