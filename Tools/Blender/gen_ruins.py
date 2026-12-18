"""ステージの縁を囲む遺跡（崩れた石壁・折れた柱・崩れたアーチ・転がった石）を作る。
blender -b --python gen_ruins.py -- export <Ruins.fbx>
blender -b --python gen_ruins.py -- preview <Stage_floor.fbx> <out.png>

大きさ：1 = ゲームの 100（アクターの拡大 1 のとき）。床は半径 FLOOR_R（Floor の SCALE_XZ × 5）、上面は高さ 0.25 くらい。
テクスチャは床と同じ Stage.fbm/StageFloor.png（_n.png）。石1個の各面に床のタイル1枚ぶんを貼る。
"""
import bpy, bmesh, sys, os, math, random
from mathutils import Vector, Matrix, Euler

SEED = 7
FLOOR_R = 14.0        # 床の半径（ゲームで 1400。Floor.h の SCALE_XZ 2.8 × 5）
WALL_R = FLOOR_R + 0.45   # 壁の中心の半径（床の縁の少し外）
WALL_T = 0.7          # 壁の厚さ
ROW_H = 0.45          # 石1段の高さ
BLOCK_L = 0.95        # 石の長さ（目安）
WALL_H = 2.6          # 壁の高さ（目安。崩れた所は低くなる）
BASE_Z = 0.2          # 壁の根元（床の上面より少し下）
PILLARS = 12          # 柱の数
ARCHES = 3            # アーチの数
FALLEN = 55           # 転がった石の数
TILES = 36            # 床のテクスチャのタイル数（gen_floor.py の T）

rnd = random.Random(SEED)
bm = bmesh.new()
uv = bm.loops.layers.uv.new("UVMap")


def tile_uv():
    """床のテクスチャからタイル1枚ぶんの範囲を選ぶ（縁の目地も含めて石の輪郭にする）"""
    i, j = rnd.randrange(TILES), rnd.randrange(TILES)
    s = 1.0 / TILES
    return i * s, j * s, s


def add_block(center, size, rot):
    """直方体の石を1個足す。size=(x,y,z)、rot=Euler。面ごとにタイル1枚を貼る"""
    sx, sy, sz = size[0] / 2, size[1] / 2, size[2] / 2
    m = Matrix.Translation(Vector(center)) @ rot.to_matrix().to_4x4()
    c = [Vector((x, y, z)) for x in (-sx, sx) for y in (-sy, sy) for z in (-sz, sz)]
    vs = [bm.verts.new(m @ p) for p in c]
    faces = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
    for f in faces:
        face = bm.faces.new([vs[k] for k in f])
        u0, v0, s = tile_uv()
        for loop, (a, b) in zip(face.loops, [(0, 0), (1, 0), (1, 1), (0, 1)]):
            loop[uv].uv = (u0 + a * s, v0 + b * s)


def noise1(x, seeds):
    return sum(math.sin(x * f + p) * a for f, p, a in seeds)


# ---- 壁：円に沿って石を積む。高さはなめらかに変え、崩れた所を作る ----
hs = [(rnd.uniform(1, 3), rnd.uniform(0, 6.28), rnd.uniform(0.3, 0.6)) for _ in range(4)]
circ = 2 * math.pi * WALL_R
n = int(circ / BLOCK_L)
rows = int(WALL_H / ROW_H) + 2
for r in range(rows):
    off = 0.5 if r % 2 else 0.0          # 段ごとに半個ずらす
    for k in range(n):
        a = (k + off) / n * 2 * math.pi
        h = WALL_H + noise1(a, hs) * 1.6   # この場所の壁の高さ
        h = max(h, 0.5)
        z0 = BASE_Z + r * ROW_H
        if z0 + ROW_H * 0.5 > BASE_Z + h:
            continue
        top = z0 + ROW_H * 1.5 > BASE_Z + h
        if top and rnd.random() < 0.35:   # 一番上はところどころ欠ける
            continue
        if r > 0 and rnd.random() < 0.03:  # 途中の石も少し抜ける
            continue
        L = circ / n * rnd.uniform(0.92, 0.99)
        jitter = 0.04 if not top else 0.12
        rot = Euler((rnd.uniform(-jitter, jitter), rnd.uniform(-jitter, jitter),
                     a + math.pi / 2 + rnd.uniform(-jitter, jitter)))
        rr = WALL_R + rnd.uniform(-0.04, 0.04)
        add_block((math.cos(a) * rr, math.sin(a) * rr, z0 + ROW_H / 2),
                  (L, WALL_T * rnd.uniform(0.9, 1.0), ROW_H * rnd.uniform(0.92, 1.0)), rot)


def add_pillar(a, R, height, broken=True):
    x, y = math.cos(a) * R, math.sin(a) * R
    add_block((x, y, BASE_Z + 0.15), (1.3, 1.3, 0.3), Euler((0, 0, a)))     # 台座
    z = BASE_Z + 0.3
    drum = 0.6
    while z + drum <= BASE_Z + height:
        last = z + drum * 2 > BASE_Z + height
        t = 0.15 if (last and broken) else 0.02
        add_block((x, y, z + drum / 2), (0.85, 0.85, drum * 0.97),
                  Euler((rnd.uniform(-t, t), rnd.uniform(-t, t), a + rnd.uniform(-0.1, 0.1))))
        z += drum
    return z


