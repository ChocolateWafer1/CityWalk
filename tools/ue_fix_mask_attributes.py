"""Route the opacity-mask chain through the material-attributes pipeline of the CityWalk skin master."""
import unreal
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
OUT = r"C:\CityWalk\_scripts\out\mask_attr_fix.txt"
lines = []
m = unreal.load_asset("/Game/CityWalk/Character/M_MetaHumanSkin_CityWalk")
attrs_src = MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_MATERIAL_ATTRIBUTES)
mask_src = MEL.get_material_property_input_node(m, unreal.MaterialProperty.MP_OPACITY_MASK)
lines.append(f"attributes source: {attrs_src}  mask source: {mask_src}")
brk = MEL.create_material_expression(m, unreal.MaterialExpressionBreakMaterialAttributes, 600, 0)
mk = MEL.create_material_expression(m, unreal.MaterialExpressionMakeMaterialAttributes, 900, 0)
src_out = ""
lines.append(f"connect attrs->break: {MEL.connect_material_expressions(attrs_src, src_out, brk, '')}")
names = ["BaseColor", "Metallic", "Specular", "Roughness", "Anisotropy", "EmissiveColor", "Opacity", "Normal", "Tangent",
         "WorldPositionOffset", "SubsurfaceColor", "ClearCoat", "ClearCoatRoughness", "AmbientOcclusion", "Refraction",
         "PixelDepthOffset", "ShadingModel", "Displacement"] + [f"CustomizedUV{i}" for i in range(8)]
for n in names:
    ok = MEL.connect_material_expressions(brk, n, mk, n)
    lines.append(f"  {n}: {ok}")
lines.append(f"mask -> make.OpacityMask: {MEL.connect_material_expressions(mask_src, '', mk, 'OpacityMask')}")
lines.append(f"make -> root: {MEL.connect_material_property(mk, '', unreal.MaterialProperty.MP_MATERIAL_ATTRIBUTES)}")
MEL.recompile_material(m)
EAL.save_loaded_asset(m)
lines.append("saved")
open(OUT, "w", encoding="utf-8").write("\n".join(str(x) for x in lines))
