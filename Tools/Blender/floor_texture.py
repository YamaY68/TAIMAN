"""Stage_fixed.fbx に床のテクスチャ（色＋法線マップ）を付けた FBX を書き出す。
blender -b --python floor_texture.py -- <Stage_fixed.fbx> <out.fbx>
テクスチャは out と同じフォルダの Stage.fbm/StageFloor.png, StageFloor_n.png を参照する。
"""
import bpy, sys, os
src, dst = sys.argv[sys.argv.index("--") + 1:]
fbm = os.path.join(os.path.dirname(os.path.abspath(dst)), "Stage.fbm")

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
ob = [o for o in bpy.data.objects if o.type == 'MESH'][0]
bpy.context.view_layer.objects.active = ob
ob.select_set(True)
# 読み込み時の軸変換を頂点に戻す（書き出しで節点に回転が残らないように）
bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)

m = ob.data.materials[0] if ob.data.materials else bpy.data.materials.new("Floor")
m.use_nodes = True
nt = m.node_tree
for n in list(nt.nodes):
    if n.type not in ('BSDF_PRINCIPLED', 'OUTPUT_MATERIAL'):
        nt.nodes.remove(n)
bsdf = [n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'][0]
bsdf.inputs['Roughness'].default_value = 0.9
col = nt.nodes.new('ShaderNodeTexImage')
col.image = bpy.data.images.load(os.path.join(fbm, "StageFloor.png"))
nt.links.new(col.outputs['Color'], bsdf.inputs['Base Color'])
nrm = nt.nodes.new('ShaderNodeTexImage')
nrm.image = bpy.data.images.load(os.path.join(fbm, "StageFloor_n.png"))
nrm.image.colorspace_settings.name = 'Non-Color'
nm = nt.nodes.new('ShaderNodeNormalMap')
nt.links.new(nrm.outputs['Color'], nm.inputs['Color'])
nt.links.new(nm.outputs['Normal'], bsdf.inputs['Normal'])
if not ob.data.materials:
    ob.data.materials.append(m)

# fix_stage.py と同じ書き出し設定（軸変換を頂点・法線に焼き込む）
bpy.ops.export_scene.fbx(filepath=dst, use_selection=True, object_types={'MESH'},
                         mesh_smooth_type='FACE', path_mode='RELATIVE', embed_textures=False,
                         apply_scale_options='FBX_SCALE_NONE', axis_forward='-Z', axis_up='Y',
                         bake_space_transform=True)
print("EXPORTED", dst)