# ---- 柱：壁の手前に並べる（折れて高さがまちまち） ----
arch_at = [rnd.uniform(0, 2 * math.pi) for _ in range(ARCHES)]
for i in range(PILLARS):
    a = (i + 0.5) / PILLARS * 2 * math.pi + rnd.uniform(-0.15, 0.15)
    if any(abs((a - b + math.pi) % (2 * math.pi) - math.pi) < 0.35 for b in arch_at):
        continue
    add_pillar(a, WALL_R - 0.8, rnd.uniform(2.0, 5.5))

# ---- アーチ：2本の柱の上に石を半円に並べ、片側が崩れている ----
for a0 in arch_at:
    span = 3.2                   # 柱の間（中心どうし）
    da = span / (WALL_R - 0.8) / 2
    hz = 0.0
    for s in (-1, 1):
        hz = add_pillar(a0 + s * da, WALL_R - 0.8, 4.2, broken=False)
    cx, cy = math.cos(a0) * (WALL_R - 0.8), math.sin(a0) * (WALL_R - 0.8)
    tx, ty = -math.sin(a0), math.cos(a0)       # 円に沿う向き
    rad = span / 2
    steps = 11
    keep = rnd.choice([(0, 7), (4, 11)])       # 片側だけ残す
    for k in range(*keep):
        t = (k + 0.5) / steps * math.pi
        px = cx + tx * math.cos(t) * rad
        py = cy + ty * math.cos(t) * rad
        pz = hz + math.sin(t) * rad
        add_block((px, py, pz), (0.85, 0.5, 0.5), Euler((0, -(t - math.pi / 2), a0 + math.pi / 2), 'XZY'))

# ---- 転がった石：壁の手前に散らばる ----
for i in range(FALLEN):
    a = rnd.uniform(0, 2 * math.pi)
    R = rnd.uniform(FLOOR_R - 0.45, FLOOR_R)
    sz = rnd.uniform(0.6, 1.0)
    add_block((math.cos(a) * R, math.sin(a) * R, BASE_Z + sz * 0.2),
              (BLOCK_L * sz, WALL_T * sz, ROW_H * sz),
              Euler((rnd.uniform(-0.5, 0.5), rnd.uniform(-0.5, 0.5), rnd.uniform(0, 6.28))))

mode = sys.argv[sys.argv.index("--") + 1]
args = sys.argv[sys.argv.index("--") + 2:]

bpy.ops.wm.read_factory_settings(use_empty=True)
me = bpy.data.meshes.new("Ruins")
bm.to_mesh(me)
ob = bpy.data.objects.new("Ruins", me)
bpy.context.scene.collection.objects.link(ob)


def make_material(fbm):
    m = bpy.data.materials.new("Ruins")
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes['Principled BSDF']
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
    return m


if mode == "export":
    dst = os.path.abspath(args[0])
    fbm = os.path.join(os.path.dirname(dst), "Stage.fbm")
    ob.data.materials.append(make_material(fbm))
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    # 拡大はしない（床の FBX と同じく、1 がゲームの 100 になる）
    bpy.ops.export_scene.fbx(filepath=dst, use_selection=True, object_types={'MESH'},
                             mesh_smooth_type='FACE', path_mode='RELATIVE', embed_textures=False,
                             apply_scale_options='FBX_SCALE_NONE', axis_forward='-Z', axis_up='Y',
                             bake_space_transform=True)
    print("EXPORTED", dst, len(me.polygons), "faces")
else:
    floor_fbx, out = args
    fbm = os.path.join(os.path.dirname(os.path.abspath(floor_fbx)), "Stage.fbm")
    mat = make_material(fbm)
    ob.data.materials.append(mat)
    bpy.ops.import_scene.fbx(filepath=floor_fbx)
    fl = [o for o in bpy.data.objects if o.type == 'MESH' and o != ob][0]
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = fl; fl.select_set(True)
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    fl.scale = (FLOOR_R / 5, FLOOR_R / 5, 0.5)       # Floor の拡大（ゲームの y が Blender の z）
    fl.data.materials.clear(); fl.data.materials.append(mat)
    # 人の大きさの目安（高さ 1.7）
    bpy.ops.mesh.primitive_cylinder_add(radius=0.3, depth=1.7, location=(0, -12.0, 0.25 + 0.85))
    sc = bpy.context.scene
    cam = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', cam); sc.collection.objects.link(co); sc.camera = co
    co.location = (2.0, -4.0, 2.4)
    d = Vector((-1.0, -14.5, 1.0)) - co.location
    co.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    cam.lens = 22
    if os.environ.get("RUINS_CAM") == "top":     # 全体を斜め上から
        co.location = (0, 18, 12)
        co.rotation_euler = (Vector((0, -2, 0)) - co.location).to_track_quat('-Z', 'Y').to_euler()
    sun = bpy.data.lights.new('s', 'SUN'); sun.energy = 4
    so = bpy.data.objects.new('s', sun); sc.collection.objects.link(so); so.rotation_euler = (0.9, 0.0, 2.4)
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
    w.node_tree.nodes['Background'].inputs[0].default_value = (0.55, 0.7, 0.9, 1)
    w.node_tree.nodes['Background'].inputs[1].default_value = 0.8
    sc.render.engine = 'CYCLES'; sc.cycles.samples = 24; sc.cycles.device = 'CPU'
    sc.render.resolution_x = 1280; sc.render.resolution_y = 720; sc.render.filepath = out
    bpy.ops.render.render(write_still=True)
    print("RENDERED", out, len(me.polygons), "faces")
