# Tarea 20: Cofres en el piso del nivel (colocacion por actos)

Lee `AGENTS.md`, `Docs/GDD.txt` y las tareas 18 (contenido de cofres) y 19
(drop de monstruos) antes de tocar codigo. Este sistema coloca cofres
fisicos en el nivel desde el inicio de la partida, repartidos por zonas y
actos. Reutiliza el actor de cofre y la tabla de la tarea 18; no crees un
segundo tipo de cofre ni dupliques porcentajes.

Primero audita el nivel actual: que mapa es el jugable, que zonas existen
(costas/bosques, marismas, periferia amurallada, ciudadela, catacumbas,
Throne Hall segun el GDD), donde estan los spawn points de jugadores y si
ya hay cofres colocados a mano. Reporta lo que encuentres antes de colocar
nada. No inventes zonas que no existan en el nivel; si una zona del GDD no
esta construida, documentalo y trabaja con las que si estan.

## Objetivo

Un sistema de puntos de spawn de cofres (chest spawn points) editable en
el nivel, que al iniciar la partida decide en el servidor que puntos
tienen cofre y de que tipo, con densidad y calidad segun el acto y la
zona. Asi cada partida el loot cambia de lugar pero la distribucion sigue
siendo justa: nadie gana por memorizar un cofre fijo, y ninguna zona de
inicio queda vacia ni cargada de loot bueno.

## Puntos de spawn

- Crea (o reutiliza si existe) un actor/punto de spawn de cofre colocable
  en el editor con estas propiedades editables: zona, acto minimo en que
  puede activarse, peso de probabilidad, y tipo de cofre permitido
  (fijo o "segun tabla de zona").
- Coloca puntos en el nivel actual con criterio de diseno: cerca de
  campamentos, ruinas, altares, esquinas de edificios y puntos de interes;
  nunca en medio de un pasillo vacio, nunca bloqueando puertas, escaleras
  ni rutas de IA, y nunca a menos de 15m de un spawn point de jugador
  (para que nadie nazca encima de un cofre bueno).
- Separacion minima entre puntos de la misma zona: 25m, para que el loot
  se reparta y obligue a moverse.
- Si colocar puntos a mano en el nivel requiere tocar el .umap, hazlo con
  Python del editor, con un commit de respaldo antes, y verifica que el
  nivel sigue abriendo y compilando. Si no puedes hacerlo de forma segura,
  deja el sistema completo en C++ con los puntos definidos en una tabla de
  datos (posiciones aproximadas por zona) y documenta en el reporte como
  colocarlos a mano en el editor. No dejes el nivel roto.

## Densidad y tipos por acto/zona

Data-driven, una sola tabla editable. Porcentaje = probabilidad de que un
punto activo tenga cofre; el tipo se tira con la segunda tabla.

Activacion de puntos por acto:
- Acto I (costas y bosques, zona de inicio): 60% de los puntos activos.
- Acto II (marismas, periferia): 50% de los puntos activos; los
  Altar-Chests sellados aparecen aqui, con guardianes si el sistema de
  enemigos ya lo soporta (si no, solo el cofre sellado y documentalo).
- Acto III (ciudadela y catacumbas): 40% de los puntos activos, pero de
  mayor calidad. La Vault de 3 cofres de las catacumbas es fija: siempre
  existe, se abre con la Ossuary Key del boss (tarea 19 / GDD); si la llave
  aun no existe en el proyecto, la Vault queda cerrada con mensaje claro y
  documentado, no abierta gratis.
- Acto IV-V (Black Bell y Throne Hall): no aparecen cofres nuevos de piso;
  solo queda el drop del Ash Herald (tarea 19). Los cofres de piso sin
  abrir fuera de la zona segura se destruyen cuando la Ash los alcanza.

