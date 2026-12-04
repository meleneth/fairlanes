"""Preview a Fairlanes source OBJ with its PNG, using renderer UV orientation."""
import argparse
from pathlib import Path
import sys

import bpy


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mesh", type=Path)
    parser.add_argument("texture", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else [])
    mesh, texture = args.mesh.resolve(), args.texture.resolve()
    for path in (mesh, texture):
        if not path.is_file():
            parser.error(f"File not found: {path}")

    bpy.context.preferences.view.show_splash = False
    print(f"Fairlanes preview: {mesh} + {texture}", flush=True)
    for obj in list(bpy.context.scene.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    result = bpy.ops.wm.obj_import(filepath=str(mesh), forward_axis="NEGATIVE_Z", up_axis="Y")
    if "FINISHED" not in result:
        raise RuntimeError(f"OBJ import failed: {result}")
    objects = [obj for obj in bpy.context.selected_objects if obj.type == "MESH"]
    if not objects:
        raise RuntimeError("OBJ contains no mesh objects")

    material = bpy.data.materials.new(texture.stem)
    if material.node_tree is None:
        material.use_nodes = True
    nodes = material.node_tree.nodes
    links = material.node_tree.links
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = 0.8
    image = nodes.new("ShaderNodeTexImage")
    image.image = bpy.data.images.load(str(texture), check_existing=True)
    image.location = (-400, 0)
    image.extension = "EXTEND"
    uv = nodes.new("ShaderNodeTexCoord")
    uv.location = (-850, 0)
    # The game samples top-down PNG coordinates; Blender samples bottom-up.
    mapping = nodes.new("ShaderNodeVectorMath")
    mapping.operation = "MULTIPLY_ADD"
    mapping.location = (-620, 0)
    mapping.inputs[1].default_value = (1, -1, 1)
    mapping.inputs[2].default_value = (0, 1, 0)
    links.new(uv.outputs["UV"], mapping.inputs[0])
    links.new(mapping.outputs[0], image.inputs["Vector"])
    links.new(image.outputs["Color"], bsdf.inputs["Base Color"])

    for obj in objects:
        if not obj.data.uv_layers:
            raise RuntimeError(f"{obj.name} has no UV map")
        obj.data.materials.clear()
        obj.data.materials.append(material)
        for polygon in obj.data.polygons:
            polygon.material_index = 0

    print(f"Fairlanes preview loaded: {len(objects)} mesh object(s), {image.image.size[:]} texture", flush=True)
    if not bpy.app.background:
        bpy.app.timers.register(frame_preview, first_interval=0.5)


def frame_preview():
    for window in bpy.context.window_manager.windows:
        for area in window.screen.areas:
            if area.type != "VIEW_3D":
                continue
            area.spaces.active.shading.type = "MATERIAL"
            region = next((r for r in area.regions if r.type == "WINDOW"), None)
            if region:
                with bpy.context.temp_override(window=window, area=area, region=region):
                    bpy.ops.view3d.view_selected(use_all_regions=False)
    return None


main()
