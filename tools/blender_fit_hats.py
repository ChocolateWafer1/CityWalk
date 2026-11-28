"""
Fit each hat to Kellan's head (offline, Blender background) so nothing clips:
  * normalise each downloaded hat (units, centre, visor/front direction),
  * place it on the head in reference-pose mesh space with a natural tilt,
  * grow it uniformly until every scalp/head vertex above the rim is >= CLEARANCE inside the hat,
  * export the placed hat (pivot at hat centre) as FBX + record its mesh-space transform (UE units) in JSON,
  * render preview shots of Kellan's head wearing each hat from four angles.
Coordinates: UE mesh space -> glTF -> Blender gives Blender = (UE.x, -UE.y, UE.z) / 100. MetaHumans face +Y in UE
mesh space, i.e. -Y in Blender.
"""
import bpy, bmesh, os, math, json, sys
from mathutils import Vector, Matrix, Quaternion
from mathutils.bvhtree import BVHTree

ROOT = r"C:\CityWalk"
RAW = os.path.join(ROOT, "_assets_raw", "hats")
OUTDIR = os.path.join(ROOT, "_assets_raw", "hats_fitted")
PHOTOS = os.path.join(ROOT, "_photos", "06_hat_fit")
FACE = os.path.join(ROOT, "_scripts", "out", "gltf", "kellan_face.gltf")
os.makedirs(OUTDIR, exist_ok=True); os.makedirs(PHOTOS, exist_ok=True)
CLEARANCE = 0.006  # metres between scalp and hat interior (short 360-wave hair; real hat bands sit snug)

HATS = {
    # name: (file, kind, tilt_back_deg, front_band_above_brow_m, textures)
    # A real hat line runs from ~2 cm above the brows at the front down to the occipital bone at the back, i.e. the hat
    # is tilted back-down ~8-10 deg relative to the head. Level (or front-down) hats leave the back edge hovering.
    "BaseballCap": (os.path.join(RAW, "baseball_cap_vanart.glb"), "glb", 8.0, 0.018, None),
    "Beanie": (os.path.join(RAW, "beanie_oluwaphemi.glb"), "glb", 6.0, 0.012, None),
    # Bucket: brim front edge just above the eyebrows (brow_z is ~eye level), worn nearly level.
    "BucketHat": (os.path.join(RAW, "bucket-hat", "source", "extracted", "Bucket Hat.obj"), "obj", 6.0, 0.025,
                  {"dir": os.path.join(RAW, "bucket-hat", "textures"), "base": "Bucket_Hat_LOD_03_initialShadingGroup_Base.png",
                   "normal": "Bucket_Hat_LOD_03_initialShadingGroup_Norm.png", "rough": "Bucket_Hat_LOD_03_initialShadingGroup_Roug.png"}),
}

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)

def import_any(path, kind):
    before = set(bpy.data.objects)
    if kind == "glb": bpy.ops.import_scene.gltf(filepath=path)
    elif kind == "obj": bpy.ops.wm.obj_import(filepath=path)
    return [o for o in bpy.data.objects if o not in before]

def join_meshes(objs, name):
    meshes = [o for o in objs if o.type == "MESH"]
    for o in objs:
        if o.type != "MESH":
            for c in o.children: pass
    bpy.ops.object.select_all(action="DESELECT")
    for o in meshes:
        o.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    # bake parent transforms into the meshes
    for o in meshes:
        mw = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = mw
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    if len(meshes) > 1:
        bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    ob.name = name
    for o in list(bpy.data.objects):
        if o.type != "MESH":
            bpy.data.objects.remove(o, do_unlink=True)
    return ob

def bounds(ob):
    vs = [ob.matrix_world @ v.co for v in ob.data.vertices]
    lo = Vector((min(v.x for v in vs), min(v.y for v in vs), min(v.z for v in vs)))
    hi = Vector((max(v.x for v in vs), max(v.y for v in vs), max(v.z for v in vs)))
    return lo, hi, vs

def apply(ob, M):
    ob.data.transform(M)
    ob.data.update()

# ---------------------------------------------------------------- head reference
reset()
face_objs = import_any(FACE, "glb")
face = [o for o in face_objs if o.type == "MESH" and "Face" in o.name][0]
for o in face_objs:
    if o.type == "MESH" and o != face:
        bpy.data.objects.remove(o, do_unlink=True)
