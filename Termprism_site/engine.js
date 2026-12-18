/*
 * Termprism — Pure Fixed-Point Q16.16 Web Preview Engine
 * Mirrors src/core/shader_effects.c, render_core.c, shaders.c & reveal.c
 */
(function (global) {
  'use strict';

  const FIXED_SHIFT = 16;
  const FIXED_ONE = 65536;
  const LUT_SIZE = 4096;
  const FIXED_PI_2 = 102944;
  const DEG_TO_RAD_FIXED = 1144;
  const TWO_PI_RAD = 2 * Math.PI;

  const SIN_LUT = new Int32Array(LUT_SIZE);
  for (let i = 0; i < LUT_SIZE; i++) {
    SIN_LUT[i] = Math.round(Math.sin((i / LUT_SIZE) * TWO_PI_RAD) * FIXED_ONE);
  }

  function fixedMul(a, b) {
    return Number((BigInt(a) * BigInt(b)) >> 16n) | 0;
  }

  function fastSinFixed(x) {
    const idx = ((Math.floor((x / 411775) * LUT_SIZE) % LUT_SIZE) + LUT_SIZE) % LUT_SIZE;
    return SIN_LUT[idx];
  }

  function distPts(x, y, cx, cy) {
    const dx = x - cx;
    const dy = y - cy;
    return Math.round(Math.hypot(dx, dy));
  }

  const SHADER_MODES = [
    { id: 0, name: '0 · Gradiente Diagonal' },
    { id: 1, name: '1 · Sunset Duplo' },
    { id: 2, name: '2 · Pulso de Fase' },
    { id: 3, name: '3 · Vertical Suave' },
    { id: 4, name: '4 · Ondas Senoidais' },
    { id: 5, name: '5 · Radial' },
    { id: 6, name: '6 · Plasma' },
    { id: 7, name: '7 · Banda Vertical' },
    { id: 8, name: '8 · Vinheta Horizontal' },
    { id: 9, name: '9 · Xadrez Alternado' },
    { id: 10, name: '10 · Matrix Scanlines' },
    { id: 11, name: '11 · Pulso Cardíaco' },
    { id: 12, name: '12 · Túnel' },
    { id: 13, name: '13 · Diamante' },
    { id: 14, name: '14 · Turbulência' },
    { id: 15, name: '15 · Scan Line' }
  ];

  const PRESETS = {
    cyberpunk: { mode: 0, speed: 19660, freq: 32768, angle: 2949120, off: [0, 137233, 274466], grad: null },
    retro: { mode: 4, speed: 13107, freq: 52428, angle: -65536, off: [274466, 137233, 0], grad: null },
    matrix: { mode: 10, speed: 6553, freq: 78643, angle: 5898240, off: null, grad: [[0, 75, 20], [50, 255, 100]] },
    sunset: { mode: 1, speed: 9830, freq: 65536, angle: -65536, off: null, grad: [[216, 40, 80], [255, 180, 40]] },
    vaporwave: { mode: 3, speed: 16384, freq: 45875, angle: -65536, off: [200000, 0, 300000], grad: null },
    ocean: { mode: 6, speed: 6553, freq: 26214, angle: 3276800, off: [0, 100000, 300000], grad: null },
    forest: { mode: 2, speed: 8192, freq: 39321, angle: -65536, off: null, grad: [[14, 77, 27], [68, 214, 84]] },
    blood: { mode: 8, speed: 13107, freq: 65536, angle: -65536, off: null, grad: [[90, 0, 0], [238, 20, 30]] },
    hacker: { mode: 0, speed: 13107, freq: 78643, angle: -65536, off: null, grad: [[0, 60, 10], [40, 255, 80]] },
    synthwave: { mode: 3, speed: 22937, freq: 39321, angle: -65536, off: [350000, 0, 150000], grad: null },
    dracula: { mode: 1, speed: 9830, freq: 65536, angle: -65536, off: null, grad: [[68, 24, 120], [255, 121, 198]] },
    aurora: { mode: 5, speed: 6553, freq: 26214, angle: -65536, off: [0, 180000, 320000], grad: null },
    neon_tokyo: { mode: 4, speed: 19660, freq: 52428, angle: -65536, off: [320000, 0, 280000], grad: null },
    fire: { mode: 3, speed: 16384, freq: 78643, angle: 7864320, off: null, grad: [[220, 30, 0], [255, 200, 0]] },
    lava: { mode: 8, speed: 16384, freq: 32768, angle: -65536, off: null, grad: [[120, 0, 0], [220, 60, 0]] },
    ice: { mode: 11, speed: 6553, freq: 19660, angle: -65536, off: null, grad: [[20, 80, 160], [128, 244, 255]] },
    galaxy: { mode: 5, speed: 9830, freq: 32768, angle: -65536, off: [80000, 0, 300000], grad: null },
    toxic: { mode: 10, speed: 16384, freq: 65536, angle: 5898240, off: null, grad: [[20, 110, 0], [150, 255, 24]] },
    midnight: { mode: 0, speed: 6553, freq: 19660, angle: 2621440, off: null, grad: [[10, 16, 69], [56, 104, 216]] },
    rose: { mode: 1, speed: 13107, freq: 65536, angle: -65536, off: null, grad: [[180, 20, 88], [255, 126, 184]] },
    vapor2: { mode: 6, speed: 19660, freq: 45875, angle: 3276800, off: [250000, 100000, 350000], grad: null },
    wormhole: { mode: 12, speed: 9830, freq: 52428, angle: -65536, off: [0, 200000, 380000], grad: null },
    vortex: { mode: 12, speed: 19660, freq: 39321, angle: -65536, off: [350000, 0, 200000], grad: null },
    diamond: { mode: 13, speed: 8192, freq: 32768, angle: -65536, off: [0, 274466, 137233], grad: null },
    prism: { mode: 13, speed: 13107, freq: 65536, angle: -65536, off: [274466, 0, 137233], grad: null },
    chaos: { mode: 14, speed: 16384, freq: 78643, angle: -65536, off: null, grad: [[0, 72, 200], [64, 240, 255]] },
    acid: { mode: 14, speed: 13107, freq: 78643, angle: -65536, off: null, grad: [[32, 160, 16], [212, 255, 40]] },
    nebula: { mode: 14, speed: 6553, freq: 78643, angle: -65536, off: null, grad: [[120, 30, 210], [56, 200, 255]] },
    radar: { mode: 15, speed: 13107, freq: 39321, angle: -65536, off: null, grad: [[0, 90, 30], [64, 255, 120]] },
    scanner: { mode: 15, speed: 19660, freq: 52428, angle: 2949120, off: null, grad: [[10, 60, 150], [56, 192, 255]] },
    crt: { mode: 15, speed: 8192, freq: 32768, angle: -65536, off: null, grad: [[160, 100, 0], [255, 224, 64]] }
  };

  const REVEAL_EFFECTS = [
    'none', 'waves', 'beams', 'rain', 'decrypt', 'matrix', 'wipe',
    'scattered', 'burn', 'expand', 'middleout', 'sweep', 'print', 'rings', 'vhstape'
  ];

  const GLYPHS_WAVES = '▁▂▃▄▅▆▇█▇▆▅▄▃▂';
  const GLYPHS_CRYPT = '!@#$%^&*?+-=<>[]{}0123456789ABCDEF';
  const GLYPHS_MATRIX = 'ｱｲｳｴｵｶｷｸｹｺｻｼｽｾｿﾀﾁﾂﾃﾄﾅﾆﾇﾈﾉﾊﾋﾌﾍﾎﾏﾐﾑﾒﾓﾔﾕﾖﾗﾘﾙﾚﾛﾜﾝ0123456789Z';
  const GLYPHS_WIPE = ' ░▒▓█';
  const GLYPHS_SCATTER = '⠁⠂⠄⠈⠐⠠⡀⢀⣀⣤⣶⣿';
  const GLYPHS_EMBER = '.,:;+*^#@';
  const GLYPHS_EXPAND = '·∘○◎●';
  const GLYPHS_RINGS = '◌◎●◉';
  const GLYPHS_VHS = '░▒▓█─━=';

  const RTINT_SHADER = 0;
  const RTINT_FLASH = 1;
  const RTINT_WAVE_CREST = 2;
  const RTINT_BEAM_HEAD = 3;
  const RTINT_RAIN_DROP = 4;
  const RTINT_MATRIX_HEAD = 5;
  const RTINT_EMBER = 6;
  const RTINT_CIPHER = 7;
  const RTINT_DIM_GHOST = 8;
  const RTINT_VHS_GLITCH = 9;

  function cellHash(seed, x, y) {
    let h = (seed ^ Math.imul(x, 2654435761) ^ Math.imul(y, 2246822519)) >>> 0;
    h ^= h >>> 16;
    h = Math.imul(h, 0x85ebca6b) >>> 0;
    h ^= h >>> 13;
    h = Math.imul(h, 0xc2b2ae35) >>> 0;
    h ^= h >>> 16;
    return h >>> 0;
  }

  function clamp255(v) {
    return v < 0 ? 0 : v > 255 ? 255 : v | 0;
  }

  function lerpChan(a, b, t) {
    return a + (((b - a) * t) / 255 | 0);
  }

  function quantizeChannel(v, level) {
    switch (level) {
      case 1: return (v & 0xfc) | (v >> 6);
      case 2: return (v & 0xf8) | (v >> 5);
      case 3: return (v >> 4) * 17;
      case 4: {
        const q = v >> 5;
        return (q << 5) | (q << 2) | (q >> 1);
      }
      case 5: return (v >> 6) * 85;
      default: return v;
    }
  }

  function computeShaderLowMode(x, y, mode, cx, cy, phase) {
    let intensity = FIXED_ONE;
    let p = 0;
    switch (mode) {
      case 1:
        p = fastSinFixed((fixedMul(x, 9830) + phase) | 0) +
            fastSinFixed((fixedMul(y, 9830) + (phase >> 1)) | 0);
        break;
      case 2: p = phase; break;
      case 3: p = ((y >> 1) + phase) | 0; break;
      case 4: p = (fixedMul(y, 52428) + fixedMul(fastSinFixed(fixedMul(x, 19660)), 196608) + phase) | 0; break;
      case 5: p = (distPts(x, y, cx, cy) - phase) | 0; break;
      case 6: {
        const py = (fixedMul(y, 13107) + FIXED_PI_2) | 0;
        p = (fixedMul(fixedMul(fastSinFixed(fixedMul(x, 13107)), fastSinFixed(py)), 655360) + phase) | 0;
        break;
      }
      case 7: {
        const ratio = cx === 0 ? 0 : Math.floor((Math.abs(x - cx) * FIXED_ONE) / cx);
        intensity = Math.max(13107, FIXED_ONE - fixedMul(ratio, 52428));
        p = (phase + fixedMul(x, 6553)) | 0;
        break;
      }
      case 8: {
        const ratio = cy === 0 ? 0 : Math.floor((Math.abs(y - cy) * FIXED_ONE) / cy);
        intensity = Math.max(19660, FIXED_ONE - fixedMul(ratio, 45875));
        p = (phase + fixedMul(y, 13107)) | 0;
        break;
      }
    }
    return { p, intensity };
  }

  function computeShaderHighMode(x, y, mode, cx, cy, phase) {
    let intensity = FIXED_ONE;
    let p = 0;
    switch (mode) {
      case 9:
        intensity = ((x >> FIXED_SHIFT) % 2 === 0) ? FIXED_ONE : 39321;
        p = (phase + fixedMul(x, 6553)) | 0;
        break;
      case 10: {
        p = (phase + fixedMul(x, 6553) + fixedMul(y, 6553)) | 0;
        const pulse = fixedMul(fastSinFixed(fixedMul(phase, 3)), 9830) + 55705;
        const ym = (((y >> FIXED_SHIFT) - (fixedMul(phase, 5) >> FIXED_SHIFT)) % 10 + 10) % 10;
        intensity = Math.max(9830, fixedMul(pulse, ym < 1 ? 45875 : FIXED_ONE));
        break;
      }
      case 11: {
        const diff = distPts(x, y, cx, cy) - phase;
        p = diff | 0;
        intensity = fixedMul((fastSinFixed(diff >> 1) + FIXED_ONE) >> 1, 52428) + 13107;
        break;
      }
      case 12: {
        const inv = Math.floor((FIXED_ONE * 16384) / Math.max(1, distPts(x, y, cx, cy)));
        p = (inv - phase + fixedMul(x - cx, 13107) + fixedMul(y - cy, 6553)) | 0;
        break;
      }
      case 13:
        p = ((Math.abs(x - cx) + Math.abs(y - cy)) - phase) | 0;
        break;
      case 14: {
        const h1 = fastSinFixed((fixedMul(x, 13107) + fixedMul(y, 6553) + phase) | 0);
        const h2 = fastSinFixed((fixedMul(x, 26214) + fixedMul(y, 13107) + (phase << 1)) | 0);
        const h3 = fastSinFixed((fixedMul(x, 6553) + fixedMul(y, 26214) + (phase >> 1)) | 0);
        p = ((h1 >> 1) + (h2 >> 2) + (h3 >> 2)) | 0;
        break;
      }
      case 15: {
        const period = FIXED_ONE * 32;
        const mask = period - 1;
        let ds = Math.abs((y & mask) - (phase & mask));
        if (ds > (period >> 1)) ds = period - ds;
        intensity = ds < FIXED_ONE * 8 ? FIXED_ONE - fixedMul(ds, FIXED_ONE >> 4) : 32768;
        p = (phase + fixedMul(x, 6553)) | 0;
        break;
      }
      default:
        p = (phase + fixedMul(x, 13107) + fixedMul(y, 6553)) | 0;
        break;
    }
    return { p, intensity };
  }

  function evalBaseShaderRgb(basePhase, cfg) {
    if (cfg.useCustomGrad) {
      const t = (fastSinFixed(basePhase) + FIXED_ONE) >> 1;
      const invT = FIXED_ONE - t;
      return [
        Number((BigInt(cfg.c1[0]) * BigInt(invT) + BigInt(cfg.c2[0]) * BigInt(t)) >> 16n),
        Number((BigInt(cfg.c1[1]) * BigInt(invT) + BigInt(cfg.c2[1]) * BigInt(t)) >> 16n),
        Number((BigInt(cfg.c1[2]) * BigInt(invT) + BigInt(cfg.c2[2]) * BigInt(t)) >> 16n)
      ];
    }
    return [
      ((fastSinFixed((basePhase + cfg.off[0]) | 0) * 127) >> 16) + 128,
      ((fastSinFixed((basePhase + cfg.off[1]) | 0) * 127) >> 16) + 128,
      ((fastSinFixed((basePhase + cfg.off[2]) | 0) * 127) >> 16) + 128
    ];
  }

  function applyShaderOpacity(rgb, x, y, cx, cy, cfg) {
    if (cfg.opacityFixed <= 0) return rgb;
    let factor = FIXED_ONE;
    if (cfg.verticalOpacity) {
      if (cy <= (FIXED_ONE >> 1)) return rgb;
      const decay = fixedMul(Math.floor((Math.abs(y - cy) * FIXED_ONE) / cy), cfg.opacityFixed);
      factor = decay >= FIXED_ONE ? 0 : FIXED_ONE - decay;
    } else if (cfg.maxDist > 0) {
      const decay = fixedMul(Math.floor((Math.abs(x - cx) * FIXED_ONE) / cfg.maxDist), cfg.opacityFixed);
      factor = decay >= FIXED_ONE ? 0 : FIXED_ONE - decay;
    }
    return [(rgb[0] * factor) >> FIXED_SHIFT, (rgb[1] * factor) >> FIXED_SHIFT, (rgb[2] * factor) >> FIXED_SHIFT];
  }

  function applyShaderPostFx(rgb, x, y, cx, cy, mode, intensity, cfg) {
    let [r, g, b] = rgb;
    if (mode !== 0 && intensity !== FIXED_ONE) {
      r = (r * intensity) >> 16;
      g = (g * intensity) >> 16;
      b = (b * intensity) >> 16;
    }
    r = clamp255(r);
    g = clamp255(g);
    b = clamp255(b);
    if (cfg.quant > 0) {
      r = quantizeChannel(r, cfg.quant);
      g = quantizeChannel(g, cfg.quant);
      b = quantizeChannel(b, cfg.quant);
    }
    if (cfg.matte > 0) {
      const matteInt = Math.max(0, Math.min(FIXED_ONE, Math.round(cfg.matte * FIXED_ONE)));
      const factor = FIXED_ONE - matteInt;
      const lift = (10 * matteInt) >> FIXED_SHIFT;
      r = ((r * factor) >> FIXED_SHIFT) + lift;
      g = ((g * factor) >> FIXED_SHIFT) + lift;
      b = ((b * factor) >> FIXED_SHIFT) + lift;
    }
    const faded = applyShaderOpacity([r, g, b], x, y, cx, cy, cfg);
    return [clamp255(faded[0]), clamp255(faded[1]), clamp255(faded[2])];
  }

  function computeShader(x, y, mode, cx, cy, phase, cfg) {
    const res = (mode >= 1 && mode <= 8)
      ? computeShaderLowMode(x, y, mode, cx, cy, phase)
      : computeShaderHighMode(x, y, mode, cx, cy, phase);
    let p = res.p;
    if (cfg.angleFixed >= 0) {
      const rad = fixedMul(cfg.angleFixed, DEG_TO_RAD_FIXED);
      const gs = fastSinFixed(rad);
      const gc = fastSinFixed((rad + FIXED_PI_2) | 0);
      p = (p + fixedMul(gc, x) + fixedMul(gs, y)) | 0;
    }
    const rgb = evalBaseShaderRgb(fixedMul(cfg.freqFixed, p), cfg);
    return applyShaderPostFx(rgb, x, y, cx, cy, mode, res.intensity, cfg);
  }

  function mixRgbTint(rgb, tr, tg, tb, k) {
    return [lerpChan(rgb[0], tr, k), lerpChan(rgb[1], tg, k), lerpChan(rgb[2], tb, k)];
  }

  function applyEmberTint(rgb, intensity) {
    if (intensity < 128) return mixRgbTint(rgb, 255, 80, 12, intensity * 2);
    const k = (intensity - 128) * 2;
    return [255, lerpChan(95, 240, k), lerpChan(15, 130, k)];
  }

  const REVEAL_TINT_TARGETS = {
    [RTINT_FLASH]:       { th: 255, lo: [255, 255, 255], hi: [255, 255, 255] },
    [RTINT_WAVE_CREST]:  { th: 180, lo: [ 24, 195, 255], hi: [205, 250, 255] },
    [RTINT_BEAM_HEAD]:   { th: 190, lo: [ 70, 225, 255], hi: [235, 255, 255] },
    [RTINT_RAIN_DROP]:   { th: 210, lo: [ 65, 175, 255], hi: [215, 245, 255] },
    [RTINT_MATRIX_HEAD]: { th: 235, lo: [  0, 255,  95], hi: [210, 255, 210] },
    [RTINT_CIPHER]:      { th: 255, lo: [ 80, 255, 175], hi: [ 80, 255, 175] },
    [RTINT_VHS_GLITCH]:  { th: 190, lo: [185, 245, 255], hi: [255, 230, 255] }
  };

  function applyRevealTint(tintMode, intensity, rgb) {
    if (tintMode === RTINT_SHADER || intensity <= 0) return rgb;
    let out;
    if (tintMode === RTINT_EMBER) {
      out = applyEmberTint(rgb, intensity);
    } else if (tintMode === RTINT_DIM_GHOST) {
      const lum = ((rgb[0] * 3 + rgb[1] * 6 + rgb[2]) / 30 | 0) + 32;
      out = mixRgbTint(rgb, lum, lum, lum + 12, intensity);
    } else {
      const rule = REVEAL_TINT_TARGETS[tintMode];
      if (!rule) return [clamp255(rgb[0]), clamp255(rgb[1]), clamp255(rgb[2])];
      const t = intensity > rule.th ? rule.hi : rule.lo;
      out = mixRgbTint(rgb, t[0], t[1], t[2], intensity);
    }
    return [clamp255(out[0]), clamp255(out[1]), clamp255(out[2])];
  }

  function pickRamp(glyphs, pct1000) {
    const idx = Math.floor((pct1000 * (glyphs.length - 1)) / 1000);
    return glyphs[Math.max(0, Math.min(glyphs.length - 1, idx))];
  }

  function revealRainMatrixBlank(effect, x, y, h, tMs, seed, ch, rgb) {
    const colH = cellHash((seed || 1) ^ 0x5241494E, x, 0);
    const startMs = colH % 780;
    const fallMs = 800 + ((colH >>> 8) % 500);
    if (tMs < startMs || tMs > startMs + fallMs) return { ch, rgb };
    const headRow = -1 + Math.floor(((tMs - startMs) * (h + 1)) / fallMs);
    const dy = headRow - y;
    const trail = effect === 'rain' ? 3 : 5;
    if (dy < 0 || dy > trail) return { ch, rgb };
    if (effect === 'rain') {
      return { ch: dy === 0 ? 'o' : '│', rgb: applyRevealTint(RTINT_RAIN_DROP, clamp255(255 - dy * 55), [120, 200, 255]) };
    }
    const g = GLYPHS_MATRIX[(colH ^ (y * 2654435761) ^ Math.floor(tMs / 55)) % GLYPHS_MATRIX.length];
    return { ch: g, rgb: applyRevealTint(RTINT_MATRIX_HEAD, dy === 0 ? 255 : clamp255(210 - dy * 35), [0, 220, 90]) };
  }

  function revealVhsBlank(y, h, tMs, hash, seed, ch, rgb) {
    const rowH = cellHash((seed || 1) ^ 0x56485354, 0, y);
    const rstart = Math.floor((y * 920) / Math.max(1, h - 1)) + (rowH % 220);
    const rdur = 340 + ((rowH >>> 8) % 160);
    if (tMs >= rstart && tMs <= rstart + rdur && ((hash ^ (Math.floor(tMs / 40) * 747796405)) % 17) === 0) {
      return { ch: '░', rgb: applyRevealTint(RTINT_VHS_GLITCH, 190, [200, 210, 255]) };
    }
    return { ch, rgb };
  }

  function revealBlankOverlay(effect, x, y, h, tMs, hash, seed, ch, rgb) {
    if (effect === 'rain' || effect === 'matrix') {
      return revealRainMatrixBlank(effect, x, y, h, tMs, seed, ch, rgb);
    }
    if (effect === 'vhstape') {
      return revealVhsBlank(y, h, tMs, hash, seed, ch, rgb);
    }
    return { ch, rgb };
  }

  const REVEAL_SCHEDULE_FNS = {
    waves: (x, y, w, h, hash, seed) => {
      const diagMax = Math.max(1, w + h * 2);
      const waveOff = (fastSinFixed((y * 29491 + ((seed || 1) & 0xffff)) | 0) * 4) >> FIXED_SHIFT;
      const coord = Math.max(0, Math.min(diagMax, x + y * 2 + waveOff));
      const startMs = Math.floor((coord * 1450) / diagMax) + (hash & 0x3f);
      return { startMs, settleMs: startMs + 480, coolMs: 220, coolTint: RTINT_WAVE_CREST };
    },
    beams: (x, y, w, h, _hash, seed) => {
      const rowH = cellHash((seed || 1) ^ 0x4245414D, 0, y);
      const colH = cellHash((seed || 1) ^ 0x4245414D, x, 1);
      const hbS = (y % 4) * 180 + Math.floor((y * 780) / Math.max(1, h - 1)) + (rowH % 90);
      const hbD = 420 + (rowH % 160);
      const distX = (y & 1) === 0 ? x : (w - 1 - x);
      const tH = hbS + Math.floor((distX * hbD) / Math.max(1, w));
      const vbS = 320 + Math.floor((x * 920) / Math.max(1, w - 1)) + (colH % 110);
      const vbD = 420 + (colH % 160);
      const startMs = Math.min(tH, vbS + Math.floor((y * vbD) / Math.max(1, h)));
      return { startMs, settleMs: startMs + 140, coolMs: 340, coolTint: RTINT_BEAM_HEAD };
    },
    rain: (x, y, _w, h, _hash, seed) => {
      const colH = cellHash((seed || 1) ^ 0x5241494E, x, 0);
      const colFall = 720 + ((colH >>> 8) % 520);
      const startMs = (colH % 900) + Math.floor(((y + 1) * colFall) / Math.max(1, h + 1));
      return { startMs, settleMs: startMs + 240, coolMs: 260, coolTint: RTINT_RAIN_DROP };
    },
    decrypt: (_x, _y, _w, _h, hash) => ({
      startMs: hash % 520, settleMs: 800 + ((hash >>> 8) % 1250), coolMs: 280, coolTint: RTINT_FLASH
    }),
    matrix: (x, y, _w, h, _hash, seed) => {
      const colH = cellHash((seed || 1) ^ 0x4D545258, x, 0);
      const colFall = 820 + ((colH >>> 8) % 520);
      const startMs = (colH % 780) + Math.floor(((y + 1) * colFall) / Math.max(1, h + 1));
      return { startMs, settleMs: startMs + 300, coolMs: 300, coolTint: RTINT_MATRIX_HEAD };
    },
    wipe: (x, y, w, h) => {
      const startMs = Math.floor(((x * 2 + y) * 1350) / Math.max(1, (w - 1) * 2 + (h - 1)));
      return { startMs, settleMs: startMs + 300, coolMs: 200, coolTint: RTINT_FLASH };
    },
    scattered: (_x, _y, _w, _h, hash) => {
      const startMs = hash % 850;
      return { startMs, settleMs: startMs + 520 + ((hash >>> 10) % 360), coolMs: 240, coolTint: RTINT_FLASH };
    },
    burn: (x, y, w, h, hash) => {
      const d1 = Math.abs(x - Math.floor(w * 0.25)) + Math.abs(y - (h - 1)) * 2;
      const d2 = Math.abs(x - Math.floor(w * 0.7)) + Math.abs(y - Math.floor(h * 0.6)) * 2;
      const startMs = Math.floor((Math.min(d1, d2) * 1200) / Math.max(1, w + h * 2)) + (hash & 0x7f);
      return { startMs, settleMs: startMs + 520, coolMs: 340, coolTint: RTINT_EMBER };
    },
    expand: (x, y, w, h, hash) => {
      const cx = Math.floor(w / 2), cy = Math.floor(h / 2);
      const maxD = Math.max(1, Math.hypot(cx, cy * 2));
      const startMs = Math.floor((Math.hypot(x - cx, (y - cy) * 2) * 1150) / maxD) + (hash & 0x3f);
      return { startMs, settleMs: startMs + 380, coolMs: 240, coolTint: RTINT_WAVE_CREST };
    },
    middleout: (x, y, w, h) => {
      const cx = Math.floor(w / 2), cy = Math.floor(h / 2);
      const adx = Math.abs(x - cx), ady = Math.abs(y - cy);
      const tH = Math.floor((adx * 580) / Math.max(1, cx));
      const tV = Math.floor((ady * 760) / Math.max(1, cy));
      const startMs = ady === 0 ? tH : (360 + tV + Math.floor(tH / 3));
      return { startMs, settleMs: startMs + 300, coolMs: 260, coolTint: RTINT_BEAM_HEAD };
    },
    sweep: (x, _y, w) => {
      const tFwd = Math.floor((x * 740) / Math.max(1, w - 1));
      const tRev = 820 + (740 - Math.min(740, tFwd));
      return { startMs: tFwd, settleMs: tRev + 220, coolMs: 220, coolTint: RTINT_FLASH };
    },
    print: (x, y, w, h) => {
      const totalVis = Math.max(1, w * h);
      const totalPrint = Math.max(700, Math.min(2000, totalVis * 18));
      const startMs = Math.floor(((y * w + x) * totalPrint) / totalVis);
      return { startMs, settleMs: startMs + 120, coolMs: 180, coolTint: RTINT_FLASH };
    },
    rings: (x, y, w, h) => {
      const cx = Math.floor(w / 2), cy = Math.floor(h / 2);
      const maxD = Math.max(1, Math.hypot(cx, cy * 2));
      const dx = x - cx, dy = (y - cy) * 2;
      const d = Math.round(Math.hypot(dx, dy));
      const spin = ((Math.round((Math.atan2(dy, dx) + Math.PI) * 162.97) + d * 48) & 0xff);
      const startMs = Math.floor((d * 1120) / maxD) + ((spin * 180) >> 8);
      return { startMs, settleMs: startMs + 440, coolMs: 240, coolTint: RTINT_WAVE_CREST };
    },
    vhstape: (_x, y, _w, h, hash, seed) => {
      const rowH = cellHash((seed || 1) ^ 0x56485354, 0, y);
      const rstart = Math.floor((y * 920) / Math.max(1, h - 1)) + (rowH % 220);
      const rdur = 340 + ((rowH >>> 8) % 160);
      return { startMs: rstart + (hash % 90), settleMs: rstart + rdur, coolMs: 260, coolTint: RTINT_VHS_GLITCH };
    }
  };

  const REVEAL_ACTIVE_FNS = {
    waves: (ch, pct) => ({ dch: pct > 750 ? ch : pickRamp(GLYPHS_WAVES, pct), tintMode: RTINT_WAVE_CREST, inten: clamp255(255 - Math.floor(pct / 8)) }),
    beams: (ch, pct) => ({ dch: pct < 350 ? '█' : ch, tintMode: RTINT_BEAM_HEAD, inten: 255 }),
    rain: (ch, pct) => ({ dch: pct >= 450 ? ch : (pct < 200 ? 'o' : '*'), tintMode: RTINT_RAIN_DROP, inten: clamp255(255 - Math.floor(pct / 10)) }),
    decrypt: (_ch, _pct, hash, tMs) => ({
      dch: GLYPHS_CRYPT[(hash ^ Math.imul(Math.floor(tMs / 45), 2654435761)) % GLYPHS_CRYPT.length],
      tintMode: RTINT_CIPHER,
      inten: 220
    }),
    matrix: (ch, pct, hash, tMs) => ({
      dch: pct >= 750 ? ch : GLYPHS_MATRIX[(hash ^ Math.imul(Math.floor(tMs / 55), 2246822519)) % GLYPHS_MATRIX.length],
      tintMode: RTINT_MATRIX_HEAD,
      inten: pct < 250 ? 255 : clamp255(230 - Math.floor(pct / 10))
    }),
    wipe: (ch, pct) => ({ dch: pct > 650 ? ch : pickRamp(GLYPHS_WIPE, pct), tintMode: RTINT_FLASH, inten: clamp255(240 - Math.floor(pct / 8)) }),
    scattered: (ch, pct, hash, tMs) => ({
      dch: pct > 760 ? ch : GLYPHS_SCATTER[(hash ^ Math.imul(Math.floor(tMs / 45), 1103515245)) % GLYPHS_SCATTER.length],
      tintMode: RTINT_FLASH,
      inten: clamp255(160 + Math.floor(pct / 11))
    }),
    burn: (ch, pct, hash, tMs) => ({
      dch: pct > 700 ? ch : GLYPHS_EMBER[(hash ^ Math.imul(Math.floor(tMs / 50), 747796405)) % GLYPHS_EMBER.length],
      tintMode: RTINT_EMBER,
      inten: clamp255(Math.floor((pct * 255) / 1000))
    }),
    expand: (ch, pct) => ({ dch: pct >= 720 ? ch : pickRamp(GLYPHS_EXPAND, pct), tintMode: RTINT_WAVE_CREST, inten: clamp255(255 - Math.floor(pct / 10)) }),
    middleout: (ch, pct) => ({ dch: pct < 400 ? '─' : (pct < 700 ? '█' : ch), tintMode: RTINT_BEAM_HEAD, inten: 255 }),
    sweep: (ch, _pct, _hash, tMs, startMs, settleMs) => {
      const revStart = settleMs > 220 ? settleMs - 220 : startMs;
      if (tMs < startMs + 90) return { dch: '▌', tintMode: RTINT_FLASH, inten: 220 };
      if (tMs < revStart) return { dch: ch, tintMode: RTINT_DIM_GHOST, inten: 185 };
      return { dch: ch, tintMode: RTINT_FLASH, inten: 255 };
    },
    print: (ch, pct) => ({ dch: pct < 450 ? '█' : ch, tintMode: RTINT_FLASH, inten: pct < 450 ? 255 : 190 }),
    rings: (ch, pct, hash, tMs) => ({
      dch: pct >= 720 ? ch : GLYPHS_RINGS[(hash + Math.floor(tMs / 40)) % GLYPHS_RINGS.length],
      tintMode: RTINT_WAVE_CREST,
      inten: clamp255(240 - Math.floor(pct / 9))
    }),
    vhstape: (ch, pct, hash, tMs) => ({
      dch: pct >= 780 ? ch : GLYPHS_VHS[(hash ^ Math.imul(Math.floor(tMs / 35), 1664525)) % GLYPHS_VHS.length],
      tintMode: RTINT_VHS_GLITCH,
      inten: clamp255(245 - Math.floor(pct / 8))
    })
  };

  function revealSample(effect, x, y, w, h, progress, ch, rgb, seed) {
    if (effect === 'none' || progress >= 1) return { ch, rgb };
    const vis = ch !== ' ' && ch !== '\t' && ch !== '\r';
    const hash = cellHash(seed || 0x9E3779B9, x, y);
    const tMs = Math.max(0, Math.min(2400, Math.round(progress * 2100)));
    if (!vis) return revealBlankOverlay(effect, x, y, h, tMs, hash, seed, ch, rgb);

    const schedFn = REVEAL_SCHEDULE_FNS[effect];
    if (!schedFn) return { ch, rgb };
    const { startMs, settleMs, coolMs, coolTint } = schedFn(x, y, w, h, hash, seed);
    if (tMs < startMs) return { ch: ' ', rgb: [0, 0, 0] };

    if (tMs < settleMs) {
      const pct = Math.floor(((tMs - startMs) * 1000) / Math.max(1, settleMs - startMs));
      const act = REVEAL_ACTIVE_FNS[effect](ch, pct, hash, tMs, startMs, settleMs);
      return { ch: act.dch, rgb: applyRevealTint(act.tintMode, act.inten, rgb) };
    }

    const post = tMs - settleMs;
    if (post >= coolMs) return { ch, rgb };
    const coolInten = clamp255(220 - Math.floor((post * 220) / coolMs));
    return { ch, rgb: applyRevealTint(coolTint, coolInten, rgb) };
  }

  function escapeHtml(ch) {
    if (ch === '&') return '&amp;';
    if (ch === '<') return '&lt;';
    if (ch === '>') return '&gt;';
    if (ch === '"') return '&quot;';
    if (ch === "'") return '&#39;';
    return ch;
  }

  function renderHtmlFrame(text, state) {
    const lines = text.split('\n');
    const h = lines.length;
    let maxW = 1;
    for (let i = 0; i < h; i++) {
      if (lines[i].length > maxW) maxW = lines[i].length;
    }
    const cx = (maxW << FIXED_SHIFT) >> 1;
    const cy = (h << FIXED_SHIFT) >> 1;
    const maxDist = distPts(0, 0, cx, cy);

    const cfg = {
      freqFixed: state.freqFixed,
      angleFixed: state.angleFixed,
      opacityFixed: state.opacityFixed,
      verticalOpacity: Boolean(state.verticalOpacity),
      maxDist,
      quant: state.quant,
      matte: state.matte,
      useCustomGrad: state.useCustomGrad,
      c1: state.c1,
      c2: state.c2,
      off: state.off
    };

    const parts = [];
    for (let y = 0; y < h; y++) {
      const line = lines[y];
      const yFixed = y << FIXED_SHIFT;
      let lastKey = '';
      let spanOpen = false;
      for (let x = 0; x < line.length; x++) {
        let ch = line[x];
        let rgb = computeShader(x << FIXED_SHIFT, yFixed, state.mode, cx, cy, state.phase, cfg);
        if (state.revealEffect !== 'none') {
          const res = revealSample(state.revealEffect, x, y, maxW, h, state.revealProgress, ch, rgb, state.seed);
          ch = res.ch;
          rgb = res.rgb;
        }
        const key = `${rgb[0]},${rgb[1]},${rgb[2]}`;
        if (key !== lastKey) {
          if (spanOpen) parts.push('</span>');
          parts.push(`<span style="color:rgb(${key})">`);
          lastKey = key;
          spanOpen = true;
        }
        parts.push(escapeHtml(ch));
      }
      if (spanOpen) parts.push('</span>');
      if (y < h - 1) parts.push('\n');
    }
    return parts.join('');
  }

  function renderToElement(targetEl, text, state) {
    const lines = text.split('\n');
    const h = lines.length;
    let maxW = 1;
    for (let i = 0; i < h; i++) {
      if (lines[i].length > maxW) maxW = lines[i].length;
    }
    const cx = (maxW << FIXED_SHIFT) >> 1;
    const cy = (h << FIXED_SHIFT) >> 1;
    const maxDist = distPts(0, 0, cx, cy);

    const cfg = {
      freqFixed: state.freqFixed,
      angleFixed: state.angleFixed,
      opacityFixed: state.opacityFixed,
      verticalOpacity: Boolean(state.verticalOpacity),
      maxDist,
      quant: state.quant,
      matte: state.matte,
      useCustomGrad: state.useCustomGrad,
      c1: state.c1,
      c2: state.c2,
      off: state.off
    };

    const doc = targetEl.ownerDocument;
    const frag = doc.createDocumentFragment();
    for (let y = 0; y < h; y++) {
      const line = lines[y];
      const yFixed = y << FIXED_SHIFT;
      let lastKey = '';
      let activeSpan = null;
      let chunk = '';

      for (let x = 0; x < line.length; x++) {
        let ch = line[x];
        let rgb = computeShader(x << FIXED_SHIFT, yFixed, state.mode, cx, cy, state.phase, cfg);
        if (state.revealEffect !== 'none') {
          const res = revealSample(state.revealEffect, x, y, maxW, h, state.revealProgress, ch, rgb, state.seed);
          ch = res.ch;
          rgb = res.rgb;
        }
        const key = `${rgb[0]},${rgb[1]},${rgb[2]}`;
        if (key !== lastKey) {
          if (activeSpan) {
            activeSpan.textContent = chunk;
            frag.appendChild(activeSpan);
          }
          activeSpan = doc.createElement('span');
          activeSpan.style.color = `rgb(${key})`;
          lastKey = key;
          chunk = ch;
        } else {
          chunk += ch;
        }
      }
      if (activeSpan) {
        activeSpan.textContent = chunk;
        frag.appendChild(activeSpan);
      }
      if (y < h - 1) frag.appendChild(doc.createTextNode('\n'));
    }
    targetEl.replaceChildren(frag);
  }

  global.TermprismWebEngine = {
    FIXED_ONE,
    SHADER_MODES,
    PRESETS,
    REVEAL_EFFECTS,
    renderHtmlFrame,
    renderToElement
  };
})(window);

