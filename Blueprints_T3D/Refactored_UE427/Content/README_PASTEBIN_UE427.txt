================================================================================
  THE LAST RELIC · PASTEBIN UE 4.27 & CHECKLIST DE REFACTORIZACION GDD (19 ASSETS)
================================================================================
Repositorio objetivo: Orb-lite/Last-Relic (HEAD base f580e3a)
Rama de diseno: Master Design Document (12 paginas) — Version determinista UE 4.27

POR QUE NO SE MODIFICAN LOS .uasset BINARIOS FUERA DEL EDITOR:
Unreal Engine 4.27 almacena bytecode Kismet y tablas Name/Export/Import serializadas.
Escribir binarios sin UnrealEditor rompe la carga del proyecto.
Estos 19 archivos .t3d usan EXCLUSIVAMENTE rutas /Game/... verificadas en Git para
copiar/pegar directo (Ctrl+A -> Ctrl+C -> Ctrl+V) dentro del EventGraph de UE 4.27.

INVENTARIO DE ARCHIVOS .t3d LISTOS PARA CTRL+V (19 ASSETS):
--------------------------------------------------------------------------------
01. [GIDEON] GideonPlayerCharacter (Character · 56 nodos / 69 cables)
    .uasset : Content/ParagonGideon/Characters/Heroes/Gideon/GideonPlayerCharacter.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/Gideon/GideonPlayerCharacter.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/Gideon/GideonPlayerCharacter_VARIABLES_Y_FUNCIONES.txt
    Logica  : Boss Tier 3 Blue · 1000/2200 HP (Oath 2.2x) · Fase 2 Enrage · 120m Ping · Vault Loot
02. [GIDEON] AIC_GideonBoss (AIController · 10 nodos / 15 cables)
    .uasset : Content/ParagonGideon/Characters/Heroes/AI_SettUP/AIC_GideonBoss.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/AIC_GideonBoss.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/AIC_GideonBoss_VARIABLES_Y_FUNCIONES.txt
    Logica  : Event OnPossess -> RunBehaviorTree(BT_GideonBoss) + Init BB_GideonBoss
03. [GIDEON] BTT_GideonIsAlive (BTService · 12 nodos / 14 cables)
    .uasset : Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonIsAlive.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonIsAlive.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonIsAlive_VARIABLES_Y_FUNCIONES.txt
    Logica  : Service vida Boss + Regeneración pasiva Ether Pool (Cap 760)
04. [GIDEON] BTS_UpdateGreystone (BTService · 14 nodos / 22 cables)
    .uasset : Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTS_UpdateGreystone.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTS_UpdateGreystone.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTS_UpdateGreystone_VARIABLES_Y_FUNCIONES.txt
    Logica  : Detecta a Greystone dentro de Aggro 4000 cm y Cast 1100 cm
05. [GIDEON] BT_GideonBoss (BehaviorTree · 10 nodos / 9 cables)
    .uasset : Content/ParagonGideon/Characters/Heroes/AI_SettUP/BT_GideonBoss.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BT_GideonBoss.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BT_GideonBoss_VARIABLES_Y_FUNCIONES.txt
    Logica  : Árbol Boss limpio · Ataca (<=1100), Persigue (R=650), Muere con Death_Back
06. [GIDEON] BTT_GideonComboAttack (BTTask · 45 nodos / 68 cables)
    .uasset : Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonComboAttack.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonComboAttack.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonComboAttack_VARIABLES_Y_FUNCIONES.txt
    Logica  : Combo Boss 4 Fases con Gate de Ether (760) + SpellPower + Abort Safety
07. [GIDEON] BP_GideonBurden (Ability · 12 nodos / 15 cables)
    .uasset : Content/ParagonGideon/Characters/Heroes/AI_SettUP/BP_GideonBurden.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BP_GideonBurden.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BP_GideonBurden_VARIABLES_Y_FUNCIONES.txt
    Logica  : Seal of Gravity (GDD 6.0s): 34 Inicial + -60% Slow (240 u/s) + 14 DoT
08. [GIDEON] BP_GideonMeteor (Ability · 10 nodos / 13 cables)
    .uasset : Content/BP_GideonMeteor.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/BP_GideonMeteor.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/BP_GideonMeteor_VARIABLES_Y_FUNCIONES.txt
    Logica  : Seal of Cataclysm: Portal 0.9s + BigImpact + P_ky_explosion + 58 AoE (R=420)
09. [GIDEON] Gideon_AnimBlueprint (AnimBP · 14 nodos / 17 cables)
    .uasset : Content/ParagonGideon/Characters/Heroes/Gideon/Gideon_AnimBlueprint.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/Gideon/Gideon_AnimBlueprint.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/Gideon/Gideon_AnimBlueprint_VARIABLES_Y_FUNCIONES.txt
    Logica  : AnimBP limpio · Speed + Direction + bIsDead + bPhase2Enraged
