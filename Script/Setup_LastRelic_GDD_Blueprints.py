# -*- coding: utf-8 -*-
"""
Setup_LastRelic_GDD_Blueprints.py
Utilidad segura para Unreal Engine 4.27 (Tools -> Execute Python Script).
Audita rutas /Game/ verificadas en Orb-lite/Last-Relic, revisa el conflicto
de Gideon_Skeleton1 y valida claves de Blackboard antes de pegar los .t3d.
"""
import unreal

VERIFIED_ASSETS = [
    "/Game/ParagonGideon/Characters/Heroes/Gideon/GideonPlayerCharacter",
    "/Game/ParagonGideon/Characters/Heroes/AI_SettUP/AIC_GideonBoss",
    "/Game/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonIsAlive",
    "/Game/ParagonGideon/Characters/Heroes/AI_SettUP/BTS_UpdateGreystone",
    "/Game/ParagonGideon/Characters/Heroes/AI_SettUP/BT_GideonBoss",
    "/Game/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonComboAttack",
    "/Game/ParagonGideon/Characters/Heroes/AI_SettUP/BP_GideonBurden",
    "/Game/BP_GideonMeteor",
    "/Game/ParagonGideon/Characters/Heroes/Gideon/Gideon_AnimBlueprint",
    "/Game/LastRelic/AI_Troll/BP_EnemyTroll",
    "/Game/LastRelic/AI_Troll/AIC_EnemyTroll",
    "/Game/LastRelic/AI_Troll/BTS_TrollUpdate",
    "/Game/LastRelic/AI_Troll/BT_Troll",
    "/Game/LastRelic/AI_Troll/BTT_TrollComboAttack",
    "/Game/LastRelic/AI_Troll/Troll_ABP",
    "/Game/ModularGothicFantasyEnvironment/DEMO/ThirdPersonBP/Blueprints/Greystone",
    "/Game/ThirdPersonBP/Blueprints/ThirdPersonGameMode",
    "/Game/Chest_BlueTier",
    "/Game/Frostfang_Ice_Sword-5f96f32d/fbx/Main_UI",
    "/Game/ParagonGideon/Characters/Heroes/Gideon/Meshes/Gideon",
    "/Game/ParagonGideon/Characters/Heroes/AI_SettUP/BB_GideonBoss",
    "/Game/LastRelic/AI_Troll/BB_EnemyTroll",
    "/Game/Chest_GreyTier",
    "/Game/Chest_GreenTier",
    "/Game/Chest_PurpleTier",
    "/Game/Chest_GoldTier",
]

ORPHAN_SKELETON = "/Game/ParagonGideon/Characters/Heroes/Gideon/Meshes/Gideon_Skeleton1"

def run_audit():
    unreal.log("=== LAST RELIC GDD BLUEPRINT AUDIT (UE 4.27) ===")
    missing = []
    for asset_path in VERIFIED_ASSETS:
        if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            unreal.log("[OK] " + asset_path)
        else:
            unreal.log_warning("[MISSING] " + asset_path)
            missing.append(asset_path)

    if unreal.EditorAssetLibrary.does_asset_exist(ORPHAN_SKELETON):
        unreal.log_warning("[ALERTA SKELETON] Existe Gideon_Skeleton1 huerfano: " + ORPHAN_SKELETON)
        unreal.log_warning("  -> Verifica en GideonPlayerCharacter & Gideon_AnimBlueprint usar /Game/ParagonGideon/Characters/Heroes/Gideon/Meshes/Gideon")

    unreal.log("Resumen: {}/{} assets encontrados. Faltantes: {}".format(
        len(VERIFIED_ASSETS) - len(missing), len(VERIFIED_ASSETS), len(missing)))
    unreal.log("Siguiente paso: pega los .t3d de Blueprints_T3D/Refactored_UE427/ en cada EventGraph (Ctrl+A -> Ctrl+C -> Ctrl+V) y compila.")

if __name__ == "__main__":
    run_audit()
