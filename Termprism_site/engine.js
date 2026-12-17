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

  const GLYPHS_CRYPT = '!@#$%^&*<>[]{}=+/~01';
  const GLYPHS_MATRIX = '01ABCDEF789XYZ';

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

  function computeShader(x, y, mode, cx, cy, phase, cfg) {
    let intensity = FIXED_ONE;
    let p = 0;

    switch (mode) {
      case 1:
        p = fastSinFixed((fixedMul(x, 9830) + phase) | 0) +
            fastSinFixed((fixedMul(y, 9830) + (phase >> 1)) | 0);
        break;
      case 2:
        p = phase;
        break;
      case 3:
        p = ((y >> 1) + phase) | 0;
        break;
      case 4:
        p = (fixedMul(y, 52428) + fixedMul(fastSinFixed(fixedMul(x, 19660)), 196608) + phase) | 0;
        break;
      case 5:
        p = (distPts(x, y, cx, cy) - phase) | 0;
        break;
      case 6: {
        const py = (fixedMul(y, 13107) + FIXED_PI_2) | 0;
        const w = fixedMul(fixedMul(fastSinFixed(fixedMul(x, 13107)), fastSinFixed(py)), 655360);
        p = (w + phase) | 0;
        break;
      }
      case 7: {
        const diff = Math.abs(x - cx);
        const ratio = cx === 0 ? 0 : Math.floor((diff * FIXED_ONE) / cx);
        intensity = Math.max(13107, FIXED_ONE - fixedMul(ratio, 52428));
        p = (phase + fixedMul(x, 6553)) | 0;
        break;
      }
      case 8: {
        const diff = Math.abs(y - cy);
        const ratio = cy === 0 ? 0 : Math.floor((diff * FIXED_ONE) / cy);
        intensity = Math.max(19660, FIXED_ONE - fixedMul(ratio, 45875));
        p = (phase + fixedMul(y, 13107)) | 0;
        break;
      }
      case 9:
        intensity = ((x >> FIXED_SHIFT) % 2 === 0) ? FIXED_ONE : 39321;
        p = (phase + fixedMul(x, 6553)) | 0;
        break;
      case 10: {
        p = (phase + fixedMul(x, 6553) + fixedMul(y, 6553)) | 0;
        const pulse = fixedMul(fastSinFixed(fixedMul(phase, 3)), 9830) + 55705;
        const ym = (((y >> FIXED_SHIFT) - (fixedMul(phase, 5) >> FIXED_SHIFT)) % 10 + 10) % 10;
        const scan = ym < 1 ? 45875 : FIXED_ONE;
        intensity = Math.max(9830, fixedMul(pulse, scan));
        break;
      }
      case 11: {
        const d = distPts(x, y, cx, cy);
        const diff = d - phase;
        p = diff | 0;
        const s = fastSinFixed(diff >> 1);
        intensity = fixedMul((s + FIXED_ONE) >> 1, 52428) + 13107;
        break;
      }
      case 12: {
        const d = Math.max(1, distPts(x, y, cx, cy));
        const inv = Math.floor((FIXED_ONE * 16384) / d);
        const angle = fixedMul(x - cx, 13107) + fixedMul(y - cy, 6553);
        p = (inv - phase + angle) | 0;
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
        const scanPos = phase & mask;
        const yWrap = y & mask;
        let ds = Math.abs(yWrap - scanPos);
        if (ds > (period >> 1)) ds = period - ds;
        intensity = ds < FIXED_ONE * 8 ? FIXED_ONE - fixedMul(ds, FIXED_ONE >> 4) : 32768;
        p = (phase + fixedMul(x, 6553)) | 0;
        break;
      }
      default:
        p = (phase + fixedMul(x, 13107) + fixedMul(y, 6553)) | 0;
        break;
    }

    if (cfg.angleFixed >= 0) {
      const rad = fixedMul(cfg.angleFixed, DEG_TO_RAD_FIXED);
      const gs = fastSinFixed(rad);
      const gc = fastSinFixed((rad + FIXED_PI_2) | 0);
      p = (p + fixedMul(gc, x) + fixedMul(gs, y)) | 0;
    }

    const basePhase = fixedMul(cfg.freqFixed, p);
    let r = 0, g = 0, b = 0;

    if (cfg.useCustomGrad) {
      const s = fastSinFixed(basePhase);
      const t = (s + FIXED_ONE) >> 1;
      const invT = FIXED_ONE - t;
      r = Number((BigInt(cfg.c1[0]) * BigInt(invT) + BigInt(cfg.c2[0]) * BigInt(t)) >> 16n);
      g = Number((BigInt(cfg.c1[1]) * BigInt(invT) + BigInt(cfg.c2[1]) * BigInt(t)) >> 16n);
      b = Number((BigInt(cfg.c1[2]) * BigInt(invT) + BigInt(cfg.c2[2]) * BigInt(t)) >> 16n);
    } else {
      r = ((fastSinFixed((basePhase + cfg.off[0]) | 0) * 127) >> 16) + 128;
      g = ((fastSinFixed((basePhase + cfg.off[1]) | 0) * 127) >> 16) + 128;
      b = ((fastSinFixed((basePhase + cfg.off[2]) | 0) * 127) >> 16) + 128;
    }

    if (mode !== 0 && intensity !== FIXED_ONE) {
      r = (r * intensity) >> 16;
      g = (g * intensity) >> 16;
      b = (b * intensity) >> 16;
    }

    if (cfg.opacityFixed > 0 && cfg.maxDist > 0) {
      const d = distPts(x, y, cx, cy);
      const decay = fixedMul(Math.floor((d * FIXED_ONE) / cfg.maxDist), cfg.opacityFixed);
      const factor = decay >= FIXED_ONE ? 0 : FIXED_ONE - decay;
      r = (r * factor) >> 16;
      g = (g * factor) >> 16;
      b = (b * factor) >> 16;
    }

    if (cfg.matte > 0) {
      const lum = (r * 77 + g * 150 + b * 29) >> 8;
      const mix = cfg.matte;
      r = Math.round(r + (lum - r) * mix);
      g = Math.round(g + (lum - g) * mix);
      b = Math.round(b + (lum - b) * mix);
    }

    r = clamp255(r);
    g = clamp255(g);
    b = clamp255(b);

    if (cfg.quant > 0) {
      r = quantizeChannel(r, cfg.quant);
      g = quantizeChannel(g, cfg.quant);
      b = quantizeChannel(b, cfg.quant);
    }

    return [r, g, b];
  }

  function revealSample(effect, x, y, w, h, progress, ch, rgb, seed) {
    if (effect === 'none' || progress >= 1) return { ch, rgb };
    if (ch === ' ' || ch === '\t' || ch === '\r') return { ch, rgb };

    const nx = w > 1 ? x / (w - 1) : 0.5;
    const ny = h > 1 ? y / (h - 1) : 0.5;
    const hash = cellHash(seed, x, y);
    const rnd = (hash & 0xffff) / 65535;
    let trigger = 0;

    switch (effect) {
      case 'waves':
        trigger = (nx * 0.7 + Math.sin(ny * Math.PI * 3) * 0.12 + 0.12) * 0.78;
        break;
      case 'beams':
        trigger = ((y % 2 === 0 ? nx : 1 - nx) * 0.75 + ny * 0.1);
        break;
      case 'rain':
        trigger = ((hash % 17) / 17) * 0.45 + (1 - ny) * 0.35;
        break;
      case 'decrypt':
        trigger = rnd * 0.72;
        if (progress < trigger) return { ch: ' ', rgb: [20, 28, 36] };
        if (progress < trigger + 0.22) {
          const g = GLYPHS_CRYPT[(hash + Math.floor(progress * 40)) % GLYPHS_CRYPT.length];
          return { ch: g, rgb: [140, 255, 220] };
        }
        return { ch, rgb };
      case 'matrix': {
        const colDelay = (cellHash(seed, x, 0) % 100) / 180;
        trigger = colDelay + ny * 0.45;
        if (progress < trigger) return { ch: ' ', rgb: [10, 30, 18] };
        if (progress < trigger + 0.12) {
          const g = GLYPHS_MATRIX[(hash + Math.floor(progress * 50)) % GLYPHS_MATRIX.length];
          return { ch: g, rgb: [180, 255, 200] };
        }
        return { ch, rgb };
      }
      case 'wipe':
        trigger = (nx + ny) * 0.42;
        break;
      case 'scattered':
        trigger = rnd * 0.85;
        break;
      case 'burn':
        trigger = (1 - ny) * 0.55 + rnd * 0.3;
        if (progress < trigger) return { ch: ' ', rgb: [0, 0, 0] };
        if (progress < trigger + 0.14) return { ch, rgb: [255, 130, 35] };
        return { ch, rgb };
      case 'expand':
        trigger = Math.abs(nx - 0.5) * 1.45;
        break;
      case 'middleout': {
        const dx = nx - 0.5;
        const dy = ny - 0.5;
        trigger = Math.hypot(dx, dy) * 1.15;
        break;
      }
      case 'sweep':
        trigger = (nx * 0.55 + ny * 0.35);
        break;
      case 'print':
        trigger = (y * w + x) / Math.max(1, w * h * 1.05);
        break;
      case 'rings': {
        const dist = Math.hypot(nx - 0.5, (ny - 0.5) * 1.6);
        trigger = dist * 0.95;
        if (progress < trigger) return { ch: ' ', rgb: [0, 0, 0] };
        if (progress < trigger + 0.09) return { ch: '·', rgb: [180, 245, 255] };
        return { ch, rgb };
      }
      case 'vhstape': {
        const jitter = ((cellHash(seed, 0, y) % 100) / 100) * 0.25;
        trigger = ny * 0.65 + jitter;
        if (progress < trigger) return { ch: ' ', rgb: [0, 0, 0] };
        if (progress < trigger + 0.12) return { ch, rgb: [255, 90, 175] };
        return { ch, rgb };
      }
      default:
        trigger = 0;
    }

    if (progress < trigger) return { ch: ' ', rgb: [0, 0, 0] };
    const fade = Math.min(1, (progress - trigger) / 0.14);
    if (fade < 1) {
      return {
        ch,
        rgb: [
          Math.round(rgb[0] * fade),
          Math.round(rgb[1] * fade),
          Math.round(rgb[2] * fade)
        ]
      };
    }
    return { ch, rgb };
  }

  function escapeHtml(ch) {
    if (ch === '&') return '&amp;';
    if (ch === '<') return '&lt;';
    if (ch === '>') return '&gt;';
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

  global.TermprismWebEngine = {
    FIXED_ONE,
    SHADER_MODES,
    PRESETS,
    REVEAL_EFFECTS,
    renderHtmlFrame
  };
})(window);