Tipo de cofre por zona (cada fila suma 100):
- Zona de inicio (Acto I): Rustic 90%, Altar 10%, Vault 0%, Herald 0%.
- Zona media (Acto II): Rustic 45%, Altar 50%, Vault 5%, Herald 0%.
- Ciudadela (Acto III): Rustic 15%, Altar 55%, Vault 30%, Herald 0%.
- Catacumbas (Acto III): Rustic 0%, Altar 40%, Vault 60%, Herald 0%
  (aparte de la Vault fija de 3 cofres).
- Herald Spoils NUNCA aparece como cofre de piso: solo dropea del boss.

Justicia de distribucion:
- Garantia por zona de inicio: cada area de spawn de jugadores tiene al
  menos 2 cofres Rustic activos en un radio de 60m al empezar. Si la
  tirada no los da, fuerza los puntos mas cercanos. Nadie empieza sin loot.
- Tope por zona: ninguna zona puede tener mas del doble de cofres activos
  que la zona vecina del mismo acto. Si la tirada lo rompe, desactiva
  puntos al azar de la zona cargada hasta cumplir.
- La semilla de la partida decide la colocacion y queda en el log, para
  reproducir la distribucion de cualquier partida.

## Cofres sellados de piso

- Altar-Chest de piso: sellado e invulnerable hasta que caigan sus
  guardianes (si existen en el nivel) y canal de apertura de 3.0s con
  pilar de luz visible a 70m, igual que en la tarea 19.
- Vault de piso: canal de 4.5s, ping de eco a 120m.
- Rustic de piso: canal de 1.5s, audio bajo a 25m, sin ping.
- Mismas reglas de cancelacion por dano, cofre looteado que se apaga y se
  destruye a los 30s, y un solo ganador si dos abren a la vez (tarea 19).

## Placeholder y lectura visual

- Mismo placeholder de la tarea 18/19: cubo con color/emissive por tipo
  (Rustic grey/marron, Altar blue, Vault purple) y luz/emitter sutil.
  Un cofre sellado se distingue de uno abierto a simple vista.
- Colision solo para interaccion; no bloquea jugadores ni IA.

## Replicacion y rendimiento

- El servidor decide activacion y tipos al iniciar; los clientes reciben
  solo los cofres activos. Relevancia de red por distancia.
- Maximo 120 cofres de piso activos a la vez en todo el mapa; si la tabla
  pide mas, escala la activacion proporcionalmente y registralo en el log.

## Assets y Blueprints

- Nunca edites .uasset/.umap como texto. Cambios de nivel y assets solo
  via Python del editor o commandlets, con commit de respaldo antes.
- Todo Blueprint tocado compila sin errores ni warnings nuevos; cada pin
  necesario conectado; desconexiones solo justificadas en el reporte con
  nodo y pin. Si la API no puede algo, detente y deja la lista manual
  exacta en el reporte.
- Animaciones existentes intactas; solo referenciar por nombre real.

## Verificacion obligatoria

1. El proyecto compila y el nivel abre sin errores nuevos.
2. Simulacion sin abrir el editor: 1,000 partidas simuladas de colocacion;
   verifica garantia de 2 Rustic por zona de inicio en el 100%, tope de
   densidad entre zonas, porcentajes de tipo por zona dentro de +-2
   puntos, y cero Herald de piso.
3. Prueba en PIE: iniciar partida, recorrer una zona de inicio y una de
   Acto II/III, abrir un Rustic y un Altar sellado, verificar canales,
   alertas y limpieza. Captura o log de cuantos cofres activos hubo.
4. Resultados y mapa de puntos colocados en `Docs/FLOOR_CHESTS.md`
   (zona, cantidad de puntos, cantidad activa promedio).

## Reporte final (obligatorio)

En espanol: auditoria del nivel que encontraste, archivos
creados/modificados, donde vive la tabla de densidad/tipos y como
editarla, cuantos puntos colocaste por zona y como moverlos en el editor,
assets/nivel tocados con pins y desconexiones justificadas, resultado de
la simulacion, como probar en PIE, y todo lo que no pudiste hacer o
verificar, dicho claramente. Si una zona del GDD no existe en el nivel,
dilo y no la inventes.
