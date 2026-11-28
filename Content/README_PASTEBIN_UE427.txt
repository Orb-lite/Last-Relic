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
   Nombre: BP_GideonMeteor
   Padre:  Actor · T3D-B1
   Estado: 1 errores | 11 nodos | 9 cables
   Vars:   AreaDamage (Float = 100), Ascent (Float = 100), AscentHeight (Float = 100), bAllowDeletion (Boolean = false), BaseDamage (Float = 100), bAutoActivateSystem (Boolean = false), bAutoDestroy (Boolean = false), bColorCommentBubble (Boolean = false), bDoFullDamage (Boolean = false), bIsConstFunc (Boolean = false)

[Blueprint] Content/Frostfang_Ice_Sword-5f96f32d/fbx/Main_UI.t3d
   Nombre: Main_UI (Refactorizado)
   Padre:  UUserWidget (UMG)
   Estado: 0 errores (blindado) | 9 nodos | 8 cables
   Vars:   Health (Float = 100), HealthPrefix (String = "HP Greystone: ")

[Blueprint] Content/LastRelic/Blueprints/Chest_BlueTier.t3d
   Nombre: Chest_BlueTier (Refactorizado)
   Padre:  AActor (Relic + VaRest)
   Estado: 0 errores (blindado) | 16 nodos | 19 cables
   Vars:   RelicName (String = "ice_Sword_BlueTier"), bChestOpened (Boolean = false), EndpointURL (String = "https://api.last-relic.local/relics/claim")

[Blueprint] Content/ModularGothicFantasyEnvironment/Blueprints/LanternMasterBP.t3d
   Nombre: LanternMasterBP (Refactorizado)
   Padre:  AActor (ModularGothicFantasyEnvironment)
   Estado: 0 errores (blindado) | 11 nodos | 12 cables
   Vars:   MaxIntensity (Float = 6500), bIsLit (Boolean = false)

[Blueprint] Content/ModularGothicFantasyEnvironment/DEMO/ThirdPersonBP/Blueprints/Greystone.t3d
   Nombre: Greystone (Refactorizado)
   Padre:  ACharacter (ModularGothicFantasyEnvironment)
   Estado: 0 errores (blindado) | 24 nodos | 32 cables
   Vars:   AttackCount (Integer = 0), Stamina (Float = 100), AttackStaminaCost (Float = 15), BaseDamage (Float = 35)

[Blueprint] Content/ParagonGideon/Characters/Heroes/AI_SettUP/AIC_GideonBoss.t3d
   Nombre: AIC_GideonBoss
   Padre:  Actor · T3D-B1
   Estado: 0 errores (blindado) | 5 nodos | 4 cables
   Vars:   AttackCount (Float = 100), bAllowDeletion (Boolean = false), bCommentBubbleVisible (Boolean = false), bHiddenEdTemporary (Boolean = false), bIsPureFunc (Boolean = false), bLegacyNeedToPurgeSkelRefs (Boolean = false), bOverrideFunction (Boolean = false), bPrintToLog (Boolean = false), bPrintToScreen (Boolean = false), bSelfContext (Boolean = false)

[Blueprint] Content/ParagonGideon/Characters/Heroes/AI_SettUP/BB_GideonBoss.t3d
   Nombre: BB_GideonBoss
   Padre:  Actor · T3D-B2
   Estado: 0 errores (blindado) | 2 nodos | 1 cables
   Vars:   AttackCount (Float = 100), BaseClass (Float = 100), bInAttackRange (Boolean = false), bInstanceSynced (Boolean = false), TargetActor (Float = 100)

