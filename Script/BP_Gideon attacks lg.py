import os
import unreal

CONTENT_ROOT = r"C:\Users\dimpz\OneDrive\Documents\Unreal Projects\VC_LastRelic\Content"
GREYSTONE_DIR_DISK = r"C:\Users\dimpz\OneDrive\Documents\Unreal Projects\VC_LastRelic\Content\ModularGothicFantasyEnvironment\DEMO\ThirdPersonBP\Blueprints"
GREYSTONE_GAME_DIR = "/Game/ModularGothicFantasyEnvironment/DEMO/ThirdPersonBP/Blueprints"

TARGET_DIRS_REL = [
    r"Characters\Gideon\Abilities\Meteor",
    r"Characters\Gideon\Abilities\SecondaryAttack",
    r"Characters\Gideon\AI",
    r"Characters\Gideon\Animations",
    r"Characters\Gideon\Particles",
]

CANDIDATE_BTs = [
    "/Game/Characters/Gideon/AI/BT_GideonBoss",
    "/Game/AI/BT_GideonBoss",
]

CANDIDATE_BBs = [
    "/Game/Characters/Gideon/AI/BB_GideonBoss",
    "/Game/AI/BB_GideonBoss",
]


def ensure_folders():
    for rel in TARGET_DIRS_REL:
        os.makedirs(os.path.join(CONTENT_ROOT, rel), exist_ok=True)
    os.makedirs(GREYSTONE_DIR_DISK, exist_ok=True)
    unreal.log("Carpetas verificadas/creadas en disco.")


def get_asset_class_str(ad):
    class_path = getattr(ad, "asset_class_path", None)
    if class_path is not None:
        asset_name = getattr(class_path, "asset_name", None)
        if asset_name:
            return str(asset_name)
        return str(class_path)
    return str(getattr(ad, "asset_class", ""))


def load_asset_safe(path):
    if not path:
        return None
    if hasattr(unreal, "EditorAssetSubsystem"):
        sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
        if sub and sub.does_asset_exist(path):
            return sub.load_asset(path)
    if hasattr(unreal, "EditorAssetLibrary") and unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.EditorAssetLibrary.load_asset(path)
    if hasattr(unreal, "load_asset"):
        try:
            return unreal.load_asset(path)
        except Exception:
            return None
    return None


def find_assets_in_registry():
    found = {
        "gideon_bp": [],
        "greystone_bp": [],
        "bt": [],
        "bb": [],
        "services": [],
        "emitters": [],
    }
    if not hasattr(unreal, "AssetRegistryHelpers"):
        unreal.log_warning("AssetRegistryHelpers no disponible en este entorno.")
        return found

    reg = unreal.AssetRegistryHelpers.get_asset_registry()
    assets = reg.get_assets_by_path("/Game", recursive=True)

    for ad in assets:
        name = str(ad.asset_name)
        pkg = str(ad.package_path)
        full = f"{pkg}/{name}"
        low = full.lower()
        cls_str = get_asset_class_str(ad)
        cls_low = cls_str.lower()

        if "gideon" in low and ("bp_" in low or "character" in low or "boss" in low) and "meteor" not in low:
            found["gideon_bp"].append(full)

        if pkg.startswith(GREYSTONE_GAME_DIR) or ("greystone" in low and "bp_" in low):
            found["greystone_bp"].append(full)

        if name.startswith("BT_") or "BehaviorTree" in cls_str:
            found["bt"].append(full)

        if name.startswith("BB_") or "BlackboardData" in cls_str:
            found["bb"].append(full)

        if name.startswith("BTS_") or "BTService" in cls_str or "BTService" in low:
            found["services"].append(full)

        if "particle" in cls_low or "niagara" in cls_low or name.lower().startswith(("p_", "ns_", "ps_")):
            found["emitters"].append(f"{full} [{cls_str}]")

    return found


def fix_ai_setup():
    ensure_folders()
    found = find_assets_in_registry()

    unreal.log("=== AUDITORIA GIDEON AI vs GREYSTONE ===")
    for k, items in found.items():
        unreal.log(f"[{k}] ({len(items)}): {items[:15]}")

    bb = None
    for p in CANDIDATE_BBs + found["bb"]:
        bb = load_asset_safe(p)
        if bb:
            unreal.log(f"Blackboard cargado: {p}")
            break

    if bb:
        try:
            keys = bb.get_editor_property("keys")
            key_names = [str(k.get_editor_property("entry_name")) for k in keys] if keys else []
            unreal.log(f"Claves actuales en BB: {key_names}")
        except Exception as e:
            unreal.log_warning(f"No se pudieron leer las claves del BB via Python: {e}")

    bt = None
    for p in CANDIDATE_BTs + found["bt"]:
        bt = load_asset_safe(p)
        if bt:
            unreal.log(f"BehaviorTree cargado: {p}")
            break

    if bt and bb:
        try:
            cur_bb = bt.get_editor_property("blackboard_asset")
            if cur_bb != bb:
                bt.set_editor_property("blackboard_asset", bb)
                unreal.log("-> Se asigno el Blackboard al BehaviorTree.")
        except Exception as e:
            unreal.log_warning(f"No se pudo asignar BB al BT via Python: {e}")

    modified_assets = []
    for g_path in found["gideon_bp"]:
        g_asset = load_asset_safe(g_path)
        if not g_asset:
            continue
        try:
            gen_cls = g_asset.generated_class() if hasattr(g_asset, "generated_class") else None
            cdo = unreal.get_default_object(gen_cls) if gen_cls else None
            if cdo and hasattr(cdo, "ai_controller_class"):
                aic = cdo.get_editor_property("ai_controller_class")
                unreal.log(f"Gideon CDO ({g_path}) -> AIControllerClass: {aic}")
                if aic is None:
                    cdo.set_editor_property("ai_controller_class", unreal.AIController)
                    modified_assets.append(g_asset)
                    unreal.log("-> Se asigno AIController por defecto a Gideon.")
        except Exception as e:
            unreal.log_warning(f"Error revisando {g_path}: {e}")

    for asset in modified_assets:
        try:
            if hasattr(unreal, "BlueprintEditorLibrary"):
                unreal.BlueprintEditorLibrary.compile_blueprint(asset)
            if hasattr(unreal, "EditorAssetSubsystem"):
                sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
                if sub:
                    sub.save_loaded_asset(asset)
        except Exception as e:
            unreal.log_warning(f"No se pudo guardar {asset}: {e}")

    unreal.log("=== FIN DE AUDITORIA ===")


fix_ai_setup()