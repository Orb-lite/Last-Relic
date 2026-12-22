# Last Relic modular warrior pack

This pack exports two base warrior meshes and a tiered set of modular static equipment from the Common warrior reference mesh.

## Build

1. Open Blender 4.5 or later and run `build_modular_characters.py` with Blender's Python console or `--background --python`.
2. The script writes the `.blend` showcase, preview render, tier meshes, base character FBX files, and `VFX_Anchors.json` under `output/`.
3. In Unreal Editor, run `import_modular_characters.py` with the Python editor plugin enabled. It imports the base meshes as skeletal assets and equipment parts as static meshes into `/Game/LastRelic/Characters/Modular/Warrior`.

The equipment item IDs follow `Warrior_<Grey|Green|Blue|Purple|Gold>_<Part>`. The C++ equipment visual component resolves meshes named `SM_Warrior_<Tier>_<Part>`.

The Common full set remains visible in the Blender showcase. The exported files keep helmet, cuirass, each shoulder, each gauntlet, each greave, each boot, cape, sword, shield, axe, and mace separate. The blue/purple/gold tiers use frost, shadow, and fire accent materials. `VFX_Anchors.json` lists the Unreal bone names and centimeter offsets for follow-up Cascade or Niagara effects.
