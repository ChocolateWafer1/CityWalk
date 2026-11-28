"""
Builds SKM_Body_Headless: the MetaHuman full combined body with the archetype head (UV tile U0) physically removed.
The masked skin material used to hide that head, but the hidden head still overlapped Kellan's own face mesh,
which covered his eyes with grey patches. Removing the triangles fixes it for good (and saves ~12k verts).
"""
import unreal, traceback
EAL = unreal.EditorAssetLibrary
GS = unreal.GeometryScript_AssetUtils
Q = unreal.GeometryScript_MeshQueries
E = unreal.GeometryScript_MeshEdits
L = unreal.GeometryScript_List
SRC = "/Game/Outfits/Shorts/Shorts/meshes/m_med_nrw_CombinedSkelMesh"
DST = "/Game/CityWalk/Character/SKM_Body_Headless"
OUT = r"C:\CityWalk\_scripts\out\headless_body.txt"
lines = []
def log(s): lines.append(str(s)); unreal.log(f"HEADLESS: {s}")
def pick(res, cls):
    if isinstance(res, cls): return res
    if isinstance(res, tuple):
        for r in res:
            if isinstance(r, cls): return r
    return None
def pick_int(res):
    if isinstance(res, int): return res
    if isinstance(res, tuple):
        for r in res:
            if isinstance(r, int) and not isinstance(r, bool): return r
    return None

try:
    if EAL.does_asset_exist(DST):
        EAL.delete_asset(DST)
    dst = EAL.duplicate_asset(SRC, DST)
    sub = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
    num_lods = sub.get_lod_count(dst)
    log(f"duplicated, lods={num_lods}")

    for lod in range(1):
        mesh = unreal.DynamicMesh()
        read_opts = unreal.GeometryScriptCopyMeshFromAssetOptions()
        read_lod = unreal.GeometryScriptMeshReadLOD()
        read_lod.set_editor_property("lod_index", lod)
        rr = GS.copy_mesh_from_skeletal_mesh(dst, mesh, read_opts, read_lod); log(f"  read result: {rr}"); mesh = pick(rr, unreal.DynamicMesh) or mesh; outcome = pick(rr, unreal.GeometryScriptOutcomePins)
        if outcome != unreal.GeometryScriptOutcomePins.SUCCESS:
            log(f"lod{lod}: read failed {outcome}"); continue
        tri_list = pick(Q.get_all_triangle_i_ds(mesh), unreal.GeometryScriptIndexList)
        tris = L.convert_index_list_to_array(tri_list)
        kill = []
        for t in tris:
            a, b, c, valid = Q.get_triangle_u_vs(mesh, 0, t)
            if valid and (a.x + b.x + c.x) / 3.0 < 1.0:
                kill.append(t)
        before = Q.get_vertex_count(mesh)
        kill_list = L.convert_array_to_index_list(kill, unreal.GeometryScriptIndexType.TRIANGLE)
        rr = E.delete_triangles_from_mesh(mesh, kill_list); ndel = pick_int(rr); mesh = pick(rr, unreal.DynamicMesh) or mesh
        mesh = pick(unreal.GeometryScript_MeshRepair.compact_mesh(mesh), unreal.DynamicMesh) or mesh
        log(f"lod{lod}: tris {len(tris)} -> removed {ndel}; verts {before} -> {Q.get_vertex_count(mesh)}")

        wopts = unreal.GeometryScriptCopyMeshToAssetOptions()
        for k, v in [("enable_recompute_normals", False), ("enable_recompute_tangents", False),
                     ("enable_remove_degenerates", False), ("replace_materials", False), ("emit_transaction", False)]:
            try: wopts.set_editor_property(k, v)
            except Exception as e: log(f"  opt {k}: {e}")
        wlod = unreal.GeometryScriptMeshWriteLOD()
        wlod.set_editor_property("lod_index", lod)
        res = GS.copy_mesh_to_skeletal_mesh(mesh, dst, wopts, wlod)
        log(f"  write lod{lod}: {res}")

    # Keep only LOD0. Lower LODs written back by Geometry Script lose their required-bone lists, so the anim pose
    # freezes in the reference pose whenever the camera is far enough to pick LOD1+ (sprint, slide). One 30k-vertex
    # body for the single player character is cheap.
    if num_lods > 1:
        log(f"remove lods 1..{num_lods - 1}: {sub.remove_lods(dst, list(range(1, num_lods)))}")
    EAL.save_loaded_asset(dst)
    log(f"saved {dst.get_path_name()}  lods={sub.get_lod_count(dst)}")
    # Export LOD0 for an offline UV/position check.
    opts = unreal.GLTFExportOptions()
    opts.set_editor_property("bake_material_inputs", unreal.GLTFMaterialBakeMode.DISABLED)
    ok = unreal.GLTFExporter.export_to_gltf(dst, r"C:\CityWalk\_scripts\out\gltf\headless_body.gltf", opts, set())
    log(f"gltf export: {ok}")
except Exception:
    log(traceback.format_exc())
finally:
    open(OUT, "w", encoding="utf-8").write("\n".join(lines))


