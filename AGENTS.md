
## Assets .uasset (regla actualizada, reemplaza la anterior)
- Si una tarea requiere tocar .uasset o Blueprints, primero investiga todo lo necesario: referencias, dependencias, valores por defecto, clases padre y como se usa el asset en el nivel.
- Nunca editar .uasset como texto ni a mano: son binarios. Los cambios se hacen con scripts de Python del editor de Unreal o commandlets.
- Antes de modificar un asset, confirma que hay commit de respaldo en la rama actual.
- Todo Blueprint tocado debe compilar sin errores ni warnings nuevos. Si no compila, revierte el cambio y reporta.
- Pines: todo pin que la logica necesite debe quedar conectado. Un pin desconectado solo es valido si la logica lo pide, y debes justificarlo por escrito en tu reporte.
- Si la API de Python no permite conectar un pin o configurar un nodo, detente: deja la lista exacta de conexiones manuales para Isaac, con nombre de nodo y pin, en vez de dejar el grafo a medias.
- Verifica en PIE o con el bot de prueba que el cambio funciona en juego, no solo que compila.
- Reporte final obligatorio: assets tocados, que se configuro, pines conectados, pines desconectados intencionales y por que, y como probarlo.

## Edit format (mandatory)
- File paths must be real paths from this repository. Never invent paths like Source/MyProject.
- Use Aider SEARCH/REPLACE blocks exactly. No Spanish headers like Archivo: before file names.
- Code, comments and file names in English. Spanish only in the final report to Isaac.
- Before editing, list the real files you found in the repo that you will touch.
- If you cannot find the existing system, say so in the report instead of inventing one.
