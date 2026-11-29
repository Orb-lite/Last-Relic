================================================================================
LAST RELIC · ESTRUCTURA DE CARPETAS CONTENT/ PARA UNREAL ENGINE 4.27
================================================================================

COMO USAR ESTE ZIP EN UNREAL ENGINE 4.27:
1. Descomprime este ZIP en la carpeta RAIZ de tu proyecto UE 4.27 (donde esta el .uproject)
   para que Content/ cree todas las subcarpetas exactas (ParagonGideon, ParagonGreystone,
   ThirdPersonBP, ModularGothicFantasyEnvironment, etc.).
2. Cada carpeta incluye:
   - <Asset>.t3d -> Pastebin nativo UE 4.27 / BlueprintUE con variables, comentarios y colores.
   - <Asset>_VARIABLES_Y_FUNCIONES.txt -> Guia exacta de variables, tipos y pasos anti-errores.
   - <Asset>.uasset -> Solo si subiste el .uasset original en esta sesion (UE 4.27 compila los
     binarios .uasset definitivos al guardar con Ctrl+S dentro del Editor).
3. Abre el Blueprint o Behavior Tree en UE 4.27, crea/verifica las variables indicadas,
   pega el contenido del .t3d (Ctrl+A -> Ctrl+C -> Ctrl+V), pulsa Compile y guarda (Ctrl+S).

BLACKBOARD RECOMENDADO (BB_GideonBoss):
   - is alive (Bool)
   - bInAttackRange (Bool)
   - TargetActor (Object -> Actor)
   - AttackCount (Int)
   - DistanceToTarget (Float)

--------------------------------------------------------------------------------
RESUMEN DE AUDITORIA Y ARCHIVOS EN CONTENT/:
--------------------------------------------------------------------------------

[Blueprint] Content/BP_GideonMeteor.t3d
   Nombre: BP_GideonMeteor (Javelin Top-Attack CoD · 6 Módulos)
   Padre:  AActor (ParagonGideon Javelin-Style Meteor)
   Estado: 0 errores (blindado) | 53 nodos | 70 cables
   Vars:   WizardLevel (Integer = 45), MagicLevel (Integer = 45), EtherCost (Float = 45), AscentHeight (Float = 1400), AscentDuration (Float = 0.55), DirectDamage (Float = 32), AreaDamage (Float = 58), BurnDamage (Float = 12), ExplosionRadius (Float = 340), GreystoneLife (Float = 455)

[Blueprint] Content/Chest_BlueTier.t3d
   Nombre: Chest_BlueTier (Refactorizado)
   Padre:  AActor (Relic + VaRest)
   Estado: 0 errores (blindado) | 16 nodos | 19 cables
   Vars:   RelicName (String = "ice_Sword_BlueTier"), WeaponTier (String = "Blue (Rare · Astral Alchemy)"), ElementalAffix (String = "Frost (-20% Speed 3s)"), WeaponAtk (Float = 38), RequiredSwordLevel (Integer = 30), bChestOpened (Boolean = false), EndpointURL (String = "https://api.last-relic.local/relics/claim")

[Blueprint] Content/Frostfang_Ice_Sword-5f96f32d/fbx/Main_UI.t3d
   Nombre: Main_UI (Refactorizado)
   Padre:  UUserWidget (UMG)
   Estado: 0 errores (blindado) | 9 nodos | 8 cables
   Vars:   Health (Float = 455), HealthPrefix (String = "Lv.35 Warrior HP: ")

[Blueprint] Content/InfinityBladeAdversaries/Enemy/Enemy_Troll/BP_EnemyTroll.t3d
   Nombre: BP_EnemyTroll (Gorila Brute · SK_Troll_Poison Lv.38)
   Padre:  ACharacter (InfinityBladeAdversaries/Enemy_Troll)
   Estado: 0 errores (blindado) | 58 nodos | 74 cables
   Vars:   GeneralLevel (Integer = 38), ClubLevel (Integer = 38), DefenseLevel (Integer = 32), ArmorDef (Float = 78), Health (Float = 873), MaxHealth (Float = 873), AggroRange (Float = 1400), AttackRange (Float = 240), AttackCount (Integer = 0), bIsAttacking (Boolean = false), HandSwipeDamage (Float = 26), OverheadDamage (Float = 42), ChargeDamage (Float = 34), PoisonDamage (Float = 18)

