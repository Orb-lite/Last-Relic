# Runner nocturno de agentes locales - Valdris Chronicle: The Last Relic
param(
    [int]$MaxTasks = 0,
    [int]$MaxFixAttempts = 3,
    [switch]$SkipCompile
)
$ErrorActionPreference = "Continue"
$env:OLLAMA_API_BASE = "http://127.0.0.1:11434"
Remove-Item Env:OPENROUTER_API_KEY -ErrorAction SilentlyContinue
Remove-Item Env:OPENAI_API_KEY -ErrorAction SilentlyContinue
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
$branch = (git branch --show-current).Trim()
if ($branch -eq "main" -or $branch -eq "master") {
    Write-Host "ERROR: estas en $branch. Crea una rama: git checkout -b agente/noche1" -ForegroundColor Red
    exit 1
}
Log "Runner iniciado en rama '$branch'"
try {
    Invoke-RestMethod -Uri "http://127.0.0.1:11434/api/tags" -TimeoutSec 5 | Out-Null
    Log "Ollama responde OK"
} catch {
    Write-Host "ERROR: Ollama no responde. Abre Ollama y reintenta." -ForegroundColor Red
    exit 1
}
$CompileCmd = $null
if (-not $SkipCompile) {
    $uproject = Get-ChildItem -Path $Root -Filter *.uproject | Select-Object -First 1
    $ueDirs = Get-ChildItem "C:\Program Files\Epic Games" -Directory -Filter "UE_*" -ErrorAction SilentlyContinue | Sort-Object Name -Descending
    if ($uproject -and $ueDirs) {
        $buildBat = Join-Path $ueDirs[0].FullName "Engine\Build\BatchFiles\Build.bat"
        $target = [IO.Path]::GetFileNameWithoutExtension($uproject.Name) + "Editor"
        $CompileCmd = "`"$buildBat`" $target Win64 Development -Project=`"$($uproject.FullName)`" -WaitMutex -NoHotReload"
        Log "Compilacion: $CompileCmd"
    } else {
        Log "AVISO: no se detecto Unreal; sigue sin puerta de compilacion."
    }
}
function Invoke-Compile {
    if (-not $CompileCmd) { return $true }
    Log "Compilando..."
    $out = cmd /c $CompileCmd 2>&1
    $code = $LASTEXITCODE
    $out | Out-File -Encoding utf8 (Join-Path $LogDir "last_compile.log")
    if ($code -eq 0) { Log "Compilacion OK"; return $true }
    Log "Compilacion FALLO (codigo $code)"
    return $false
}
function Invoke-Agent($taskFile) {
    aider --model ollama_chat/qwen2.5-coder:7b --edit-format diff --yes-always --no-suggest-shell-commands --no-detect-urls --no-check-update --no-analytics --message-file $taskFile
}
$tasks = Get-ChildItem $TasksDir -Filter *.md | Sort-Object Name
$done = 0
foreach ($task in $tasks) {
    $marker = Join-Path $StateDir ($task.BaseName + ".done")
    if (Test-Path $marker) { Log "Saltando $($task.Name) (ya hecha)"; continue }
    if ($MaxTasks -gt 0 -and $done -ge $MaxTasks) { Log "Limite alcanzado"; break }
    Log "=== Tarea: $($task.Name) ==="
    Invoke-Agent $task.FullName
    $ok = Invoke-Compile
    $attempt = 0
    while (-not $ok -and $attempt -lt $MaxFixAttempts) {
        $attempt++
        Log "Correccion $attempt de $MaxFixAttempts"
        $errTail = (Get-Content (Join-Path $LogDir "last_compile.log") -Tail 60) -join "`n"
        $fixFile = Join-Path $LogDir "fix_task.md"
        Set-Content -Encoding utf8 $fixFile "Lee AGENTS.md. La tarea anterior dejo el proyecto sin compilar. Corrige SOLO estos errores, sin cambiar la logica ni borrar sistemas. Si un error viene de un asset que no puedes tocar por script, detente y reportalo.`n`nErrores:`n$errTail"
        Invoke-Agent $fixFile
        $ok = Invoke-Compile
    }
    if (-not $ok) {
        Log "DETENIDO: $($task.Name) no compila. Revisa Tools\agent_logs\REPORT.md"
        exit 2
    }
    git add -A -- . ":!Tools/agent_logs" ":!Tools/agent_state"
    if (git status --porcelain) { git commit -m "Agente local: $($task.BaseName)" }
    New-Item -ItemType File -Force $marker | Out-Null
    $done++
    Log "Tarea completada: $($task.Name)"
}
Log "Runner termino. Tareas completadas: $done"
Write-Host "Listo. Reporte en Tools\agent_logs\REPORT.md" -ForegroundColor Green
