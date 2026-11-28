"""Import the fitted hats (GLB) into /Game/CityWalk/Hats and write the hat catalogue lines (mesh-space placement)."""
import unreal, json, os
FIT = r"C:\CityWalk\_assets_raw\hats_fitted\hat_fit.json"
CATALOG = r"C:\CityWalk\_scripts\hats_catalog.txt"
REPORT = r"C:\CityWalk\_scripts\out\import_hats.txt"
NAMES = {"BaseballCap": "Baseball Cap", "Beanie": "Knit Beanie", "BucketHat": "Bucket Hat"}
fit = json.load(open(FIT, encoding="utf-8-sig"))
lines, report = [], []
tools = unreal.AssetToolsHelpers.get_asset_tools()
reg = unreal.AssetRegistryHelpers.get_asset_registry()
for key in ["BaseballCap", "Beanie", "BucketHat"]:
    f = fit.get(key)
    if not f: continue
    dest = f"/Game/CityWalk/Hats/{key}"
    if unreal.EditorAssetLibrary.does_directory_exist(dest):
        unreal.EditorAssetLibrary.delete_directory(dest)
    task = unreal.AssetImportTask()
    task.filename = f["file"]
    task.destination_path = dest
    task.automated = True
    task.replace_existing = True
    task.save = True
    tools.import_asset_tasks([task])
    meshes = [a for a in reg.get_assets_by_path(dest, recursive=True) if str(a.asset_class_path.asset_name) == "StaticMesh"]
    report.append(f"{key}: imported {task.imported_object_paths} meshes={[str(m.package_name) for m in meshes]}")
    if not meshes: continue
    mesh_path = str(meshes[0].package_name)
    sm = unreal.load_asset(mesh_path)
    # no collision needed; nanite off (small, skinned-adjacent prop); keep LODs auto
    try:
        sm.set_editor_property("light_map_resolution", 64)
    except Exception: pass
    try:  # small prop: plain mesh rendering (Nanite would need Nanite usage on every imported material)
        ns = sm.get_editor_property("nanite_settings"); ns.set_editor_property("enabled", False)
        sm.set_editor_property("nanite_settings", ns)
    except Exception as e:
        report.append(f"  nanite off failed: {e}")
    unreal.EditorAssetLibrary.save_asset(mesh_path)
    t = f["ue_translation_cm"]; q = f["ue_rotation_quat_xyzw"]
    sc = f.get("scale_xyz") or [f.get("scale", 1.0)] * 3
    name = mesh_path.rsplit("/", 1)[1]
    lines.append(f'+Hats=(DisplayName="{NAMES[key]}",StaticMesh="{mesh_path}.{name}",AttachBone="head",'
                 f'AttachOffset=(Rotation=(X={q[0]:.6f},Y={q[1]:.6f},Z={q[2]:.6f},W={q[3]:.6f}),'
                 f'Translation=(X={t[0]:.4f},Y={t[1]:.4f},Z={t[2]:.4f}),Scale3D=(X={sc[0]:.5f},Y={sc[1]:.5f},Z={sc[2]:.5f})),'
                 f'bAttachOffsetInMeshSpace=True)')
open(CATALOG, "w", encoding="utf-8").write("\n".join(lines) + "\n")
open(REPORT, "w", encoding="utf-8").write("\n".join(report))

