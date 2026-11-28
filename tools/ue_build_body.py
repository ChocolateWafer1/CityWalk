"""
Builds the CityWalk full-body setup:
  * M_MetaHumanSkin_CityWalk: copy of Kellan's skin master, switched to Masked. Opacity hides
    (a) the archetype head that the full combined body carries in UV tile 0 (Kellan's own face mesh is used instead) and
    (b) skin under the worn garments via three body-mask texture parameters (white = visible).
  * MI_Body_Kellan_Full: Kellan's skin instance re-parented onto that master.
  * Marks the plugin metahuman_base_skel as compatible with the sample's skeleton so the retarget anim BP drives the full body.
Also dumps the T-shirt material parameters (checker investigation).
"""
import unreal

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
DST = "/Game/CityWalk/Character"
REPORT = r"C:\CityWalk\_scripts\out\build_body.txt"
lines = []
def log(s): lines.append(str(s)); unreal.log(f"BUILD_BODY: {s}")

def dup(src, dst):
    if EAL.does_asset_exist(dst):
        EAL.delete_asset(dst)
    return EAL.duplicate_asset(src, dst)

try:
    # 1) Masked skin master
    master = dup("/Game/MetaHumans/Common/Shared/Materials/M_MetaHumanSkin_Simplified", f"{DST}/M_MetaHumanSkin_CityWalk")
    master.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    master.set_editor_property("opacity_mask_clip_value", 0.5)

    X = -1800
    uv = MEL.create_material_expression(master, unreal.MaterialExpressionTextureCoordinate, X, 2000)
    u = MEL.create_material_expression(master, unreal.MaterialExpressionComponentMask, X + 200, 2000)
    u.set_editor_property("r", True); u.set_editor_property("g", False); u.set_editor_property("b", False); u.set_editor_property("a", False)
    MEL.connect_material_expressions(uv, "", u, "")
    sub = MEL.create_material_expression(master, unreal.MaterialExpressionSubtract, X + 400, 2000)
    sub.set_editor_property("const_b", 0.995)
    MEL.connect_material_expressions(u, "", sub, "A")
    mul = MEL.create_material_expression(master, unreal.MaterialExpressionMultiply, X + 600, 2000)
    mul.set_editor_property("const_b", 1000.0)
    MEL.connect_material_expressions(sub, "", mul, "A")
    body_region = MEL.create_material_expression(master, unreal.MaterialExpressionSaturate, X + 800, 2000)
    MEL.connect_material_expressions(mul, "", body_region, "")

    frac = MEL.create_material_expression(master, unreal.MaterialExpressionFrac, X + 200, 2200)
    MEL.connect_material_expressions(uv, "", frac, "")
    white = unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture")
    prev = body_region
    for i, name in enumerate(["BodyMask_Top", "BodyMask_Bottom", "BodyMask_Shoes"]):
        t = MEL.create_material_expression(master, unreal.MaterialExpressionTextureSampleParameter2D, X + 400, 2300 + i * 260)
        t.set_editor_property("parameter_name", name)
        t.set_editor_property("texture", white)
        t.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        MEL.connect_material_expressions(frac, "", t, "UVs")
        m = MEL.create_material_expression(master, unreal.MaterialExpressionMultiply, X + 1000 + i * 200, 2100 + i * 120)
        MEL.connect_material_expressions(prev, "", m, "A")
        MEL.connect_material_expressions(t, "R", m, "B")
        prev = m
    MEL.connect_material_property(prev, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    MEL.recompile_material(master)
    EAL.save_loaded_asset(master)
    log(f"master ok: {master.get_path_name()}")

    # 2) Instances: common simplified body MI -> new master, Kellan MI -> that
    common = dup("/Game/MetaHumans/Common/Body/Materials/MI_BodySynthesized_Simplified", f"{DST}/MI_BodyCommon_CityWalk")
    MEL.set_material_instance_parent(common, master)
    EAL.save_loaded_asset(common)
    kellan = dup("/Game/MetaHumans/Kellan/Body/Materials/MI_BodySynthesized_Simplified", f"{DST}/MI_Body_Kellan_Full")
    MEL.set_material_instance_parent(kellan, common)
    EAL.save_loaded_asset(kellan)
    log(f"instances ok: {kellan.get_path_name()} params={list(MEL.get_texture_parameter_names(kellan))[:6]}...")

    # 3) Skeleton compatibility (sample skeleton <-> MetaHuman plugin skeleton)
    gasp_skel = unreal.load_asset("/Game/MetaHumans/Common/Female/Medium/NormalWeight/Body/metahuman_base_skel")
    plug_skel = unreal.load_asset("/MetaHumanCharacter/Female/Medium/NormalWeight/Body/metahuman_base_skel")
    for a, b in [(gasp_skel, plug_skel), (plug_skel, gasp_skel)]:
        try:
            comp = list(a.get_editor_property("compatible_skeletons"))
            if b not in comp:
                comp.append(b)
                a.set_editor_property("compatible_skeletons", comp)
            EAL.save_loaded_asset(a)
            log(f"compatible: {a.get_path_name()} -> {[c.get_path_name() for c in comp]}")
        except Exception as e:
            log(f"compat err on {a.get_path_name() if a else None}: {e}")

    # 4) T-shirt material parameter dump
    for p in ["/Game/Outfits/OA_Crewneckt/OA_Crewneckt/OA_Crewneckt/Materials/Crewneckt/Male/M_m_top_crewneckt_nrm",
              "/Game/Outfits/OA_Crewneckt/OA_Tshirt3QSlv/OA_Tshirt3QSlv/Materials/M_bod01_crewtee"]:
        mi = unreal.load_asset(p)
        log(f"=== {p} parent={mi.get_editor_property('parent').get_path_name()}")
        for n in MEL.get_texture_parameter_names(mi):
            t = MEL.get_material_instance_texture_parameter_value(mi, n)
            log(f"   tex {n} = {t.get_path_name() if t else None}")
        for n in MEL.get_scalar_parameter_names(mi):
            v = MEL.get_material_instance_scalar_parameter_value(mi, n)
            if "print" in str(n).lower() or "strength" in str(n).lower() or "tiling" in str(n).lower():
                log(f"   scl {n} = {v}")
        for n in MEL.get_vector_parameter_names(mi):
            v = MEL.get_material_instance_vector_parameter_value(mi, n)
            log(f"   vec {n} = ({v.r:.3f},{v.g:.3f},{v.b:.3f})")
except Exception:
    import traceback; log(traceback.format_exc())
finally:
    open(REPORT, "w", encoding="utf-8").write("\n".join(lines))
