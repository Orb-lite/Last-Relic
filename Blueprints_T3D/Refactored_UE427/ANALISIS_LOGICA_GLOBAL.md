# Reporte Global de Lógica del Juego — Last Relic (UE 4.27)

Generado: 2026-11-29T00:21:06.742Z

## Resumen Cuantitativo
- Assets analizados: 19 (18 Blueprints, 1 Behavior Trees)
- Nodos totales: 420
- Conexiones totales: 507
- Módulos de comentario: 57
- Variables declaradas: 108
- Errores críticos: 0 · Avisos: 1

## Flujos Principales del Juego
### 1. Ciclo IA Boss Gideon (Posesión -> Persecución -> Combate) [OK]
AIC_GideonBoss inicia BT_GideonBoss con is alive=true y TargetActor; BTS_UpdateGreystone mide distancia cada 0.15s para alternar entre Move To y BTT_GideonComboAttack.
- GideonPlayerCharacter (Refactorizado): Boss Character (AI Controller = AIC_GideonBoss) (0 errores)
- AIC_GideonBoss (Refactorizado · AIController): EventPossess -> RunBehaviorTree + Init Blackboard (0 errores)
- BT_GideonBoss (Refactorizado · Árbol): Selector Root -> Rama is alive / Move To / Combo (0 errores)
- BTT_GideonIsAlive (Refactorizado · BTService): BTService (EventReceiveTickAI -> actualiza "is alive") (0 errores)
- BTS_UpdateGreystone (Refactorizado · BTService): Actualiza DistanceToTarget, bInAttackRange y TargetActor (0 errores)

### 2. Ciclo Habilidades Wizard Lv.45 (Burden & Meteor Javelin Top-Attack) [OK]
BTT_GideonComboAttack alterna Slot 0 (Seal of Gravity: -24 directo + 3x -9 DoT + Slow 240) y Slot 1 (Seal of Cataclysm: Javelin +82°, cenit Z+1400, -32 directo + -58 AoE + -12 Burn).
- BTT_GideonComboAttack (Refactorizado · 2 Ataques): Gideon Wizard Lv.45 (999 HP) -> Switch AttackCount (0..1) (0 errores)
- BP_GideonBurden (Refactorizado · 6 Módulos): Seal of Gravity -> -24 directo + 3x -9 DoT + Slow 240 (-60%) (0 errores)
- BP_GideonMeteor (Javelin Top-Attack CoD · 6 Módulos): Seal of Cataclysm -> -32 directo + -58 AoE (R=340) + -12 Burn (0 errores)

### 3. Ciclo Warrior de Espada Lv.35, Animación y HUD (Greystone & ThirdPerson) [OK]
Sword Warrior Lv.35 (455 HP, 610 Ether, BaseDamage 36.2, ArmorMit 0.484x) con combo de espada, salto con Stamina, EventAnyDamage y sincronización de AnimBP + Main_UI.
- Greystone (Refactorizado): Sword Lv.35 (455 HP · 36.2 Dmg · ArmorMit 0.484x) combo 3 golpes (0 errores)
- Greystone_AnimBlueprint (Refactorizado): Calcula Speed y bIsInAir en cada frame (0 errores)
- ThirdPersonCharacter (Refactorizado): Locomoción, Salto con Stamina y EventAnyDamage (Max 455 HP) (0 errores)
- Main_UI (Refactorizado): Actualiza barra de vida en formato "Lv.35 Warrior HP: X" (0 errores)

### 4. Ciclo Mundo, Ice Sword Blue Rare e Integración VaRest [OK]
Chest_BlueTier entrega ice_Sword_BlueTier (Tier Blue Rare · 38 Atk · Frost -20% Spd) por VaRest; ThirdPersonGameMode monta Main_UI; LanternMasterBP y Barghest animan el mundo.
- ThirdPersonGameMode (Refactorizado): Inicializa RelicsCollected=0 y monta Main_UI (0 errores)
- Chest_BlueTier (Refactorizado): Overlap -> VaRest JSON POST -> equipa Ice Sword Blue Rare (38 Atk) (0 errores)
- LanternMasterBP (Refactorizado): Timeline encender/apagar PointLight al acercarse (0 errores)
- BP_BARGHEST_OptionsSetUp (Refactorizado): Configura estado agresivo e inicia animación inicial (0 errores)

### 5. Ciclo Monstruo Gorila: Enemy_Troll (SK_Troll_Poison Lv.38 · 4 Ataques) [OK]
Bruto Gorila Catacomb Tier III (873 HP, ArmorMit 0.470x) con persecución AIMoveTo y combo de 4 ataques reales: HandSwipe (-26), Overhead Slam (-42 AoE), Charge (-34) y Poison Vomit (-18).
- BP_EnemyTroll (Gorila Brute · SK_Troll_Poison Lv.38): Aggro -> AIMoveTo -> Combo 4 ataques Gorila + AnyDamage 0.470x (0 errores)
- Greystone (Refactorizado): Recibe impactos del Troll y responde con Ice Sword Blue Rare (0 errores)
- Chest_BlueTier (Refactorizado): Recompensa / Ice Sword Blue Rare (38 Atk · Frost) (0 errores)

