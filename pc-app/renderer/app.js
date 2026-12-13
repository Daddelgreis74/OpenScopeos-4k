(() => {
  const video = document.getElementById('video');
  const frozenLayer = document.getElementById('frozenLayer');
  const splitLayer = document.getElementById('splitLayer');
  const refImgEl = document.getElementById('refImgEl');
  const splitLine = document.getElementById('splitLine');
  const canvas = document.getElementById('canvas');
  const ctx = canvas.getContext('2d');

  const wbMatrix = document.getElementById('wbMatrix');
  const sharpMatrix = document.getElementById('sharpMatrix');
  const off = document.createElement('canvas');
  const offCtx = off.getContext('2d', { willReadFrequently: true });
  const peakCanvas = document.createElement('canvas');
  const peakCtx = peakCanvas.getContext('2d', { willReadFrequently: true });

  const camSelect = document.getElementById('camSelect');
  const resSelect = document.getElementById('resSelect');
  const statusOverlay = document.getElementById('statusOverlay');
  const zoomBadge = document.getElementById('zoomBadge');

  const state = {
    stream: null,
    zoom: 1.0,
    panX: 0,
    panY: 0,
    rotDeg: 0,
    mirrorH: false,
    mirrorV: false,
    frozen: false,
    split: false,
    splitPos: 0.5,
    hasRef: false,
    invert: false,
    gray: false,
    bri: 100,
    con: 100,
    sat: 100,
    sha: 0,
    wbR: 100,
    wbG: 100,
    wbB: 100,
    peaking: false,
    peakingColor: 'green',
    peakThresh: 45,
    gridMode: 2,
    calibProfile: 1,
    calibPxMm: [80, 120, 240, 480],
    tool: 'none',
    measurements: [],
    draftPts: [],
    calibrating: false,
    calibPts: [],
    recording: false,
    recorder: null,
    recChunks: [],
    recStart: 0,
    overlayDirty: true
  };

  try {
    const saved = JSON.parse(localStorage.getItem('yizhan_studio_calib') || 'null');
    if (saved && Array.isArray(saved.pxMm) && saved.pxMm.length === 4) {
      state.calibPxMm = saved.pxMm;
      state.calibProfile = saved.profile ?? 1;
    }
  } catch {}

  function saveCalib() {
    localStorage.setItem('yizhan_studio_calib', JSON.stringify({
      profile: state.calibProfile,
      pxMm: state.calibPxMm
    }));
  }

  const inpPxMm = document.getElementById('inpPxMm');
  const calibProfileSel = document.getElementById('calibProfile');
  calibProfileSel.value = String(state.calibProfile);
  inpPxMm.value = String(state.calibPxMm[state.calibProfile]);

  function applyGpuTransformAndFilter() {
    const hasTransform = (state.zoom !== 1 || state.panX !== 0 || state.panY !== 0 || state.rotDeg !== 0 || state.mirrorH || state.mirrorV);
    const tf = hasTransform
      ? `translate(${state.panX}px, ${state.panY}px) scale(${state.zoom}) rotate(${state.rotDeg}deg) scale(${state.mirrorH ? -1 : 1}, ${state.mirrorV ? -1 : 1})`
      : 'none';

    const r = (state.wbR / 100).toFixed(3);
    const g = (state.wbG / 100).toFixed(3);
    const b = (state.wbB / 100).toFixed(3);
    wbMatrix.setAttribute('values', `${r} 0 0 0 0  0 ${g} 0 0 0  0 0 ${b} 0 0  0 0 0 1 0`);

    const a = state.sha / 35;
    if (a > 0.01) {
      const c = (1 + 4 * a).toFixed(3);
      const s = (-a).toFixed(3);
      sharpMatrix.setAttribute('kernelMatrix', `0 ${s} 0 ${s} ${c} ${s} 0 ${s} 0`);
    } else {
      sharpMatrix.setAttribute('kernelMatrix', '0 0 0 0 1 0 0 0 0');
    }

    const useSvg = (state.sha > 0 || state.wbR !== 100 || state.wbG !== 100 || state.wbB !== 100);
    const hasFilter = (state.bri !== 100 || state.con !== 100 || state.sat !== 100 || state.gray || state.invert || useSvg);
    const flt = hasFilter
      ? (`brightness(${state.bri}%) contrast(${state.con}%) saturate(${state.sat}%)` +
         (state.gray ? ' grayscale(100%)' : '') +
         (state.invert ? ' invert(100%)' : '') +
         (useSvg ? ' url(#yizhanFx)' : ''))
      : 'none';

    video.style.transform = tf;
    video.style.filter = flt;
    frozenLayer.style.transform = tf;
    frozenLayer.style.filter = flt;
    state.overlayDirty = true;
  }

  function applySplitView() {
    const active = state.split && state.hasRef;
    splitLayer.classList.toggle('hidden', !active);
    splitLine.classList.toggle('hidden', !active);
    if (active) {
      const pct = (state.splitPos * 100).toFixed(1);
      splitLayer.style.clipPath = `inset(0 ${100 - state.splitPos * 100}% 0 0)`;
      splitLine.style.left = `${pct}%`;
    }
  }

  async function listCameras(preserveId) {
    const prevId = preserveId ?? camSelect.value;
    const devices = await navigator.mediaDevices.enumerateDevices();
    const cams = devices.filter(d => d.kind === 'videoinput');
    camSelect.innerHTML = '';
    cams.forEach((c, idx) => {
      const opt = document.createElement('option');
      opt.value = c.deviceId;
      opt.textContent = c.label || `Kamera ${idx + 1}`;
      if (prevId && c.deviceId === prevId) opt.selected = true;
      else if (!prevId && /uvc|yizhan|usb|camera/i.test(c.label)) opt.selected = true;
      camSelect.appendChild(opt);
    });
    if (!cams.length) statusOverlay.textContent = 'Keine USB-Kamera gefunden';
  }

  let switching = false;
  let streamToken = 0;

  function startFpsMonitor(token) {
    if (typeof video.requestVideoFrameCallback !== 'function') return;
    let frames = 0;
    let winStart = performance.now();
    const onFrame = (now) => {
      if (token !== streamToken) return;
      frames++;
      const elapsed = now - winStart;
      if (elapsed >= 1000) {
        const fps = (frames * 1000 / elapsed).toFixed(1);
        statusOverlay.textContent = `Verbunden: ${video.videoWidth}×${video.videoHeight} @ ${fps} FPS`;
        frames = 0;
        winStart = now;
      }
      video.requestVideoFrameCallback(onFrame);
    };
    video.requestVideoFrameCallback(onFrame);
  }

  async function startCamera() {
    if (switching) return;
    switching = true;
    const token = ++streamToken;
    const [w, h] = resSelect.value.split('x').map(Number);
    statusOverlay.textContent = `Verbinde ${w}×${h}...`;

    try {
      const selectedId = camSelect.value;
      const needLabels = Array.from(camSelect.options).some(o => /^Kamera \d+$/.test(o.textContent));

      if (state.stream) {
        state.stream.getTracks().forEach(t => t.stop());
        state.stream = null;
        video.srcObject = null;
        await new Promise(r => setTimeout(r, 350));
      }

      const constraints = {
        video: {
          deviceId: selectedId ? { exact: selectedId } : undefined,
          width: { ideal: w },
          height: { ideal: h },
          frameRate: { ideal: 30 }
        },
        audio: false
      };

      state.stream = await navigator.mediaDevices.getUserMedia(constraints);
      video.srcObject = state.stream;
      await video.play();
      if (needLabels) await listCameras(selectedId);
      statusOverlay.textContent = `Verbunden: ${video.videoWidth}×${video.videoHeight} @ ... FPS`;
      state.overlayDirty = true;
      startFpsMonitor(token);
    } catch (e) {
      statusOverlay.textContent = `Kamera-Fehler: ${e.message}`;
    } finally {
      switching = false;
    }
  }

  function screenToNorm(sx, sy) {
    const cw = canvas.width, ch = canvas.height;
    const vw = (state.rotDeg % 180 === 0) ? (video.videoWidth || 1920) : (video.videoHeight || 1080);
    const vh = (state.rotDeg % 180 === 0) ? (video.videoHeight || 1080) : (video.videoWidth || 1920);
    const scale = Math.min(cw / vw, ch / vh) * state.zoom;
    return {
      x: (sx - (cw / 2 + state.panX)) / (vw * scale),
      y: (sy - (ch / 2 + state.panY)) / (vh * scale)
    };
  }

  function normToScreen(nx, ny) {
    const cw = canvas.width, ch = canvas.height;
    const vw = (state.rotDeg % 180 === 0) ? (video.videoWidth || 1920) : (video.videoHeight || 1080);
    const vh = (state.rotDeg % 180 === 0) ? (video.videoHeight || 1080) : (video.videoWidth || 1920);
    const scale = Math.min(cw / vw, ch / vh) * state.zoom;
    return {
      x: cw / 2 + state.panX + nx * vw * scale,
      y: ch / 2 + state.panY + ny * vh * scale
    };
  }

  function distMm(p1, p2) {
    const vw = (state.rotDeg % 180 === 0) ? (video.videoWidth || 1920) : (video.videoHeight || 1080);
    const vh = (state.rotDeg % 180 === 0) ? (video.videoHeight || 1080) : (video.videoWidth || 1920);
    const px = Math.hypot((p2.x - p1.x) * vw, (p2.y - p1.y) * vh);
    return { px, mm: px / (state.calibPxMm[state.calibProfile] || 120) };
  }

  function fmtLen(mm) {
    return mm < 1.0 ? `${(mm * 1000).toFixed(0)} µm` : `${mm.toFixed(2)} mm`;
  }

  function drawPeakingOverlay() {
    const vw = video.videoWidth, vh = video.videoHeight;
    if (!vw || !vh) return;
    const pw = 320, ph = Math.max(1, Math.round((pw * vh) / vw));
    if (peakCanvas.width !== pw || peakCanvas.height !== ph) {
      peakCanvas.width = pw; peakCanvas.height = ph;
    }
    peakCtx.drawImage(state.frozen ? frozenLayer : video, 0, 0, pw, ph);
    const imgData = peakCtx.getImageData(0, 0, pw, ph);
    const d = imgData.data;
    const out = new Uint8ClampedArray(d.length);
    const thresh = state.peakThresh;
    const rgb = state.peakingColor === 'red' ? [255, 50, 50]
              : state.peakingColor === 'cyan' ? [0, 220, 255] : [0, 255, 120];
    for (let y = 1; y < ph - 1; y++) {
      for (let x = 1; x < pw - 1; x++) {
        const i = (y * pw + x) * 4;
        const lum = (idx) => d[idx] * 0.3 + d[idx + 1] * 0.59 + d[idx + 2] * 0.11;
        const edge = Math.abs(lum(i + 4) - lum(i - 4)) + Math.abs(lum(i + pw * 4) - lum(i - pw * 4));
        if (edge > thresh) {
          out[i] = rgb[0]; out[i + 1] = rgb[1]; out[i + 2] = rgb[2]; out[i + 3] = 220;
        }
      }
    }
    peakCtx.putImageData(new ImageData(out, pw, ph), 0, 0);

    const cw = canvas.width, ch = canvas.height;
    const rotW = (state.rotDeg % 180 === 0) ? vw : vh;
    const rotH = (state.rotDeg % 180 === 0) ? vh : vw;
    const scale = Math.min(cw / rotW, ch / rotH) * state.zoom;
    ctx.save();
    ctx.translate(cw / 2 + state.panX, ch / 2 + state.panY);
    ctx.rotate((state.rotDeg * Math.PI) / 180);
    ctx.scale(state.mirrorH ? -1 : 1, state.mirrorV ? -1 : 1);
    ctx.drawImage(peakCanvas, -(vw * scale) / 2, -(vh * scale) / 2, vw * scale, vh * scale);
    ctx.restore();
  }

  function drawOverlayTo(targetCtx, cw, ch) {
    const cx = cw / 2, cy = ch / 2;

    if (state.peaking) drawPeakingOverlay();

    if (state.gridMode >= 1) {
      targetCtx.strokeStyle = 'rgba(0, 255, 136, 0.78)';
      targetCtx.lineWidth = 1.5;
      targetCtx.beginPath();
      targetCtx.moveTo(0, cy); targetCtx.lineTo(cw, cy);
      targetCtx.moveTo(cx, 0); targetCtx.lineTo(cx, ch);
      targetCtx.stroke();

      if (state.gridMode >= 2) {
        const vw = (state.rotDeg % 180 === 0) ? (video.videoWidth || 1920) : (video.videoHeight || 1080);
        const vh = (state.rotDeg % 180 === 0) ? (video.videoHeight || 1080) : (video.videoWidth || 1920);
        const baseScale = Math.min(cw / vw, ch / vh);
        const step = (state.calibPxMm[state.calibProfile] || 120) * baseScale * state.zoom;
        if (step > 12) {
          targetCtx.beginPath();
          for (let dx = step; dx < cw / 2; dx += step) {
            targetCtx.moveTo(cx - dx, cy - 10); targetCtx.lineTo(cx - dx, cy + 10);
            targetCtx.moveTo(cx + dx, cy - 10); targetCtx.lineTo(cx + dx, cy + 10);
          }
          for (let dy = step; dy < ch / 2; dy += step) {
            targetCtx.moveTo(cx - 10, cy - dy); targetCtx.lineTo(cx + 10, cy - dy);
            targetCtx.moveTo(cx - 10, cy + dy); targetCtx.lineTo(cx + 10, cy + dy);
          }
          targetCtx.stroke();

          const barW = step > 260 ? step / 2 : step;
          const barTxt = step > 260 ? `P${state.calibProfile + 1}: 500 µm` : `P${state.calibProfile + 1}: 1.0 mm`;
          const bx = cw - 30 - barW, by = ch - 30;
          targetCtx.fillStyle = 'rgba(11,17,32,0.8)';
          targetCtx.fillRect(bx - 10, by - 28, barW + 20, 38);
          targetCtx.strokeStyle = '#00ff88'; targetCtx.lineWidth = 3;
          targetCtx.beginPath();
          targetCtx.moveTo(bx, by - 6); targetCtx.lineTo(bx, by + 4);
          targetCtx.moveTo(bx, by); targetCtx.lineTo(bx + barW, by);
          targetCtx.moveTo(bx + barW, by - 6); targetCtx.lineTo(bx + barW, by + 4);
          targetCtx.stroke();
          targetCtx.fillStyle = '#00ff88'; targetCtx.font = 'bold 12px Consolas, monospace';
          targetCtx.fillText(barTxt, bx, by - 12);
        }
      }
      if (state.gridMode === 3) {
        const vw = (state.rotDeg % 180 === 0) ? (video.videoWidth || 1920) : (video.videoHeight || 1080);
        const vh = (state.rotDeg % 180 === 0) ? (video.videoHeight || 1080) : (video.videoWidth || 1920);
        const step = (state.calibPxMm[state.calibProfile] || 120) * Math.min(cw / vw, ch / vh) * state.zoom;
        if (step > 16) {
          targetCtx.strokeStyle = 'rgba(0, 212, 255, 0.25)'; targetCtx.lineWidth = 1;
          targetCtx.beginPath();
          for (let gx = cx % step; gx < cw; gx += step) { targetCtx.moveTo(gx, 0); targetCtx.lineTo(gx, ch); }
          for (let gy = cy % step; gy < ch; gy += step) { targetCtx.moveTo(0, gy); targetCtx.lineTo(cw, gy); }
          targetCtx.stroke();
        }
      }
    }

    const allM = [...state.measurements];
    if (state.draftPts.length) allM.push({ type: state.tool, pts: state.draftPts, draft: true });
    targetCtx.font = 'bold 13px Consolas, monospace';
    allM.forEach(m => {
      const spts = m.pts.map(p => normToScreen(p.x, p.y));
      targetCtx.strokeStyle = m.draft ? '#ffd166' : '#00d4ff';
      targetCtx.fillStyle = m.draft ? '#ffd166' : '#00d4ff';
      targetCtx.lineWidth = 2;
      spts.forEach(sp => { targetCtx.beginPath(); targetCtx.arc(sp.x, sp.y, 4, 0, Math.PI * 2); targetCtx.fill(); });

      if (m.type === 'line' && spts.length === 2) {
        targetCtx.beginPath(); targetCtx.moveTo(spts[0].x, spts[0].y); targetCtx.lineTo(spts[1].x, spts[1].y); targetCtx.stroke();
        const d = distMm(m.pts[0], m.pts[1]);
        targetCtx.fillText(fmtLen(d.mm), (spts[0].x + spts[1].x) / 2 + 8, (spts[0].y + spts[1].y) / 2 - 8);
      } else if (m.type === 'circle' && spts.length === 2) {
        const r = Math.hypot(spts[1].x - spts[0].x, spts[1].y - spts[0].y);
        targetCtx.beginPath(); targetCtx.arc(spts[0].x, spts[0].y, r, 0, Math.PI * 2); targetCtx.stroke();
        const d = distMm(m.pts[0], m.pts[1]);
        targetCtx.fillText(`Ø ${fmtLen(d.mm * 2)} | A=${(Math.PI * d.mm * d.mm).toFixed(2)} mm²`, spts[0].x + 10, spts[0].y - 10);
      } else if (m.type === 'angle' && spts.length >= 2) {
        targetCtx.beginPath(); targetCtx.moveTo(spts[0].x, spts[0].y); targetCtx.lineTo(spts[1].x, spts[1].y);
        if (spts.length === 3) targetCtx.lineTo(spts[2].x, spts[2].y);
        targetCtx.stroke();
        if (spts.length === 3) {
          const v1x = spts[0].x - spts[1].x, v1y = spts[0].y - spts[1].y;
          const v2x = spts[2].x - spts[1].x, v2y = spts[2].y - spts[1].y;
          const cos = (v1x * v2x + v1y * v2y) / (Math.hypot(v1x, v1y) * Math.hypot(v2x, v2y) || 1);
          const deg = Math.acos(Math.max(-1, Math.min(1, cos))) * 180 / Math.PI;
          targetCtx.fillText(`${deg.toFixed(1)}°`, spts[1].x + 10, spts[1].y - 10);
        }
      }
    });
  }

  let lastPeakMs = 0;
  function tick(ts) {
    const vp = document.getElementById('viewport');
    if (canvas.width !== vp.clientWidth || canvas.height !== vp.clientHeight) {
      canvas.width = vp.clientWidth;
      canvas.height = vp.clientHeight;
      state.overlayDirty = true;
    }

    if (state.peaking && ts - lastPeakMs > 80) {
      lastPeakMs = ts;
      state.overlayDirty = true;
    }

    if (state.overlayDirty) {
      ctx.clearRect(0, 0, canvas.width, canvas.height);
      drawOverlayTo(ctx, canvas.width, canvas.height);
      state.overlayDirty = false;
    }

    if (state.recording) {
      const sec = Math.floor((Date.now() - state.recStart) / 1000);
      document.getElementById('recTimer').textContent =
        `${String(Math.floor(sec / 60)).padStart(2, '0')}:${String(sec % 60).padStart(2, '0')}`;
    }
    requestAnimationFrame(tick);
  }

  // UI Wiring
  const bindSlider = (id, valId, key, suffix = '') => {
    const el = document.getElementById(id), v = document.getElementById(valId);
    el.addEventListener('input', () => {
      state[key] = Number(el.value);
      v.textContent = el.value + suffix;
      applyGpuTransformAndFilter();
    });
  };
  bindSlider('slBri', 'valBri', 'bri', '%');
  bindSlider('slCon', 'valCon', 'con', '%');
  bindSlider('slSat', 'valSat', 'sat', '%');
  bindSlider('slSha', 'valSha', 'sha');
  bindSlider('slWbR', 'valWbR', 'wbR', '%');
  bindSlider('slWbG', 'valWbG', 'wbG', '%');
  bindSlider('slWbB', 'valWbB', 'wbB', '%');
  bindSlider('slPeakThresh', 'valPeakThresh', 'peakThresh');

  document.getElementById('slSplit').addEventListener('input', e => {
    state.splitPos = Number(e.target.value) / 100;
    document.getElementById('valSplit').textContent = e.target.value + '%';
    applySplitView();
  });

  function updateZoom(z) {
    state.zoom = Math.max(1.0, Math.min(8.0, Math.round(z * 10) / 10));
    zoomBadge.textContent = `${state.zoom.toFixed(1)}x`;
    applyGpuTransformAndFilter();
  }
  document.getElementById('btnZoomIn').onclick = () => updateZoom(state.zoom + 0.5);
  document.getElementById('btnZoomOut').onclick = () => updateZoom(state.zoom - 0.5);
  document.getElementById('btnZoomReset').onclick = () => { state.panX = 0; state.panY = 0; updateZoom(1.0); };
  document.getElementById('btnRotate').onclick = () => { state.rotDeg = (state.rotDeg + 90) % 360; applyGpuTransformAndFilter(); };
  document.getElementById('btnMirrorH').onclick = (e) => { state.mirrorH = !state.mirrorH; e.target.classList.toggle('active', state.mirrorH); applyGpuTransformAndFilter(); };
  document.getElementById('btnMirrorV').onclick = (e) => { state.mirrorV = !state.mirrorV; e.target.classList.toggle('active', state.mirrorV); applyGpuTransformAndFilter(); };
  document.getElementById('btnInvert').onclick = (e) => { state.invert = !state.invert; e.target.classList.toggle('active', state.invert); applyGpuTransformAndFilter(); };
  document.getElementById('btnGray').onclick = (e) => { state.gray = !state.gray; e.target.classList.toggle('active', state.gray); applyGpuTransformAndFilter(); };

  document.getElementById('btnResetColor').onclick = () => {
    state.invert = false; state.gray = false;
    state.bri = state.con = state.sat = state.wbR = state.wbG = state.wbB = 100; state.sha = 0;
    ['btnInvert', 'btnGray'].forEach(id => document.getElementById(id).classList.remove('active'));
    [['slBri','valBri',100,'%'],['slCon','valCon',100,'%'],['slSat','valSat',100,'%'],
     ['slSha','valSha',0,''],['slWbR','valWbR',100,'%'],['slWbG','valWbG',100,'%'],['slWbB','valWbB',100,'%']]
      .forEach(([s,v,val,suf]) => { document.getElementById(s).value = val; document.getElementById(v).textContent = val + suf; });
    applyGpuTransformAndFilter();
  };

  document.getElementById('btnWbAuto').onclick = () => {
    if (!video.videoWidth) return;
    off.width = 160; off.height = 90;
    offCtx.drawImage(video, 0, 0, 160, 90);
    const d = offCtx.getImageData(40, 20, 80, 50).data;
    let sr = 0, sg = 0, sb = 0, cnt = d.length / 4;
    for (let i = 0; i < d.length; i += 4) { sr += d[i]; sg += d[i + 1]; sb += d[i + 2]; }
    const avg = (sr + sg + sb) / (3 * cnt) || 1;
    state.wbR = Math.max(50, Math.min(150, Math.round((avg / (sr / cnt || 1)) * 100)));
    state.wbG = Math.max(50, Math.min(150, Math.round((avg / (sg / cnt || 1)) * 100)));
    state.wbB = Math.max(50, Math.min(150, Math.round((avg / (sb / cnt || 1)) * 100)));
    [['slWbR','valWbR',state.wbR],['slWbG','valWbG',state.wbG],['slWbB','valWbB',state.wbB]]
      .forEach(([s,v,val]) => { document.getElementById(s).value = val; document.getElementById(v).textContent = val + '%'; });
    applyGpuTransformAndFilter();
  };

  document.getElementById('btnPeaking').onclick = (e) => {
    state.peaking = !state.peaking;
    e.target.classList.toggle('active', state.peaking);
    e.target.textContent = state.peaking ? 'Peaking: Ein' : 'Peaking: Aus';
    state.overlayDirty = true;
  };
  document.getElementById('peakingColor').onchange = e => { state.peakingColor = e.target.value; state.overlayDirty = true; };
  document.getElementById('gridMode').onchange = e => { state.gridMode = Number(e.target.value); state.overlayDirty = true; };

  calibProfileSel.onchange = () => {
    state.calibProfile = Number(calibProfileSel.value);
    inpPxMm.value = String(state.calibPxMm[state.calibProfile]);
    saveCalib(); state.overlayDirty = true;
  };
  inpPxMm.onchange = () => {
    state.calibPxMm[state.calibProfile] = Math.max(10, Number(inpPxMm.value) || 120);
    saveCalib(); state.overlayDirty = true;
  };

  document.querySelectorAll('.tool').forEach(btn => {
    btn.onclick = () => {
      document.querySelectorAll('.tool').forEach(b => b.classList.remove('active'));
      btn.classList.add('active');
      state.tool = btn.dataset.tool;
      state.draftPts = []; state.overlayDirty = true;
    };
  });
  document.getElementById('btnClearMeas').onclick = () => { state.measurements = []; state.draftPts = []; state.overlayDirty = true; };

  document.getElementById('btnCalibStart').onclick = () => {
    state.calibrating = true; state.calibPts = [];
    document.getElementById('calibMmLabel').textContent = document.getElementById('inpCalibMm').value;
    document.getElementById('calibBanner').classList.remove('hidden');
  };
  document.getElementById('btnCalibCancel').onclick = () => {
    state.calibrating = false; state.calibPts = [];
    document.getElementById('calibBanner').classList.add('hidden');
  };

  function captureVideoDataUrl() {
    const c = document.createElement('canvas');
    c.width = video.videoWidth || 1920; c.height = video.videoHeight || 1080;
    c.getContext('2d').drawImage(video, 0, 0, c.width, c.height);
    return c.toDataURL('image/png');
  }

  document.getElementById('btnFreeze').onclick = (e) => {
    state.frozen = !state.frozen;
    if (state.frozen && video.videoWidth) {
      frozenLayer.src = captureVideoDataUrl();
      frozenLayer.classList.remove('hidden');
      video.classList.add('hidden');
    } else {
      frozenLayer.classList.add('hidden');
      video.classList.remove('hidden');
    }
    e.target.classList.toggle('active', state.frozen);
  };
  document.getElementById('btnRefCapture').onclick = () => {
    if (video.videoWidth) {
      refImgEl.src = captureVideoDataUrl();
      state.hasRef = true; state.split = true;
      document.getElementById('btnSplit').classList.add('active');
      applySplitView();
    }
  };
  document.getElementById('btnSplit').onclick = (e) => {
    state.split = !state.split;
    if (state.split && !state.hasRef && video.videoWidth) {
      refImgEl.src = captureVideoDataUrl(); state.hasRef = true;
    }
    e.target.classList.toggle('active', state.split);
    applySplitView();
  };
  document.getElementById('btnRefLoad').onclick = () => document.getElementById('refFile').click();
  document.getElementById('refFile').onchange = (e) => {
    const f = e.target.files[0]; if (!f) return;
    refImgEl.src = URL.createObjectURL(f);
    state.hasRef = true; state.split = true;
    document.getElementById('btnSplit').classList.add('active');
    applySplitView();
  };

  document.getElementById('btnSnap').onclick = () => {
    const snap = document.createElement('canvas');
    snap.width = canvas.width; snap.height = canvas.height;
    const sctx = snap.getContext('2d');
    const src = (state.frozen && frozenLayer.complete) ? frozenLayer : video;
    const sw = src.videoWidth || src.naturalWidth || 1920;
    const sh = src.videoHeight || src.naturalHeight || 1080;
    const rotW = (state.rotDeg % 180 === 0) ? sw : sh;
    const rotH = (state.rotDeg % 180 === 0) ? sh : sw;
    const scale = Math.min(snap.width / rotW, snap.height / rotH) * state.zoom;
    sctx.fillStyle = '#050811'; sctx.fillRect(0, 0, snap.width, snap.height);
    sctx.save();
    sctx.filter = video.style.filter;
    sctx.translate(snap.width / 2 + state.panX, snap.height / 2 + state.panY);
    sctx.rotate((state.rotDeg * Math.PI) / 180);
    sctx.scale(state.mirrorH ? -1 : 1, state.mirrorV ? -1 : 1);
    sctx.drawImage(src, -(sw * scale) / 2, -(sh * scale) / 2, sw * scale, sh * scale);
    sctx.restore();
    if (document.getElementById('chkSnapOverlay').checked) sctx.drawImage(canvas, 0, 0);
    snap.toBlob(blob => {
      const a = document.createElement('a');
      a.href = URL.createObjectURL(blob);
      a.download = `YIZHAN_${new Date().toISOString().replace(/[:.]/g, '-')}.png`;
      a.click();
    }, 'image/png');
  };

  document.getElementById('btnRec').onclick = (e) => {
    if (!state.recording) {
      if (!state.stream) return;
      state.recChunks = [];
      state.recorder = new MediaRecorder(state.stream, { mimeType: 'video/webm;codecs=vp9' });
      state.recorder.ondataavailable = ev => { if (ev.data.size > 0) state.recChunks.push(ev.data); };
      state.recorder.onstop = () => {
        const blob = new Blob(state.recChunks, { type: 'video/webm' });
        const a = document.createElement('a');
        a.href = URL.createObjectURL(blob);
        a.download = `YIZHAN_${new Date().toISOString().replace(/[:.]/g, '-')}.webm`;
        a.click();
      };
      state.recorder.start(250);
      state.recording = true; state.recStart = Date.now();
      e.target.classList.add('active'); e.target.textContent = '■ Stopp';
      document.getElementById('recTimer').classList.remove('hidden');
    } else {
      state.recorder.stop();
      state.recording = false;
      e.target.classList.remove('active'); e.target.textContent = '● Aufnahme';
      document.getElementById('recTimer').classList.add('hidden');
    }
  };

  let dragging = false, dragX = 0, dragY = 0;
  canvas.addEventListener('wheel', e => {
    e.preventDefault();
    updateZoom(state.zoom + (e.deltaY < 0 ? 0.3 : -0.3));
  }, { passive: false });

  canvas.addEventListener('mousedown', e => {
    const rect = canvas.getBoundingClientRect();
    const sx = e.clientX - rect.left, sy = e.clientY - rect.top;
    if (e.button === 0 && (state.calibrating || state.tool !== 'none')) {
      const np = screenToNorm(sx, sy);
      if (state.calibrating) {
        state.calibPts.push(np);
        if (state.calibPts.length === 2) {
          const vw = (state.rotDeg % 180 === 0) ? (video.videoWidth || 1920) : (video.videoHeight || 1080);
          const vh = (state.rotDeg % 180 === 0) ? (video.videoHeight || 1080) : (video.videoWidth || 1920);
          const px = Math.hypot((state.calibPts[1].x - state.calibPts[0].x) * vw, (state.calibPts[1].y - state.calibPts[0].y) * vh);
          const mm = Math.max(0.01, Number(document.getElementById('inpCalibMm').value) || 1.0);
          state.calibPxMm[state.calibProfile] = Math.round(px / mm);
          inpPxMm.value = String(state.calibPxMm[state.calibProfile]);
          saveCalib();
          state.calibrating = false; state.calibPts = [];
          document.getElementById('calibBanner').classList.add('hidden');
          state.overlayDirty = true;
        }
        return;
      }
      state.draftPts.push(np);
      const needed = (state.tool === 'angle') ? 3 : 2;
      if (state.draftPts.length === needed) {
        state.measurements.push({ type: state.tool, pts: state.draftPts });
        state.draftPts = [];
      }
      state.overlayDirty = true;
      return;
    }
    dragging = true; dragX = e.clientX; dragY = e.clientY;
  });

  window.addEventListener('mousemove', e => {
    if (!dragging) return;
    state.panX += e.clientX - dragX;
    state.panY += e.clientY - dragY;
    dragX = e.clientX; dragY = e.clientY;
    applyGpuTransformAndFilter();
  });
  window.addEventListener('mouseup', () => { dragging = false; });

  document.getElementById('btnFullscreen').onclick = () => {
    if (!document.fullscreenElement) document.documentElement.requestFullscreen();
    else document.exitFullscreen();
  };
  document.getElementById('btnSidebar').onclick = () => {
    document.getElementById('sidebar').classList.toggle('hidden');
  };

  // Version & Auto-Updater UI
  const appVersionEl = document.getElementById('appVersion');
  const sidebarVersionEl = document.getElementById('sidebarVersion');
  const updateStatusEl = document.getElementById('updateStatus');
  const updateProgressWrap = document.getElementById('updateProgressWrap');
  const updateProgressBar = document.getElementById('updateProgressBar');
  const btnCheckUpdate = document.getElementById('btnCheckUpdate');
  const btnDownloadUpdate = document.getElementById('btnDownloadUpdate');
  const btnInstallUpdate = document.getElementById('btnInstallUpdate');
  const btnOpenReleases = document.getElementById('btnOpenReleases');
  const btnUpdateTop = document.getElementById('btnUpdate');

  if (window.yizhanStudio) {
    window.yizhanStudio.getVersion().then(ver => {
      const txt = `v${ver}`;
      if (appVersionEl) appVersionEl.textContent = txt;
      if (sidebarVersionEl) sidebarVersionEl.textContent = txt;
    });

    const triggerCheck = () => window.yizhanStudio.checkUpdates();
    if (btnCheckUpdate) btnCheckUpdate.onclick = triggerCheck;
    if (btnUpdateTop) btnUpdateTop.onclick = triggerCheck;
    if (btnDownloadUpdate) btnDownloadUpdate.onclick = () => window.yizhanStudio.downloadUpdate();
    if (btnInstallUpdate) btnInstallUpdate.onclick = () => window.yizhanStudio.installUpdate();
    if (btnOpenReleases) btnOpenReleases.onclick = () => window.yizhanStudio.openReleases();

    window.yizhanStudio.onUpdateStatus(payload => {
      if (!payload) return;
      if (updateStatusEl) updateStatusEl.textContent = payload.message || '';
      if (btnDownloadUpdate) btnDownloadUpdate.classList.toggle('hidden', payload.state !== 'available');
      if (btnInstallUpdate) btnInstallUpdate.classList.toggle('hidden', payload.state !== 'downloaded');
      if (updateProgressWrap && updateProgressBar) {
        if (payload.state === 'downloading') {
          updateProgressWrap.classList.remove('hidden');
          updateProgressBar.style.width = `${payload.percent || 0}%`;
        } else {
          updateProgressWrap.classList.add('hidden');
        }
      }
      if (btnUpdateTop) {
        btnUpdateTop.classList.toggle('active', payload.state === 'available' || payload.state === 'downloaded');
        btnUpdateTop.textContent = payload.state === 'available' ? `⬇ v${payload.version}`
                                 : payload.state === 'downloaded' ? '↻ Installieren' : '↻ Update';
      }
    });
  }

  camSelect.onchange = startCamera;
  resSelect.onchange = startCamera;
  document.getElementById('btnReconnect').onclick = startCamera;

  (async () => {
    applyGpuTransformAndFilter();
    await listCameras();
    await startCamera();
    requestAnimationFrame(tick);
  })();
})();