10. [TROLL] BP_EnemyTroll (Character · 38 nodos / 45 cables)
    .uasset : Content/LastRelic/AI_Troll/BP_EnemyTroll.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BP_EnemyTroll.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BP_EnemyTroll_VARIABLES_Y_FUNCIONES.txt
    Logica  : Monstruo Común Tier I · 220/308 HP (Oath 1.4x) · Hit React · Loot 62/30/8 + Vial
11. [TROLL] AIC_EnemyTroll (AIController · 10 nodos / 15 cables)
    .uasset : Content/LastRelic/AI_Troll/AIC_EnemyTroll.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/AIC_EnemyTroll.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/AIC_EnemyTroll_VARIABLES_Y_FUNCIONES.txt
    Logica  : Inicializa las 5 claves reales de BB_EnemyTroll al poseer
12. [TROLL] BTS_TrollUpdate (BTService · 16 nodos / 25 cables)
    .uasset : Content/LastRelic/AI_Troll/BTS_TrollUpdate.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BTS_TrollUpdate.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BTS_TrollUpdate_VARIABLES_Y_FUNCIONES.txt
    Logica  : Reparentado a BTService_BlueprintBase · 25m Aggro / 220cm Melee
13. [TROLL] BT_Troll (BehaviorTree · 11 nodos / 10 cables)
    .uasset : Content/LastRelic/AI_Troll/BT_Troll.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BT_Troll.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BT_Troll_VARIABLES_Y_FUNCIONES.txt
    Logica  : Patrulla/Idle -> Chase 25m -> Melee 220cm -> Death
14. [TROLL] BTT_TrollComboAttack (BTTask · 26 nodos / 37 cables)
    .uasset : Content/LastRelic/AI_Troll/BTT_TrollComboAttack.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BTT_TrollComboAttack.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BTT_TrollComboAttack_VARIABLES_Y_FUNCIONES.txt
    Logica  : Combo Melee Común: HandSwipe / Hammer / Overhead (18 dmg)
15. [TROLL] Troll_ABP (AnimBP · 11 nodos / 12 cables)
    .uasset : Content/LastRelic/AI_Troll/Troll_ABP.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/Troll_ABP.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/Troll_ABP_VARIABLES_Y_FUNCIONES.txt
    Logica  : AnimBP limpio · SK_Troll_Poison_Skeleton_BlendSpace1D
16. [SYSTEMS] Greystone (Character · 60 nodos / 69 cables)
    .uasset : Content/ModularGothicFantasyEnvironment/DEMO/ThirdPersonBP/Blueprints/Greystone.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/ModularGothicFantasyEnvironment/DEMO/ThirdPersonBP/Blueprints/Greystone.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/ModularGothicFantasyEnvironment/DEMO/ThirdPersonBP/Blueprints/Greystone_VARIABLES_Y_FUNCIONES.txt
    Logica  : Jugador Warrior: 3 Maestrías + Parry/Riposte 1.60x + Vial Belt + Black Bell
17. [SYSTEMS] ThirdPersonGameMode (GameMode · 29 nodos / 29 cables)
    .uasset : Content/ThirdPersonBP/Blueprints/ThirdPersonGameMode.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/ThirdPersonBP/Blueprints/ThirdPersonGameMode.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/ThirdPersonBP/Blueprints/ThirdPersonGameMode_VARIABLES_Y_FUNCIONES.txt
    Logica  : Ciclo 5 Actos + Black Bell (Act IV No Respawn) + Coronation + OmniCap 50%
18. [SYSTEMS] Chest_BlueTier (LootChest · 13 nodos / 15 cables)
    .uasset : Content/Chest_BlueTier.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/Chest_BlueTier.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/Chest_BlueTier_VARIABLES_Y_FUNCIONES.txt
    Logica  : Cofre Astral Alchemy (Blue Rare) + Roll + Claim VaRest JSON
19. [SYSTEMS] Main_UI (HUDWidget · 11 nodos / 11 cables)
    .uasset : Content/Frostfang_Ice_Sword-5f96f32d/fbx/Main_UI.uasset
    .t3d    : Blueprints_T3D/Refactored_UE427/Content/Frostfang_Ice_Sword-5f96f32d/fbx/Main_UI.t3d
    Guia    : Blueprints_T3D/Refactored_UE427/Content/Frostfang_Ice_Sword-5f96f32d/fbx/Main_UI_VARIABLES_Y_FUNCIONES.txt
    Logica  : HUD UMG limpio: Barra HP (Health/MaxHealth) + Texto Greystone

NOTA CRITICA DE MESH PARA GIDEON (HEAD f580e3a):
Aviso Git f580e3a: Gideon_Skeleton1.uasset fue subido en f580e3a, pero Meshes/Gideon.uasset sigue solo en tu PC local. Haz git add a Content/ParagonGideon/Characters/Heroes/Gideon/Meshes/Gideon.uasset si otro dev clona el repo.

SCRIPT AUXILIAR EN UE 4.27:
Ejecuta Script/Setup_LastRelic_GDD_Blueprints.py en Tools -> Execute Python Script
para auditar las rutas /Game/, el skeleton de Gideon y las claves de Blackboard.
