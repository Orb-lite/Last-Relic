# Kit de agentes locales nocturnos — The Last Relic

## Instalacion (una vez)
1. Copia `runner.ps1` y la carpeta `tasks/` a la raiz del proyecto (junto al .uproject).
2. Pon el GDD en `Docs/` como texto o markdown (Aider no lee PDF bien).
   Si tienes el PDF: `pdftotext The_Last_Relic_Main_Page_EN.pdf Docs/GDD.txt` (o conviertelo como puedas y guardalo en Docs/).
3. Agrega a `.gitignore`: `Tools/agent_logs/` y `Tools/agent_state/`
4. Rama de trabajo: `git checkout -b agente/noche1`

## Antes de dormir
- Laptop conectada, suspension desactivada, editor de Unreal CERRADO (la GPU es para el agente).
- Ollama abierto.
- Prueba corta primero: `.\runner.ps1 -MaxTasks 1`
- Si la primera tarea sale bien: `.\runner.ps1`

## Que hace
- Toma las tareas de `tasks/` en orden, una por una, con Aider + modelo local (sin tokens).
- Despues de cada tarea compila el proyecto. Si falla, le devuelve el error al agente (max 3 intentos).
- Si una tarea no compila tras los intentos, se detiene y deja reporte. No sigue rompiendo cosas.
- Cada tarea terminada queda commiteada en tu rama. Nunca toca main, nunca hace push.
- Reporte en `Tools/agent_logs/REPORT.md`.

## Al despertar
1. Lee el reporte.
2. Revisa commits: `git log --oneline main..HEAD`
3. Prueba el juego. Mergea solo lo que sirva: `git checkout main; git merge agente/noche1`
4. Para repetir una tarea: borra su marca en `Tools/agent_state/` y corre el runner otra vez.

## Notas
- El modelo local es junior: espera errores de diseno. La puerta de compilacion evita desastres, no garantiza buen diseno.
- OneDrive sincronizando mientras el agente commitea puede dar conflictos. Si pasa seguido, mueve el proyecto fuera de OneDrive.
