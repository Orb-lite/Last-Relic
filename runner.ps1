# Runner nocturno de agentes locales - Valdris Chronicle: The Last Relic
# Uso:  .\runner.ps1                 (procesa todas las tareas pendientes)
#       .\runner.ps1 -MaxTasks 3     (solo 3 tareas, para probar)
#       .\runner.ps1 -SkipCompile    (sin puerta de compilacion, no recomendado)
param(
    [int]$MaxTasks = 0,
    [int]$MaxFixAttempts = 3,
    [switch]$SkipCompile
)

$ErrorActionPreference = "Continue"
$env:OLLAMA_API_BASE = "http://127.0.0.1:11434"

$Root = Get-Location
$TasksDir = Join-Path $Root "tasks"
$StateDir = Join-Path $Root "Tools\agent_state"
$LogDir = Join-Path $Root "Tools\agent_logs"
New-Item -ItemType Directory -Force $StateDir, $LogDir | Out-Null
$Report = Join-Path $LogDir "REPORT.md"

function Log($msg) {
    $line = "[{0}] {1}" -f (Get-Date -Format "yyyy-MM-dd HH:mm:ss"), $msg
    Write-Host $line
    Add-Content -Encoding utf8 $Report $line
}

# --- Seguridad: nunca trabajar en main ---
$branch = (git branch --show-current).Trim()
if ($branch -eq "main" -or $branch -eq "master") {
    Write-Host "ERROR: estas en $branch. Crea una rama primero: git checkout -b agente/noche1" -ForegroundColor Red
    exit 1
}
Log "Runner iniciado en rama '$branch'"

# --- Verificar Ollama ---
try {
    Invoke-RestMethod -Uri "http://127.0.0.1:11434/api/tags" -TimeoutSec 5 | Out-Null
    Log "Ollama responde OK"
} catch {
    Write-Host "ERROR: Ollama no responde en 127.0.0.1:11434. Abre Ollama y reintenta." -ForegroundColor Red
    exit 1
}

# --- Detectar comando de compilacion de Unreal ---
$CompileCmd = $null
if (-not $SkipCompile) {
    $uproject = Get-ChildItem -Path $Root -Filter *.uproject | Select-Object -First 1
    $ueDirs = Get-ChildItem "C:\Program Files\Epic Games" -Directory -Filter "UE_*" -ErrorAction SilentlyContinue |
              Sort-Object Name -Descending
    if ($uproject -and $ueDirs) {
        $buildBat = Join-Path $ueDirs[0].FullName "Engine\Build\BatchFiles\Build.bat"
        $target = [IO.Path]::GetFileNameWithoutExtension($uproject.Name) + "Editor"
        $CompileCmd = "`"$buildBat`" $target Win64 Development -Project=`"$($uproject.FullName)`" -WaitMutex -NoHotReload"
        Log "Compilacion: $CompileCmd"
    } else {
        Log "AVISO: no se detecto Unreal para compilar; se sigue sin puerta de compilacion."
    }
}

function Invoke-Compile {
    if (-not $CompileCmd) { return $true }
    Log "Compilando..."
    $out = cmd /c $CompileCmd 2>&1
    $code = $LASTEXITCODE
    $out | Out-File -Encoding utf8 (Join-Path $LogDir "last_compile.log")
    if ($code -eq 0) { Log "Compilacion OK"; return $true }
    Log "Compilacion FALLO (codigo $code). Ver Tools\agent_logs\last_compile.log"
    return $false
}

function Invoke-Agent($taskFile) {
    aider --yes-always --no-suggest-shell-commands --no-detect-urls --no-check-update --message-file $taskFile
}

# --- Cola de tareas ---
$tasks = Get-ChildItem $TasksDir -Filter *.md | Sort-Object Name
$done = 0
foreach ($task in $tasks) {
    $marker = Join-Path $StateDir ($task.BaseName + ".done")
    if (Test-Path $marker) { Log "Saltando $($task.Name) (ya hecha)"; continue }
    if ($MaxTasks -gt 0 -and $done -ge $MaxTasks) { Log "Limite de $MaxTasks tareas alcanzado"; break }

    Log "=== Tarea: $($task.Name) ==="
    Invoke-Agent $task.FullName

    $ok = Invoke-Compile
    $attempt = 0
    while (-not $ok -and $attempt -lt $MaxFixAttempts) {
        $attempt++
        Log "Intento de correccion $attempt de $MaxFixAttempts"
        $errTail = (Get-Content (Join-Path $LogDir "last_compile.log") -Tail 60) -join "`n"
        $fixFile = Join-Path $LogDir "fix_task.md"
        Set-Content -Encoding utf8 $fixFile @"
Lee AGENTS.md. La tarea anterior dejo el proyecto sin compilar.
Corrige SOLO los errores de compilacion siguientes, sin cambiar la logica ni borrar sistemas.
Si un error viene de un asset o Blueprint que no puedes tocar por script, detente y reportalo.

Errores (ultimas lineas del log):
$errTail
"@
        Invoke-Agent $fixFile
        $ok = Invoke-Compile
    }

    if (-not $ok) {
        Log "DETENIDO: $($task.Name) no compila tras $MaxFixAttempts intentos. Revisa el reporte y el log."
        Add-Content -Encoding utf8 $Report "`n## Detenido en $($task.Name)`nRevisa Tools/agent_logs/last_compile.log, corrige a mano o ajusta la tarea, y vuelve a correr el runner. Las tareas anteriores quedaron commiteadas en la rama $branch."
        exit 2
    }

    # Commit de cualquier resto que Aider no haya commiteado (sin logs ni estado)
    git add -A -- . ":!Tools/agent_logs" ":!Tools/agent_state"
    $pending = git status --porcelain
    if ($pending) {
        git commit -m "Agente local: $($task.BaseName)"
    }
    New-Item -ItemType File -Force $marker | Out-Null
    $done++
    Log "Tarea completada: $($task.Name)"
}

Log "Runner termino. Tareas completadas en esta corrida: $done"
Add-Content -Encoding utf8 $Report "`n## Corrida terminada $(Get-Date -Format 'yyyy-MM-dd HH:mm')`nTareas completadas: $done. Revisa los commits de la rama $branch antes de mergear a main."
Write-Host "`nListo. Reporte en Tools\agent_logs\REPORT.md" -ForegroundColor Green
