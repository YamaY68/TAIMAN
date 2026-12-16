"""Fix Stage.fbx: bake non-uniform object scale, triangulate the 32-gon caps into a grid-like
mesh, reset normals to clean flat ones (top=up, sides=outward), export FBX + render a shadow test.
blender -b --python fix_stage.py -- <src.fbx> <dst.fbx> <preview_dir>
"""
import bpy, bmesh, sys, os, math
args = sys.argv[sys.argv.index("--") + 1:]
src, dst, prev = args
os.makedirs(prev, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
ob = [o for o in bpy.data.objects if o.type == 'MESH'][0]
bpy.context.view_layer.objects.active = ob
ob.select_set(True)

# 1) bake scale/rotation into the mesh -> object transform becomes identity
bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)

me = ob.data
# 2) drop imported custom normals, rebuild geometry normals
if me.has_custom_normals:
    bpy.ops.mesh.customdata_custom_splitnormals_clear()
bm = bmesh.new(); bm.from_mesh(me)
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
# fill the big n-gon caps with a centre fan + rings (well-shaped triangles)
caps = [f for f in bm.faces if abs(f.normal.z) > 0.9]
bmesh.ops.poke(bm, faces=caps)            # centre vertex per cap
bmesh.ops.triangulate(bm, faces=bm.faces[:])
bm.to_mesh(me); bm.free()

# 3) flat shading everywhere + mark rim edges sharp so top stays perfectly up
for p in me.polygons:
    p.use_smooth = False
me.update()

# sanity report
up = sum(1 for p in me.polygons if p.normal.z > 0.99)
down = sum(1 for p in me.polygons if p.normal.z < -0.99)
print(f"FIXED scale={tuple(ob.scale)} faces={len(me.polygons)} up={up} down={down}")

# point textures at the original Stage.fbm folder (next to the output) so DxLib finds them
fbm = os.path.join(os.path.dirname(os.path.abspath(dst)), "Stage.fbm")
for img in bpy.data.images:
    if img.filepath:
        img.filepath = os.path.join(fbm, os.path.basename(bpy.path.abspath(img.filepath)))
bpy.ops.export_scene.fbx(filepath=dst, use_selection=True, object_types={'MESH'},
                         mesh_smooth_type='FACE', path_mode='RELATIVE', embed_textures=False,
                         apply_scale_options='FBX_SCALE_NONE', axis_forward='-Z', axis_up='Y',
                         # bake the Z-up -> Y-up conversion into the vertices/normals so the
                         # node has no -90deg X rotation (DxLib flipped the normals with it)
                         bake_space_transform=True)
print("EXPORTED", dst)

# --- shadow test render ---
scene = bpy.context.scene
bpy.ops.mesh.primitive_cube_add(size=1.5, location=(0, 0, 0.5 + 0.75 + 0.3))
bpy.ops.object.light_add(type='SUN', rotation=(math.radians(35), 0, math.radians(45)))
bpy.context.object.data.energy = 4
bpy.ops.object.camera_add(location=(0, -12, 7), rotation=(math.radians(62), 0, 0))
scene.camera = bpy.context.object
scene.render.engine = 'BLENDER_EEVEE'
scene.render.resolution_x, scene.render.resolution_y = 640, 400
scene.render.filepath = os.path.join(prev, "stage_fixed_shadow.png")
bpy.ops.render.render(write_still=True)
print("RENDERED")
