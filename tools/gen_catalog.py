"""Regenerates the [/Script/CityWalk.OutfitSettings] section of DefaultGame.ini (and verifies every asset exists)."""
import re, sys, os

PROJ = r"C:\CityWalk\GameAnimationSample"
INI = os.path.join(PROJ, "Config", "DefaultGame.ini")
O = "/Game/Outfits"
missing = []

def exists(path):
    f = os.path.join(PROJ, "Content", path[len("/Game/"):].replace("/", os.sep) + ".uasset")
    if not os.path.exists(f):
        missing.append(path)
    return path

def obj(path):
    exists(path)
    return f'"{path}.{path.rsplit("/", 1)[1]}"'

def col(rgb):
    r, g, b = rgb
    return f"(R={r:.4f},G={g:.4f},B={b:.4f},A=1.0)"

def item(slot, name, cloth=None, mask=None, material=None, colors=None, static=None, offset=None, bone="head", hide_hair=False):
    parts = [f'DisplayName="{name}"']
    if cloth: parts.append(f"ClothAsset={obj(cloth)}")
    if static: parts.append(f"StaticMesh={obj(static)}")
    if material: parts.append(f"Materials=({obj(material)})")
    if colors:
        parts.append("Colors=(" + ",".join(f'(Parameter="{p}",Value={col(v)})' for p, v in colors) + ")")
    if mask: parts.append(f"BodyMask={obj(mask)}")
    if static:
        parts.append(f'AttachBone="{bone}"')
        if offset:
            (tx, ty, tz), (qx, qy, qz, qw), s = offset
            parts.append(f"AttachOffset=(Rotation=(X={qx},Y={qy},Z={qz},W={qw}),Translation=(X={tx},Y={ty},Z={tz}),Scale3D=(X={s},Y={s},Z={s}))")
        if hide_hair: parts.append("bHideHair=True")
    return f"+{slot}=(" + ",".join(parts) + ")"

HEATHER = (0.20, 0.20, 0.20)
def solid(rgb):  # Epic's fabric material is two-tone by default (body / sleeves); real tees are one colour
    return [("diffuse_color_1", rgb), ("diffuse_color_2", rgb)]
WHITE, BLACK, NAVY, OLIVE, CHARCOAL, OATMEAL = (0.62, 0.62, 0.60), (0.018, 0.018, 0.02), (0.022, 0.034, 0.085), (0.045, 0.05, 0.028), (0.045, 0.045, 0.048), (0.33, 0.28, 0.21)

