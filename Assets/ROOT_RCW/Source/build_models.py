# Builds the Cyber Warfare item models in Blender and exports one FBX per model.
# Run: blender --background --factory-startup --python build_models.py [-- rubberducky gps]
# Conventions (as AER): meters, Z up in Blender (exported Y up), origin at the bottom center, collision meshes UCX_,
# LOD0 / LOD1. Material slot names are AER material names; the prefabs assign the AER .emat files.
# Rubber Ducky: same body, plug position and size as the AER flash drive, so the AER port prop offsets fit.
import bpy
import bmesh
import math
import os
import sys
from mathutils import Vector

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")


def clear():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    for c in list(bpy.data.collections):
        bpy.data.collections.remove(c)
    for m in list(bpy.data.meshes):
        bpy.data.meshes.remove(m)


def mat(name, rgb, metal=0.0, rough=0.6, emit=None):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.use_nodes = True
    b = m.node_tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = (*rgb, 1)
    b.inputs["Metallic"].default_value = metal
    b.inputs["Roughness"].default_value = rough
    if emit:
        b.inputs["Emission Color"].default_value = (*emit, 1)
        b.inputs["Emission Strength"].default_value = 2.0
    return m


def materials():
    return {
        "plastic": mat("AER_Plastic_Dark", (0.035, 0.037, 0.04), 0.0, 0.55),
        "olive": mat("AER_Plastic_Olive", (0.12, 0.13, 0.08), 0.0, 0.6),
        "metal": mat("AER_Metal", (0.55, 0.55, 0.57), 1.0, 0.35),
        "rubber": mat("AER_Rubber", (0.02, 0.02, 0.02), 0.0, 0.9),
        "led": mat("AER_LED", (0.1, 0.8, 0.2), 0.0, 0.3, emit=(0.1, 1, 0.2)),
        "logo": mat("RCW_DuckLogo", (1, 1, 1), 0.0, 0.6),
    }


def new_coll(name):
    c = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(c)
    return c


def box(name, size, loc, material, col, bevel=0.0, rot=(0, 0, 0)):
    """Box; bevel rounds every edge (bmesh bevel, 3 segments)."""
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2]))
    if bevel > 0:
        bmesh.ops.bevel(bm, geom=list(bm.edges) + list(bm.verts), offset=bevel, segments=3, profile=0.5,
                        affect='EDGES', clamp_overlap=True)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    ob.location = loc
    ob.rotation_euler = rot
    col.objects.link(ob)
    if material:
        me.materials.append(material)
    return ob


def cyl(name, r, depth, loc, material, col, rot=(0, 0, 0), verts=16):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=verts, radius1=r, radius2=r, depth=depth)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    ob.location = loc
    ob.rotation_euler = rot
    col.objects.link(ob)
    me.materials.append(material)
    return ob


def sphere(name, r, loc, material, col, scale=(1, 1, 1), seg=16, ring=8):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=seg, v_segments=ring, radius=r)
    for v in bm.verts:
        v.co = Vector((v.co.x * scale[0], v.co.y * scale[1], v.co.z * scale[2]))
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    ob.location = loc
    col.objects.link(ob)
    me.materials.append(material)
    return ob


def plane(name, w, h, loc, material, col, rot=(0, 0, 0)):
    """Single quad with UV 0-1 (U along X), facing +Z before rotation."""
    me = bpy.data.meshes.new(name)
    verts = [(-w / 2, -h / 2, 0), (w / 2, -h / 2, 0), (w / 2, h / 2, 0), (-w / 2, h / 2, 0)]
    me.from_pydata(verts, [], [(0, 1, 2, 3)])
    me.uv_layers.new(name="UVMap")
    uv = me.uv_layers.active.data
    for i, c in enumerate([(0, 0), (1, 0), (1, 1), (0, 1)]):
        uv[i].uv = c
    ob = bpy.data.objects.new(name, me)
    ob.location = loc
    ob.rotation_euler = rot
    col.objects.link(ob)
    me.materials.append(material)
    return ob


