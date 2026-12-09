# Valdris Chronicles: Last Relic — Pixel Streaming (PC + Touch Web)

## Qué se incluyó
1. **Plugin PixelStreaming activado** en `VC_LastRelic.uproject` y **`DemoMapNight` fijado como mapa principal** (`EditorStartupMap`, `GameDefaultMap` y `ServerDefaultMap` en `Config/DefaultEngine.ini`).
2. **Controles dentro de Unreal Engine 4.27**:
   - Botón `[T] TOUCH PAD` y clúster táctil en pantalla (`UValdrisHUDWidget`: Ataque, Pergamino Arcano, Saltar, Loot `[E]`, Viales `[1]`–`[4]`, Quick-Swap `[Q]`, Inventario `[I]`/`[Tab]`, Minimapa `[M]`).
   - Detección automática cuando entra un toque (`ETouchIndex::Touch1`).
3. **Página Web lista para montar (`Web/PixelStreaming/`)**:
   - `index.html`, `valdris-ps.css`, `valdris-ps-client.js` + texturas de botones en `Web/PixelStreaming/assets/`.
   - **Modo PC**: Captura de ratón con Pointer Lock para cámara TPS 360°, teclado completo (`WASD`, `LMB`, `RMB/F`, `Espacio`, `1-4`, `Q`, `E`, `I/Tab`, `M`, `+/-`, `ESC` libera cursor) y métricas WebRTC (`FPS`, `RTT ms`, resolución).
   - **Modo Touch (Móvil / Tablet)**: Joystick virtual multitáctil izquierdo (`WASD` + sprint en el borde), zona derecha táctil para rotar cámara con sensibilidad ajustable, switch `CÁMARA / TOCAR UI` para tocar elementos UMG, y botones con el arte de Valdris.

## Cómo montarlo en tu página web
1. Sube la carpeta `Web/PixelStreaming/` a tu servidor web (Nginx, Vercel, Netlify, Apache o dentro de `SignallingWebServer/Public/`).
2. Inicia el servidor SignallingWebServer de UE 4.27 y lanza el juego con `Script/Launch_PixelStreaming.bat` (o tu `.exe` empaquetado con `-PixelStreamingIP=127.0.0.1 -PixelStreamingPort=8888 -RenderOffScreen -AudioMixer`).
3. Puedes pasar la URL del Signalling por parámetro URL:
   `https://tupagina.com/?ss=wss://stream.tudominio.com&autoconnect=1`
   O incrustarlo vía `<iframe>` en tu web principal.