[Blueprint] Content/ParagonGideon/Characters/Heroes/AI_SettUP/BP_GideonBurden.t3d
   Nombre: BP_GideonBurden
   Padre:  Actor · T3D-B3
   Estado: 0 errores (blindado) | 11 nodos | 9 cables
   Vars:   AreaClass (Float = 100), bAllowDeletion (Boolean = false), BaseDamage (Float = 100), bAutoActivate (Boolean = false), bAutoActivateSystem (Boolean = false), bAutoDestroy (Boolean = false), bFromSweep (Boolean = false), bInternalEvent (Boolean = false), bIsConstFunc (Boolean = false), bIsPureFunc (Boolean = false)

[BehaviorTree] Content/ParagonGideon/Characters/Heroes/AI_SettUP/BT_GideonBoss.t3d
   Nombre: BT_GideonBoss
   Padre:  UBehaviorTree · T3D-B4
   Estado: 0 errores (blindado) | 2 nodos | 1 cables
   Vars:   bApplyDecoratorScope (Boolean = false), bInAttackRange (Boolean = false), bIsUsingModCounter (Boolean = false), bStopOnOverlapNeedsUpdate (Boolean = false), TargetActor (Float = 100)

[BehaviorTree] Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTS_UpdateGreystone.t3d
   Nombre: BTS_UpdateGreystone
   Padre:  UBehaviorTree · T3D-B5
   Estado: 0 errores (blindado) | 7 nodos | 5 cables
   Vars:   AttackInRange (Float = 100), AttackRange (Float = 100), bAllowDeletion (Boolean = false), bCommentBubbleVisible (Boolean = false), bInAttackRange (Boolean = false), bIsConstFunc (Boolean = false), bIsPureFunc (Boolean = false), bLegacyNeedToPurgeSkelRefs (Boolean = false), bOverrideFunction (Boolean = false), bSelfContext (Boolean = false)

[BehaviorTree] Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonComboAttack.t3d
   Nombre: BTT_GideonComboAttack
   Padre:  UBehaviorTree · T3D-B6
   Estado: 0 errores (blindado) | 9 nodos | 7 cables
   Vars:   Attack (Float = 100), AttackCount (Float = 100), bAllowDeletion (Boolean = false), bAutoActivateSystem (Boolean = false), bAutoDestroy (Boolean = false), bCommentBubblePinned (Boolean = false), bCommentBubbleVisible (Boolean = false), bCommentBubbleVisible_InDetailsPanel (Boolean = false), bHasDefaultPin (Boolean = false), bIsConstFunc (Boolean = false)

[BehaviorTree] Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonIsAlive.t3d
   Nombre: BTT_GideonIsAlive
   Padre:  UBehaviorTree · T3D-B7
   Estado: 0 errores (blindado) | 4 nodos | 3 cables
   Vars:   bAllowDeletion (Boolean = false), bIsPureFunc (Boolean = false), bLegacyNeedToPurgeSkelRefs (Boolean = false), bOverrideFunction (Boolean = false), bSelfContext (Boolean = false), bSuccess (Boolean = false), Target (Float = 100), TargetType (Float = 100), IsDataOnly (Boolean = false)

[Blueprint] Content/ParagonGideon/Characters/Heroes/AI_SettUP/Imported/Attacks_logic_burden.t3d
   Nombre: Attacks logic burden
   Padre:  T3D Importado · T3D-001
   Estado: 1 errores | 33 nodos | 28 cables
   Vars:   ProjectileMovement (Object Reference (Actor/Component) = "None"), HomingTargetComponent (Object Reference (Actor/Component) = "None"), Sphere (Object Reference (Actor/Component) = "None"), CharacterMovement (Object Reference (Actor/Component) = "None"), MaxAcceleration (Float = "320.000000")

[Blueprint] Content/ParagonGideon/Characters/Heroes/Gideon/Gideon_BossAI.t3d
   Nombre: Gideon_BossAI (vs Greystone)
   Padre:  ACharacter / AI Boss (GideonPlayerCharacter)
   Estado: 0 errores (blindado) | 31 nodos | 39 cables
   Vars:   BossHealth (Float = 1000), AggroRange (Float = 1600), AttackRange (Float = 260), AttackCount (Integer = 0), bIsAttacking (Boolean = false)

