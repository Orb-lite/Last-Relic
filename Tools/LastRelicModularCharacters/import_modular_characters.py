import unreal
import json
import os

SOURCE_DIR = r"C:\Users\dimpz\OneDrive\Documents\Unreal Projects\VC_LastRelic\Tools\LastRelicModularCharacters\output\FBX"
DESTINATION = "/Game/LastRelic/Characters/Modular/Warrior"


def make_task(filename, is_skeletal, skeleton=None):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", filename)
    task.set_editor_property("destination_path", DESTINATION)
    task.set_editor_property("destination_name", os.path.splitext(os.path.basename(filename))[0])
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    task.set_editor_property("replace_existing", False)
    options = unreal.FbxImportUI()
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_as_skeletal", is_skeletal)
    options.set_editor_property("import_materials", True)
    options.set_editor_property("import_textures", True)
    if not is_skeletal:
        options.static_mesh_import_data.set_editor_property("remove_degenerates", False)
        options.static_mesh_import_data.set_editor_property("auto_generate_collision", False)
    if is_skeletal and skeleton:
        options.set_editor_property("skeleton", skeleton)
    task.set_editor_property("options", options)
    return task


files = sorted([
    os.path.join(SOURCE_DIR, name)
    for name in os.listdir(SOURCE_DIR)
    if name.lower().endswith(".fbx") and not name.lower().endswith("_handle.fbx")
])
base_files = [path for path in files if os.path.basename(path).startswith("SK_BaseWarrior_")]
static_files = [path for path in files if path not in base_files]
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
imported = []
base_skeleton = None
for path in base_files:
    asset_name = os.path.splitext(os.path.basename(path))[0]
    asset_path = DESTINATION + "/" + asset_name + "." + asset_name
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        imported.append(asset_path)
        if base_skeleton is None:
            mesh = unreal.EditorAssetLibrary.load_asset(asset_path)
            if mesh:
                base_skeleton = mesh.get_editor_property("skeleton")
        continue
    task = make_task(path, True, base_skeleton)
    asset_tools.import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    imported.extend(paths)
    if paths and base_skeleton is None:
        mesh = unreal.EditorAssetLibrary.load_asset(paths[0])
        if mesh:
            base_skeleton = mesh.get_editor_property("skeleton")
for path in static_files:
    asset_name = os.path.splitext(os.path.basename(path))[0]
    asset_path = DESTINATION + "/" + asset_name + "." + asset_name
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        imported.append(asset_path)
        continue
    task = make_task(path, False)
    asset_tools.import_asset_tasks([task])
    imported.extend(task.get_editor_property("imported_object_paths"))
unreal.EditorAssetLibrary.save_directory(DESTINATION, only_if_is_dirty=False, recursive=True)
report = {"destination": DESTINATION, "imported_count": len(imported), "assets": imported, "base_skeleton": base_skeleton.get_path_name() if base_skeleton else None}
with open(os.path.join(os.path.dirname(SOURCE_DIR), "import_log.json"), "w") as stream:
    json.dump(report, stream, indent=2)
print("MODULAR_CHARACTER_IMPORT", json.dumps(report))
