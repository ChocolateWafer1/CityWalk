"""
1) Make the full-body skin instances inherit the Masked blend mode (clear base-property overrides).
2) Audit every catalogue garment: cloth asset -> materials -> parent chain -> textures; report what is missing.
3) Repair Slim Jeans: re-parent its material onto the jeans master that ships in the sibling sub-package.
"""
import unreal, re
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
OUT = r"C:\CityWalk\_scripts\out\fix_materials.txt"
lines = []
def log(s): lines.append(str(s))

try:
    master = unreal.load_asset("/Game/CityWalk/Character/M_MetaHumanSkin_CityWalk")
    log(f"master blend={master.get_editor_property('blend_mode')}")
    for p in ["/Game/CityWalk/Character/MI_BodyCommon_CityWalk", "/Game/CityWalk/Character/MI_Body_Kellan_Full"]:
        mi = unreal.load_asset(p)
        bpo = mi.get_editor_property("base_property_overrides")
        log(f"{p} before: override_blend={bpo.get_editor_property('override_blend_mode')} blend={bpo.get_editor_property('blend_mode')}")
        bpo.set_editor_property("override_blend_mode", True)
        bpo.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        bpo.set_editor_property("override_opacity_mask_clip_value", True)
        bpo.set_editor_property("opacity_mask_clip_value", 0.5)
        mi.set_editor_property("base_property_overrides", bpo)
        MEL.update_material_instance(mi)
        EAL.save_loaded_asset(mi)
        bpo = mi.get_editor_property("base_property_overrides")
        log(f"   after: override_blend={bpo.get_editor_property('override_blend_mode')} blend={bpo.get_editor_property('blend_mode')}")

    # Repair slim jeans parent
    jm = unreal.load_asset("/Game/Outfits/Jeans_slm/Jeans_slm/Materials/Jeans_slm/M_btm_jeans_slm_custom")
    jmaster = unreal.load_asset("/Game/Outfits/Jeansakn/Jeansakn/Materials/M_jeans_nrm_custom_master")
    if jm and jmaster:
        log(f"slim jeans parent before={jm.get_editor_property('parent')}")
        MEL.set_material_instance_parent(jm, jmaster)
        EAL.save_loaded_asset(jm)
        log(f"slim jeans parent after={jm.get_editor_property('parent').get_path_name()}")
        for n in MEL.get_texture_parameter_names(jm):
            t = MEL.get_material_instance_texture_parameter_value(jm, n)
            log(f"   tex {n} = {t.get_path_name() if t else None}")

    # Audit
    cfg = open(r"C:\CityWalk\GameAnimationSample\Config\DefaultGame.ini", encoding="utf-8-sig").read()
    for cloth in re.findall(r'ClothAsset="([^".]+)\.', cfg):
        ca = unreal.load_asset(cloth)
        mats = ca.get_editor_property("materials") if ca else []
        problems = []
        seen = set()
        for sm in mats:
            mi = sm.get_editor_property("material_interface")
            if mi is None:
                problems.append(f"slot {sm.get_editor_property('material_slot_name')} has no material"); continue
            if mi.get_path_name() in seen: continue
            seen.add(mi.get_path_name())
            m = mi
            while isinstance(m, unreal.MaterialInstance):
                if m.get_editor_property("parent") is None:
                    problems.append(f"{m.get_name()} has no parent")
                for n in MEL.get_texture_parameter_names(m):
                    if MEL.get_material_instance_texture_parameter_value(m, n) is None:
                        problems.append(f"{m.get_name()}.{n} texture missing")
                m = m.get_editor_property("parent")
        log(f"{'OK ' if not problems else 'BAD'} {cloth.rsplit('/',1)[1]}  {problems[:4]}")
except Exception:
    import traceback; log(traceback.format_exc())
finally:
    open(OUT, "w", encoding="utf-8").write("\n".join(lines))
