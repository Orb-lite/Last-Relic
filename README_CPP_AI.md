# IA de combate en C++ (UE 4.27)

El módulo `VC_LastRelic` agrega actores base, controladores, AnimInstances, servicios y tareas de Behavior Tree en `Source/VC_LastRelic/Private/RelicCombatAI.*` y `RelicChestRewards.*`.

## Clases para asignar manualmente

| Blueprint existente | Base C++ | Controller C++ | AnimInstance C++ |
| --- | --- | --- | --- |
| Gideon enemigo | `AGideonCombatantCharacter` | `AGideonCombatAIController` | `UGideonCombatAnimInstance` |
| Greystone | `AGreystoneCombatantCharacter` | Player Controller existente | `UGreystoneCombatAnimInstance` |
| Troll enemigo | `ATrollCombatantCharacter` | `ATrollCombatAIController` | `UTrollCombatAnimInstance` |

Al reparentar los Blueprints, conserva el Skeletal Mesh y el AnimBP asignados. Si el constructor o `BeginPlay()` detectan un controlador o malla sin asignar, cargan los fallbacks (`AGideonCombatAIController` / `ATrollCombatAIController`, `SK_Troll_Poison`, `Troll_ABP`, `ABP_GideonCombat_CPP`). Si no reparentas, añade la etiqueta `Greystone` al jugador.

## Solución de `Troll_ABP` y fallback automático

- Se restauraron `URelicCombatAnimInstance`, `UGideonCombatAnimInstance`, `UGreystoneCombatAnimInstance` y `UTrollCombatAnimInstance`, evitando que cualquier `AnimBlueprint` reparentado quede corrupto por falta de clase padre.
- Si `Troll_ABP` tiene errores de compilación en el editor o no instancia un `UAnimInstance`, `ATrollCombatantCharacter::Tick()` activa automáticamente el modo de animación directa (`SingleNode`) reproduciendo `ExoGame_Troll_Idle_New`, `ExoGame_Troll_Walk_Fwd`, las 4 secuencias de ataque y `ExoGame_Troll_React_Death` para que nunca quede en T-pose.
- Si `Troll_ABP` está sano, C++ envía `AttackCount` acotado al rango `0..2` del `BlendListByInt` existente y reproduce los ataques vía Montage dinámico en `DefaultSlot`. Para restaurar o limpiar `Troll_ABP` manualmente en UE 4.27:
  1. Compila primero en Visual Studio (`Development Editor | Win64`).
  2. Abre `Troll_ABP` -> `Class Settings` -> Parent Class: `UTrollCombatAnimInstance`.
  3. En `AnimGraph`, asegúrate de conectar un nodo `Slot 'DefaultSlot'` antes del `Output Pose` y limpia el `EventGraph` si ya usas `NativeUpdateAnimation`.

## Movimiento / BB, BT y ataques verificados

- **Persecución y rango 2D con cápsula**: tanto `ARelicCombatAIController` como `UBTS_RelicCombatState` miden distancia 2D + suma de radios de cápsula, ignoran objetivos muertos y usan `AddMovementInput` directo si no hay `NavMeshBoundsVolume`.
- **Sincronización Blackboard + Watchdog**: `UBTS_RelicCombatState` escribe simultáneamente `bInAttackRange`/`bInInRange` y `bIsAlive`/`bIsIsAlive`/`is alive`. Si un Behavior Tree queda bloqueado en rango de ataque, el controlador dispara el ataque directamente tras el cooldown.
- **Ataques del Troll (`ATrollCombatantCharacter`)**:
  - `0` Hand Swipe: wind-up `0.32s`, daño escalado en cono frontal + `P_ky_hit2`.
  - `1` Overhead Slam: wind-up `0.45s`, impacto radial frontal + `P_ky_hit2`.
  - `2` Charge: impulso frontal real (`LaunchCharacter`) + impacto con knockback.
  - `3` Poison Vomit: traza segmentada real (`PointDistToSegment`), daño inicial + 3 ticks de veneno.
- **Ataques de Gideon (`AGideonCombatantCharacter`)**:
  - `0` Gravity/Burden: `P_Burden_Cast`, `P_Gideon_Burden_HitCharacter`, DoT y slow sin acumulación infinita ni reducción permanente de velocidad.
  - `1` Meteor (CD 14s): `P_Meteor_Cast`, `P_Gideon_Meteor_Portal`, impacto radial completo con `P_Gideon_MeteorBigImpact` y quemadura en área.
- **Jugador (`RelicChestRewards.cpp`)**: espada y pergamino filtran enemigos muertos y compensan el radio de cápsula en enemigos grandes como el Troll.

## Compilar

Abre `VC_LastRelic.sln` con Visual Studio 2019, selecciona `Development Editor` y `Win64`, y compila `VC_LastRelicEditor` antes de abrir el proyecto en Unreal Engine 4.27.
