"""Export skeletal meshes to glTF (no material baking) for offline inspection in Blender."""
import unreal, os
OUTDIR = r"C:\CityWalk\_scripts\out\gltf"
os.makedirs(OUTDIR, exist_ok=True)
opts = unreal.GLTFExportOptions()
for prop, val in [("bake_material_inputs", unreal.GLTFMaterialBakeMode.DISABLED), 
                  ("export_vertex_skin_weights", True), ("export_level_of_detail", 0)]:
    if val is None: continue
    try:
        opts.set_editor_property(prop, val)
    except Exception as e:
        unreal.log_warning(f"opt {prop}: {e}")
for path, name in [("/Game/Outfits/Shorts/Shorts/meshes/m_med_nrw_CombinedSkelMesh", "combined_m_med_nrw"),
                   ("/Game/MetaHumans/Kellan/Male/Medium/NormalWeight/Body/m_med_nrw_body", "kellan_body_cut"),
                   ("/Game/MetaHumans/Kellan/Face/Kellan_FaceMesh", "kellan_face")]:
    asset = unreal.EditorAssetLibrary.load_asset(path)
    ok = unreal.GLTFExporter.export_to_gltf(asset, os.path.join(OUTDIR, name + ".gltf"), opts, set())
    unreal.log(f"GLTF {name}: {ok}")

