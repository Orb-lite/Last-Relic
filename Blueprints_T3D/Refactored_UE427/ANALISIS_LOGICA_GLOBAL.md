# Reporte Global de Lógica y Refactorización GDD — The Last Relic (UE 4.27)

Alineado al **Master Design Document (12 páginas)** y verificado contra el árbol real de assets `/Game/...` en `Orb-lite/Last-Relic` (base `f580e3a`).

## Resumen Cuantitativo
- **Assets refactorizados con Pastebin `.t3d` + Checklist**: 19 (9 Gideon Boss, 6 Troll Común, 4 Sistemas Core GDD)
- **Nodos totales verificados**: 408
- **Conexiones (wires) verificadas sin pines rotos**: 510
- **Variables tipadas UE 4.27 declaradas**: 96
- **Módulos comentados**: 28
- **Errores de simulación / exportación T3D**: 0

---

## 1. Gideon — Boss Tier 3 Blue (`GideonPlayerCharacter` & `BT_GideonBoss`)
- **Clase y Escalado GDD**: Wizard / Boss Tier 3 Blue (`Oath` multiplicador `2.2x` -> **2200 HP** sobre base `1000 HP`, `Ether=760`, `Armor=90`, `DefenseLevel=41`).
- **Mitigación Exacta**: `100 / (100 + EffectiveArmor)` -> `0.414` (`100 / 241.5`) + Ledger retroactivo de daño por jugador.
- **IA y Percepción (`AIC_GideonBoss` + `BTS_UpdateGreystone` + `BTT_GideonIsAlive`)**: Aggro **4000 cm**, Cast **1100 cm**, regeneración `+6 Ether/tick`, limpieza de animación Troll filtrada en `BT_GideonBoss`, soporte `EventReceiveAbortAI -> FinishAbort` en `BTT_GideonComboAttack`.
- **Rotación de Combate (Switch 0..3 con Ether Gate `>= 35` y SpellPower Scaling)**:
  - `Slot 0`: Cosmic Bolt (`-28`, `Primary_Attack_A_Medium_Montage`, `P_ky_hit2`).
  - `Slot 1`: `BP_GideonBurden` (`Seal of Gravity`: `6.0s` slow `-60%` a `240 u/s` + DoT `+14`).
  - `Slot 2`: `BP_GideonMeteor` (`Seal of Cataclysm`: portal `0.9s` telegraph + `P_ky_explosion` + `58` AoE).
  - `Slot 3`: Abyssal Surge (burst fase 2 / Ether drain).
- **Fase 2 Enrage (`<= 50% HP`)**: Activa `bPhase2Enraged`, VFX `P_ky_darkStorm`, **120m Stairway Echo Ping** y al morir garantiza `/Game/Chest_BlueTier` + Vault Roll (**14% Gold / 49% Purple**).
- **Aviso de Skeleton en Git**: Verifica en UE 4.27 que `GideonPlayerCharacter` y `Gideon_AnimBlueprint` apunten a `/Game/ParagonGideon/Characters/Heroes/Gideon/Meshes/Gideon` (y evita usar `Gideon_Skeleton1` huérfano).

## 2. Troll — Monstruo Común Tier I (`BP_EnemyTroll` & `BT_Troll`)
- **Escalado GDD**: Common Monster Tier I (`Wanderer 1.0x = 220 HP` / `Oath 1.4x = 308 HP`), `Armor=18` (`Mitigation = 0.847`).
- **IA Corregida**: `BTS_TrollUpdate` reparentado a `BTService_BlueprintBase` (en Git `f580e3a` estaba como Task), `Aggro=1400 cm`, `Attack=240 cm`.
- **Combate (`BTT_TrollComboAttack`)**: Combo cuerpo a cuerpo con `P_ky_hit2`, `ExoGame_Troll_Hit_React` y abortado seguro `EventReceiveAbortAI -> FinishAbort`.
- **Loot Tabla Difficulty I**: Al morir dropea `62% Chest_GreyTier / 30% Chest_GreenTier / 8% Chest_BlueTier` + notificación de **Starter Belt Vial** garantizado.

