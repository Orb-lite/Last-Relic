import os
import unreal

CONTENT_ROOT = r"C:\Users\dimpz\OneDrive\Documents\Unreal Projects\VC_LastRelic\Content"
GREYSTONE_DIR_DISK = r"C:\Users\dimpz\OneDrive\Documents\Unreal Projects\VC_LastRelic\Content\ModularGothicFantasyEnvironment\DEMO\ThirdPersonBP\Blueprints"

TARGET_DIRS_REL = [
    r"Characters\Gideon\Abilities\Meteor",
    r"Characters\Gideon\Abilities\SecondaryAttack",
    r"Characters\Gideon\AI",
    r"Characters\Gideon\Animations",
    r"Characters\Gideon\Particles",
]

TARGET_ASSETS = {
    "meteor_bp": ("/Game/Characters/Gideon/Abilities/Meteor", "BP_GideonMeteor"),
    "attack2_bp": ("/Game/Characters/Gideon/Abilities/SecondaryAttack", "BP_GideonAttack2"),
    "bt_boss": ("/Game/Characters/Gideon/AI", "BT_GideonBoss"),
    "bb_boss": ("/Game/Characters/Gideon/AI", "BB_GideonBoss"),
    "service_greystone": ("/Game/Characters/Gideon/AI", "BTS_UpdateGreystone"),
}


def ensure_disk_folders():
    for rel in TARGET_DIRS_REL:
        full_path = os.path.join(CONTENT_ROOT, rel)
        os.makedirs(full_path, exist_ok=True)
    os.makedirs(GREYSTONE_DIR_DISK, exist_ok=True)
    unreal.log("Carpetas verificadas y creadas en disco.")


def get_asset_registry():
    if hasattr(unreal, "AssetRegistryHelpers"):
        return unreal.AssetRegistryHelpers.get_asset_registry()
    return None


def scan_project_assets():
    registry = get_asset_registry()
    if not registry:
        unreal.log_warning("AssetRegistryHelpers no disponible.")
        return []

    all_assets = registry.get_assets_by_path("/Game", recursive=True)
    keywords = ("gideon", "meteor", "greystone", "bt_", "bb_", "bts_", "death", "attack", "anim")
    emitters = []
    matched = []

    for asset_data in all_assets:
        pkg_path = str(asset_data.package_path)
        asset_name = str(asset_data.asset_name)
        asset_class = str(asset_data.asset_class_path.asset_name) if hasattr(asset_data, "asset_class_path") else str(asset_data.asset_class)
        full_lower = f"{pkg_path}/{asset_name} {asset_class}".lower()

        if "particle" in asset_class.lower() or "niagara" in asset_class.lower() or asset_name.lower().startswith(("p_", "ns_", "ps_")):
            emitters.append(f"{pkg_path}/{asset_name} [{asset_class}]")

        if any(k in full_lower for k in keywords):
            matched.append(f"{pkg_path}/{asset_name} [{asset_class}]")

    unreal.log(f"--- ASSETS RELACIONADOS ENCONTRADOS ({len(matched)}) ---")
    for item in sorted(matched)[:120]:
        unreal.log(item)

    unreal.log(f"--- EMITTERS DISPONIBLES ({len(emitters)}) ---")
    for em in sorted(emitters):
        unreal.log(em)

    return emitters


def create_blueprint_if_missing(package_path: str, asset_name: str, parent_class):
    full_game_path = f"{package_path}/{asset_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(full_game_path) if hasattr(unreal, "EditorAssetLibrary") else False:
        unreal.log(f"Ya existe: {full_game_path}")
        return unreal.load_asset(full_game_path)

    if hasattr(unreal, "AssetToolsHelpers"):
        asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("ParentClass", parent_class)
        created = asset_tools.create_asset(asset_name, package_path, unreal.Blueprint, factory)
        if created:
            unreal.log(f"Creado Blueprint: {full_game_path}")
        return created
    return None


ensure_disk_folders()
scan_project_assets()

if hasattr(unreal, "EditorAssetLibrary"):
    pkg, name = TARGET_ASSETS["meteor_bp"]
    create_blueprint_if_missing(pkg, name, unreal.Actor)
    pkg2, name2 = TARGET_ASSETS["attack2_bp"]
    create_blueprint_if_missing(pkg2, name2, unreal.Actor)