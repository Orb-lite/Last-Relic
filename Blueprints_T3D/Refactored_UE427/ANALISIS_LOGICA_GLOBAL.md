# Reporte Global de Lógica del Juego — Last Relic (UE 4.27)

Generado: 2026-11-28T23:47:58.772Z

## Resumen Cuantitativo
- Assets analizados: 18 (17 Blueprints, 1 Behavior Trees)
- Nodos totales: 360
- Conexiones totales: 431
- Módulos de comentario: 53
- Variables declaradas: 64
- Errores críticos: 0 · Avisos: 1

## Flujos Principales del Juego
### 1. Ciclo IA Boss Gideon (Posesión -> Persecución -> Combate) [OK]
AIC_GideonBoss inicia BT_GideonBoss con is alive=true y TargetActor; BTS_UpdateGreystone mide distancia cada 0.15s para alternar entre Move To y BTT_GideonComboAttack.
- GideonPlayerCharacter (Refactorizado): Boss Character (AI Controller = AIC_GideonBoss) (0 errores)
- AIC_GideonBoss (Refactorizado · AIController): EventPossess -> RunBehaviorTree + Init Blackboard (0 errores)
- BT_GideonBoss (Refactorizado · Árbol): Selector Root -> Rama is alive / Move To / Combo (0 errores)
- BTT_GideonIsAlive (Refactorizado · BTService): BTService (EventReceiveTickAI -> actualiza "is alive") (0 errores)
- BTS_UpdateGreystone (Refactorizado · BTService): Actualiza DistanceToTarget, bInAttackRange y TargetActor (0 errores)

### 2. Ciclo Habilidades Boss (Burden & Meteor Javelin Top-Attack) [OK]
BTT_GideonComboAttack selecciona Slot 0 (Burden DoT + Slow) o Slot 1 (Meteor Javelin: lanzamiento +82°, cenit Z+1400, picada -90° y detonación AoE).
- BTT_GideonComboAttack (Refactorizado · 2 Ataques): Cast Gideon/Greystone -> Switch AttackCount (0..1) (0 errores)
- BP_GideonBurden (Refactorizado · 6 Módulos): Homing Projectile -> -15 directo + DoT (-5) + Slow (280) (0 errores)
- BP_GideonMeteor (Javelin Top-Attack CoD · 6 Módulos): Javelin Top-Attack -> -18 directo + -28 AoE (R=340) + -6 Burn (0 errores)

### 3. Ciclo Jugador, Animación y HUD (Greystone & ThirdPerson) [OK]
Control de movimiento, cámara, salto/combo con gasto de Stamina, detección por SphereTrace, recepción de daño (EventAnyDamage) y sincronización de AnimBP + Main_UI.
- Greystone (Refactorizado): Combo 3 ataques con gasto de Stamina y ApplyDamage (0 errores)
- Greystone_AnimBlueprint (Refactorizado): Calcula Speed y bIsInAir en cada frame (0 errores)
- ThirdPersonCharacter (Refactorizado): Locomoción, Salto con Stamina y EventAnyDamage (0 errores)
- Main_UI (Refactorizado): Actualiza barra de vida en formato "HP: X" (0 errores)

### 4. Ciclo Mundo, Reliquias e Integración VaRest [OK]
Chest_BlueTier envía telemetría JSON por VaRest al recoger una reliquia; ThirdPersonGameMode monta Main_UI e inicializa RelicsCollected; LanternMasterBP anima luces.
- ThirdPersonGameMode (Refactorizado): Inicializa RelicsCollected=0 y monta Main_UI (0 errores)
- Chest_BlueTier (Refactorizado): Overlap -> VaRest JSON POST -> abre cofre (0 errores)
- LanternMasterBP (Refactorizado): Timeline encender/apagar PointLight al acercarse (0 errores)
- BP_BARGHEST_OptionsSetUp (Refactorizado): Configura estado agresivo e inicia animación inicial (0 errores)

## Contrato de Blackboard (BB_GideonBoss)
- TargetActor (Object) [ok]: Escritores: AIC_GideonBoss (Refactorizado · AIController), BTS_UpdateGreystone (Refactorizado · BTService) | Lectores: BT_GideonBoss (Refactorizado · Árbol), BT_GideonBoss (Refactorizado · Árbol) — Contrato completo: tiene escritor activo y lector en Behavior Tree.
- is alive (Bool) [ok]: Escritores: AIC_GideonBoss (Refactorizado · AIController), BTT_GideonIsAlive (Refactorizado · BTService), BTT_GideonIsAlive (Refactorizado · BTService) | Lectores: BT_GideonBoss (Refactorizado · Árbol), BT_GideonBoss (Refactorizado · Árbol) — Inicializada en AIC_GideonBoss y actualizada en BTT_GideonIsAlive mediante Event Receive Tick AI (Controlled Pawn).
- bInAttackRange (Bool) [ok]: Escritores: BTS_UpdateGreystone (Refactorizado · BTService) | Lectores: BT_GideonBoss (Refactorizado · Árbol), BT_GideonBoss (Refactorizado · Árbol) — Contrato completo: tiene escritor activo y lector en Behavior Tree.
- DistanceToTarget (Float) [missing_reader]: Escritores: BTS_UpdateGreystone (Refactorizado · BTService) | Lectores: Ninguno — Actualizada por Service/Blueprint (informativa o pendiente de Decorator).
- AttackCount (Int) [ok]: Escritores: BTT_GideonComboAttack (Refactorizado · 2 Ataques) | Lectores: BTT_GideonComboAttack (Refactorizado · 2 Ataques) — Contrato completo: tiene escritor activo y lector en Behavior Tree.