def join(objs, name, consistent=True):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        bpy.context.view_layer.objects.active = o
        o.select_set(True)
        for m in list(o.modifiers):
            bpy.ops.object.modifier_apply(modifier=m.name)
        o.select_set(False)
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active
    o.name = name
    o.data.name = name
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    if consistent:
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.mesh.normals_make_consistent(inside=False)
        bpy.ops.object.mode_set(mode='OBJECT')
    return o


def uv_box(o):
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.cube_project(cube_size=0.5)
    bpy.ops.object.mode_set(mode='OBJECT')


def collider(name, size, loc, col):
    return box("UCX_" + name, size, loc, None, col)


def add_lods(col, ratio):
    for o in [o for o in col.objects if o.type == 'MESH' and not o.name.startswith("UCX_")]:
        base = o.name
        o.name = base + "_LOD0"
        lod = o.copy()
        lod.data = o.data.copy()
        lod.name = base + "_LOD1"
        col.objects.link(lod)
        bpy.ops.object.select_all(action='DESELECT')
        bpy.context.view_layer.objects.active = lod
        lod.select_set(True)
        mod = lod.modifiers.new("decimate", 'DECIMATE')
        mod.ratio = ratio
        bpy.ops.object.modifier_apply(modifier=mod.name)


def export(col, name, lod_ratio=0.4):
    path = os.path.join(OUT, name)
    os.makedirs(path, exist_ok=True)
    add_lods(col, lod_ratio)
    bpy.ops.object.select_all(action='DESELECT')
    for o in col.objects:
        o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(path, name + ".fbx"), use_selection=True, apply_unit_scale=True,
                             axis_forward='-Z', axis_up='Y', mesh_smooth_type='FACE', add_leaf_bones=False,
                             bake_anim=False, object_types={'MESH'})


def rubberducky(M):
    """Black flash drive (AER stick size, plug along +X) with the duck logo decal on top and bottom.
    The logo quads keep their 0-1 UVs (box UVs are projected on the body before the quads are joined)."""
    name = "ROOT_RCW_Rubberducky"
    col = new_coll(name)
    parts = [box("body", (0.045, 0.018, 0.008), (0, 0, 0.004), M["plastic"], col, bevel=0.0015),
             box("plug", (0.012, 0.012, 0.0045), (0.0285, 0, 0.004), M["metal"], col),
             box("ring", (0.006, 0.004, 0.003), (-0.025, 0, 0.004), M["metal"], col)]
    body = join(parts, name)
    uv_box(body)
    top = plane("logo_top", 0.034, 0.017, (0, 0, 0.00805), M["logo"], col)
    bottom = plane("logo_bottom", 0.034, 0.017, (0, 0, -0.00005), M["logo"], col, rot=(math.pi, 0, 0))
    join([body, top, bottom], name, consistent=False)
    collider(name, (0.057, 0.018, 0.008), (0.006, 0, 0.004), col)
    export(col, name)


def gps(M):
    """Magnetic GPS tracker puck: olive case, metal magnet plate, status LED, antenna stub."""
    name = "ROOT_RCW_GpsTracker"
    col = new_coll(name)
    parts = [box("case", (0.046, 0.032, 0.012), (0, 0, 0.0075), M["olive"], col, bevel=0.003),
             box("magnet", (0.036, 0.024, 0.0015), (0, 0, 0.00075), M["metal"], col),
             cyl("led", 0.0016, 0.001, (0.016, 0.009, 0.0138), M["led"], col, verts=10),
             cyl("antenna", 0.0025, 0.006, (-0.017, -0.009, 0.0163), M["rubber"], col, verts=12),
             box("seam", (0.03, 0.0008, 0.0005), (0, -0.004, 0.0136), M["rubber"], col)]
    o = join(parts, name)
    uv_box(o)
    collider(name, (0.047, 0.033, 0.0193), (0, 0, 0.0097), col)
    export(col, name)


BUILDERS = {"rubberducky": rubberducky, "gps": gps}


def build(only=None):
    clear()
    M = materials()
    for key, fn in BUILDERS.items():
        if not only or key in only:
            fn(M)
    return [c.name for c in bpy.data.collections]


if __name__ == "__main__":
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    build(argv)
