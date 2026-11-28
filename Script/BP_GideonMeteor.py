import os
import unreal

CONTENT_ROOT = r"C:\Users\dimpz\OneDrive\Documents\Unreal Projects\VC_LastRelic\Content"
GREYSTONE_DIR_DISK = r"C:\Users\dimpz\OneDrive\Documents\Unreal Projects\VC_LastRelic\Content\ModularGothicFantasyEnvironment\DEMO\ThirdPersonBP\Blueprints"
METEOR_DIR_REL = r"Characters\Gideon\Abilities\Meteor"
METEOR_ASSET_NAME = "BP_GideonMeteor"


def ensure_folders():
  meteor_dir_disk = os.path.join(CONTENT_ROOT, METEOR_DIR_REL)
  os.makedirs(meteor_dir_disk, exist_ok=True)
  os.makedirs(GREYSTONE_DIR_DISK, exist_ok=True)
  unreal.log(f"Carpeta Meteor lista: {meteor_dir_disk}")
  unreal.log(f"Carpeta Greystone lista: {GREYSTONE_DIR_DISK}")
  return meteor_dir_disk


def load_asset_safe(game_path: str):
  if hasattr(unreal, "EditorAssetSubsystem"):
    sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    if sub:
      return sub.load_asset(game_path)
  if hasattr(unreal, "load_asset"):
    return unreal.load_asset(game_path)
  return None


ensure_folders()
meteor_game_path = (
    "/Game/" + METEOR_DIR_REL.replace("\\", "/") + "/" + METEOR_ASSET_NAME
)
bp = load_asset_safe(meteor_game_path)

if bp:
  unreal.log(f"Asset encontrado: {bp.get_name()} ({meteor_game_path})")
else:
  unreal.log_warning(
      f"Carpetas creadas. No se encontro {meteor_game_path} en disco."
  )