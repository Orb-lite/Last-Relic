@echo off
title Valdris Chronicles - UE 4.27 Pixel Streaming
setlocal

set UE4_DIR=C:\Program Files\Epic Games\UE_4.27
set PROJECT_PATH=%~dp0..\VC_LastRelic.uproject
set SIGNALLING_DIR=%UE4_DIR%\Engine\Source\Programs\PixelStreaming\WebServers\SignallingWebServer

echo [1/2] Iniciando SignallingWebServer en puerto HTTP 80 y Streamer 8888...
if exist "%SIGNALLING_DIR%\platform_scripts\cmd\Start_SignallingServer.ps1" (
  start "Valdris SignallingWebServer" powershell -ExecutionPolicy Bypass -File "%SIGNALLING_DIR%\platform_scripts\cmd\Start_SignallingServer.ps1"
) else (
  echo AVISO: No se encontro SignallingWebServer en %SIGNALLING_DIR%. Inicia cirrus.js manualmente.
)

timeout /t 3 /nobreak >nul

echo [2/2] Lanzando VC_LastRelic (DemoMapNight) con Pixel Streaming (127.0.0.1:8888)...
start "" "%UE4_DIR%\Engine\Binaries\Win64\UE4Editor.exe" "%PROJECT_PATH%" /Game/ModularGothicFantasyEnvironment/Maps/DemoMapNight -game -ResX=1280 -ResY=720 -AudioMixer -PixelStreamingIP=127.0.0.1 -PixelStreamingPort=8888 -AllowPixelStreamingCommands

echo Listo. Abre Web\PixelStreaming\index.html en tu pagina o navegador (PC o Movil).
endlocal
