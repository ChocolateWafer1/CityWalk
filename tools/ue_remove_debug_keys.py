"""Removes the Game Animation Sample's debug bindings (swap pawn/character, teleport, ragdoll, takedown) from IMC_Sandbox."""
import unreal
OUT = r"C:\CityWalk\_scripts\out\keys.txt"
DEBUG_ACTIONS = {"IA_NextPawn", "IA_NextVisualOverride", "IA_TeleportToTarget", "IA_TriggerRagdoll", "IA_Takedown"}
imc = unreal.load_asset("/Game/Input/IMC_Sandbox")
removed = []
for m in list(imc.get_editor_property("default_key_mappings").get_editor_property("mappings")):
    a = m.get_editor_property("action")
    k = m.get_editor_property("key")
    if a and a.get_name() in DEBUG_ACTIONS:
        imc.unmap_key(a, k)
        removed.append(f"{a.get_name()} = {k.get_editor_property('key_name')}")
unreal.EditorAssetLibrary.save_loaded_asset(imc)
left = []
for m in imc.get_editor_property("default_key_mappings").get_editor_property("mappings"):
    a = m.get_editor_property("action")
    left.append(f"{a.get_name() if a else None} = {m.get_editor_property('key').get_editor_property('key_name')}")
open(OUT, "w").write("REMOVED:\n" + "\n".join(removed) + "\n\nREMAINING:\n" + "\n".join(left))