[Blueprint] Content/ModularGothicFantasyEnvironment/Blueprints/LanternMasterBP.t3d
   Nombre: LanternMasterBP (Refactorizado)
   Padre:  AActor (ModularGothicFantasyEnvironment)
   Estado: 0 errores (blindado) | 11 nodos | 12 cables
   Vars:   MaxIntensity (Float = 6500), bIsLit (Boolean = false)

[Blueprint] Content/ModularGothicFantasyEnvironment/DEMO/ThirdPersonBP/Blueprints/Greystone.t3d
   Nombre: Greystone (Refactorizado)
   Padre:  ACharacter (ModularGothicFantasyEnvironment)
   Estado: 0 errores (blindado) | 34 nodos | 43 cables
   Vars:   GeneralLevel (Integer = 35), SwordLevel (Integer = 35), DefenseLevel (Integer = 30), WeaponMastery (Float = 0.5), WeaponAtk (Float = 38), WeaponTier (String = "Blue (Rare · Astral Alchemy · Frost)"), ArmorDef (Float = 75), AttackCount (Integer = 0), Stamina (Float = 100), AttackStaminaCost (Float = 15), BaseDamage (Float = 36.2), Health (Float = 455), MaxHealth (Float = 455), Ether (Float = 610)

[Blueprint] Content/ParagonGideon/Characters/Heroes/AI_SettUP/AIC_GideonBoss.t3d
   Nombre: AIC_GideonBoss (Refactorizado · AIController)
   Padre:  AAIController
   Estado: 0 errores (blindado) | 10 nodos | 10 cables
   Vars:   TargetKeyName (Name = "TargetActor"), AliveKeyName (Name = "is alive"), bBehaviorTreeStarted (Boolean = false)

[Blueprint] Content/ParagonGideon/Characters/Heroes/AI_SettUP/BP_GideonBurden.t3d
   Nombre: BP_GideonBurden (Refactorizado · 6 Módulos)
   Padre:  AActor (ParagonGideon Burden Projectile)
   Estado: 0 errores (blindado) | 34 nodos | 40 cables
   Vars:   WizardLevel (Integer = 45), MagicLevel (Integer = 45), EtherCost (Float = 40), InitialDamage (Float = 24), TickDamage (Float = 9), SlowSpeed (Float = 240), NormalSpeed (Float = 600), GreystoneLife (Float = 455), GreystoneWalkSpeed (Float = 600)

[BehaviorTree] Content/ParagonGideon/Characters/Heroes/AI_SettUP/BT_GideonBoss.t3d
   Nombre: BT_GideonBoss (Refactorizado · Árbol)
   Padre:  UBehaviorTree (BB_GideonBoss)
   Estado: 0 errores (blindado) | 10 nodos | 9 cables
   Vars:   GideonLife (Float = 999), AttackRange (Float = 260), AttackCount (Integer = 0)

[Blueprint] Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTS_UpdateGreystone.t3d
   Nombre: BTS_UpdateGreystone (Refactorizado · BTService)
   Padre:  UBTService_BlueprintBase
   Estado: 0 errores (blindado) | 14 nodos | 18 cables
   Vars:   AttackRange (Float = 260), TargetKeyName (Name = "TargetActor"), DistanceKeyName (Name = "DistanceToTarget"), InRangeKeyName (Name = "bInAttackRange")

[Blueprint] Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonComboAttack.t3d
   Nombre: BTT_GideonComboAttack (Refactorizado · 2 Ataques)
   Padre:  UBTTask_BlueprintBase
   Estado: 0 errores (blindado) | 26 nodos | 44 cables
   Vars:   AttackCount (Name = "AttackCount"), WizardLevel (Integer = 45), MagicLevel (Integer = 45), GideonLife (Float = 999), GideonMesh (Object Reference (Actor/Component) = "Gideon.Mesh")

