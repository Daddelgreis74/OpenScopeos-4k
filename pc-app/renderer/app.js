(() => {
  const video = document.getElementById('video');
  const canvas = document.getElementById('canvas');
  const ctx = canvas.getContext('2d', { willReadFrequently: true });
  const off = document.createElement('canvas');
  const offCtx = off.getContext('2d', { willReadFrequently: true });
  const fxCanvas = document.createElement('canvas');
  const fxCtx = fxCanvas.getContext('2d', { willReadFrequently: true });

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
    frozenImg: null,
    split: false,
    splitPos: 0.5,
    refImg: null,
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
    recStart: 0
  };

  // Load saved calibration profiles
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

  async function listCameras() {
    const devices = await navigator.mediaDevices.enumerateDevices();
    const cams = devices.filter(d => d.kind === 'videoinput');
    camSelect.innerHTML = '';
    cams.forEach((c, idx) => {
      const opt = document.createElement('option');
      opt.value = c.deviceId;
      opt.textContent = c.label || `Kamera ${idx + 1}`;
      if (/uvc|yizhan|usb|camera/i.test(c.label)) opt.selected = true;
      camSelect.appendChild(opt);
    });
    if (!cams.length) statusOverlay.textContent = 'Keine USB-Kamera gefunden';
  }

  async function startCamera() {
    if (state.stream) {
      state.stream.getTracks().forEach(t => t.stop());
      state.stream = null;
    }
    const [w, h] = resSelect.value.split('x').map(Number);
    const constraints = {
      video: {
        deviceId: camSelect.value ? { exact: camSelect.value } : undefined,
        width: { ideal: w },
        height: { ideal: h },
        frameRate: { ideal: 30 }
      },
      audio: false
    };
    try {
      state.stream = await navigator.mediaDevices.getUserMedia(constraints);
      video.srcObject = state.stream;
      await video.play();
      await listCameras();
      statusOverlay.textContent = `Verbunden: ${video.videoWidth}×${video.videoHeight}`;
    } catch (e) {
      statusOverlay.textContent = `Kamera-Fehler: ${e.message}`;
    }
  }

  // Screen <-> Normalized Image Coordinates (-0.5..0.5)
  function screenToNorm(sx, sy) {
    const cw = canvas.width, ch = canvas.height;
    const vw = (state.rotDeg % 180 === 0) ? (video.videoWidth || 1920) : (video.videoHeight || 1080);
    const vh = (state.rotDeg % 180 === 0) ? (video.videoHeight || 1080) : (video.videoWidth || 1920);
    const baseScale = Math.min(cw / vw, ch / vh);
    const scale = baseScale * state.zoom;
    const dx = (sx - (cw / 2 + state.panX)) / (vw * scale);
    const dy = (sy - (ch / 2 + state.panY)) / (vh * scale);
    return { x: dx, y: dy };
  }

  function normToScreen(nx, ny) {
    const cw = canvas.width, ch = canvas.height;
    const vw = (state.rotDeg % 180 === 0) ? (video.videoWidth || 1920) : (video.videoHeight || 1080);
    const vh = (state.rotDeg % 180 === 0) ? (video.videoHeight || 1080) : (video.videoWidth || 1920);
    const baseScale = Math.min(cw / vw, ch / vh);
    const scale = baseScale * state.zoom;
    return {
      x: cw / 2 + state.panX + nx * vw * scale,
      y: ch / 2 + state.panY + ny * vh * scale
    };
  }

  function distMm(p1, p2) {
    const vw = (state.rotDeg % 180 === 0) ? (video.videoWidth || 1920) : (video.videoHeight || 1080);
    const vh = (state.rotDeg % 180 === 0) ? (video.videoHeight || 1080) : (video.videoWidth || 1920);
    const dxPx = (p2.x - p1.x) * vw;
    const dyPx = (p2.y - p1.y) * vh;
    const px = Math.hypot(dxPx, dyPx);
    const pxPerMm = state.calibPxMm[state.calibProfile] || 120;
    return { px, mm: px / pxPerMm };
  }

  function fmtLen(mm) {
    return mm < 1.0 ? `${(mm * 1000).toFixed(0)} µm` : `${mm.toFixed(2)} mm`;
  }

  function applyPixelEffects(srcDrawable, w, h) {
    const pw = 480;
    const ph = Math.max(1, Math.round((pw * h) / w));
    if (fxCanvas.width !== pw || fxCanvas.height !== ph) {
      fxCanvas.width = pw; fxCanvas.height = ph;
    }
    fxCtx.drawImage(srcDrawable, 0, 0, pw, ph);
    const imgData = fxCtx.getImageData(0, 0, pw, ph);
    const d = imgData.data;
    const copy = (state.sha > 0 || state.peaking) ? new Uint8ClampedArray(d) : null;

    const rGain = state.wbR / 100;
    const gGain = state.wbG / 100;
    const bGain = state.wbB / 100;
    const sharpAmt = state.sha / 50;
    const thresh = state.peakThresh;
    const peakRgb = state.peakingColor === 'red' ? [255, 50, 50]
                  : state.peakingColor === 'cyan' ? [0, 220, 255] : [0, 255, 120];

    for (let y = 1; y < ph - 1; y++) {
      for (let x = 1; x < pw - 1; x++) {
        const i = (y * pw + x) * 4;
        let r = d[i] * rGain, g = d[i + 1] * gGain, b = d[i + 2] * bGain;

        if (sharpAmt > 0 && copy) {
          const up = ((y - 1) * pw + x) * 4;
          const dn = ((y + 1) * pw + x) * 4;
          const lf = (y * pw + (x - 1)) * 4;
          const rt = (y * pw + (x + 1)) * 4;
          const lapR = 4 * copy[i] - copy[up] - copy[dn] - copy[lf] - copy[rt];
          const lapG = 4 * copy[i + 1] - copy[up + 1] - copy[dn + 1] - copy[lf + 1] - copy[rt + 1];
          const lapB = 4 * copy[i + 2] - copy[up + 2] - copy[dn + 2] - copy[lf + 2] - copy[rt + 2];
          r += lapR * sharpAmt; g += lapG * sharpAmt; b += lapB * sharpAmt;
        }

        if (state.peaking && copy) {
          const lum = (idx) => (copy[idx] * 0.3 + copy[idx + 1] * 0.59 + copy[idx + 2] * 0.11);
          const gx = lum(i + 4) - lum(i - 4);
          const gy = lum(i + pw * 4) - lum(i - pw * 4);
          if (Math.abs(gx) + Math.abs(gy) > thresh) {
            r = peakRgb[0]; g = peakRgb[1]; b = peakRgb[2];
          }
        }

        d[i] = r < 0 ? 0 : (r > 255 ? 255 : r);
        d[i + 1] = g < 0 ? 0 : (g > 255 ? 255 : g);
        d[i + 2] = b < 0 ? 0 : (b > 255 ? 255 : b);
      }
    }
    fxCtx.putImageData(imgData, 0, 0);
  }

  function drawOverlay() {
    const cw = canvas.width, ch = canvas.height;
    const cx = cw / 2, cy = ch / 2;

    if (state.gridMode >= 1) {
      ctx.strokeStyle = 'rgba(0, 255, 136, 0.78)';
      ctx.lineWidth = 1.5;
      ctx.beginPath();
      ctx.moveTo(0, cy); ctx.lineTo(cw, cy);
      ctx.moveTo(cx, 0); ctx.lineTo(cx, ch);
      ctx.stroke();

      if (state.gridMode >= 2) {
        const vw = (state.rotDeg % 180 === 0) ? (video.videoWidth || 1920) : (video.videoHeight || 1080);
        const vh = (state.rotDeg % 180 === 0) ? (video.videoHeight || 1080) : (video.videoWidth || 1920);
        const baseScale = Math.min(cw / vw, ch / vh);
        const step = (state.calibPxMm[state.calibProfile] || 120) * baseScale * state.zoom;
        if (step > 12) {
          ctx.beginPath();
          for (let dx = step; dx < cw / 2; dx += step) {
            ctx.moveTo(cx - dx, cy - 10); ctx.lineTo(cx - dx, cy + 10);
            ctx.moveTo(cx + dx, cy - 10); ctx.lineTo(cx + dx, cy + 10);
          }
          for (let dy = step; dy < ch / 2; dy += step) {
            ctx.moveTo(cx - 10, cy - dy); ctx.lineTo(cx + 10, cy - dy);
            ctx.moveTo(cx - 10, cy + dy); ctx.lineTo(cx + 10, cy + dy);
          }
          ctx.stroke();

          // Scale bar bottom-right
          const barW = step > 260 ? step / 2 : step;
          const barTxt = step > 260 ? `P${state.calibProfile + 1}: 500 µm` : `P${state.calibProfile + 1}: 1.0 mm`;
          const bx = cw - 30 - barW, by = ch - 30;
          ctx.fillStyle = 'rgba(11,17,32,0.8)';
          ctx.fillRect(bx - 10, by - 28, barW + 20, 38);
          ctx.strokeStyle = '#00ff88'; ctx.lineWidth = 3;
          ctx.beginPath();
          ctx.moveTo(bx, by - 6); ctx.lineTo(bx, by + 4);
          ctx.moveTo(bx, by); ctx.lineTo(bx + barW, by);
          ctx.moveTo(bx + barW, by - 6); ctx.lineTo(bx + barW, by + 4);
          ctx.stroke();
          ctx.fillStyle = '#00ff88'; ctx.font = 'bold 12px Consolas, monospace';
          ctx.fillText(barTxt, bx, by - 12);
        }
      }
      if (state.gridMode === 3) {
        const vw = (state.rotDeg % 180 === 0) ? (video.videoWidth || 1920) : (video.videoHeight || 1080);
        const vh = (state.rotDeg % 180 === 0) ? (video.videoHeight || 1080) : (video.videoWidth || 1920);
        const step = (state.calibPxMm[state.calibProfile] || 120) * Math.min(cw / vw, ch / vh) * state.zoom;
        if (step > 16) {
          ctx.strokeStyle = 'rgba(0, 212, 255, 0.25)'; ctx.lineWidth = 1;
          ctx.beginPath();
          for (let gx = cx % step; gx < cw; gx += step) { ctx.moveTo(gx, 0); ctx.lineTo(gx, ch); }
          for (let gy = cy % step; gy < ch; gy += step) { ctx.moveTo(0, gy); ctx.lineTo(cw, gy); }
          ctx.stroke();
        }
      }
    }

    // Measurements
    const allM = [...state.measurements];
    if (state.draftPts.length) allM.push({ type: state.tool, pts: state.draftPts, draft: true });
    ctx.font = 'bold 13px Consolas, monospace';
    allM.forEach(m => {
      const spts = m.pts.map(p => normToScreen(p.x, p.y));
      ctx.strokeStyle = m.draft ? '#ffd166' : '#00d4ff';
      ctx.fillStyle = m.draft ? '#ffd166' : '#00d4ff';
      ctx.lineWidth = 2;
      spts.forEach(sp => { ctx.beginPath(); ctx.arc(sp.x, sp.y, 4, 0, Math.PI * 2); ctx.fill(); });

      if (m.type === 'line' && spts.length === 2) {
        ctx.beginPath(); ctx.moveTo(spts[0].x, spts[0].y); ctx.lineTo(spts[1].x, spts[1].y); ctx.stroke();
        const d = distMm(m.pts[0], m.pts[1]);
        ctx.fillText(fmtLen(d.mm), (spts[0].x + spts[1].x) / 2 + 8, (spts[0].y + spts[1].y) / 2 - 8);
      } else if (m.type === 'circle' && spts.length === 2) {
        const r = Math.hypot(spts[1].x - spts[0].x, spts[1].y - spts[0].y);
        ctx.beginPath(); ctx.arc(spts[0].x, spts[0].y, r, 0, Math.PI * 2); ctx.stroke();
        const d = distMm(m.pts[0], m.pts[1]);
        const diam = d.mm * 2;
        const area = Math.PI * d.mm * d.mm;
        ctx.fillText(`Ø ${fmtLen(diam)} | A=${area.toFixed(2)} mm²`, spts[0].x + 10, spts[0].y - 10);
      } else if (m.type === 'angle' && spts.length >= 2) {
        ctx.beginPath(); ctx.moveTo(spts[0].x, spts[0].y); ctx.lineTo(spts[1].x, spts[1].y);
        if (spts.length === 3) ctx.lineTo(spts[2].x, spts[2].y);
        ctx.stroke();
        if (spts.length === 3) {
          const v1x = spts[0].x - spts[1].x, v1y = spts[0].y - spts[1].y;
          const v2x = spts[2].x - spts[1].x, v2y = spts[2].y - spts[1].y;
          const cos = (v1x * v2x + v1y * v2y) / (Math.hypot(v1x, v1y) * Math.hypot(v2x, v2y) || 1);
          const deg = Math.acos(Math.max(-1, Math.min(1, cos))) * 180 / Math.PI;
          ctx.fillText(`${deg.toFixed(1)}°`, spts[1].x + 10, spts[1].y - 10);
        }
      }
    });
  }

  function renderFrame(drawHudOverlay = true) {
    const vp = document.getElementById('viewport');
    if (canvas.width !== vp.clientWidth || canvas.height !== vp.clientHeight) {
      canvas.width = vp.clientWidth;
      canvas.height = vp.clientHeight;
    }
    const cw = canvas.width, ch = canvas.height;
    ctx.fillStyle = '#050811';
    ctx.fillRect(0, 0, cw, ch);

    const src = (state.frozen && state.frozenImg) ? state.frozenImg : video;
    const sw = src.videoWidth || src.width || 0;
    const sh = src.videoHeight || src.height || 0;
    if (sw > 0 && sh > 0) {
      let drawSource = src;
      const needFx = state.sha > 0 || state.peaking || state.wbR !== 100 || state.wbG !== 100 || state.wbB !== 100;
      if (needFx) {
        applyPixelEffects(src, sw, sh);
        drawSource = fxCanvas;
      }

      const rotW = (state.rotDeg % 180 === 0) ? sw : sh;
      const rotH = (state.rotDeg % 180 === 0) ? sh : sw;
      const scale = Math.min(cw / rotW, ch / rotH) * state.zoom;

      ctx.save();
      ctx.filter = `brightness(${state.bri}%) contrast(${state.con}%) saturate(${state.sat}%)` +
                   (state.gray ? ' grayscale(100%)' : '') +
                   (state.invert ? ' invert(100%)' : '');
      ctx.translate(cw / 2 + state.panX, ch / 2 + state.panY);
      ctx.rotate((state.rotDeg * Math.PI) / 180);
      ctx.scale(state.mirrorH ? -1 : 1, state.mirrorV ? -1 : 1);
      ctx.drawImage(drawSource, -(sw * scale) / 2, -(sh * scale) / 2, sw * scale, sh * scale);
      ctx.restore();
    }

    if (state.split && state.refImg) {
      const sx = Math.round(cw * state.splitPos);
      ctx.save();
      ctx.beginPath(); ctx.rect(0, 0, sx, ch); ctx.clip();
      const rs = Math.min(cw / state.refImg.width, ch / state.refImg.height);
      const rw = state.refImg.width * rs, rh = state.refImg.height * rs;
      ctx.drawImage(state.refImg, (cw - rw) / 2, (ch - rh) / 2, rw, rh);
      ctx.restore();
      ctx.strokeStyle = '#ffd166'; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(sx, 0); ctx.lineTo(sx, ch); ctx.stroke();
    }

    if (drawHudOverlay) drawOverlay();
  }

  function loop() {
    renderFrame(true);
    if (state.recording) {
      const sec = Math.floor((Date.now() - state.recStart) / 1000);
      document.getElementById('recTimer').textContent =
        `${String(Math.floor(sec / 60)).padStart(2, '0')}:${String(sec % 60).padStart(2, '0')}`;
    }
    requestAnimationFrame(loop);
  }

  // UI Wiring
  const bindSlider = (id, valId, key, suffix = '') => {
    const el = document.getElementById(id), v = document.getElementById(valId);
    el.addEventListener('input', () => { state[key] = Number(el.value); v.textContent = el.value + suffix; });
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
  });

  function updateZoom(z) {
    state.zoom = Math.max(1.0, Math.min(8.0, Math.round(z * 10) / 10));
    zoomBadge.textContent = `${state.zoom.toFixed(1)}x`;
  }
  document.getElementById('btnZoomIn').onclick = () => updateZoom(state.zoom + 0.5);
  document.getElementById('btnZoomOut').onclick = () => updateZoom(state.zoom - 0.5);
  document.getElementById('btnZoomReset').onclick = () => { state.panX = 0; state.panY = 0; updateZoom(1.0); };
  document.getElementById('btnRotate').onclick = () => { state.rotDeg = (state.rotDeg + 90) % 360; };
  document.getElementById('btnMirrorH').onclick = (e) => { state.mirrorH = !state.mirrorH; e.target.classList.toggle('active', state.mirrorH); };
  document.getElementById('btnMirrorV').onclick = (e) => { state.mirrorV = !state.mirrorV; e.target.classList.toggle('active', state.mirrorV); };
  document.getElementById('btnInvert').onclick = (e) => { state.invert = !state.invert; e.target.classList.toggle('active', state.invert); };
  document.getElementById('btnGray').onclick = (e) => { state.gray = !state.gray; e.target.classList.toggle('active', state.gray); };

  document.getElementById('btnResetColor').onclick = () => {
    state.invert = false; state.gray = false;
    state.bri = state.con = state.sat = state.wbR = state.wbG = state.wbB = 100; state.sha = 0;
    ['btnInvert', 'btnGray'].forEach(id => document.getElementById(id).classList.remove('active'));
    [['slBri','valBri',100,'%'],['slCon','valCon',100,'%'],['slSat','valSat',100,'%'],
     ['slSha','valSha',0,''],['slWbR','valWbR',100,'%'],['slWbG','valWbG',100,'%'],['slWbB','valWbB',100,'%']]
      .forEach(([s,v,val,suf]) => { document.getElementById(s).value = val; document.getElementById(v).textContent = val + suf; });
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
  };

  document.getElementById('btnPeaking').onclick = (e) => {
    state.peaking = !state.peaking;
    e.target.classList.toggle('active', state.peaking);
    e.target.textContent = state.peaking ? 'Peaking: Ein' : 'Peaking: Aus';
  };
  document.getElementById('peakingColor').onchange = e => { state.peakingColor = e.target.value; };
  document.getElementById('gridMode').onchange = e => { state.gridMode = Number(e.target.value); };

  calibProfileSel.onchange = () => {
    state.calibProfile = Number(calibProfileSel.value);
    inpPxMm.value = String(state.calibPxMm[state.calibProfile]);
    saveCalib();
  };
  inpPxMm.onchange = () => {
    state.calibPxMm[state.calibProfile] = Math.max(10, Number(inpPxMm.value) || 120);
    saveCalib();
  };

  document.querySelectorAll('.tool').forEach(btn => {
    btn.onclick = () => {
      document.querySelectorAll('.tool').forEach(b => b.classList.remove('active'));
      btn.classList.add('active');
      state.tool = btn.dataset.tool;
      state.draftPts = [];
    };
  });
  document.getElementById('btnClearMeas').onclick = () => { state.measurements = []; state.draftPts = []; };

  // Calibration click flow
  document.getElementById('btnCalibStart').onclick = () => {
    state.calibrating = true;
    state.calibPts = [];
    document.getElementById('calibMmLabel').textContent = document.getElementById('inpCalibMm').value;
    document.getElementById('calibBanner').classList.remove('hidden');
  };
  document.getElementById('btnCalibCancel').onclick = () => {
    state.calibrating = false;
    state.calibPts = [];
    document.getElementById('calibBanner').classList.add('hidden');
  };

  // Freeze & Reference Split-Screen
  function captureCurrentToCanvas() {
    const c = document.createElement('canvas');
    c.width = video.videoWidth || 1920; c.height = video.videoHeight || 1080;
    c.getContext('2d').drawImage(video, 0, 0, c.width, c.height);
    return c;
  }
  document.getElementById('btnFreeze').onclick = (e) => {
    state.frozen = !state.frozen;
    if (state.frozen && video.videoWidth) state.frozenImg = captureCurrentToCanvas();
    e.target.classList.toggle('active', state.frozen);
  };
  document.getElementById('btnRefCapture').onclick = () => {
    if (video.videoWidth) { state.refImg = captureCurrentToCanvas(); state.split = true; document.getElementById('btnSplit').classList.add('active'); }
  };
  document.getElementById('btnSplit').onclick = (e) => {
    state.split = !state.split;
    if (state.split && !state.refImg && video.videoWidth) state.refImg = captureCurrentToCanvas();
    e.target.classList.toggle('active', state.split);
  };
  document.getElementById('btnRefLoad').onclick = () => document.getElementById('refFile').click();
  document.getElementById('refFile').onchange = (e) => {
    const f = e.target.files[0]; if (!f) return;
    const img = new Image();
    img.onload = () => { state.refImg = img; state.split = true; document.getElementById('btnSplit').classList.add('active'); };
    img.src = URL.createObjectURL(f);
  };

  // Snapshot & Video Recording
  document.getElementById('btnSnap').onclick = () => {
    const withOv = document.getElementById('chkSnapOverlay').checked;
    if (!withOv) renderFrame(false);
    canvas.toBlob(blob => {
      const a = document.createElement('a');
      a.href = URL.createObjectURL(blob);
      a.download = `YIZHAN_${new Date().toISOString().replace(/[:.]/g, '-')}.png`;
      a.click();
    }, 'image/png');
    if (!withOv) renderFrame(true);
  };

  document.getElementById('btnRec').onclick = (e) => {
    if (!state.recording) {
      const stream = canvas.captureStream(30);
      state.recChunks = [];
      state.recorder = new MediaRecorder(stream, { mimeType: 'video/webm;codecs=vp9' });
      state.recorder.ondataavailable = ev => { if (ev.data.size > 0) state.recChunks.push(ev.data); };
      state.recorder.onstop = () => {
        const blob = new Blob(state.recChunks, { type: 'video/webm' });
        const a = document.createElement('a');
        a.href = URL.createObjectURL(blob);
        a.download = `YIZHAN_${new Date().toISOString().replace(/[:.]/g, '-')}.webm`;
        a.click();
      };
      state.recorder.start(250);
      state.recording = true;
      state.recStart = Date.now();
      e.target.classList.add('active'); e.target.textContent = '■ Stopp';
      document.getElementById('recTimer').classList.remove('hidden');
    } else {
      state.recorder.stop();
      state.recording = false;
      e.target.classList.remove('active'); e.target.textContent = '● Aufnahme';
      document.getElementById('recTimer').classList.add('hidden');
    }
  };

  // Mouse Zoom, Pan, & Measurement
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
        }
        return;
      }
      state.draftPts.push(np);
      const needed = (state.tool === 'angle') ? 3 : 2;
      if (state.draftPts.length === needed) {
        state.measurements.push({ type: state.tool, pts: state.draftPts });
        state.draftPts = [];
      }
      return;
    }
    dragging = true; dragX = e.clientX; dragY = e.clientY;
  });

  window.addEventListener('mousemove', e => {
    if (!dragging) return;
    state.panX += e.clientX - dragX;
    state.panY += e.clientY - dragY;
    dragX = e.clientX; dragY = e.clientY;
  });
  window.addEventListener('mouseup', () => { dragging = false; });

  document.getElementById('btnFullscreen').onclick = () => {
    if (!document.fullscreenElement) document.documentElement.requestFullscreen();
    else document.exitFullscreen();
  };
  document.getElementById('btnSidebar').onclick = () => {
    document.getElementById('sidebar').classList.toggle('hidden');
  };

  camSelect.onchange = startCamera;
  resSelect.onchange = startCamera;
  document.getElementById('btnReconnect').onclick = startCamera;

  (async () => {
    await listCameras();
    await startCamera();
    requestAnimationFrame(loop);
  })();
})();
