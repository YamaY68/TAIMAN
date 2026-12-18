"""ボス（TestEnemy）の左手の刃だけを白くしたマスク画像を作る（BossGlowPS で刃を光らせる所）。
blender -b --python gen_blade_mask.py -- <T-Pose.fbx> <out.png> [size]

T ポーズで、左手の骨（mixamorig:LeftHand）より先（前腕→手の向き）にある頂点を刃とみなし、
その頂点だけでできた面を UV に塗る。
"""
import bpy, sys, numpy as np
args = sys.argv[sys.argv.index("--") + 1:]
src, dst = args[0], args[1]
SIZE = int(args[2]) if len(args) > 2 else 1024
MARGIN = -0.02     # 手の骨の位置からこの割合（前腕の長さに対して）手前までを刃に含める
DILATE = 3         # UV の継ぎ目が欠けないように塗りを広げるピクセル数

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
me_ob = [o for o in bpy.data.objects if o.type == 'MESH'][0]
hand = arm.matrix_world @ arm.data.bones["mixamorig:LeftHand"].head_local
fore = arm.matrix_world @ arm.data.bones["mixamorig:LeftForeArm"].head_local
axis = (hand - fore)
L = axis.length
axis.normalize()

mw = me_ob.matrix_world
me = me_ob.data
blade = np.zeros(len(me.vertices), bool)
for v in me.vertices:
    t = (mw @ v.co - hand).dot(axis) / L
    blade[v.index] = t > MARGIN
print("blade verts", int(blade.sum()), "/", len(me.vertices))

uvl = me.uv_layers.active.data
img = np.zeros((SIZE, SIZE), np.float32)
for poly in me.polygons:
    if not all(blade[me.loops[li].vertex_index] for li in poly.loop_indices):
        continue
    uvs = [np.array(uvl[li].uv) * (SIZE - 1) for li in poly.loop_indices]
    for k in range(1, len(uvs) - 1):
        tri = [uvs[0], uvs[k], uvs[k + 1]]
        xs = [p[0] for p in tri]; ys = [p[1] for p in tri]
        x0, x1 = int(max(min(xs), 0)), int(min(max(xs) + 1, SIZE - 1))
        y0, y1 = int(max(min(ys), 0)), int(min(max(ys) + 1, SIZE - 1))
        if x1 < x0 or y1 < y0:
            continue
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
        (ax, ay), (bx, by), (cx, cy) = tri
        d = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
        if abs(d) < 1e-9:
            continue
        w0 = ((by - cy) * (gx - cx) + (cx - bx) * (gy - cy)) / d
        w1 = ((cy - ay) * (gx - cx) + (ax - cx) * (gy - cy)) / d
        w2 = 1 - w0 - w1
        inside = (w0 >= -0.01) & (w1 >= -0.01) & (w2 >= -0.01)
        img[y0:y1 + 1, x0:x1 + 1][inside] = 1.0
for _ in range(DILATE):
    p = np.pad(img, 1)
    img = np.maximum.reduce([p[1:-1, 1:-1], p[:-2, 1:-1], p[2:, 1:-1], p[1:-1, :-2], p[1:-1, 2:]])
img = img[::-1]   # Blender の UV は下が 0、画像は上が 0
im = bpy.data.images.new("mask", SIZE, SIZE, alpha=False)
px = np.repeat(img[::-1].reshape(-1, 1), 4, axis=1); px[:, 3] = 1.0   # Blender の画像は下の行から
im.pixels.foreach_set(px.ravel())
im.filepath_raw = dst; im.file_format = 'PNG'; im.save()
print("SAVED", dst)