fmw = face.matrix_world.copy()
head_vs = [fmw @ v.co for v in face.data.vertices]
skull_top = max(v.z for v in head_vs)
head_cx = sum(v.x for v in head_vs) / len(head_vs)
# Brow line: ~2.8 cm above the eyeball centres (fallback: 11.5 cm below the skull top); front of head = minimum Y (faces -Y)
eye_mats = [i for i, m in enumerate(face.data.materials) if m and "eye" in m.name.lower() and "lash" not in m.name.lower()
            and "shell" not in m.name.lower() and "edge" not in m.name.lower()]
eye_vs = [fmw @ face.data.vertices[vi].co for p in face.data.polygons if p.material_index in eye_mats for vi in p.vertices]
brow_z = (sum(v.z for v in eye_vs) / len(eye_vs) + 0.028) if eye_vs else skull_top - 0.115
print(f"[head] face materials={[m.name if m else None for m in face.data.materials]}")
print(f"[head] eye materials={[face.data.materials[i].name for i in eye_mats]} brow_z={brow_z:.4f} (skull-top estimate {skull_top - 0.115:.4f})")
front_y = min(v.y for v in head_vs if abs(v.z - brow_z) < 0.01)
back_y = max(v.y for v in head_vs if abs(v.z - brow_z) < 0.01)
head_cy = (front_y + back_y) / 2
print(f"[head] top={skull_top:.4f} brow_z={brow_z:.4f} front_y={front_y:.4f} back_y={back_y:.4f} cx={head_cx:.4f}")
# Scalp points: skin-section vertices (largest material group) above the brow line
from collections import Counter
mat_counts = Counter(p.material_index for p in face.data.polygons)
skin_idx = mat_counts.most_common(1)[0][0]
skin_verts = set(vi for p in face.data.polygons if p.material_index == skin_idx for vi in p.vertices)
scalp = [fmw @ face.data.vertices[i].co for i in skin_verts if (fmw @ face.data.vertices[i].co).z > brow_z - 0.005]
print(f"[head] skin material index={skin_idx} scalp points={len(scalp)}")

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
results = {}
_prev = os.path.join(OUTDIR, "hat_fit.json")
if argv and os.path.exists(_prev):
    results = json.load(open(_prev, encoding="utf-8-sig"))