## Hallazgos y Recomendaciones
- [WARNING] Selector · BT_GideonBoss (Refactorizado · Árbol): "BTT_GideonIsAlive" está conectado como BTService pero usa prefijo BTT_ (Task). -> Verifica que "BTT_GideonIsAlive" herede de BTService_BlueprintBase (recomendado renombrarlo a BTS_GideonIsAlive).

## Inventario por Asset
- BP_GideonMeteor (Javelin Top-Attack CoD · 6 Módulos) (Content/BP_GideonMeteor) | 53 nodos, 70 cables, 7 vars, 0 errores, 0 avisos
- Chest_BlueTier (Refactorizado) (Content/Chest_BlueTier) | 16 nodos, 19 cables, 3 vars, 0 errores, 0 avisos
- Main_UI (Refactorizado) (Content/Frostfang_Ice_Sword-5f96f32d/fbx/Main_UI) | 9 nodos, 8 cables, 2 vars, 0 errores, 0 avisos
- LanternMasterBP (Refactorizado) (Content/ModularGothicFantasyEnvironment/Blueprints/LanternMasterBP) | 11 nodos, 12 cables, 2 vars, 0 errores, 0 avisos
- Greystone (Refactorizado) (Content/ModularGothicFantasyEnvironment/DEMO/ThirdPersonBP/Blueprints/Greystone) | 33 nodos, 42 cables, 6 vars, 0 errores, 0 avisos
- AIC_GideonBoss (Refactorizado · AIController) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/AIC_GideonBoss) | 10 nodos, 10 cables, 3 vars, 0 errores, 0 avisos
- BP_GideonBurden (Refactorizado · 6 Módulos) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/BP_GideonBurden) | 34 nodos, 40 cables, 6 vars, 0 errores, 0 avisos
- BT_GideonBoss (Refactorizado · Árbol) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/BT_GideonBoss) | 10 nodos, 9 cables, 3 vars, 0 errores, 1 avisos
- BTS_UpdateGreystone (Refactorizado · BTService) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTS_UpdateGreystone) | 14 nodos, 18 cables, 4 vars, 0 errores, 0 avisos
- BTT_GideonComboAttack (Refactorizado · 2 Ataques) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonComboAttack) | 26 nodos, 44 cables, 3 vars, 0 errores, 0 avisos
- BTT_GideonIsAlive (Refactorizado · BTService) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonIsAlive) | 8 nodos, 10 cables, 2 vars, 0 errores, 0 avisos
- Gideon_BossAI (vs Greystone) (Content/ParagonGideon/Characters/Heroes/Gideon/Gideon_BossAI) | 31 nodos, 39 cables, 5 vars, 0 errores, 0 avisos
- GideonPlayerCharacter (Refactorizado) (Content/ParagonGideon/Characters/Heroes/Gideon/GideonPlayerCharacter) | 38 nodos, 44 cables, 7 vars, 0 errores, 0 avisos
- Greystone_AnimBlueprint (Refactorizado) (Content/ParagonGreystone/Characters/Heroes/Greystone/Greystone_AnimBlueprint) | 8 nodos, 8 cables, 2 vars, 0 errores, 0 avisos
- GreystonePlayerCharacter (Refactorizado) (Content/ParagonGreystone/Characters/Heroes/Greystone/GreystonePlayerCharacter) | 19 nodos, 21 cables, 3 vars, 0 errores, 0 avisos
- BP_BARGHEST_OptionsSetUp (Refactorizado) (Content/QuadrapedCreatures/Barghest/Blueprint/BP_BARGHEST_OptionsSetUp) | 8 nodos, 7 cables, 1 vars, 0 errores, 0 avisos
- ThirdPersonCharacter (Refactorizado) (Content/ThirdPersonBP/Blueprints/ThirdPersonCharacter) | 27 nodos, 25 cables, 4 vars, 0 errores, 0 avisos
- ThirdPersonGameMode (Refactorizado) (Content/ThirdPersonBP/Blueprints/ThirdPersonGameMode) | 5 nodos, 5 cables, 1 vars, 0 errores, 0 avisos