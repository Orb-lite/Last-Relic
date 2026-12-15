# Tarea 19: Drop de cofres por monstruos

Lee `AGENTS.md`, `Docs/GDD.txt` y la tarea 18 (sistema de cofres por tier)
antes de tocar codigo. Depende de la tarea 18: reutiliza su tabla de
porcentajes, sus garantias y su pity. No dupliques la tabla de tiers en
otro lugar; este sistema solo decide CUANDO un monstruo suelta un cofre y
DE QUE TIPO, y el contenido lo genera el sistema de la tarea 18.

Primero busca en el proyecto las clases .cpp existentes de enemigos y el
sistema de muerte/drops que ya exista. La logica va en esas clases; no
crees clases nuevas de enemy/boss sin aprobacion. No inventes nombres de
enemigos, rutas ni assets: usa los que ya estan en el proyecto y en el GDD
(Marauders, Mire Leech, Altar Sentinel, Spires Watcher, Ossuary Knight,
Catacomb Wyrm, Black Bell Executioner / Ash Herald).

## Objetivo

Cuando un monstruo muere, el servidor tira si suelta un cofre fisico en el
piso, de que tipo, y lo spawnea junto al cadaver para que cualquier
jugador lo abra. Todo server-authoritative, con RNG con semilla registrada
en el log (enemigo, acto, tirada, resultado) para reproducir cualquier drop.

## Probabilidad de soltar cofre segun dificultad del monstruo

Data-driven, en una sola tabla editable. Cada fila suma 100 e incluye
"sin cofre".

- Dificultad I (Acto I-II, ej. Marauders, Mire Leech):
  sin cofre 70%, Rustic Stash 28%, Sealed Altar-Chest 2%, Vault 0%, Herald 0%.
- Dificultad II (Acto II-III, ej. Altar Sentinel, Spires Watcher):
  sin cofre 45%, Rustic Stash 30%, Sealed Altar-Chest 24%, Vault 1%, Herald 0%.
- Dificultad III (Acto III-IV, bosses de catacumba, ej. Ossuary Knight,
  Catacomb Wyrm):
  sin cofre 0%, Rustic Stash 0%, Sealed Altar-Chest 35%, Catacomb Vault 65%,
  Herald 0%. Un boss de catacumba SIEMPRE suelta cofre.
- Dificultad IV (Acto IV-V, Ash Herald / Black Bell Executioner):
  sin cofre 0%, Ash Herald Spoils 100%. Siempre, sin tirada.

Reglas:
- Si un enemigo no tiene dificultad asignada en los datos, usa
  Dificultad I y deja un warning en el log con su nombre. No truene.
- El tipo de cofre se decide al morir, no al abrir. El contenido se genera
  al abrir con el sistema de la tarea 18, usando la especializacion y el
  pity del jugador que abre (no del que mato al monstruo).
- El cofre dropeado es de todos: cualquiera puede abrirlo, incluido quien
  no dio el ultimo golpe. Sin loot instanciado por jugador en esta tarea.

## Spawn fisico del cofre

- Spawnea en la posicion del monstruo al morir, proyectado al piso
  (line trace hacia abajo) para que no flote ni se hunda. Si el punto cae
  dentro de una pared u obstaculo, busca el punto navegable mas cercano
  en un radio de 300 cm; si no hay, spawnea en la posicion del monstruo.
- Pequena animacion/impulso de aparicion si el sistema de items ya tiene
  una; si no, aparece directo. No toques las animaciones existentes.
- Placeholder mientras no hay arte: cubo con el color/emissive del tipo de
  cofre (Rustic = grey/marron, Altar = blue, Vault = purple, Herald = gold)
  y una luz o emitter sutil del mismo color para que se vea de lejos.
  Reutiliza los placeholders de la tarea 18 si ya existen.
- Colision: no bloquea el paso de jugadores ni de IA; solo responde al
  canal de interaccion. No debe empujar personajes ni quedarse atorado
  en el cadaver.

## Apertura, tiempos y limpieza

- Canal de apertura segun tipo (del GDD): Rustic 1.5s, Altar 3.0s,
  Vault 4.5s, Herald instantaneo al abrir. Si el jugador recibe dano o
  se mueve fuera de rango, el canal se cancela y el cofre queda cerrado.
- Alerta PvP al empezar a abrir (del GDD): Rustic audio 25m sin ping,
  Altar pilar de luz visible a 70m, Vault ping de eco a 120m,
  Herald marcador global en la brujula. Implementa lo que el proyecto ya
  soporte (audio/luz/ping); si falta un sistema (ej. brujula), deja el
  evento disparado y documentado en el reporte, no inventes el sistema.
- Un cofre abierto y vacio se marca como looteado (color apagado, sin luz)
  y se destruye a los 30s. Un cofre sin abrir dura hasta el fin del acto
  en que cayo + 1 acto, y luego se destruye solo. Nada de cofres eternos
  acumulandose: maximo 60 cofres de monstruo vivos a la vez; si se pasa,
  destruye primero los Rustic sin abrir mas viejos.
- Si el monstruo muere fuera de la zona jugable o en el vacio, no spawnees
  cofre y registralo en el log.

## Anti-farmeo y justicia

- Los monstruos que respawnean (si existen) bajan su probabilidad de cofre
  a la mitad en cada respawn dentro de la misma partida, minimo 5% de
  Rustic. Los bosses de Dificultad III/IV no respawnean.
- El pity de la tarea 18 aplica igual para cofres de monstruo: cuentan
  para el contador del jugador que los abre.

## Replicacion

- El cofre es un actor replicado: el servidor decide spawn, tipo, apertura
  y contenido; los clientes solo ven estado (cerrado/abriendo/looteado) y
  el contenido ya generado. Relevancia de red acorde al tamano del mapa;
  no repliques cofres al otro lado del mapa sin necesidad.
- Dos jugadores abriendo el mismo cofre a la vez: gana el primero que
  completa el canal; al otro se le cancela con feedback claro.

## Assets y Blueprints

- Nunca edites un .uasset como texto. Assets nuevos o modificados solo via
  Python del editor o commandlets, investigando referencias y defaults.
- Todo Blueprint tocado compila sin errores ni warnings nuevos; cada pin
  que la logica necesite queda conectado. Pin desconectado solo si la
  logica lo exige, justificado en el reporte con nodo y pin.
- Si la API de Python no puede configurar algo, detente ahi y deja la
  lista exacta de conexiones manuales en el reporte.

## Verificacion obligatoria

1. El proyecto compila sin errores nuevos.
2. Simulacion: 10,000 muertes por dificultad; el porcentaje real de cada
   tipo de cofre cae dentro de +-1.5 puntos de la tabla. Dificultad III
   y IV sueltan cofre en el 100% de los casos.
3. Prueba en PIE o test: matar un monstruo de cada dificultad, verificar
   spawn en el piso, apertura con su canal, contenido generado por la
   tarea 18, cancelacion al recibir dano, y limpieza del cofre looteado.
4. Resultados en `Docs/MONSTER_CHEST_DROPS.md`.

## Reporte final (obligatorio)

En espanol: archivos creados/modificados, donde vive la tabla de
probabilidades y como editarla, que enemigos quedaron en cada dificultad,
assets tocados con pins conectados y desconexiones justificadas,
resultado de la simulacion, como probar en PIE paso a paso, y todo lo que
no pudiste hacer o verificar, dicho claramente.