[Blueprint] Content/ParagonGideon/Characters/Heroes/Gideon/GideonPlayerCharacter.t3d
   Nombre: GideonPlayerCharacter (Refactorizado)
   Padre:  ACharacter (ParagonGideon)
   Estado: 0 errores (blindado) | 29 nodos | 34 cables
   Vars:   Attacking (Boolean = false), AttackCount (Integer = 0), Mana (Float = 100), ManaCost (Float = 15), CastDamage (Float = 40)

[Blueprint] Content/ParagonGideon/FX/Particles/Gideon/Abilities/Burden/FX/BP_GideonBurden.t3d
   Nombre: BP_GideonBurden (Refactorizado · 6 Módulos)
   Padre:  AActor (ParagonGideon Burden Projectile)
   Estado: 0 errores (blindado) | 34 nodos | 40 cables
   Vars:   InitialDamage (Float = 8), TickDamage (Float = 3), SlowSpeed (Float = 320), NormalSpeed (Float = 600), GreystoneLife (Float = 144), GreystoneWalkSpeed (Float = 600)

[Blueprint] Content/ParagonGideon/FX/Particles/Gideon/Abilities/Meteor/FX/BP_GideonMeteor.t3d
   Nombre: BP_GideonMeteor (Javelin Top-Attack CoD · 6 Módulos)
   Padre:  AActor (ParagonGideon Javelin-Style Meteor)
   Estado: 0 errores (blindado) | 53 nodos | 70 cables
   Vars:   AscentHeight (Float = 1400), AscentDuration (Float = 0.55), DirectDamage (Float = 18), AreaDamage (Float = 28), BurnDamage (Float = 6), ExplosionRadius (Float = 340), GreystoneLife (Float = 144)

[Blueprint] Content/ParagonGreystone/Characters/Heroes/Greystone/Greystone_AnimBlueprint.t3d
   Nombre: Greystone_AnimBlueprint (Refactorizado)
   Padre:  UAnimInstance (ParagonGreystone)
   Estado: 0 errores (blindado) | 8 nodos | 8 cables
   Vars:   Speed (Float = 0), bIsInAir (Boolean = false)

[Blueprint] Content/ParagonGreystone/Characters/Heroes/Greystone/GreystonePlayerCharacter.t3d
   Nombre: GreystonePlayerCharacter (Refactorizado)
   Padre:  ACharacter (ParagonGreystone)
   Estado: 0 errores (blindado) | 19 nodos | 21 cables
   Vars:   Attacking (Boolean = false), AttackCount (Integer = 0), BaseTurnRate (Float = 45)

[Blueprint] Content/QuadrapedCreatures/Barghest/Blueprint/BP_BARGHEST_OptionsSetUp.t3d
   Nombre: BP_BARGHEST_OptionsSetUp (Refactorizado)
   Padre:  ASkeletalMeshActor (QuadrapedCreatures)
   Estado: 0 errores (blindado) | 8 nodos | 7 cables
   Vars:   bIsAggro (Boolean = true)

[Blueprint] Content/ThirdPersonBP/Blueprints/ThirdPersonCharacter.t3d
   Nombre: ThirdPersonCharacter (Refactorizado)
   Padre:  ACharacter (ThirdPersonBP)
   Estado: 0 errores (blindado) | 27 nodos | 25 cables
   Vars:   BaseTurnRate (Float = 45), BaseLookUpRate (Float = 45), Stamina (Float = 100), Health (Float = 100)

[Blueprint] Content/ThirdPersonBP/Blueprints/ThirdPersonGameMode.t3d
   Nombre: ThirdPersonGameMode (Refactorizado)
   Padre:  AGameModeBase (ThirdPersonBP)
   Estado: 0 errores (blindado) | 5 nodos | 5 cables
   Vars:   RelicsCollected (Integer = 0)