## 3. Sistemas Core GDD (`Greystone`, `ThirdPersonGameMode`, `Chest_BlueTier`, `Main_UI`)
- **Greystone (Jugador Warrior)**:
  - **Universal Vitality**: `MaxHP = 185 + (GeneralLv - 8) * 10` (`455 HP` @ Lv.35).
  - **3 Ejes de Maestría Separados**: `SwordLv`, `DefenseLv`, `WeaponMastery`.
  - **Combo 3 Golpes**: `Attack_PrimaryA/B/C_Montage` + ventana **Parry/Riposte `1.60x`** (`P_Greystone_Deflect_Looping` + `P_Greystone_Primary_Impact`).
  - **Vial Belt**: Curación con cast `0.8s` + cooldown `1.0s` + chequeo **Act IV Black Bell (`bNoRespawnActive`)** en `AnyDamage`.
- **ThirdPersonGameMode**: Loop completo de **5 Actos (`AdvanceMatchAct`)** con bloqueo de respawn al llegar al Acto IV (Black Bell), **Omni-Lv.100 Gold Cap (`35% -> 50%`)**, y fórmula `SquadScore = Kills*100 + Assists*45 + TeamHealing/25`.
- **Chest_BlueTier**: Bloqueo `bChestOpened`, `CastToGreystone`, VFX `P_ky_aquaStorm`, y telemetría/reclamo **VaRest POST JSON**.
- **Main_UI**: Binding dinámico `Health / MaxHealth` normalizado (`0..1`) conectado a ProgressBar + TextBlock.

## 4. Inventario Completo de Pastebins `.t3d`
| Entidad | Asset | Clase | Nodos | Cables | Pastebin `.t3d` |
| :--- | :--- | :--- | :---: | :---: | :--- |
| gideon | `GideonPlayerCharacter` | `Character` | 56 | 69 | `Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/Gideon/GideonPlayerCharacter.t3d` |
| gideon | `AIC_GideonBoss` | `AIController` | 10 | 15 | `Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/AIC_GideonBoss.t3d` |
| gideon | `BTT_GideonIsAlive` | `BTService_BlueprintBase` | 12 | 14 | `Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonIsAlive.t3d` |
| gideon | `BTS_UpdateGreystone` | `BTService_BlueprintBase` | 14 | 22 | `Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTS_UpdateGreystone.t3d` |
| gideon | `BT_GideonBoss` | `BehaviorTree` | 10 | 9 | `Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BT_GideonBoss.t3d` |
| gideon | `BTT_GideonComboAttack` | `BTTask_BlueprintBase` | 45 | 68 | `Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonComboAttack.t3d` |
| gideon | `BP_GideonBurden` | `Actor` | 12 | 15 | `Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/AI_SettUP/BP_GideonBurden.t3d` |
| gideon | `BP_GideonMeteor` | `Actor` | 10 | 13 | `Blueprints_T3D/Refactored_UE427/Content/BP_GideonMeteor.t3d` |
| gideon | `Gideon_AnimBlueprint` | `AnimInstance` | 14 | 17 | `Blueprints_T3D/Refactored_UE427/Content/ParagonGideon/Characters/Heroes/Gideon/Gideon_AnimBlueprint.t3d` |
| troll | `BP_EnemyTroll` | `Character` | 38 | 45 | `Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BP_EnemyTroll.t3d` |
| troll | `AIC_EnemyTroll` | `AIController` | 10 | 15 | `Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/AIC_EnemyTroll.t3d` |
| troll | `BTS_TrollUpdate` | `BTService_BlueprintBase` | 16 | 25 | `Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BTS_TrollUpdate.t3d` |
| troll | `BT_Troll` | `BehaviorTree` | 11 | 10 | `Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BT_Troll.t3d` |
| troll | `BTT_TrollComboAttack` | `BTTask_BlueprintBase` | 26 | 37 | `Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/BTT_TrollComboAttack.t3d` |
| troll | `Troll_ABP` | `AnimInstance` | 11 | 12 | `Blueprints_T3D/Refactored_UE427/Content/LastRelic/AI_Troll/Troll_ABP.t3d` |
| systems | `Greystone` | `Character` | 60 | 69 | `Blueprints_T3D/Refactored_UE427/Content/ModularGothicFantasyEnvironment/DEMO/ThirdPersonBP/Blueprints/Greystone.t3d` |
| systems | `ThirdPersonGameMode` | `GameModeBase` | 29 | 29 | `Blueprints_T3D/Refactored_UE427/Content/ThirdPersonBP/Blueprints/ThirdPersonGameMode.t3d` |
| systems | `Chest_BlueTier` | `Actor` | 13 | 15 | `Blueprints_T3D/Refactored_UE427/Content/Chest_BlueTier.t3d` |
| systems | `Main_UI` | `UserWidget` | 11 | 11 | `Blueprints_T3D/Refactored_UE427/Content/Frostfang_Ice_Sword-5f96f32d/fbx/Main_UI.t3d` |
