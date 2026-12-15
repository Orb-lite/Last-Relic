# Tarea 18: Sistema de cofres por tier con drop justo

Lee `AGENTS.md` y `Docs/GDD.txt` antes de tocar codigo. Trabaja en pasos
pequenos y verificables. No inventes clases, rutas ni assets: primero busca
en el proyecto el sistema de loot/cofres/items que ya existe (incluidos los
cofres por tier que ya estan en Content) y reutilizalo. Si ya existe una
tabla de loot, extiendela; no crees un sistema paralelo.

## Objetivo

Implementar en C++ (logica en las clases .cpp existentes de player/enemy/
loot; no crear clases nuevas de player/enemy/boss sin aprobacion) un sistema
de cofres con varios items por cofre, tiers con porcentajes de dropeo y
reglas de justicia. El sistema debe ser data-driven: los porcentajes viven
en una sola tabla de datos editable (struct/DataTable), no regados por el
codigo. El roll debe ser server-authoritative y usar un RNG con semilla
registrada en el log para poder reproducir cualquier apertura.

## Tiers (ya existen en el GDD, no renombrar)

Tier 1 Grey "Rusted Forge", Tier 2 Green "Tempered Steel",
Tier 3 Blue "Astral Alchemy", Tier 4 Purple "Cursed Relic",
Tier 5 Gold "Royal Vestige".

Escala de poder por tier (multiplicador de stats base):
Grey 1.00, Green 1.08, Blue 1.16 + 1 afijo elemental,
Purple 1.24 + 1 pasiva, Gold 1.32 + efecto unico.
No aumentes estas diferencias: la habilidad debe pesar mas que la suerte.

## Tipos de cofre y probabilidad de tier POR ITEM

Cada item tira su tier por separado. Cada fila suma 100.

- Rustic Stash (3 items): Grey 65, Green 27, Blue 7, Purple 1, Gold 0.
- Sealed Altar-Chest (4 items): Grey 15, Green 38, Blue 34, Purple 11, Gold 2.
- Catacomb Vault (5 items): Grey 0, Green 12, Blue 38, Purple 38, Gold 12.
- Ash Herald Spoils (4 items): Grey 0, Green 0, Blue 8, Purple 57, Gold 35.

## Composicion de cada cofre (categorias garantizadas)

- Rustic Stash: 1 arma, 1 armadura, 1 wildcard.
- Sealed Altar-Chest: 1 arma, 2 armaduras, 1 wildcard.
  Garantia: minimo 1 item Blue o mejor en el cofre.
- Catacomb Vault: 1 arma, 2 armaduras, 1 off-hand/escudo, 1 wildcard.
  Garantia: minimo 1 item Purple o mejor en el cofre.
- Ash Herald Spoils: 1 arma, 2 armaduras, 1 wildcard.
  Garantia: minimo 1 item Purple o mejor en el cofre.

Wildcard: arma 30%, armadura 35%, off-hand 15%, consumible 20%.

Reglas de categorias:
- Las armaduras de un mismo cofre salen de slots distintos
  (casco, pecho, piernas, botas). Nunca dos items del mismo slot de
  armadura en un cofre.
- Los consumibles (pociones/viales) van en su propia tirada y nunca
  reemplazan el slot de arma o armadura garantizado.
- El arma tiene 30% de probabilidad de ser del tipo de la especializacion
  actual del jugador que abre; el 70% restante se reparte en partes iguales
  entre los demas tipos de arma (sword, club, axe, crossbows, magic).

## Garantias y pity (justicia)

- Si tras tirar todos los items no se cumple la garantia del cofre
  (Blue+ en Altar, Purple+ en Vault/Herald), sube el item de mayor tier
  del cofre al tier minimo garantizado. No vuelvas a tirar todo el cofre.
- Pity por jugador: lleva un contador de cofres abiertos sin obtener
  ningun item Blue o mejor. Al llegar a 3, el siguiente item de arma que
  salga de un cofre se fuerza a Blue como minimo y el contador se reinicia.
  El contador tambien se reinicia en cuanto salga cualquier Blue o mejor.
- Ningun cofre puede salir vacio ni con menos items de los definidos.

## Placeholders (mientras no hay arte final)

Usa las formas placeholder ya definidas: cubos para armadura/piernas,
rectangulos para espadas, rectangulos delgados para hachas, esferas para
mazas, cubos medianos para crossbows, emitters para magia, esferas
pequenas para pociones. El color del placeholder/emissive debe reflejar
el tier (grey, green, blue, purple, gold) para que el drop se lea de lejos.

## Assets y Blueprints

- Nunca edites un .uasset como texto: son binarios. Si necesitas crear o
  modificar assets referenciados desde C++, hazlo con scripts de Python
  del editor o commandlets, investigando antes referencias, dependencias,
  defaults y clases padre.
- Todo Blueprint tocado debe compilar sin errores ni warnings nuevos.
  Cada pin que la logica necesite debe quedar conectado; un pin
  desconectado solo se permite si la logica lo exige, y debes justificarlo
  en el reporte final con nombre de nodo y pin.
- Si la API de Python no puede conectar o configurar algo, detente en ese
  punto y deja la lista exacta de conexiones manuales (nodo y pin) en el
  reporte. No dejes trabajo a medias en silencio.
- Las animaciones ya estan hechas: no las toques, solo referencialas por
  su nombre real si hace falta.

## Verificacion obligatoria

1. El proyecto compila sin errores nuevos.
2. Escribe una prueba de simulacion (consola o test) que abra 10,000
   cofres de cada tipo y reporte el porcentaje real de cada tier.
   Debe caer dentro de +-1.5 puntos porcentuales de la tabla de arriba
   (la garantia y el pity pueden mover Blue/Purple ligeramente hacia
   arriba; documenta cuanto).
3. La misma simulacion verifica: ningun cofre vacio, ninguna armadura
   repetida de slot en un cofre, garantias cumplidas en el 100% de los
   cofres Altar/Vault/Herald, y pity disparandose tras 3 cofres sin Blue+.
4. Deja los resultados de la simulacion en `Docs/CHEST_DROP_SIMULATION.md`.

## Reporte final (obligatorio)

Termina con un reporte en espanol que incluya:
- Archivos creados/modificados y que hace cada uno.
- Donde vive la tabla de porcentajes y como editarla.
- Assets tocados, su configuracion, pins conectados y cualquier pin
  desconectado intencional con su justificacion.
- Resultado de la simulacion de 10,000 cofres por tipo.
- Como probar en PIE: que cofre abrir, que deberia salir y que log mirar.
- Cualquier cosa que no pudiste hacer y por que. Si algo no se puede
  verificar, dilo; no afirmes que funciona sin evidencia.
