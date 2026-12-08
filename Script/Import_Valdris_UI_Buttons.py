import os
import unreal

"""
Ejecutar dentro de Unreal Engine 4.27 (Tools -> Execute Python Script) para importar
todos los PNG de botones UI generados en Content/LastRelic/UI/Buttons/ como UTexture2D
con compresion UserInterface2D (RGBA), MipGen NoMipmaps y TextureGroup UI.
"""

def import_valdris_ui_buttons():
    content_dir = unreal.Paths.project_content_dir()
    source_dir = os.path.join(content_dir, "LastRelic", "UI", "Buttons")
    dest_path = "/Game/LastRelic/UI/Buttons"

    if not os.path.isdir(source_dir):
        unreal.log_error(f"Directorio no encontrado: {source_dir}")
        return

    tasks = []
    for filename in sorted(os.listdir(source_dir)):
        if not filename.lower().endswith(".png"):
            continue
        task = unreal.AssetImportTask()
        task.filename = os.path.join(source_dir, filename)
        task.destination_path = dest_path
        task.destination_name = os.path.splitext(filename)[0]
        task.automated = True
        task.replace_existing = True
        task.save = True
        tasks.append(task)

    if not tasks:
        unreal.log_warning("No se encontraron PNGs para importar.")
        return

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    asset_tools.import_asset_tasks(tasks)

    for task in tasks:
        asset_path = f"{dest_path}/{task.destination_name}.{task.destination_name}"
        tex = unreal.EditorAssetLibrary.load_asset(asset_path)
        if isinstance(tex, unreal.Texture2D):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITORICON)
            tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
            tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            tex.set_editor_property("srgb", True)
            unreal.EditorAssetLibrary.save_loaded_asset(tex)
            unreal.log(f"[Valdris UI] Importado y configurado: {asset_path}")


if __name__ == "__main__":
    import_valdris_ui_buttons()