[Blueprint] Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonIsAlive.t3d
   Nombre: BTT_GideonIsAlive (Refactorizado · BTService)
   Padre:  UBTService_BlueprintBase
   Estado: 0 errores (blindado) | 8 nodos | 10 cables
   Vars:   IsAliveKeyName (Name = "is alive"), GideonLife (Float = 999)

[Blueprint] Content/ParagonGideon/Characters/Heroes/Gideon/Gideon_BossAI.t3d
   Nombre: Gideon_BossAI (vs Greystone)
   Padre:  ACharacter / AI Boss (GideonPlayerCharacter)
   Estado: 0 errores (blindado) | 31 nodos | 39 cables
   Vars:   BossHealth (Float = 1000), AggroRange (Float = 1600), AttackRange (Float = 260), AttackCount (Integer = 0), bIsAttacking (Boolean = false)

[Blueprint] Content/ParagonGideon/Characters/Heroes/Gideon/GideonPlayerCharacter.t3d
   Nombre: GideonPlayerCharacter (Refactorizado)
   Padre:  ACharacter (ParagonGideon)
   Estado: 0 errores (blindado) | 39 nodos | 45 cables
   Vars:   GeneralLevel (Integer = 45), MagicLevel (Integer = 45), DefenseLevel (Integer = 41), ArmorDef (Float = 90), Attacking (Boolean = false), AttackCount (Integer = 0), Mana (Float = 760), ManaCost (Float = 40), CastDamage (Float = 83.6), life (Float = 999), max life (Float = 999)

[Blueprint] Content/ParagonGreystone/Characters/Heroes/Greystone/Greystone_AnimBlueprint.t3d
   Nombre: Greystone_AnimBlueprint (Refactorizado)
   Padre:  UAnimInstance (ParagonGreystone)
   Estado: 0 errores (blindado) | 8 nodos | 8 cables
   Vars:   Speed (Float = 0), bIsInAir (Boolean = false)

[Blueprint] Content/ParagonGreystone/Characters/Heroes/Greystone/GreystonePlayerCharacter.t3d
   Nombre: GreystonePlayerCharacter (Refactorizado)
   Padre:  ACharacter (ParagonGreystone)
   Estado: 0 errores (blindado) | 19 nodos | 21 cables
   Vars:   GeneralLevel (Integer = 35), SwordLevel (Integer = 35), WeaponAtk (Float = 38), WeaponTier (String = "Blue (Rare · Frost)"), Health (Float = 455), Ether (Float = 610), Attacking (Boolean = false), AttackCount (Integer = 0), BaseTurnRate (Float = 45)

[Blueprint] Content/QuadrapedCreatures/Barghest/Blueprint/BP_BARGHEST_OptionsSetUp.t3d
   Nombre: BP_BARGHEST_OptionsSetUp (Refactorizado)
   Padre:  ASkeletalMeshActor (QuadrapedCreatures)
   Estado: 0 errores (blindado) | 8 nodos | 7 cables
   Vars:   bIsAggro (Boolean = true)

[Blueprint] Content/ThirdPersonBP/Blueprints/ThirdPersonCharacter.t3d
   Nombre: ThirdPersonCharacter (Refactorizado)
   Padre:  ACharacter (ThirdPersonBP)
   Estado: 0 errores (blindado) | 27 nodos | 25 cables
   Vars:   BaseTurnRate (Float = 45), BaseLookUpRate (Float = 45), Stamina (Float = 100), Health (Float = 455)

[Blueprint] Content/ThirdPersonBP/Blueprints/ThirdPersonGameMode.t3d
   Nombre: ThirdPersonGameMode (Refactorizado)
   Padre:  AGameModeBase (ThirdPersonBP)
   Estado: 0 errores (blindado) | 5 nodos | 5 cables
   Vars:   RelicsCollected (Integer = 0)
