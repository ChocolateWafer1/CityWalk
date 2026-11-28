"""Build clean PBR materials for the imported hats (the glTF importer mis-wired them) + report what it created."""
import unreal
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
OUT = r"C:\CityWalk\_scripts\out\hat_mats.txt"
log = []
reg = unreal.AssetRegistryHelpers.get_asset_registry()

# 1) Simple textured master: BaseColor (sRGB), Normal, Roughness/AO/Metal via separate texture params.
mpath = "/Game/CityWalk/Hats/M_HatFabric"
if EAL.does_asset_exist(mpath): EAL.delete_asset(mpath)
m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_HatFabric", "/Game/CityWalk/Hats", unreal.Material, unreal.MaterialFactoryNew())
def tex(name, x, y, sampler):
    t = MEL.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
    t.set_editor_property("parameter_name", name)
    t.set_editor_property("sampler_type", sampler)
    t.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture") if sampler != unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL else unreal.load_asset("/Engine/EngineMaterials/DefaultNormal"))
    return t
bc = tex("BaseColor", -600, -200, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
nm = tex("Normal", -600, 100, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
rg = tex("Roughness", -600, 400, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
tint = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -600, -450)
tint.set_editor_property("parameter_name", "Tint"); tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
mul = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, -250)
MEL.connect_material_expressions(bc, "RGB", mul, "A"); MEL.connect_material_expressions(tint, "", mul, "B")
MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(nm, "RGB", unreal.MaterialProperty.MP_NORMAL)
rmul = MEL.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 400)
rmul.set_editor_property("const_b", 1.0)
rsc = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -600, 650)
rsc.set_editor_property("parameter_name", "RoughnessScale"); rsc.set_editor_property("default_value", 1.0)
MEL.connect_material_expressions(rg, "R", rmul, "A"); MEL.connect_material_expressions(rsc, "", rmul, "B")
MEL.connect_material_property(rmul, "", unreal.MaterialProperty.MP_ROUGHNESS)
spec = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 600); spec.set_editor_property("r", 0.35)
MEL.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)
m.set_editor_property("used_with_static_lighting", False)
MEL.recompile_material(m); EAL.save_loaded_asset(m)

def textures_in(folder):
    return {str(a.asset_name): unreal.load_asset(str(a.package_name)) for a in reg.get_assets_by_path(folder, recursive=True)
            if str(a.asset_class_path.asset_name) == "Texture2D"}

def describe_existing(folder):
    for a in reg.get_assets_by_path(folder, recursive=True):
        if str(a.asset_class_path.asset_name) in ("MaterialInstanceConstant", "Material") and "M_HatFabric" not in str(a.asset_name):
            mi = unreal.load_asset(str(a.package_name))
            try:
                names = MEL.get_texture_parameter_names(mi)
                log.append(f"  {a.asset_name}: " + ", ".join(f"{n}={(MEL.get_material_instance_texture_parameter_value(mi, n).get_name() if MEL.get_material_instance_texture_parameter_value(mi, n) else None)}" for n in names))
            except Exception as e:
                log.append(f"  {a.asset_name}: {e}")

def make_mi(name, folder, base, normal, rough, srgb_fix=True):
    path = f"{folder}/{name}"
    if EAL.does_asset_exist(path): EAL.delete_asset(path)
    mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, m)
    if base:
        base.set_editor_property("srgb", True); EAL.save_loaded_asset(base)
        MEL.set_material_instance_texture_parameter_value(mi, "BaseColor", base)
    if normal:
        normal.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        normal.set_editor_property("srgb", False); EAL.save_loaded_asset(normal)
        MEL.set_material_instance_texture_parameter_value(mi, "Normal", normal)
    if rough:
        rough.set_editor_property("srgb", False); EAL.save_loaded_asset(rough)
        MEL.set_material_instance_texture_parameter_value(mi, "Roughness", rough)
    EAL.save_loaded_asset(mi)
    return mi

# 2) Bucket hat: textures are clearly named.
bfold = "/Game/CityWalk/Hats/BucketHat"
log.append("BucketHat existing materials:"); describe_existing(bfold)
bt = textures_in(bfold)
log.append(f"BucketHat textures: {list(bt)}")
pick = lambda d, key: next((v for k, v in d.items() if key in k), None)
bmi = make_mi("MI_BucketHat", bfold, pick(bt, "Base"), pick(bt, "Norm"), pick(bt, "Roug"))

# 3) Cap: identify textures by what the importer's material bound them to.
cfold = "/Game/CityWalk/Hats/BaseballCap"
log.append("Cap existing materials:"); describe_existing(cfold)
ct = textures_in(cfold)
log.append("Cap textures: " + ", ".join(f"{k}(srgb={v.get_editor_property('srgb')},comp={v.get_editor_property('compression_settings')},{v.blueprint_get_size_x()}px)" for k, v in ct.items()))

# Assign MI to bucket hat mesh slots
for folder, mi in [(bfold, bmi)]:
    for a in reg.get_assets_by_path(folder, recursive=True):
        if str(a.asset_class_path.asset_name) == "StaticMesh":
            sm = unreal.load_asset(str(a.package_name))
            for i in range(len(sm.get_editor_property("static_materials"))):
                sm.set_material(i, mi)
            EAL.save_loaded_asset(sm)
            log.append(f"assigned {mi.get_name()} to {a.asset_name}")
open(OUT, "w", encoding="utf-8").write("\n".join(log))