for hat_name, (path, kind, tilt, front_above_brow, tex) in HATS.items():
    if argv and hat_name not in argv:
        continue
    CLEARANCE = {"BaseballCap": 0.006, "Beanie": 0.003, "BucketHat": 0.005}[hat_name]
    reset()
    objs = import_any(path, kind)
    hat = join_meshes(objs, hat_name)
    # remove tiny disconnected fragments (stray fibres / floating bits) - keep only real parts (> 50 vertices)
    bm = bmesh.new(); bm.from_mesh(hat.data)
    seen = set(); drop = []
    for v0 in bm.verts:
        if v0.index in seen: continue
        stack = [v0]; comp = []
        seen.add(v0.index)
        while stack:
            v = stack.pop(); comp.append(v)
            for e in v.link_edges:
                o = e.other_vert(v)
                if o.index not in seen:
                    seen.add(o.index); stack.append(o)
        if len(comp) <= 50: drop += comp
    if drop:
        bmesh.ops.delete(bm, geom=drop, context="VERTS")
        print(f"[{hat_name}] removed {len(drop)} vertices of floating fragments")
    bm.to_mesh(hat.data); bm.free(); hat.data.update()
    lo, hi, vs = bounds(hat)
    size = hi - lo
    # 1) units -> metres (real hats are ~0.2-0.3 m across)
    s = 0.25 / max(size.x, size.y)
    if 0.5 < s < 2.0: s = 1.0
    apply(hat, Matrix.Scale(s, 4))
    lo, hi, vs = bounds(hat)
    if hat_name == "BaseballCap":
        # long horizontal axis = crown + visor; the visor end is the thin (low vertical extent) end
        long_axis = 0 if (hi.x - lo.x) > (hi.y - lo.y) else 1
        L = hi[long_axis] - lo[long_axis]
        end_lo = [v for v in vs if v[long_axis] < lo[long_axis] + 0.12 * L]
        end_hi = [v for v in vs if v[long_axis] > hi[long_axis] - 0.12 * L]
        zext = lambda pts: max(p.z for p in pts) - min(p.z for p in pts)
        visor_at_low = zext(end_lo) < zext(end_hi)
        # rotate so the visor points to -Y
        if long_axis == 1:
            ang = 0.0 if visor_at_low else math.pi
        else:
            ang = (-math.pi / 2) if visor_at_low else (math.pi / 2)   # -X -> -Y : rotate -90 ; +X -> -Y : +90
        apply(hat, Matrix.Rotation(ang, 4, "Z"))
        lo, hi, vs = bounds(hat)
        # crown = everything behind the visor root; its width (x) defines the head opening
        crown_w = hi.x - lo.x
        crown_back = hi.y
        crown_cy = crown_back - crown_w * 0.55
        band_z = min(v.z for v in vs if v.y > crown_cy)
        apply(hat, Matrix.Translation(Vector((-(lo.x + hi.x) / 2, -crown_cy, -band_z))))
    else:
        ctr = (lo + hi) / 2
        apply(hat, Matrix.Translation(-Vector((ctr.x, ctr.y, lo.z))))
    lo, hi, vs = bounds(hat)
    if hat_name == "BucketHat":
        # The source model is tipped ~20 deg (front brim pushed up, back drooping), which made it perch on the back of
        # the head. Level it: fit a plane through the lowest brim point of each of 36 sectors and rotate it flat.
        import numpy as np
        cx0, cy0 = (lo.x + hi.x) / 2, (lo.y + hi.y) / 2
        lowest = {}
        for v in vs:
            k = int((math.atan2(v.y - cy0, v.x - cx0) + math.pi) / (2 * math.pi) * 36) % 36
            if k not in lowest or v.z < lowest[k].z: lowest[k] = v
        P = np.array([[p.x, p.y, 1.0] for p in lowest.values()]); Z = np.array([p.z for p in lowest.values()])
        a, b, c = np.linalg.lstsq(P, Z, rcond=None)[0]
        rx, ry = math.atan(-b), math.atan(a)
        apply(hat, Matrix.Rotation(ry, 4, "Y") @ Matrix.Rotation(rx, 4, "X"))
        lo, hi, vs = bounds(hat)
        ctr = (lo + hi) / 2
        apply(hat, Matrix.Translation(-Vector((ctr.x, ctr.y, lo.z))))
        lo, hi, vs = bounds(hat)
        print(f"[BucketHat] levelled source tilt: {math.degrees(rx):.1f} deg about X, {math.degrees(ry):.1f} deg about Y")
    # 2) normalise the head opening to a real-world ~19 cm crown width (adult hat size ~58 cm)
    width = hi.x - lo.x
    if hat_name != "BucketHat":
        apply(hat, Matrix.Scale(0.19 / width, 4))
    lo, hi, vs = bounds(hat)
    if hat_name == "Beanie":
        # Knit stretches: match the opening ellipse to the head (width x, depth y) at band height + clearance.
        band = [p for p in scalp if abs(p.z - (brow_z + front_above_brow + 0.01)) < 0.012] or scalp
        head_hw = max(abs(p.x - head_cx) for p in band)
        head_hd = max(abs(p.y - head_cy) for p in band)
        ring = [v for v in vs if v.z < lo.z + 0.08 * (hi.z - lo.z)]
        cx = sum(v.x for v in ring) / len(ring); cy = sum(v.y for v in ring) / len(ring)
        radii = sorted(math.hypot(v.x - cx, v.y - cy) for v in ring)
        radii = [r for r in radii if r > 0.04]
        in_hw = in_hd = radii[len(radii) // 20]   # 5th percentile = inner wall of the (round) opening
        apply(hat, Matrix.Translation(Vector((-cx, -cy, 0))))
        sx = (head_hw + CLEARANCE) / in_hw
        sy = (head_hd + CLEARANCE) / in_hd
        sz = (sx + sy) / 2
        apply(hat, Matrix.Diagonal((sx, sy, sz, 1.0)))
        print(f"[Beanie] stretch to head: head half-width {head_hw:.3f} depth {head_hd:.3f}; scale x{sx:.2f} y{sy:.2f} z{sz:.2f}")
        lo, hi, vs = bounds(hat)
    print(f"[{hat_name}] normalised size: {tuple(round(v, 3) for v in (hi - lo))}")

    # ---- Reference of the normalised hat (its lowest rim is at z=0, centred in x/y).
    #   cap:    z=0 is the band; it is placed so the band's front edge sits `front_above_brow` above the brow line.
    #   bucket: z=0 is the drooping brim; it is placed so the brim's FRONT edge sits `front_above_brow` above the brow line.
    hcx, hcy = 0.0, 0.0
    band_z = 0.0
    rad = lambda v: math.hypot(v.x - hcx, v.y - hcy)
    crown_r = (hi.x - lo.x) / 2 if hat_name == "BaseballCap" else 0.5 * min(hi.x - lo.x, hi.y - lo.y) * 0.8
    front_pts = [v for v in vs if v.y < lo.y + 0.25 * (hi.y - lo.y)]
    front_local = min(front_pts, key=lambda v: v.z) if hat_name == "BucketHat" else Vector((0.0, lo.y, 0.0))
    head_half_depth = (back_y - front_y) / 2

    # Interior proxy: the hat surface itself (single-sided garment meshes); inside test via BVH ray cast from the head centre.
    def placed_matrix(scale, sz=None, lift=0.0):
        # Hat centred on the head's vertical axis, tilted back-down by `tilt` (front up), raised so the front
        # reference point lands `front_above_brow` (+lift) above the brow line; sz = crown-depth scale (soft crowns settle).
        sz = scale if sz is None else sz
        R = Matrix.Rotation(-math.radians(tilt), 4, "X")
        S = Matrix.Diagonal((scale, scale, sz, 1.0))
        if hat_name == "BucketHat":
            front_z = (R @ S @ front_local).z
        else:
            front_z = (R @ Vector((0.0, -head_half_depth, 0.0))).z   # band front hugs the forehead
        zt = brow_z + front_above_brow + lift - front_z
        return Matrix.Translation(Vector((head_cx, head_cy, zt))) @ R @ S

    def hat_bvh(M):
        bm = bmesh.new(); bm.from_mesh(hat.data)
        # ignore a closed bottom across the head opening: it sits inside the head and is never seen
        bm.normal_update()
        cap_faces = [f for f in bm.faces if f.normal.z < -0.6 and abs(f.calc_center_median().z - band_z) < 0.03
                     and rad(f.calc_center_median()) < crown_r * 0.9]
        if cap_faces: bmesh.ops.delete(bm, geom=cap_faces, context="FACES")
        bm.transform(M)
        bvh = BVHTree.FromBMesh(bm)
        bm.free()
        return bvh

    def penetration(scale, sz=None, lift=0.0):
        M = placed_matrix(scale, sz, lift)
        bvh = hat_bvh(M)
        centre = Vector((head_cx, head_cy, brow_z + 0.02))
        Minv = M.inverted()
        worst = 1.0
        for p in scalp:
            if (Minv @ p).z < band_z + 0.004 / (sz if sz else scale):
                continue  # below the band: not covered by the crown
            d = p - centre
            dist = d.length
            if dist < 1e-4: continue
            hit = bvh.ray_cast(centre, d.normalized(), 0.5)
            if hit[0] is None:
                continue  # ray escapes under the rim (face/ears below the hat) -> not covered, fine
            margin = (hit[0] - centre).length - dist  # >0: hat surface is outside the vertex
            worst = min(worst, margin)
        return worst

    def touches_head(scale, sz, lift):
        # Brim / band against everything below the band (ears, forehead, back of the head): nearest-surface distance.
        M = placed_matrix(scale, sz, lift)
        bvh = hat_bvh(M)
        Minv = M.inverted()
        closest = 1.0
        for p in head_vs:
            if (Minv @ p).z >= band_z + 0.004 / sz:
                continue
            hit = bvh.find_nearest(p, 0.02)
            if hit[0] is not None:
                closest = min(closest, hit[3])
        return closest

    def fit(lift):
        scale = 0.80
        while scale <= 1.35:
            # deepest crown allowed (no squash) must clear at this band width, otherwise widen the band
            if penetration(scale, scale, lift) >= CLEARANCE:
                lo_s, hi_s = 0.55 * scale, scale          # crown-depth scale search: shallowest that still clears
                for _ in range(16):
                    mid = (lo_s + hi_s) / 2
                    if penetration(scale, mid, lift) >= CLEARANCE: hi_s = mid
                    else: lo_s = mid
                return scale, hi_s
            scale *= 1.01
        return scale, scale

    lift = 0.0
    while True:
        scale, sz = fit(lift)
        gap_below = touches_head(scale, sz, lift)
        if gap_below >= 0.003 or lift >= 0.015:
            break
        lift += 0.002   # brim/band would touch an ear or the brow: raise the hat line a little
    final_margin = penetration(scale, sz, lift)
    M = placed_matrix(scale, sz, lift)
    print(f"[{hat_name}] front band {(front_above_brow + lift)*100:.1f} cm above brow, tilt back {tilt} deg, band scale={scale:.3f}, "
          f"crown depth scale={sz:.3f}, crown clearance={final_margin*100:.2f} cm, brim-to-head gap={gap_below*100:.2f} cm")
    # Export the hat with pivot at its own centre (unplaced) and record the placement transform.
    bpy.ops.object.select_all(action="DESELECT"); hat.select_set(True); bpy.context.view_layer.objects.active = hat
    if tex:  # OBJ has no material bindings -> build one so the FBX carries textures
        mat = bpy.data.materials.new(hat_name + "_Mat"); mat.use_nodes = True
        nt = mat.node_tree; bsdf = nt.nodes["Principled BSDF"]
        def t(n, nc=False):
            node = nt.nodes.new("ShaderNodeTexImage"); node.image = bpy.data.images.load(os.path.join(tex["dir"], tex[n]))
            if nc: node.image.colorspace_settings.name = "Non-Color"
            return node
        nt.links.new(t("base").outputs["Color"], bsdf.inputs["Base Color"])
        nt.links.new(t("rough", True).outputs["Color"], bsdf.inputs["Roughness"])
        nm = nt.nodes.new("ShaderNodeNormalMap"); nt.links.new(t("normal", True).outputs["Color"], nm.inputs["Color"])
        nt.links.new(nm.outputs["Normal"], bsdf.inputs["Normal"])
        hat.data.materials.clear(); hat.data.materials.append(mat)
    glb = os.path.join(OUTDIR, f"SM_{hat_name}.glb")
    bpy.ops.export_scene.gltf(filepath=glb, use_selection=True, export_format="GLB")

    loc, rot, sca = M.decompose()
    # Blender -> UE mesh space: (x, -y, z) * 100 ; quaternion reflect across XZ: (w, -x, y, -z)
    results[hat_name] = {
        "ue_translation_cm": [loc.x * 100, -loc.y * 100, loc.z * 100],
        "ue_rotation_quat_xyzw": [-rot.x, rot.y, -rot.z, rot.w],
        "scale_xyz": [sca.x, sca.y, sca.z], "min_clearance_cm": final_margin * 100, "file": glb,
    }

    if os.environ.get("HATFIT_NORENDER"):
        continue
    # Preview render: head + placed hat, four angles
    hat.data.transform(M)
    hob = hat
    pre = import_any(FACE, "glb")
    head_ob = [o for o in pre if o.type == "MESH" and "Face" in o.name][0]
    for o in pre:
        if o != head_ob and o.type == "MESH": bpy.data.objects.remove(o, do_unlink=True)
    skin = bpy.data.materials.new("Skin"); skin.use_nodes = True
    skin.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.32, 0.20, 0.14, 1)
    head_ob.data.materials.clear(); head_ob.data.materials.append(skin)
    if not tex and not hob.data.materials:
        pass
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"; sc.cycles.samples = 48; sc.cycles.use_denoising = True
    try:
        prefs = bpy.context.preferences.addons["cycles"].preferences; prefs.compute_device_type = "CUDA"; prefs.get_devices()
        for d in prefs.devices: d.use = True
        sc.cycles.device = "GPU"
    except Exception: pass
    sc.render.resolution_x, sc.render.resolution_y = 900, 900
    w = bpy.data.worlds.new("W"); sc.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[1].default_value = 0.8
    sun = bpy.data.objects.new("Sun", bpy.data.lights.new("Sun", "SUN")); sun.data.energy = 3.5
    sun.rotation_euler = (math.radians(50), 0, math.radians(30)); sc.collection.objects.link(sun)
    cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam")); cam.data.lens = 85; sc.collection.objects.link(cam); sc.camera = cam
    target = Vector((head_cx, head_cy, skull_top - 0.08))
    for i, yaw in enumerate([-90, -20, 0, 90]):  # front (camera at -Y), 3/4, side, straight back
        a = math.radians(yaw)
        cam.location = target + Vector((math.cos(a), math.sin(a), 0.12)) * 0.75
        cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
        sc.render.filepath = os.path.join(PHOTOS, f"{hat_name}_{i}.png")
        bpy.ops.render.render(write_still=True)

json.dump(results, open(os.path.join(OUTDIR, "hat_fit.json"), "w"), indent=1)
print("HAT FIT DONE", json.dumps(results, indent=1))













