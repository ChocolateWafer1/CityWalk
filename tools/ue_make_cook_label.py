"""Create a PrimaryAssetLabel that forces the cooker to include every wardrobe asset referenced only from config."""
import unreal, re
INI = r"C:\CityWalk\GameAnimationSample\Config\DefaultGame.ini"
OUT = r"C:\CityWalk\_scripts\out\cook_label.txt"
cfg = open(INI, encoding="utf-8-sig").read()
section = re.search(r"\[/Script/CityWalk\.OutfitSettings\]([\s\S]*?)(?=\n\[|\Z)", cfg).group(1)
paths = sorted(set(re.findall(r'"?(/Game/[^".,)\s]+)\.[^".,)\s]+"?', section)))
paths.append("/Game/MetaHumans/Kellan/BP_Kellan")
assets, missing = [], []
for p in paths:
    a = unreal.load_asset(p)
    (assets if a else missing).append(a if a else p)
path = "/Game/CityWalk/PAL_CityWalkWardrobe"
if unreal.EditorAssetLibrary.does_asset_exist(path):
    unreal.EditorAssetLibrary.delete_asset(path)
label = unreal.AssetToolsHelpers.get_asset_tools().create_asset("PAL_CityWalkWardrobe", "/Game/CityWalk", unreal.PrimaryAssetLabel, None)
label.set_editor_property("explicit_assets", assets)
rules = label.get_editor_property("rules")
rules.set_editor_property("cook_rule", unreal.PrimaryAssetCookRule.ALWAYS_COOK)
rules.set_editor_property("priority", 10)
label.set_editor_property("rules", rules)
label.set_editor_property("label_assets_in_my_directory", False)
unreal.EditorAssetLibrary.save_loaded_asset(label)
open(OUT, "w", encoding="utf-8").write(f"label assets: {len(assets)}\nmissing: {missing}\n" + "\n".join(a.get_path_name() for a in assets))
