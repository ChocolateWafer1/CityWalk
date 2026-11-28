import unreal
OUT = r"C:\CityWalk\_scripts\out\move_unused.txt"
EAL = unreal.EditorAssetLibrary
L = []
tools = unreal.AssetToolsHelpers.get_asset_tools()
data = []
for n in ["BP_Echo", "BP_Twinblast"]:
    src = f"/Game/Blueprints/RetargetedCharacters/{n}"
    a = EAL.load_asset(src)
    if a:
        data.append(unreal.AssetRenameData(a, "/Game/CityWalkUnused", n))
L.append(f"rename ok: {tools.rename_assets(data)}")
# Fix up the redirectors left behind so referencers (GM_Sandbox) point at the new location
reg = unreal.AssetRegistryHelpers.get_asset_registry()
redirs = [EAL.load_asset(str(x.package_name)) for x in reg.get_assets_by_path("/Game/Blueprints/RetargetedCharacters", recursive=False)
          if str(x.asset_class_path.asset_name) == "ObjectRedirector"]
redirs = [r for r in redirs if r]
L.append(f"redirectors: {len(redirs)}")
if redirs:
    tools.fixup_referencers(redirs)
for p in ["/Game/CityWalkUnused/BP_Echo", "/Game/CityWalkUnused/BP_Twinblast", "/Game/Blueprints/RetargetedCharacters/BP_Echo", "/Game/Blueprints/RetargetedCharacters/BP_Twinblast"]:
    L.append(f"{p}: exists={EAL.does_asset_exist(p)}")
L.append("GM_Sandbox deps referencing unused: " + str([str(d) for d in reg.get_dependencies("/Game/Blueprints/GM_Sandbox", unreal.AssetRegistryDependencyOptions()) if "Echo" in str(d) or "Twinblast" in str(d)]))
open(OUT, "w").write("\n".join(L))
