/**
 * Valdris Chronicles: Last Relic - UE 4.27 Pixel Streaming Web Client (PC + Multi-Touch)
 * Implementa el protocolo WebRTC + SignallingWebServer + DataChannel binario oficial de UE 4.27.
 */
(() => {
  'use strict';

  const ToStreamer = {
    IFrameRequest: 0,
    RequestQualityControl: 1,
    UIInteraction: 50,
    Command: 51,
    KeyDown: 60,
    KeyUp: 61,
    KeyPress: 62,
    MouseEnter: 70,
    MouseLeave: 71,
    MouseDown: 72,
    MouseUp: 73,
    MouseMove: 74,
    MouseWheel: 75,
    TouchStart: 80,
    TouchEnd: 81,
    TouchMove: 82,
  };

  const FromStreamer = {
    QualityControlOwnership: 0,
    Response: 1,
    Command: 2,
    FreezeFrame: 3,
    UnfreezeFrame: 4,
    VideoEncoderAvgQP: 5,
    LatencyTest: 6,
    InitialSettings: 7,
  };

  const rootEl = document.getElementById('valdris-ps-root');
  const stageEl = document.getElementById('stream-stage');
  const videoEl = document.getElementById('stream-video');
  const freezeEl = document.getElementById('freeze-frame');
  const topbarEl = document.getElementById('ps-topbar');
  const showBarBtn = document.getElementById('btn-show-bar');
  const hideBarBtn = document.getElementById('btn-hide-bar');
  const wsInput = document.getElementById('ps-ws-url');
  const connectBtn = document.getElementById('btn-connect');
  const lobbyConnectBtn = document.getElementById('btn-lobby-connect');
  const lobbyOverlay = document.getElementById('lobby-overlay');
  const statusBadge = document.getElementById('ps-status-badge');
  const pointerLockBtn = document.getElementById('btn-pointer-lock');
  const audioBtn = document.getElementById('btn-audio');
  const fullscreenBtn = document.getElementById('btn-fullscreen');
  const helpBtn = document.getElementById('btn-help');
  const closeHelpBtn = document.getElementById('btn-close-help');
  const helpModal = document.getElementById('help-modal');
  const pcLockHint = document.getElementById('pc-lock-hint');
  const statsPill = document.getElementById('stats-pill');
  const statResEl = document.getElementById('stat-res');
  const statFpsEl = document.getElementById('stat-fps');
  const statRttEl = document.getElementById('stat-rtt');

  const touchOverlay = document.getElementById('touch-overlay');
  const touchTapModeBtn = document.getElementById('touch-btn-tapmode');
  const touchSensSlider = document.getElementById('touch-sens-slider');
  const joyZone = document.getElementById('touch-joystick-zone');
  const joyBase = document.getElementById('touch-joystick-base');
  const joyKnob = document.getElementById('touch-joystick-knob');
  const lookZone = document.getElementById('touch-look-zone');

  const modeButtons = Array.from(document.querySelectorAll('[data-set-mode]'));

  let ws = null;
  let pc = null;
  let dc = null;
  let iceConfig = { iceServers: [{ urls: ['stun:stun.l.google.com:19302'] }] };
  let statsTimer = null;
  let controlMode = 'auto';
  let touchUiTapMode = false;
  let touchLookSensitivity = Number(touchSensSlider?.value || 1.2);
  let lastMouseNorm = { x: 32768, y: 32768 };
  const pressedKeys = new Set();

  function resolveDefaultWsUrl() {
    const params = new URLSearchParams(window.location.search);
    const fromParam = params.get('ss');
    if (fromParam) return fromParam;
    if (window.VALDRIS_SIGNALLING_URL) return window.VALDRIS_SIGNALLING_URL;
    if (window.location.protocol === 'https:') {
      return `wss://${window.location.host}`;
    }
    if (window.location.hostname && window.location.hostname !== 'localhost' && window.location.hostname !== '') {
      return `ws://${window.location.host}`;
    }
    return 'ws://127.0.0.1:80';
  }

  wsInput.value = resolveDefaultWsUrl();

  function setStatus(state, label) {
    statusBadge.dataset.state = state;
    statusBadge.textContent = label;
    connectBtn.textContent = state === 'connected' || state === 'connecting' ? 'DESCONECTAR' : 'CONECTAR';
  }

  let liveDetectedPlatform = null; // null | 'pc' | 'touch'

  function isMobileDevice() {
    const ua = navigator.userAgent || '';
    const isMobileUA = /Android|webOS|iPhone|iPad|iPod|BlackBerry|IEMobile|Opera Mini|Mobile|Tablet/i.test(ua);
    const isIPadOS = navigator.platform === 'MacIntel' && navigator.maxTouchPoints > 1;
    const isCoarseOnly =
      window.matchMedia('(pointer: coarse)').matches &&
      !window.matchMedia('(any-pointer: fine)').matches &&
      !window.matchMedia('(hover: hover)').matches;
    return isMobileUA || isIPadOS || isCoarseOnly;
  }

  function isTouchEnvironment() {
    if (controlMode === 'touch') return true;
    if (controlMode === 'pc') return false;
    if (liveDetectedPlatform === 'pc') return false;
    if (liveDetectedPlatform === 'touch') return true;
    return isMobileDevice();
  }

  function applyControlModeUI() {
    const useTouch = isTouchEnvironment();
    rootEl.dataset.mode = useTouch ? 'touch' : 'pc';
    const isConnected = statusBadge.dataset.state === 'connected';
    touchOverlay.classList.toggle('hidden', !(useTouch && isConnected));
    pcLockHint.classList.toggle('hidden', !(!useTouch && isConnected && document.pointerLockElement !== stageEl));
    modeButtons.forEach((btn) => {
      btn.classList.toggle('active', btn.dataset.setMode === controlMode);
      if (btn.dataset.setMode === 'auto') {
        btn.textContent = useTouch ? 'AUTO · MÓVIL' : 'AUTO · PC';
      }
    });
    if (dc && dc.readyState === 'open') {
      sendUIInteraction({ valdrisPlatform: useTouch ? 'mobile' : 'pc' });
    }
  }

  function setControlMode(mode) {
    controlMode = mode;
    if (mode === 'touch' && document.pointerLockElement === stageEl) {
      document.exitPointerLock?.();
    }
    applyControlModeUI();
  }

  modeButtons.forEach((btn) => {
    btn.addEventListener('click', () => {
      liveDetectedPlatform = null;
      setControlMode(btn.dataset.setMode || 'auto');
    });
  });

  window.addEventListener('pointerdown', (e) => {
    if (controlMode !== 'auto') return;
    if (e.pointerType === 'mouse' && liveDetectedPlatform !== 'pc') {
      liveDetectedPlatform = 'pc';
      applyControlModeUI();
    } else if (e.pointerType === 'touch' && isMobileDevice() && liveDetectedPlatform !== 'touch') {
      liveDetectedPlatform = 'touch';
      applyControlModeUI();
    }
  }, { passive: true });

  window.addEventListener('mousemove', (e) => {
    if (controlMode !== 'auto') return;
    if (Math.abs(e.movementX) > 2 || Math.abs(e.movementY) > 2) {
      if (liveDetectedPlatform !== 'pc' && !isMobileDevice()) {
        liveDetectedPlatform = 'pc';
        applyControlModeUI();
      }
    }
  }, { passive: true });

  function sendDC(buffer) {
    if (dc && dc.readyState === 'open') {
      dc.send(buffer);
      return true;
    }
    return false;
  }

  function sendKeyDown(keyCode, isRepeat = false) {
    const buf = new ArrayBuffer(3);
    const view = new DataView(buf);
    view.setUint8(0, ToStreamer.KeyDown);
    view.setUint8(1, keyCode & 0xff);
    view.setUint8(2, isRepeat ? 1 : 0);
    sendDC(buf);
  }

  function sendKeyUp(keyCode) {
    const buf = new ArrayBuffer(2);
    const view = new DataView(buf);
    view.setUint8(0, ToStreamer.KeyUp);
    view.setUint8(1, keyCode & 0xff);
    sendDC(buf);
  }

  function sendKeyPress(charCode) {
    const buf = new ArrayBuffer(3);
    const view = new DataView(buf);
    view.setUint8(0, ToStreamer.KeyPress);
    view.setUint16(1, charCode & 0xffff, true);
    sendDC(buf);
  }

  function pressKeyVirtual(keyCode) {
    if (!pressedKeys.has(keyCode)) {
      pressedKeys.add(keyCode);
      sendKeyDown(keyCode, false);
    }
  }

  function releaseKeyVirtual(keyCode) {
    if (pressedKeys.has(keyCode)) {
      pressedKeys.delete(keyCode);
      sendKeyUp(keyCode);
    }
  }

  function releaseAllKeys() {
    for (const code of Array.from(pressedKeys)) {
      sendKeyUp(code);
    }
    pressedKeys.clear();
  }

  function getVideoRect() {
    const rect = stageEl.getBoundingClientRect();
    const vidW = videoEl.videoWidth || rect.width || 1920;
    const vidH = videoEl.videoHeight || rect.height || 1080;
    const stageAspect = rect.width / Math.max(1, rect.height);
    const vidAspect = vidW / Math.max(1, vidH);

    let renderW = rect.width;
    let renderH = rect.height;
    let offsetX = rect.left;
    let offsetY = rect.top;

    if (stageAspect > vidAspect) {
      renderW = rect.height * vidAspect;
      offsetX = rect.left + (rect.width - renderW) / 2;
    } else {
      renderH = rect.width / vidAspect;
      offsetY = rect.top + (rect.height - renderH) / 2;
    }

    return { offsetX, offsetY, renderW: Math.max(1, renderW), renderH: Math.max(1, renderH) };
  }

  function normalizeClientCoords(clientX, clientY) {
    const r = getVideoRect();
    const nx = Math.max(0, Math.min(1, (clientX - r.offsetX) / r.renderW));
    const ny = Math.max(0, Math.min(1, (clientY - r.offsetY) / r.renderH));
    return {
      x: Math.round(nx * 65535),
      y: Math.round(ny * 65535),
      renderW: r.renderW,
      renderH: r.renderH,
    };
  }

  function sendMouseButton(type, button, xNorm, yNorm) {
    const buf = new ArrayBuffer(6);
    const view = new DataView(buf);
    view.setUint8(0, type);
    view.setUint8(1, button & 0xff);
    view.setUint16(2, xNorm & 0xffff, true);
    view.setUint16(4, yNorm & 0xffff, true);
    sendDC(buf);
  }

  function sendMouseMove(xNorm, yNorm, dxNorm, dyNorm) {
    const buf = new ArrayBuffer(9);
    const view = new DataView(buf);
    view.setUint8(0, ToStreamer.MouseMove);
    view.setUint16(1, xNorm & 0xffff, true);
    view.setUint16(3, yNorm & 0xffff, true);
    view.setInt16(5, Math.max(-32768, Math.min(32767, Math.round(dxNorm))), true);
    view.setInt16(7, Math.max(-32768, Math.min(32767, Math.round(dyNorm))), true);
    sendDC(buf);
  }

  function sendMouseWheel(delta, xNorm, yNorm) {
    const buf = new ArrayBuffer(7);
    const view = new DataView(buf);
    view.setUint8(0, ToStreamer.MouseWheel);
    view.setInt16(1, Math.max(-32768, Math.min(32767, Math.round(delta))), true);
    view.setUint16(3, xNorm & 0xffff, true);
    view.setUint16(5, yNorm & 0xffff, true);
    sendDC(buf);
  }

  function sendTouchPacket(type, touches) {
    const count = Math.min(10, touches.length);
    if (count === 0) return;
    const buf = new ArrayBuffer(2 + count * 7);
    const view = new DataView(buf);
    view.setUint8(0, type);
    view.setUint8(1, count);
    let off = 2;
    for (let i = 0; i < count; i += 1) {
      const t = touches[i];
      view.setUint16(off, t.x & 0xffff, true);
      view.setUint16(off + 2, t.y & 0xffff, true);
      view.setUint8(off + 4, t.id & 0xff);
      view.setUint8(off + 5, 255);
      view.setUint8(off + 6, 1);
      off += 7;
    }
    sendDC(buf);
  }

  function sendStringMessage(type, str) {
    const byteLen = str.length * 2;
    const buf = new ArrayBuffer(3 + byteLen);
    const view = new DataView(buf);
    view.setUint8(0, type);
    view.setUint16(1, byteLen, true);
    for (let i = 0; i < str.length; i += 1) {
      view.setUint16(3 + i * 2, str.charCodeAt(i), true);
    }
    sendDC(buf);
  }

  function sendUIInteraction(payload) {
    const text = typeof payload === 'string' ? payload : JSON.stringify(payload);
    return sendStringMessage(ToStreamer.UIInteraction, text);
  }

  function handleFromStreamerMessage(data) {
    if (!(data instanceof ArrayBuffer) || data.byteLength < 1) return;
    const view = new DataView(data);
    const msgType = view.getUint8(0);

    if (msgType === FromStreamer.FreezeFrame && data.byteLength > 5) {
      const len = view.getUint32(1, true);
      const jpegBytes = new Uint8Array(data, 5, Math.min(len, data.byteLength - 5));
      const blob = new Blob([jpegBytes], { type: 'image/jpeg' });
      const oldUrl = freezeEl.dataset.blobUrl;
      if (oldUrl) URL.revokeObjectURL(oldUrl);
      const url = URL.createObjectURL(blob);
      freezeEl.dataset.blobUrl = url;
      freezeEl.src = url;
      freezeEl.classList.remove('hidden');
    } else if (msgType === FromStreamer.UnfreezeFrame) {
      freezeEl.classList.add('hidden');
    }
  }

  function cleanupConnection() {
    releaseAllKeys();
    if (statsTimer) {
      clearInterval(statsTimer);
      statsTimer = null;
    }
    if (dc) {
      try { dc.close(); } catch {}
      dc = null;
    }
    if (pc) {
      try { pc.close(); } catch {}
      pc = null;
    }
    if (ws) {
      try { ws.close(); } catch {}
      ws = null;
    }
    videoEl.srcObject = null;
    freezeEl.classList.add('hidden');
    lobbyOverlay.classList.remove('hidden');
    statsPill.classList.add('hidden');
    setStatus('disconnected', 'DESCONECTADO');
    applyControlModeUI();
  }

  function setupDataChannel(channel) {
    dc = channel;
    dc.binaryType = 'arraybuffer';
    dc.onopen = () => {
      sendDC(new Uint8Array([ToStreamer.RequestQualityControl]).buffer);
      sendDC(new Uint8Array([ToStreamer.IFrameRequest]).buffer);
      sendUIInteraction({ valdrisPlatform: isTouchEnvironment() ? 'mobile' : 'pc' });
    };
    dc.onmessage = (evt) => handleFromStreamerMessage(evt.data);
  }

  async function handleOffer(offerMsg) {
    if (pc) {
      try { pc.close(); } catch {}
    }

    pc = new RTCPeerConnection(iceConfig);

    pc.ondatachannel = (evt) => setupDataChannel(evt.channel);

    pc.ontrack = (evt) => {
      if (evt.streams && evt.streams[0]) {
        videoEl.srcObject = evt.streams[0];
        videoEl.play().catch(() => {});
      }
    };

    pc.onicecandidate = (evt) => {
      if (evt.candidate && ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({
          type: 'iceCandidate',
          candidate: evt.candidate,
        }));
      }
    };

    pc.onconnectionstatechange = () => {
      if (!pc) return;
      if (pc.connectionState === 'connected') {
        setStatus('connected', 'EN VIVO');
        lobbyOverlay.classList.add('hidden');
        statsPill.classList.remove('hidden');
        applyControlModeUI();
        startStatsPolling();
      } else if (pc.connectionState === 'failed' || pc.connectionState === 'disconnected') {
        setStatus('error', 'RECONECTANDO');
      }
    };

    const sdpDesc = new RTCSessionDescription({ type: 'offer', sdp: offerMsg.sdp });
    await pc.setRemoteDescription(sdpDesc);
    const answer = await pc.createAnswer();
    await pc.setLocalDescription(answer);

    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify({
        type: 'answer',
        sdp: answer.sdp,
      }));
    }
  }

  function startStatsPolling() {
    if (statsTimer) clearInterval(statsTimer);
    statsTimer = setInterval(async () => {
      if (!pc) return;
      try {
        const stats = await pc.getStats();
        let fps = '--';
        let rtt = '--';
        stats.forEach((report) => {
          if (report.type === 'inbound-rtp' && report.kind === 'video') {
            if (typeof report.framesPerSecond === 'number') {
              fps = Math.round(report.framesPerSecond);
            }
          }
          if (report.type === 'candidate-pair' && report.state === 'succeeded') {
            if (typeof report.currentRoundTripTime === 'number') {
              rtt = Math.round(report.currentRoundTripTime * 1000);
            }
          }
        });
        const w = videoEl.videoWidth || 0;
        const h = videoEl.videoHeight || 0;
        statResEl.textContent = w && h ? `${w}x${h}` : '--';
        statFpsEl.textContent = `${fps} FPS`;
        statRttEl.textContent = `${rtt} ms`;
      } catch {}
    }, 1000);
  }

  function connect(customUrl) {
    if (ws || pc) {
      cleanupConnection();
      if (!customUrl) return;
    }

    const url = (customUrl || wsInput.value || '').trim();
    if (!url) return;

    setStatus('connecting', 'CONECTANDO...');
    try {
      ws = new WebSocket(url);
    } catch {
      setStatus('error', 'URL INVÁLIDA');
      return;
    }

    ws.onopen = () => {
      setStatus('connecting', 'ESPERANDO UE4...');
    };

    ws.onmessage = async (evt) => {
      let msg;
      try {
        msg = JSON.parse(evt.data);
      } catch {
        return;
      }

      if (msg.type === 'config') {
        if (msg.peerConnectionOptions) {
          iceConfig = msg.peerConnectionOptions;
        }
      } else if (msg.type === 'offer') {
        await handleOffer(msg);
      } else if (msg.type === 'iceCandidate' && pc && msg.candidate) {
        try {
          await pc.addIceCandidate(new RTCIceCandidate(msg.candidate));
        } catch {}
      } else if (msg.type === 'ping') {
        ws.send(JSON.stringify({ type: 'pong', time: msg.time }));
      }
    };

    ws.onerror = () => {
      setStatus('error', 'ERROR DE RED');
    };

    ws.onclose = () => {
      if (statusBadge.dataset.state !== 'disconnected') {
        cleanupConnection();
      }
    };
  }

  connectBtn.addEventListener('click', () => {
    if (ws || pc) {
      cleanupConnection();
    } else {
      connect();
    }
  });
  lobbyConnectBtn.addEventListener('click', () => connect());

  window.addEventListener('keydown', (e) => {
    if (document.activeElement === wsInput) return;

    if (e.code === 'F8') {
      e.preventDefault();
      toggleTopBar();
      return;
    }
    if (e.key === 'h' || e.key === 'H') {
      helpModal.classList.toggle('hidden');
      return;
    }

    if (!dc || dc.readyState !== 'open') return;

    if (e.code === 'Tab' || e.code === 'Space' || e.code.startsWith('Arrow')) {
      e.preventDefault();
    }

    const code = e.keyCode || e.which;
    const isRep = pressedKeys.has(code);
    pressedKeys.add(code);
    sendKeyDown(code, isRep);

    if (e.key && e.key.length === 1) {
      sendKeyPress(e.key.charCodeAt(0));
    }

    if (!isTouchEnvironment() && (code === 73 || code === 9) && document.pointerLockElement === stageEl) {
      document.exitPointerLock?.();
    }
  });

  window.addEventListener('keyup', (e) => {
    if (document.activeElement === wsInput) return;
    const code = e.keyCode || e.which;
    pressedKeys.delete(code);
    sendKeyUp(code);
  });

  window.addEventListener('blur', releaseAllKeys);
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) releaseAllKeys();
  });

  stageEl.addEventListener('mouseenter', () => {
    if (!isTouchEnvironment()) sendDC(new Uint8Array([ToStreamer.MouseEnter]).buffer);
  });
  stageEl.addEventListener('mouseleave', () => {
    if (!isTouchEnvironment()) sendDC(new Uint8Array([ToStreamer.MouseLeave]).buffer);
  });

  stageEl.addEventListener('mousedown', (e) => {
    if (isTouchEnvironment() || !dc || dc.readyState !== 'open') return;
    stageEl.focus();

    if (videoEl.muted) {
      videoEl.muted = false;
      audioBtn.textContent = 'AUDIO ON';
    }

    if (document.pointerLockElement !== stageEl) {
      const norm = normalizeClientCoords(e.clientX, e.clientY);
      lastMouseNorm = { x: norm.x, y: norm.y };
      sendMouseButton(ToStreamer.MouseDown, e.button, norm.x, norm.y);
    } else {
      sendMouseButton(ToStreamer.MouseDown, e.button, 32768, 32768);
    }
  });

  stageEl.addEventListener('mouseup', (e) => {
    if (isTouchEnvironment() || !dc || dc.readyState !== 'open') return;
    if (document.pointerLockElement !== stageEl) {
      const norm = normalizeClientCoords(e.clientX, e.clientY);
      lastMouseNorm = { x: norm.x, y: norm.y };
      sendMouseButton(ToStreamer.MouseUp, e.button, norm.x, norm.y);
    } else {
      sendMouseButton(ToStreamer.MouseUp, e.button, 32768, 32768);
    }
  });

  stageEl.addEventListener('mousemove', (e) => {
    if (isTouchEnvironment() || !dc || dc.readyState !== 'open') return;
    const r = getVideoRect();
    if (document.pointerLockElement === stageEl) {
      const dx = (e.movementX / r.renderW) * 65536;
      const dy = (e.movementY / r.renderH) * 65536;
      sendMouseMove(32768, 32768, dx, dy);
    } else {
      const norm = normalizeClientCoords(e.clientX, e.clientY);
      const dx = norm.x - lastMouseNorm.x;
      const dy = norm.y - lastMouseNorm.y;
      lastMouseNorm = { x: norm.x, y: norm.y };
      sendMouseMove(norm.x, norm.y, dx, dy);
    }
  });

  stageEl.addEventListener('wheel', (e) => {
    if (isTouchEnvironment() || !dc || dc.readyState !== 'open') return;
    e.preventDefault();
    const norm = normalizeClientCoords(e.clientX, e.clientY);
    const delta = e.deltaY < 0 ? 120 : -120;
    sendMouseWheel(delta, norm.x, norm.y);
  }, { passive: false });

  stageEl.addEventListener('contextmenu', (e) => e.preventDefault());

  pointerLockBtn.addEventListener('click', () => {
    if (document.pointerLockElement === stageEl) {
      document.exitPointerLock?.();
    } else {
      stageEl.requestPointerLock?.();
    }
  });

  document.addEventListener('pointerlockchange', () => {
    const locked = document.pointerLockElement === stageEl;
    pointerLockBtn.textContent = locked ? 'SOLTAR RATÓN' : 'RATÓN TPS';
    applyControlModeUI();
  });

  let joyPointerId = null;
  let joyOrigin = { x: 0, y: 0 };
  const JOY_RADIUS = 52;

  function updateJoystickFromPointer(clientX, clientY) {
    let dx = clientX - joyOrigin.x;
    let dy = clientY - joyOrigin.y;
    const dist = Math.hypot(dx, dy);
    if (dist > JOY_RADIUS) {
      dx = (dx / dist) * JOY_RADIUS;
      dy = (dy / dist) * JOY_RADIUS;
    }
    joyKnob.style.transform = `translate(${dx}px, ${dy}px)`;

    const nx = dx / JOY_RADIUS;
    const ny = dy / JOY_RADIUS;
    const dead = 0.24;

    if (ny < -dead) pressKeyVirtual(87); else releaseKeyVirtual(87);
    if (ny > dead) pressKeyVirtual(83); else releaseKeyVirtual(83);
    if (nx < -dead) pressKeyVirtual(65); else releaseKeyVirtual(65);
    if (nx > dead) pressKeyVirtual(68); else releaseKeyVirtual(68);
    if (dist > JOY_RADIUS * 0.88) pressKeyVirtual(16); else releaseKeyVirtual(16);
  }

  function resetJoystick() {
    joyPointerId = null;
    joyKnob.style.transform = 'translate(0px, 0px)';
    [87, 83, 65, 68, 16].forEach(releaseKeyVirtual);
  }

  joyZone.addEventListener('pointerdown', (e) => {
    e.preventDefault();
    e.stopPropagation();
    if (joyPointerId !== null) return;
    joyPointerId = e.pointerId;
    joyZone.setPointerCapture(e.pointerId);
    const rect = joyBase.getBoundingClientRect();
    joyOrigin = { x: rect.left + rect.width / 2, y: rect.top + rect.height / 2 };
    updateJoystickFromPointer(e.clientX, e.clientY);
  });

  joyZone.addEventListener('pointermove', (e) => {
    if (e.pointerId !== joyPointerId) return;
    e.preventDefault();
    updateJoystickFromPointer(e.clientX, e.clientY);
  });

  const endJoy = (e) => {
    if (e.pointerId === joyPointerId) {
      e.preventDefault();
      resetJoystick();
    }
  };
  joyZone.addEventListener('pointerup', endJoy);
  joyZone.addEventListener('pointercancel', endJoy);

  let lookPointerId = null;
  let lastLookPos = { x: 0, y: 0 };

  touchTapModeBtn?.addEventListener('click', () => {
    touchUiTapMode = !touchUiTapMode;
    touchTapModeBtn.textContent = touchUiTapMode ? 'TOCAR UI: ACTIVO' : 'CÁMARA: ACTIVA';
    touchTapModeBtn.classList.toggle('tap-active', touchUiTapMode);
  });

  touchSensSlider?.addEventListener('input', () => {
    touchLookSensitivity = Number(touchSensSlider.value || 1.2);
  });

  lookZone.addEventListener('pointerdown', (e) => {
    e.preventDefault();
    if (videoEl.muted) {
      videoEl.muted = false;
      audioBtn.textContent = 'AUDIO ON';
    }
    if (touchUiTapMode) {
      const norm = normalizeClientCoords(e.clientX, e.clientY);
      sendMouseButton(ToStreamer.MouseDown, 0, norm.x, norm.y);
      sendTouchPacket(ToStreamer.TouchStart, [{ x: norm.x, y: norm.y, id: 0 }]);
      lookPointerId = e.pointerId;
      lookZone.setPointerCapture(e.pointerId);
      return;
    }
    if (lookPointerId !== null) return;
    lookPointerId = e.pointerId;
    lookZone.setPointerCapture(e.pointerId);
    lastLookPos = { x: e.clientX, y: e.clientY };
  });

  lookZone.addEventListener('pointermove', (e) => {
    if (e.pointerId !== lookPointerId) return;
    e.preventDefault();
    if (touchUiTapMode) {
      const norm = normalizeClientCoords(e.clientX, e.clientY);
      sendTouchPacket(ToStreamer.TouchMove, [{ x: norm.x, y: norm.y, id: 0 }]);
      return;
    }
    const r = getVideoRect();
    const dxPx = (e.clientX - lastLookPos.x) * touchLookSensitivity;
    const dyPx = (e.clientY - lastLookPos.y) * touchLookSensitivity;
    lastLookPos = { x: e.clientX, y: e.clientY };
    const dx = (dxPx / r.renderW) * 65536;
    const dy = (dyPx / r.renderH) * 65536;
    sendMouseMove(32768, 32768, dx, dy);
  });

  const endLook = (e) => {
    if (e.pointerId !== lookPointerId) return;
    e.preventDefault();
    if (touchUiTapMode) {
      const norm = normalizeClientCoords(e.clientX, e.clientY);
      sendMouseButton(ToStreamer.MouseUp, 0, norm.x, norm.y);
      sendTouchPacket(ToStreamer.TouchEnd, [{ x: norm.x, y: norm.y, id: 0 }]);
    }
    lookPointerId = null;
  };
  lookZone.addEventListener('pointerup', endLook);
  lookZone.addEventListener('pointercancel', endLook);

  document.querySelectorAll('#touch-overlay [data-key], #touch-overlay [data-mouse]').forEach((btn) => {
    const activePointers = new Set();

    btn.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      e.stopPropagation();
      btn.setPointerCapture(e.pointerId);
      activePointers.add(e.pointerId);
      btn.classList.add('is-pressed');

      if (btn.dataset.mouse !== undefined) {
        sendMouseButton(ToStreamer.MouseDown, Number(btn.dataset.mouse), 32768, 32768);
      } else if (btn.dataset.key !== undefined) {
        const keyCode = Number(btn.dataset.key);
        sendKeyDown(keyCode, false);
        if (keyCode === 73 && touchTapModeBtn) {
          touchUiTapMode = !touchUiTapMode;
          touchTapModeBtn.textContent = touchUiTapMode ? 'TOCAR UI: ACTIVO' : 'CÁMARA: ACTIVA';
          touchTapModeBtn.classList.toggle('tap-active', touchUiTapMode);
        }
      }
    });

    const releaseBtn = (e) => {
      if (!activePointers.has(e.pointerId)) return;
      e.preventDefault();
      activePointers.delete(e.pointerId);
      if (activePointers.size === 0) {
        btn.classList.remove('is-pressed');
        if (btn.dataset.mouse !== undefined) {
          sendMouseButton(ToStreamer.MouseUp, Number(btn.dataset.mouse), 32768, 32768);
        } else if (btn.dataset.key !== undefined) {
          sendKeyUp(Number(btn.dataset.key));
        }
      }
    };

    btn.addEventListener('pointerup', releaseBtn);
    btn.addEventListener('pointercancel', releaseBtn);
  });

  function toggleTopBar() {
    const hidden = topbarEl.classList.toggle('hidden');
    showBarBtn.classList.toggle('hidden', !hidden);
  }
  hideBarBtn.addEventListener('click', toggleTopBar);
  showBarBtn.addEventListener('click', toggleTopBar);

  audioBtn.addEventListener('click', () => {
    videoEl.muted = !videoEl.muted;
    audioBtn.textContent = videoEl.muted ? 'AUDIO OFF' : 'AUDIO ON';
  });

  fullscreenBtn.addEventListener('click', () => {
    if (!document.fullscreenElement) {
      rootEl.requestFullscreen?.().catch(() => {});
    } else {
      document.exitFullscreen?.().catch(() => {});
    }
  });

  helpBtn.addEventListener('click', () => helpModal.classList.remove('hidden'));
  closeHelpBtn.addEventListener('click', () => helpModal.classList.add('hidden'));

  window.ValdrisPixelStreaming = {
    connect,
    disconnect: cleanupConnection,
    setControlMode,
    sendUIInteraction,
  };

  applyControlModeUI();
  if (new URLSearchParams(window.location.search).get('autoconnect') === '1') {
    connect();
  }
})();
