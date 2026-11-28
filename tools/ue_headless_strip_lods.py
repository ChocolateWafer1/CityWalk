import unreal
OUT = r"C:\CityWalk\_scripts\out\headless_lods.txt"
sub = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
m = unreal.load_asset("/Game/CityWalk/Character/SKM_Body_Headless")
lines = [f"loaded {m}", f"lods before {sub.get_lod_count(m)}"]
n = sub.get_lod_count(m)
if n > 1:
    lines.append(f"remove: {sub.remove_lods(m, list(range(1, n)))}")
unreal.EditorAssetLibrary.save_loaded_asset(m)
lines.append(f"lods after {sub.get_lod_count(m)}")
open(OUT, "w").write("\n".join(lines))
