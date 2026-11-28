"""Offscreen Blender preview renders of the downloaded hat models (run with blender -b -P this.py -- <out_dir>)."""
import bpy, os, sys, math, glob
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
OUT = argv[0]
RAW = r"C:\CityWalk\_assets_raw\hats"
os.makedirs(OUT, exist_ok=True)

HATS = [
    ("baseball_cap", "glb", os.path.join(RAW, "baseball_cap_vanart.glb"), None),
    ("beanie", "glb", os.path.join(RAW, "beanie_oluwaphemi.glb"), None),
    ("bucket_hat", "obj", os.path.join(RAW, "bucket-hat", "source", "extracted", "Bucket Hat.obj"),
     {"base": "Bucket_Hat_LOD_03_initialShadingGroup_Base.png", "normal": "Bucket_Hat_LOD_03_initialShadingGroup_Norm.png",
      "rough": "Bucket_Hat_LOD_03_initialShadingGroup_Roug.png", "dir": os.path.join(RAW, "bucket-hat", "textures")}),
    ("chullo", "fbx", os.path.join(RAW, "chullo-hat", "source", "Chullo Hat LOD 02 thick.fbx"),
     {"base": "Chullo_Hat_LOD_02_thin_Mesh_BaseColor.png", "normal": "Chullo_Hat_LOD_02_thin_Mesh_Normal.png",
      "rough": "Chullo_Hat_LOD_02_thin_Mesh_Roughness.png", "opacity": "Chullo_Hat_LOD_02_thin_Mesh_Opacity.png",
      "dir": os.path.join(RAW, "chullo-hat", "textures")}),
]


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    prefs = bpy.context.preferences.addons["cycles"].preferences
    try:
        prefs.compute_device_type = "CUDA"
        prefs.get_devices()
        for d in prefs.devices:
            d.use = True
        scene.cycles.device = "GPU"
    except Exception:
        scene.cycles.device = "CPU"
    scene.cycles.samples = 96
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 1280
    scene.render.resolution_y = 960
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    world = bpy.data.worlds.new("World")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes["Background"]
    bg.inputs[0].default_value = (0.045, 0.047, 0.05, 1)
    bg.inputs[1].default_value = 0.6
    return scene


def make_material(spec):
    mat = bpy.data.materials.new("HatMat")
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    def tex(name, non_color=False):
        node = nt.nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(os.path.join(spec["dir"], spec[name]))
        if non_color:
            node.image.colorspace_settings.name = "Non-Color"
        return node
    nt.links.new(tex("base").outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(tex("rough", True).outputs["Color"], bsdf.inputs["Roughness"])
    nmap = nt.nodes.new("ShaderNodeNormalMap")
    nt.links.new(tex("normal", True).outputs["Color"], nmap.inputs["Color"])
    nt.links.new(nmap.outputs["Normal"], bsdf.inputs["Normal"])
    if "opacity" in spec:
        nt.links.new(tex("opacity", True).outputs["Color"], bsdf.inputs["Alpha"])
    return mat


for name, kind, path, spec in HATS:
    scene = reset()
    if kind == "glb":
        bpy.ops.import_scene.gltf(filepath=path)
    elif kind == "obj":
        bpy.ops.wm.obj_import(filepath=path)
    else:
        bpy.ops.import_scene.fbx(filepath=path)

    meshes = [o for o in scene.objects if o.type == "MESH"]
    if spec:
        mat = make_material(spec)
        for o in meshes:
            o.data.materials.clear()
            o.data.materials.append(mat)

    # Frame the model.
    pts = [o.matrix_world @ Vector(c) for o in meshes for c in o.bound_box]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    center = (lo + hi) / 2
    size = max((hi - lo).x, (hi - lo).y, (hi - lo).z)
    print(f"[{name}] bounds size (blender units) = {tuple(round(v, 4) for v in (hi - lo))}")

    cam_data = bpy.data.cameras.new("Cam")
    cam_data.lens = 85
    cam = bpy.data.objects.new("Cam", cam_data)
    scene.collection.objects.link(cam)
    scene.camera = cam

    def light(n, loc, energy, sz):
        ld = bpy.data.lights.new(n, "AREA")
        ld.energy = energy * size * size
        ld.size = sz * size
        lo_ = bpy.data.objects.new(n, ld)
        lo_.location = center + Vector(loc) * size
        scene.collection.objects.link(lo_)
        d = center - lo_.location
        lo_.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
    light("Key", (1.6, -1.4, 1.6), 60, 1.2)
    light("Fill", (-1.8, -0.8, 0.6), 18, 2.0)
    light("Rim", (-0.6, 1.8, 1.4), 45, 1.0)

    for i, (yaw, pitch) in enumerate([(35, 18), (160, 22), (260, 10)]):
        dist = size * 3.6
        y, p = math.radians(yaw), math.radians(pitch)
        cam.location = center + Vector((math.cos(y) * math.cos(p), math.sin(y) * math.cos(p), math.sin(p))) * dist
        cam.rotation_euler = (center - cam.location).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = os.path.join(OUT, f"{name}_{i}.png")
        bpy.ops.render.render(write_still=True)
    print(f"[{name}] rendered")