catalogue = [
    item("Tops", "Crew Neck T-Shirt", f"{O}/OA_Crewneckt/OA_Crewneckt/ClothAssets/CA_Crewneckt_m_med_nrw",
         f"{O}/OA_Crewneckt/OA_Crewneckt/Materials/f_bodymask_top_crewneckt_nrm", colors=solid(WHITE)),
    item("Tops", "Tucked T-Shirt", f"{O}/OA_CrewnecktTk/OA_CrewnecktTk/ClothAssets/CA_CrewnecktT_m_med_nrw",
         f"{O}/OA_CrewnecktTk/OA_CrewnecktTk/Materials/Textures/f_bodymask_top_crewneckt_nrm", colors=solid(BLACK)),
    item("Tops", "3/4 Sleeve Tee", f"{O}/OA_Tshirt3QSlv/OA_Tshirt3QSlv/ClothAssets/CA_Tshirt3QSlv_m_med_nrw",
         f"{O}/OA_Tshirt3QSlv/OA_Tshirt3QSlv/Materials/f_med_nrw_bodymask_Tshirt3qsl", colors=solid(NAVY)),
    item("Tops", "Long Sleeve Tee", f"{O}/OA_TshirtLngSlv/OA_TshirtLngSlv/ClothAssets/CA_TshirtLngSlv_m_med_nrw",
         f"{O}/OA_TshirtLngSlv/OA_TshirtLngSlv/Materials/f_med_nrw_bodymask_TshirtLngSlv", colors=solid(HEATHER)),
    item("Tops", "Long Sleeve, Cuffed", f"{O}/OA_TshirtLngCufSlv/OA_TshirtLngCufSlv/ClothAssets/CA_TshirtLngCufSlv_m_med_nrw",
         f"{O}/OA_TshirtLngCufSlv/OA_TshirtLngCufSlv/Materials/f_med_nrw_bodymask_TshirtLngCufSLV", colors=solid(OLIVE)),
    item("Tops", "Sleeves Pushed Up", f"{O}/OA_TshirtPushCufSlv/OA_TshirtPushCufSlv/ClothAssets/CA_TshirtPushCufSlv_m_med_nrw",
         f"{O}/OA_TshirtPushCufSlv/OA_TshirtPushCufSlv/Materials/f_med_nrw_bodymask_TsirtPushCufSlv", colors=solid(WHITE)),
    item("Tops", "Tucked Long Sleeve", f"{O}/OA_TshirtTkLngSlv/OA_TshirtTkLngSlv/ClothAssets/CA_TshirtTkLngSlv_m_med_nrw",
         f"{O}/OA_TshirtTkLngSlv/OA_TshirtTkLngSlv/Materials/Textures/bodymask_TshirtTkLngSlv", colors=solid(CHARCOAL)),
    item("Tops", "Hoodie", f"{O}/Hoodie/Hoodie/ClothAssets/CA_hoodie_m_med_nrw",
         f"{O}/Hoodie/Hoodie/Materials/Textures/f_bodymask_top_hoodie",
         colors=[("diffuse_color_1", HEATHER), ("diffuse_color_2", HEATHER)]),
    item("Tops", "Knit Sweater", f"{O}/Sweater/Sweater/ClothAssets/CA_sweater_m_med_nrw",
         f"{O}/Sweater/Sweater/Materials/Textures/m_bodymask_top_sweater", colors=solid(OATMEAL)),

    item("Bottoms", "Jeans", f"{O}/Jeans/Jeans/ClothAssets/CA_jeans_m_med_nrw",
         f"{O}/Jeans/Jeans/Materials/Textures/m_bodymask_btm_jeans"),
    item("Bottoms", "Slim Jeans", f"{O}/Jeans_slm/Jeans_slm/ClothAssets/CA_jeans_slm_m_med_nrw",
         f"{O}/Jeans_slm/Jeans_slm/Materials/Textures/m_bodymask_btm_jeans_slm"),
    item("Bottoms", "Denim Shorts", f"{O}/Jeansakn/Jeansakn/ClothAssets/CA_Jeansakn_m_med_nrw",
         f"{O}/Jeansakn/Jeansakn/Materials/Textures/f_bodymask_bot_jeansakn_slm"),
    item("Bottoms", "Dark Slim Jeans", f"{O}/Jeansmcf/Jeansmcf/ClothAssets/CA_jeansmcf_m_med_nrw",
         f"{O}/Jeansmcf/Jeansmcf/Materials/Textures/Jeansmcf_bodymask"),
    item("Bottoms", "Cargo Pants", f"{O}/Cargopants/Cargopants/ClothAssets/CA_Cargopants_m_med_nrw",
         f"{O}/Cargopants/Cargopants/Materials/Textures/f_bodymask_bot_cargopants"),
    item("Bottoms", "Shorts", f"{O}/Shorts/Shorts/ClothAssets/CA_shorts_m_med_nrw",
         f"{O}/Shorts/Shorts/Materials/Textures/f_bodymask_btm_shorts"),

    item("Shoes", "Running Shoes", f"{O}/RunningShoes/Runningshoes/ClothAssets/CA_runningshoes_m_med_nrw",
         f"{O}/RunningShoes/Runningshoes/Materials/Textures/f_bodymask_shs_runningshoes"),
    item("Shoes", "Casual Sneakers", f"{O}/CasualSneakers/CasualSneakers/ClothAssets/CA_casualsneakers_m_med_nrw",
         f"{O}/CasualSneakers/CasualSneakers/Materials/Textures/m_bodymask_shs_casualsneakers"),
    item("Shoes", "High-Tops", f"{O}/Hightop/Hightop/ClothAssets/CA_hightop_m_med_nrw",
         f"{O}/Hightop/Hightop/Materials/Textures/m_bodymask_shs_hightop"),
    item("Shoes", "Work Boots", f"{O}/Boots/Boots/ClothAssets/CA_Boots_m_med_nrw",
         f"{O}/Boots/Boots/Materials/Textures/f_bodymask_shs_boots"),
    item("Shoes", "Chelsea Boots", f"{O}/Chelseaboots/Chelseaboots/ClothAssets/CA_chelseaboots_m_med_nrw",
         f"{O}/Chelseaboots/Chelseaboots/Materials/Textures/m_bodymask_shs_chelseaboots"),
]

HATS_FILE = os.path.join(os.path.dirname(__file__), "hats_catalog.txt")
hats = [l.strip() for l in open(HATS_FILE, encoding="utf-8")] if os.path.exists(HATS_FILE) else []

header = [
    "[/Script/CityWalk.OutfitSettings]",
    "VisualOverrideClass=/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C",
    "VisualOverrideComponentName=VisualOverride",
    "BodyComponentName=Body",
    "TopComponentName=Torso",
    "BottomComponentName=Legs",
    "ShoesComponentName=Feet",
    "+HairComponentNames=Hair",
    "DefaultSelection=(Top=0,Bottom=0,Shoes=0,Hat=-1)",
    "BodyMeshOverride=" + obj("/Game/CityWalk/Character/SKM_Body_Headless").strip('"'),
    "+BodyMaterialOverrides=" + obj("/Game/CityWalk/Character/MI_Body_Kellan_Full").strip('"'),
    "+BodyMaskParameters=BodyMask_Top",
    "+BodyMaskParameters=BodyMask_Bottom",
    "+BodyMaskParameters=BodyMask_Shoes",
]

text = open(INI, encoding="utf-8-sig").read()
text = re.sub(r"\n*\[/Script/CityWalk\.OutfitSettings\][\s\S]*?(?=\n\[|\Z)", "", text).rstrip() + "\n\n"
text += "\n".join(header + catalogue + hats) + "\n"
open(INI, "w", encoding="utf-8").write(text)
print(f"Wrote {len(catalogue)} garments + {len(hats)} hats")
if missing:
    print("MISSING ASSETS:")
    for m in missing: print("  ", m)