## Contrato de Blackboard (BB_GideonBoss)
- TargetActor (Object) [ok]: Escritores: AIC_GideonBoss (Refactorizado · AIController), BTS_UpdateGreystone (Refactorizado · BTService) | Lectores: BT_GideonBoss (Refactorizado · Árbol), BT_GideonBoss (Refactorizado · Árbol) — Contrato completo: tiene escritor activo y lector en Behavior Tree.
- is alive (Bool) [ok]: Escritores: AIC_GideonBoss (Refactorizado · AIController), BTT_GideonIsAlive (Refactorizado · BTService), BTT_GideonIsAlive (Refactorizado · BTService) | Lectores: BT_GideonBoss (Refactorizado · Árbol), BT_GideonBoss (Refactorizado · Árbol) — Inicializada en AIC_GideonBoss y actualizada en BTT_GideonIsAlive mediante Event Receive Tick AI (Controlled Pawn).
- bInAttackRange (Bool) [ok]: Escritores: BTS_UpdateGreystone (Refactorizado · BTService) | Lectores: BT_GideonBoss (Refactorizado · Árbol), BT_GideonBoss (Refactorizado · Árbol) — Contrato completo: tiene escritor activo y lector en Behavior Tree.
- DistanceToTarget (Float) [missing_reader]: Escritores: BTS_UpdateGreystone (Refactorizado · BTService) | Lectores: Ninguno — Actualizada por Service/Blueprint (informativa o pendiente de Decorator).
- AttackCount (Int) [ok]: Escritores: BTT_GideonComboAttack (Refactorizado · 2 Ataques) | Lectores: BTT_GideonComboAttack (Refactorizado · 2 Ataques) — Contrato completo: tiene escritor activo y lector en Behavior Tree.

## Hallazgos y Recomendaciones
- [WARNING] Selector · BT_GideonBoss (Refactorizado · Árbol): "BTT_GideonIsAlive" está conectado como BTService pero usa prefijo BTT_ (Task). -> Verifica que "BTT_GideonIsAlive" herede de BTService_BlueprintBase (recomendado renombrarlo a BTS_GideonIsAlive).

## Inventario por Asset
- BP_GideonMeteor (Javelin Top-Attack CoD · 6 Módulos) (Content/BP_GideonMeteor) | 53 nodos, 70 cables, 10 vars, 0 errores, 0 avisos
- Chest_BlueTier (Refactorizado) (Content/Chest_BlueTier) | 16 nodos, 19 cables, 7 vars, 0 errores, 0 avisos
- Main_UI (Refactorizado) (Content/Frostfang_Ice_Sword-5f96f32d/fbx/Main_UI) | 9 nodos, 8 cables, 2 vars, 0 errores, 0 avisos
- BP_EnemyTroll (Gorila Brute · SK_Troll_Poison Lv.38) (Content/InfinityBladeAdversaries/Enemy/Enemy_Troll/BP_EnemyTroll) | 58 nodos, 74 cables, 14 vars, 0 errores, 0 avisos
- LanternMasterBP (Refactorizado) (Content/ModularGothicFantasyEnvironment/Blueprints/LanternMasterBP) | 11 nodos, 12 cables, 2 vars, 0 errores, 0 avisos
- Greystone (Refactorizado) (Content/ModularGothicFantasyEnvironment/DEMO/ThirdPersonBP/Blueprints/Greystone) | 34 nodos, 43 cables, 14 vars, 0 errores, 0 avisos
- AIC_GideonBoss (Refactorizado · AIController) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/AIC_GideonBoss) | 10 nodos, 10 cables, 3 vars, 0 errores, 0 avisos
- BP_GideonBurden (Refactorizado · 6 Módulos) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/BP_GideonBurden) | 34 nodos, 40 cables, 9 vars, 0 errores, 0 avisos
- BT_GideonBoss (Refactorizado · Árbol) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/BT_GideonBoss) | 10 nodos, 9 cables, 3 vars, 0 errores, 1 avisos
- BTS_UpdateGreystone (Refactorizado · BTService) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTS_UpdateGreystone) | 14 nodos, 18 cables, 4 vars, 0 errores, 0 avisos
- BTT_GideonComboAttack (Refactorizado · 2 Ataques) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonComboAttack) | 26 nodos, 44 cables, 5 vars, 0 errores, 0 avisos
- BTT_GideonIsAlive (Refactorizado · BTService) (Content/ParagonGideon/Characters/Heroes/AI_SettUP/BTT_GideonIsAlive) | 8 nodos, 10 cables, 2 vars, 0 errores, 0 avisos
- Gideon_BossAI (vs Greystone) (Content/ParagonGideon/Characters/Heroes/Gideon/Gideon_BossAI) | 31 nodos, 39 cables, 5 vars, 0 errores, 0 avisos
- GideonPlayerCharacter (Refactorizado) (Content/ParagonGideon/Characters/Heroes/Gideon/GideonPlayerCharacter) | 39 nodos, 45 cables, 11 vars, 0 errores, 0 avisos
- Greystone_AnimBlueprint (Refactorizado) (Content/ParagonGreystone/Characters/Heroes/Greystone/Greystone_AnimBlueprint) | 8 nodos, 8 cables, 2 vars, 0 errores, 0 avisos
- GreystonePlayerCharacter (Refactorizado) (Content/ParagonGreystone/Characters/Heroes/Greystone/GreystonePlayerCharacter) | 19 nodos, 21 cables, 9 vars, 0 errores, 0 avisos
- BP_BARGHEST_OptionsSetUp (Refactorizado) (Content/QuadrapedCreatures/Barghest/Blueprint/BP_BARGHEST_OptionsSetUp) | 8 nodos, 7 cables, 1 vars, 0 errores, 0 avisos
- ThirdPersonCharacter (Refactorizado) (Content/ThirdPersonBP/Blueprints/ThirdPersonCharacter) | 27 nodos, 25 cables, 4 vars, 0 errores, 0 avisos
- ThirdPersonGameMode (Refactorizado) (Content/ThirdPersonBP/Blueprints/ThirdPersonGameMode) | 5 nodos, 5 cables, 1 vars, 0 errores, 0 avisos