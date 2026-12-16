"""Demo: bouncing ball with squash & stretch. Run:
blender --background --python demo_bounce.py -- <output_dir>
"""
import bpy, sys, os, math

out_dir = sys.argv[sys.argv.index("--") + 1] if "--" in sys.argv else os.getcwd()
os.makedirs(out_dir, exist_ok=True)

# --- clean scene ---
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.frame_start, scene.frame_end = 1, 48
scene.render.fps = 24

# --- materials ---
def mat(name, rgb):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*rgb, 1)
    m.diffuse_color = (*rgb, 1)  # used by Workbench
    return m

# --- ground ---
bpy.ops.mesh.primitive_plane_add(size=20)
ground = bpy.context.object
ground.data.materials.append(mat("Ground", (0.8, 0.8, 0.85)))

# --- ball ---
bpy.ops.mesh.primitive_uv_sphere_add(radius=1, segments=48, ring_count=24)
ball = bpy.context.object
ball.name = "Ball"
bpy.ops.object.shade_smooth()
ball.data.materials.append(mat("BallMat", (0.9, 0.25, 0.1)))

# keys: (frame, z, scale_xy, scale_z)
keys = [
    (1, 5.0, 1.0, 1.0),
    (11, 1.15, 0.9, 1.15),   # stretched while falling
    (13, 0.7, 1.3, 0.7),     # squash on impact
    (15, 1.15, 0.9, 1.15),
    (25, 5.0, 1.0, 1.0),     # apex
    (35, 1.15, 0.9, 1.15),
    (37, 0.7, 1.3, 0.7),
    (39, 1.15, 0.9, 1.15),
    (48, 5.0, 1.0, 1.0),
]
for f, z, sxy, sz in keys:
    ball.location = (math.sin(f / 48 * math.pi * 2) * 3, 0, z)
    ball.scale = (sxy, sxy, sz)
    ball.keyframe_insert("location", frame=f)
    ball.keyframe_insert("scale", frame=f)

# --- camera & light ---
bpy.ops.object.camera_add(location=(0, -14, 4), rotation=(math.radians(82), 0, 0))
scene.camera = bpy.context.object
bpy.ops.object.light_add(type="SUN", location=(5, -5, 10), rotation=(math.radians(40), 0, math.radians(30)))
bpy.context.object.data.energy = 3

# --- render settings (Workbench = fast, works headless) ---
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "MATERIAL"
scene.display.shading.show_shadows = True
scene.render.resolution_x, scene.render.resolution_y = 640, 360
scene.render.image_settings.file_format = "PNG"

for f in (1, 12, 13, 25):
    scene.frame_set(f)
    scene.render.filepath = os.path.join(out_dir, f"frame_{f:03d}.png")
    bpy.ops.render.render(write_still=True)

bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out_dir, "demo_bounce.blend"))
print("DONE", out_dir)
