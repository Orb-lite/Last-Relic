# IA de combate en C++ (UE 4.27)

El módulo `VC_LastRelic` agrega actores base, controladores, servicios y tareas de Behavior Tree en `Source/VC_LastRelic/Private/RelicCombatAI.*`. Los assets existentes de mapa, malla, AnimBP, Blackboard y Behavior Tree no se editan.

## Clases para asignar manualmente

| Blueprint existente | Base C++ | Controller C++ |
| --- | --- | --- |
| Gideon enemigo | `AGideonCombatantCharacter` | `AGideonCombatAIController` |
| Greystone | `AGreystoneCombatantCharacter` | Player Controller existente |
| Troll enemigo | `ATrollCombatantCharacter` | `ATrollCombatAIController` |

Al reparentar los Blueprints, conserva el Skeletal Mesh y el AnimBP asignados. Si no reparentas, añade la etiqueta `Greystone` al actor que debe ser perseguido. Los controladores buscan esa etiqueta; `TargetTag` se puede cambiar en defaults.

El C++ de Greystone ya enlaza `LeftMouseButton` en `SetupPlayerInputComponent`, busca al enemigo más cercano etiquetado como `Gideon` o `Troll`, recorre el combo y descuenta stamina. El C++ de los enemigos toma el objetivo etiquetado como `Greystone`.

## Movimiento / BB y BT

Con `BehaviorTreeAsset` sin asignar, el controlador C++ busca al actor etiquetado, actualiza `TargetActor` si existe Blackboard, persigue con `MoveToActor` y ataca al entrar en rango. Se requiere un `NavMeshBoundsVolume` que cubra el camino y que el pawn tenga `Auto Possess AI` configurado.

Para ejecutar un Behavior Tree, asigna `BehaviorTreeAsset` y activa `bUseBehaviorTree`. Configura el Blackboard del BT y agrega el servicio C++ correspondiente: `UBTS_GideonCombatState` o `UBTS_TrollCombatState`. Nombres por defecto:

- Gideon: `TargetActor`, `DistanceToTarget`, `bInAttackRange`, `is alive`.
- Troll: `TargetActor`, `DistanceToTarget`, `bInAttackRange`, `bIsAlive`, `bIsDead`, `bInAggroRange`.

Los servicios validan que cada clave exista antes de escribirla. Inserta tareas `UBTT_GideonAttack` y `UBTT_TrollAttack` en las ramas de ataque. `AttackIndex=-1` selecciona un ataque aleatorio; índices fijos son Gideon 0 (Gravity) / 1 (Meteor), Troll 0 (Swipe) / 1 (Slam) / 2 (Charge) / 3 (Poison). El BT debe incluir un `Move To` con la clave `TargetActor`.

## Animaciones y efectos 3D

El código carga assets existentes por rutas `/Game/...`:

- Gideon: `Burden_Fast_Montage`, `RMB_Cast_Montage`, partículas de Burden y Meteor.
- Greystone: `Attack_PrimaryA/B/C_Montage` y `P_Greystone_Primary_Impact`.
- Troll: secuencias `ExoGame_Troll_Attack_HandSwipe`, `_Overhead`, `_Charge` y `_Vomit`. El código actualiza las variables del AnimBP `bIsAttacking` y `AttackCount` y baja `bIsAttacking` al acabar la secuencia. Los nombres de variables son editables.

Las animaciones de movimiento siguen viniendo del AnimBP asignado al Skeletal Mesh. Para que el Montage de cada personaje se vea, su AnimGraph tiene que contener el Slot usado por ese Montage.

## Control de AnimBlueprint desde C++

Reparenta los AnimBlueprints existentes a `UGideonCombatAnimInstance`, `UGreystoneCombatAnimInstance` o `UTrollCombatAnimInstance`. `NativeUpdateAnimation` calcula `Speed`, `Direction`, salto/caída y estados de ataque, reacción y muerte, y sincroniza los nombres que usan los AnimBlueprints (`bIsInAir`/`IsInAir`/`isInAir`, `bIsAttacking`/`IsAttacking`/`isAttacking`, `AttackCount`/`CurrentAttack`, etc.). La lógica del EventGraph puede quitarse después de reparentar.

Mantén el AnimGraph y sus estados/poses: C++ actualiza los datos y reproduce los assets, mientras el AnimGraph mezcla y envía las poses al esqueleto. Si se borra también ese grafo, no habrá locomoción mezclada que renderizar. Los ataques aplican daño solo si un `Sweep` del canal `Pawn` confirma la colisión; los impactos de área usan daño radial con oclusión.

## Compilar

Abre `VC_LastRelic.sln` con Visual Studio 2019, selecciona `Development Editor` y `Win64`, y compila `VC_LastRelicEditor`. También se puede compilar desde el editor con Live Coding desactivado.
