(function () {
  'use strict';

  const gfontsLink = document.getElementById('gfonts-css');
  if (gfontsLink && gfontsLink.media !== 'all') {
    gfontsLink.media = 'all';
  }

  function initMobileNav() {
    const navToggle = document.querySelector('[data-nav-toggle]');
    const mobileNav = document.getElementById('mobile-nav');
    if (!navToggle || !mobileNav || mobileNav.dataset.bound === '1') return;
    mobileNav.dataset.bound = '1';
    const setOpen = (isOpen) => {
      mobileNav.setAttribute('data-open', isOpen ? 'true' : 'false');
      navToggle.setAttribute('aria-expanded', isOpen ? 'true' : 'false');
    };
    navToggle.addEventListener('click', (ev) => {
      ev.stopPropagation();
      setOpen(mobileNav.getAttribute('data-open') !== 'true');
    });
    mobileNav.querySelectorAll('a').forEach((link) => {
      link.addEventListener('click', () => setOpen(false));
    });
    document.addEventListener('keydown', (ev) => {
      if (ev.key === 'Escape' && mobileNav.getAttribute('data-open') === 'true') {
        setOpen(false);
      }
    });
  }

  function initCopyButtons() {
    document.querySelectorAll('[data-copy-target]').forEach((btn) => {
      if (btn.dataset.copyBound === '1') return;
      btn.dataset.copyBound = '1';
      btn.addEventListener('click', () => {
        const target = document.getElementById(btn.getAttribute('data-copy-target'));
        if (!target) return;
        const text = (target.textContent || '').trim();
        if (!text || !navigator.clipboard) return;
        navigator.clipboard.writeText(text).then(() => {
          const prev = btn.textContent;
          btn.textContent = 'Copiado';
          btn.classList.add('copied');
          window.setTimeout(() => {
            btn.textContent = prev;
            btn.classList.remove('copied');
          }, 1600);
        }).catch(() => {});
      });
    });
  }

  initMobileNav();
  initCopyButtons();

  const E = window.TermprismWebEngine;
  if (!E) return;

  const SAMPLES = {
    banner:
      '╔══════════════════════════════════════════════════════════════════════════╗\n' +
      '║████████╗███████╗██████╗░███╗░░░███╗██████╗░██████╗░██╗░██████╗███╗░░░███╗║\n' +
      '║╚══██╔══╝██╔════╝██╔══██╗████╗░████║██╔══██╗██╔══██╗██║██╔════╝████╗░████║║\n' +
      '║░░░██║░░░█████╗░░██████╔╝██╔████╔██║██████╔╝██████╔╝██║╚█████╗░██╔████╔██║║\n' +
      '║░░░██║░░░██╔══╝░░██╔══██╗██║╚██╔╝██║██╔═══╝░██╔══██╗██║░╚═══██╗██║╚██╔╝██║║\n' +
      '║░░░██║░░░███████╗██║░░██║██║░╚═╝░██║██║░░░░░██║░░██║██║██████╔╝██║░╚═╝░██║║\n' +
      '║░░░╚═╝░░░╚══════╝╚═╝░░╚═╝╚═╝░░░░░╚═╝╚═╝░░░░░╚═╝░░╚═╝╚═╝╚═════╝░╚═╝░░░░░╚═╝║\n' +
      '╚══════════════════════════════════════════════════════════════════════════╝',
    logs:
      '[13:42:01] tprism     worker-pool=8 threads=active writev=atomic\n' +
      '[13:42:02] shader     mode=plasma q16.16=enabled fpu=0\n' +
      '[13:42:03] reveal     effect=waves loop=always-reveal status=ok\n' +
      '[13:42:04] target     android-arm64 bionic=verified linker=/system/bin/linker64',
    shield:
      '   ▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄\n' +
      '  █  TERMPRISM // Q16.16 ENGINE  █\n' +
      '  █  16 SHADERS · 31 PRESETS     █\n' +
      '  █  14 REVEALS · C99 ZERO-FPU   █\n' +
      '   ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀'
  };

  const CHAPTERS = {
    origem: {
      meta: 'Capítulo 01 · Origem no Termux (Android)',
      title: '25 segundos olhando para um banner de cinco linhas',
      body:
        'O projeto nasceu no Android dentro do Termux para resolver uma frustração real ao abrir o terminal. Ferramentas tradicionais baseadas em lolcat processavam o texto linha por linha — cada quebra multiplicava a latência de renderização e tornava banners simples lentos demais para uso diário.',
      beforeTitle: 'Colorizadores linha a linha',
      beforeBody: 'Emitiam uma sequência ANSI por caractere, sem visão espacial do quadro e presos a ponto flutuante.',
      afterTitle: 'Quadro único em buffer',
      afterBody: 'O motor passou a tratar o texto inteiro como uma grade 2D calculada de uma só vez antes do writev.'
    },
    q16: {
      meta: 'Capítulo 02 · Determinismo em Ponto Fixo Q16.16',
      title: 'Matemática idêntica de x86 até ARM32 e WebAssembly',
      body:
        'Em vez de depender de float ou double, toda a trigonometria, rotação angular, plasma e opacidade do motor foi escrita com inteiros de 32 e 64 bits no formato Q16.16, apoiada por uma tabela pré-calculada de seno com 4096 posições.',
      beforeTitle: 'Dependência de FPU',
      beforeBody: 'Resultados variavam conforme flags de compilação e ambiente de execução.',
      afterTitle: 'Aritmética exata Q16.16',
      afterBody: 'Zero ponto flutuante em src/, determinismo binário e execução enxuta em hardware modesto.'
    },
    neonx: {
      meta: 'Capítulo 03 · Era NeonX',
      title: 'Da prova de conceito ao motor multithread completo',
      body:
        'Como NeonX, o projeto cresceu rapidamente: ganhou RenderPool com fatias paralelas para até 64 threads, cache por linha para suprimir escapes repetidos, 16 modos de shader, 31 presets, modo stream (-L) para logs em tempo real, testes ASan/UBSan e 14 efeitos de revelação de caracteres.',
      beforeTitle: 'Pipeline simples',
      beforeBody: 'Apenas colorização estática com opções limitadas e leitura básica.',
      afterTitle: 'Arquitetura desacoplada',
      afterBody: 'Driver abstrato RenderDriver unificando CLI nativo, testes unitários e ponte Emscripten WASM.'
    },
    renascimento: {
      meta: 'Capítulo 04 · O Renascimento como Termprism & tprism',
      title: 'Identidade única, biblioteca reentrante e binário enxuto',
      body:
        'Para romper a colisão de nomes no ecossistema e consolidar a maturidade da engine C, o projeto renasce como Termprism. O cabeçalho mestre termprism.h introduz TermprismContext para renderização paralela sem estado global, pacotes de distribuição organizados e o comando direto tprism no terminal.',
      beforeTitle: 'NeonX monolítico',
      beforeBody: 'Nome genérico e estado compartilhado estático limitando múltiplos contextos.',
      afterTitle: 'Termprism + tprism',
      afterBody: 'Marca própria, TermprismContext thread-safe, builds Android Bionic verificados e comando ágil.'
    }
  };

  const CODE_SNIPPETS = {
    cli:
`# Efeito de revelação em loop contínuo com preset aleatório
cat banner.txt | tprism -e waves --preset cyberpunk

# Loop de revelação (-wr) alternando efeitos aleatórios (-R)
cat banner.txt | tprism -wr -R -s 2.5

# Logs em tempo real (-L) com gradiente customizado
tail -f /var/log/syslog | tprism -L --c1 "#00e5b0" --c2 "#38bdf8"

# Renderização direta de arquivo em frame único (-S)
tprism banner.txt --preset matrix -S`,
    clib:
`#include "termprism.h"

static void put_cb(RenderDriver *self, wchar_t c) { (void)self; putwchar(c); }
static void color_cb(RenderDriver *self, int r, int g, int b) {
    (void)self; wprintf(L"\\033[38;2;%d;%d;%dm", r, g, b);
}
static void reset_cb(RenderDriver *self) { (void)self; wprintf(L"\\033[0m"); }

int main(void) {
    termprism_init_lut();
    TermprismContext ctx;
    termprism_context_init(&ctx);

    struct termprism_options opts = {0};
    shaders_ctx_set_preset("nebula", &opts, &ctx);

    RenderDriver drv = { color_cb, reset_cb, put_cb, NULL, COLOR_TRUE };
    const wchar_t txt[] = L"Termprism Engine";
    termprism_ctx_render_line(&ctx, txt, 16, 0, 0, opts.anim_mode, 8 << 16, 0, 16 << 16, &drv);
    return 0;
}`,
    wasm:
`// Ponte JavaScript para termprism.js + termprism.wasm (gerados por make wasm)
window.Module = {
  locateFile: (file) => 'wasm/' + file,
  onRuntimeInitialized: () => {
    Module._termprism_wasm_init();
    Module.ccall('termprism_wasm_set_preset', 'number', ['string', 'number', 'number'], ['aurora', 0, 0]);

    // Saída HTML pronta (16 shaders + 14 efeitos RevealEngine em C)
    const frameHtml = Module.ccall(
      'termprism_wasm_render_html',
      'string',
      ['string', 'number', 'number', 'number', 'number', 'string', 'number', 'number'],
      [texto, 5, 0, 0, phaseFixed, 'waves', 32768, 2026]
    );

    // Ou saída ANSI 24-bit bruta:
    const frameAnsi = Module.ccall(
      'termprism_apply_colors',
      'string',
      ['string', 'number', 'number', 'number', 'number'],
      [texto, 5, largura, altura, phaseFixed]
    );
  }
};`
  };

  const INSTALL_SNIPPETS = {
    linux:
`case "$(uname -m)" in
  x86_64|amd64) arch=x64 ;;
  i*86|x86)     arch=x86 ;;
  aarch64|arm64) arch=arm64 ;;
  arm*)         arch=arm32 ;;
  *) echo "Arquitetura não suportada: $(uname -m)" >&2 && exit 1 ;;
esac
curl -LO "https://github.com/inrryoff/Termprism/releases/latest/download/termprism_linux-\${arch}.zip"
unzip -o "termprism_linux-\${arch}.zip"
sudo mv tprism /usr/local/bin/
sudo chmod +x /usr/local/bin/tprism
rm -f "termprism_linux-\${arch}.zip"`,
    android:
`case "$(uname -m)" in
  aarch64|arm64) arch=arm64 ;;
  arm*)          arch=arm32 ;;
  *) echo "Arquitetura não suportada: $(uname -m)" >&2 && exit 1 ;;
esac
curl -LO "https://github.com/inrryoff/Termprism/releases/latest/download/termprism_android-\${arch}.zip"
unzip -o "termprism_android-\${arch}.zip"
mv tprism "$PREFIX/bin/"
chmod +x "$PREFIX/bin/tprism"
rm -f "termprism_android-\${arch}.zip"`,
    macos:
`case "$(uname -m)" in
  arm64|aarch64) arch=arm64 ;;
  x86_64)        arch=x64 ;;
  *) echo "Arquitetura não suportada: $(uname -m)" >&2 && exit 1 ;;
esac
curl -LO "https://github.com/inrryoff/Termprism/releases/latest/download/termprism_macos-\${arch}.zip"
unzip -o "termprism_macos-\${arch}.zip"
sudo mv tprism /usr/local/bin/
sudo chmod +x /usr/local/bin/tprism
sudo xattr -d com.apple.quarantine /usr/local/bin/tprism
rm -f "termprism_macos-\${arch}.zip"`,
    win_ps:
`$arch = if ([Environment]::Is64BitOperatingSystem) { "x64" } else { "x86" }
curl.exe -LO "https://github.com/inrryoff/Termprism/releases/latest/download/termprism_windows-$arch.zip"
Expand-Archive "termprism_windows-$arch.zip" -DestinationPath . -Force
Move-Item -Path ".\\tprism.exe" -Destination "C:\\Windows\\System32\\" -Force
Remove-Item "termprism_windows-$arch.zip" -Force`,
    source:
`git clone https://github.com/inrryoff/Termprism.git
cd Termprism
make clean test WERROR=1
sudo make install`
  };

  function hexToRgb(hex) {
    const clean = hex.replace('#', '');
    return [
      parseInt(clean.slice(0, 2), 16) || 0,
      parseInt(clean.slice(2, 4), 16) || 0,
      parseInt(clean.slice(4, 6), 16) || 0
    ];
  }

  function rgbToHex(rgb) {
    return (
      '#' +
      rgb
        .map((c) => c.toString(16).padStart(2, '0'))
        .join('')
    );
  }

  function copyWithFeedback(btn, text) {
    if (!navigator.clipboard) return;
    navigator.clipboard.writeText(text).then(() => {
      const prev = btn.textContent;
      btn.textContent = 'Copiado';
      btn.classList.add('copied');
      window.setTimeout(() => {
        btn.textContent = prev;
        btn.classList.remove('copied');
      }, 1600);
    }).catch(() => {});
  }


  function initStoryTabs() {
    const storyButtons = document.querySelectorAll('[data-chapter]');
    if (storyButtons.length === 0 || !document.getElementById('story-title')) return;
    const renderChapter = (key) => {
      const ch = CHAPTERS[key];
      if (!ch) return;
      document.getElementById('story-meta').textContent = ch.meta;
      document.getElementById('story-title').textContent = ch.title;
      document.getElementById('story-body').textContent = ch.body;
      document.getElementById('story-before-title').textContent = ch.beforeTitle;
      document.getElementById('story-before-body').textContent = ch.beforeBody;
      document.getElementById('story-after-title').textContent = ch.afterTitle;
      document.getElementById('story-after-body').textContent = ch.afterBody;
      storyButtons.forEach((b) => {
        const on = b.getAttribute('data-chapter') === key;
        b.classList.toggle('active', on);
        b.setAttribute('aria-selected', on ? 'true' : 'false');
      });
    };
    storyButtons.forEach((btn) => {
      btn.addEventListener('click', () => renderChapter(btn.getAttribute('data-chapter')));
    });
    renderChapter('renascimento');
  }

  function initPreTabs(selector, attr, preId, snippets, defaultKey) {
    const buttons = document.querySelectorAll(selector);
    const pre = document.getElementById(preId);
    if (buttons.length === 0 || !pre) return;
    const renderTab = (key) => {
      if (!snippets[key]) return;
      pre.textContent = snippets[key];
      buttons.forEach((b) => {
        const on = b.getAttribute(attr) === key;
        b.classList.toggle('active', on);
        b.setAttribute('aria-selected', on ? 'true' : 'false');
      });
    };
    buttons.forEach((btn) => btn.addEventListener('click', () => renderTab(btn.getAttribute(attr))));
    renderTab(defaultKey);
  }

  function initSimulator() {
    const elOut = document.getElementById('term-output');
    const elInput = document.getElementById('term-input');
    if (!elOut || !elInput) return;

  const MAX_SIM_INPUT_CHARS = 8192;
  const sim = {
    running: true,
    preset: 'cyberpunk',
    mode: 0,
    speed: 2.0,
    freq: 0.5,
    angle: 45,
    opacity: 0,
    quant: 0,
    matte: 0,
    useCustomGrad: false,
    c1: [0, 229, 176],
    c2: [56, 189, 248],
    off: [0, 137233, 274466],
    revealEffect: 'waves',
    alwaysReveal: false,
    revealProgress: 0,
    phase: 0,
    seed: 2026
  };

  const elMode = document.getElementById('sim-mode');
  const elPreset = document.getElementById('sim-preset');
  const elReveal = document.getElementById('sim-reveal');
  const elAlwaysReveal = document.getElementById('sim-wr');
  const elSpeed = document.getElementById('sim-speed');
  const elFreq = document.getElementById('sim-freq');
  const elAngle = document.getElementById('sim-angle');
  const elAngleToggle = document.getElementById('sim-angle-on');
  const elQuant = document.getElementById('sim-quant');
  const elMatte = document.getElementById('sim-matte');
  const elUseGrad = document.getElementById('sim-use-grad');
  const elColor1 = document.getElementById('sim-c1');
  const elColor2 = document.getElementById('sim-c2');
  const elHex1 = document.getElementById('sim-c1-hex');
  const elHex2 = document.getElementById('sim-c2-hex');
  const elGradPreview = document.getElementById('sim-grad-preview');
  const btnSwapHex = document.getElementById('sim-swap-hex');
  const btnRandomHex = document.getElementById('sim-random-hex');
  const elHexSwatches = document.getElementById('sim-hex-swatches');

  const HEX_PALETTES = [
    ['Emerald → Sky', '#00e5b0', '#38bdf8'],
    ['Cyberpunk', '#ff007f', '#00f0ff'],
    ['Synthwave', '#f72585', '#7209b7'],
    ['Solar Flare', '#ff6b00', '#ffd60a'],
    ['Aurora', '#00ff87', '#60efff'],
    ['Crimson Night', '#ff1e56', '#ffac41'],
    ['Ultraviolet', '#9d4edd', '#4cc9f0'],
    ['Toxic Lime', '#b5ff00', '#00c853'],
    ['Oceanic', '#0077b6', '#00f5d4'],
    ['Rose Gold', '#ff758f', '#ffd166'],
    ['Ice Pulse', '#caf0f8', '#4361ee'],
    ['Vapor Pastel', '#ff99c8', '#a9def9']
  ];

  function normalizeHex(raw) {
    if (typeof raw !== 'string') return '';
    const cleaned = raw.trim().replace(/^#/, '');
    if (/^[0-9a-fA-F]{3}$/.test(cleaned)) {
      return '#' + cleaned.split('').map((ch) => ch + ch).join('').toLowerCase();
    }
    if (/^[0-9a-fA-F]{6}$/.test(cleaned)) {
      return '#' + cleaned.toLowerCase();
    }
    return '';
  }

  function hslToHex(h, s, l) {
    const c = (1 - Math.abs(2 * l - 1)) * s;
    const x = c * (1 - Math.abs(((h / 60) % 2) - 1));
    const m = l - c / 2;
    let r = 0, g = 0, b = 0;
    if (h < 60) { r = c; g = x; }
    else if (h < 120) { r = x; g = c; }
    else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; }
    else if (h < 300) { r = x; b = c; }
    else { r = c; b = x; }
    return rgbToHex([
      Math.round((r + m) * 255),
      Math.round((g + m) * 255),
      Math.round((b + m) * 255)
    ]);
  }

  function syncHexUi() {
    const c1 = normalizeHex(elColor1.value) || '#00e5b0';
    const c2 = normalizeHex(elColor2.value) || '#38bdf8';
    if (elHex1 && document.activeElement !== elHex1) elHex1.value = c1;
    if (elHex2 && document.activeElement !== elHex2) elHex2.value = c2;
    if (elGradPreview) {
      elGradPreview.style.background = `linear-gradient(90deg, ${c1}, ${c2})`;
      elGradPreview.style.opacity = elUseGrad.checked ? '1' : '0.45';
    }
    if (elHexSwatches) {
      Array.from(elHexSwatches.children).forEach((btn) => {
        const match = elUseGrad.checked && btn.dataset.c1 === c1 && btn.dataset.c2 === c2;
        btn.classList.toggle('is-active', match);
        btn.setAttribute('aria-pressed', match ? 'true' : 'false');
      });
    }
  }

  function applyHexPair(hex1, hex2) {
    const c1 = normalizeHex(hex1);
    const c2 = normalizeHex(hex2);
    if (!c1 || !c2) return;
    elColor1.value = c1;
    elColor2.value = c2;
    if (elHex1) elHex1.value = c1;
    if (elHex2) elHex2.value = c2;
    elUseGrad.checked = true;
    readControlsToCustom();
    syncHexUi();
  }

  if (elHexSwatches) {
    HEX_PALETTES.forEach(([label, c1, c2]) => {
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'hex-swatch';
      btn.dataset.c1 = c1;
      btn.dataset.c2 = c2;
      btn.title = `${label} (${c1} → ${c2})`;
      btn.setAttribute('aria-label', `Aplicar paleta ${label}`);
      btn.setAttribute('aria-pressed', 'false');
      btn.style.background = `linear-gradient(135deg, ${c1}, ${c2})`;
      btn.addEventListener('click', () => applyHexPair(c1, c2));
      elHexSwatches.appendChild(btn);
    });
  }
  const elCmdOut = document.getElementById('sim-cli-cmd');
  const elRuntimeStatus = document.getElementById('sim-runtime-status');
  const btnToggleWasm = document.getElementById('sim-toggle-wasm');
  const btnPause = document.getElementById('sim-toggle-play');
  const btnReplayReveal = document.getElementById('sim-replay-reveal');

  let wasmAvailable = false;
  let useWasm = true;
  let wasmRenderHtml = null;

  elInput.value = SAMPLES.banner;

  E.SHADER_MODES.forEach((m) => {
    const opt = document.createElement('option');
    opt.value = String(m.id);
    opt.textContent = m.name;
    elMode.appendChild(opt);
  });

  Object.keys(E.PRESETS).forEach((name) => {
    const opt = document.createElement('option');
    opt.value = name;
    opt.textContent = name;
    elPreset.appendChild(opt);
  });

  E.REVEAL_EFFECTS.forEach((name) => {
    const opt = document.createElement('option');
    opt.value = name;
    opt.textContent = name === 'none' ? 'Sem revelação' : name;
    elReveal.appendChild(opt);
  });

  function updateCliPreview() {
    const flags = [];
    if (sim.preset !== 'custom') {
      flags.push(`--preset ${sim.preset}`);
    } else {
      flags.push(`-m ${sim.mode}`);
    }
    flags.push(`-s ${sim.speed.toFixed(1)}`);
    flags.push(`-f ${sim.freq.toFixed(1)}`);
    if (elAngleToggle.checked) flags.push(`-A ${sim.angle}`);
    if (sim.quant > 0) flags.push(`-q ${sim.quant}`);
    if (sim.matte > 0) flags.push(`--fo ${sim.matte.toFixed(2)}`);
    if (sim.useCustomGrad && sim.preset === 'custom') {
      flags.push(`--c1 "${rgbToHex(sim.c1)}" --c2 "${rgbToHex(sim.c2)}"`);
    }
    if (sim.revealEffect !== 'none') flags.push(`-e ${sim.revealEffect}`);
    if (sim.alwaysReveal) flags.push('-wr');
    elCmdOut.textContent = `cat banner.txt | tprism ${flags.join(' ')}`;
  }

  function applyPreset(name) {
    const p = E.PRESETS[name];
    if (!p) return;
    sim.preset = name;
    sim.mode = p.mode;
    sim.speed = Number(((p.speed / E.FIXED_ONE) * 10).toFixed(2));
    sim.freq = Number(((p.freq / E.FIXED_ONE) * 10).toFixed(2));
    if (p.angle >= 0) {
      elAngleToggle.checked = true;
      sim.angle = Math.round(p.angle / E.FIXED_ONE);
    } else {
      elAngleToggle.checked = false;
      sim.angle = 0;
    }
    if (p.grad) {
      sim.useCustomGrad = true;
      sim.c1 = p.grad[0].slice();
      sim.c2 = p.grad[1].slice();
      elUseGrad.checked = true;
      elColor1.value = rgbToHex(sim.c1);
      elColor2.value = rgbToHex(sim.c2);
      if (elHex1) elHex1.value = elColor1.value;
      if (elHex2) elHex2.value = elColor2.value;
    } else {
      sim.useCustomGrad = false;
      sim.off = p.off ? p.off.slice() : [0, 137233, 274466];
      elUseGrad.checked = false;
    }

    elPreset.value = name;
    elMode.value = String(sim.mode);
    elSpeed.value = String(Math.min(10, Math.max(0.2, sim.speed)));
    elFreq.value = String(Math.min(10, Math.max(0.2, sim.freq)));
    elAngle.value = String(sim.angle);
    syncLabels();
    syncHexUi();
    updateCliPreview();
  }

  function syncLabels() {
    document.getElementById('val-speed').textContent = sim.speed.toFixed(1);
    document.getElementById('val-freq').textContent = sim.freq.toFixed(1);
    document.getElementById('val-angle').textContent = elAngleToggle.checked ? `${sim.angle}°` : 'desl.';
    document.getElementById('val-quant').textContent = sim.quant === 0 ? '24-bit' : `q=${sim.quant}`;
    document.getElementById('val-matte').textContent = sim.matte.toFixed(2);
  }

  function readControlsToCustom() {
    sim.preset = 'custom';
    sim.mode = parseInt(elMode.value, 10) || 0;
    sim.speed = parseFloat(elSpeed.value) || 2.0;
    sim.freq = parseFloat(elFreq.value) || 3.0;
    sim.angle = parseInt(elAngle.value, 10) || 0;
    sim.quant = parseInt(elQuant.value, 10) || 0;
    sim.matte = parseFloat(elMatte.value) || 0;
    sim.useCustomGrad = elUseGrad.checked;
    sim.c1 = hexToRgb(elColor1.value);
    sim.c2 = hexToRgb(elColor2.value);
    syncLabels();
    syncHexUi();
    updateCliPreview();
  }

  elPreset.addEventListener('change', () => applyPreset(elPreset.value));
  elMode.addEventListener('change', readControlsToCustom);
  elSpeed.addEventListener('input', () => {
    sim.speed = parseFloat(elSpeed.value) || 2.0;
    syncLabels();
    updateCliPreview();
  });
  elFreq.addEventListener('input', () => {
    sim.freq = parseFloat(elFreq.value) || 3.0;
    syncLabels();
    updateCliPreview();
  });
  elAngle.addEventListener('input', () => {
    elAngleToggle.checked = true;
    sim.angle = parseInt(elAngle.value, 10) || 0;
    syncLabels();
    updateCliPreview();
  });
  elAngleToggle.addEventListener('change', () => {
    syncLabels();
    updateCliPreview();
  });
  elQuant.addEventListener('input', () => {
    sim.quant = parseInt(elQuant.value, 10) || 0;
    syncLabels();
    updateCliPreview();
  });
  elMatte.addEventListener('input', () => {
    sim.matte = parseFloat(elMatte.value) || 0;
    syncLabels();
    updateCliPreview();
  });
  elUseGrad.addEventListener('change', readControlsToCustom);
  elColor1.addEventListener('input', () => {
    elUseGrad.checked = true;
    if (elHex1) elHex1.value = elColor1.value;
    readControlsToCustom();
  });
  elColor2.addEventListener('input', () => {
    elUseGrad.checked = true;
    if (elHex2) elHex2.value = elColor2.value;
    readControlsToCustom();
  });
  if (elHex1) {
    elHex1.addEventListener('input', () => {
      const norm = normalizeHex(elHex1.value);
      if (norm) {
        elColor1.value = norm;
        elUseGrad.checked = true;
        readControlsToCustom();
      }
    });
    elHex1.addEventListener('blur', () => { elHex1.value = normalizeHex(elColor1.value) || '#00e5b0'; });
  }
  if (elHex2) {
    elHex2.addEventListener('input', () => {
      const norm = normalizeHex(elHex2.value);
      if (norm) {
        elColor2.value = norm;
        elUseGrad.checked = true;
        readControlsToCustom();
      }
    });
    elHex2.addEventListener('blur', () => { elHex2.value = normalizeHex(elColor2.value) || '#38bdf8'; });
  }
  if (btnSwapHex) {
    btnSwapHex.addEventListener('click', () => applyHexPair(elColor2.value, elColor1.value));
  }
  if (btnRandomHex) {
    btnRandomHex.addEventListener('click', () => {
      const baseHue = Math.floor(Math.random() * 360);
      const offset = 55 + Math.floor(Math.random() * 145);
      const c1 = hslToHex(baseHue, 0.92, 0.62);
      const c2 = hslToHex((baseHue + offset) % 360, 0.92, 0.60);
      applyHexPair(c1, c2);
    });
  }

  elReveal.addEventListener('change', () => {
    sim.revealEffect = elReveal.value;
    sim.revealProgress = 0;
    updateCliPreview();
  });

  elAlwaysReveal.addEventListener('change', () => {
    sim.alwaysReveal = elAlwaysReveal.checked;
    if (sim.alwaysReveal && sim.revealEffect === 'none') {
      sim.revealEffect = 'waves';
      elReveal.value = 'waves';
    }
    sim.revealProgress = 0;
    updateCliPreview();
  });

  btnReplayReveal.addEventListener('click', () => {
    if (sim.revealEffect === 'none') {
      sim.revealEffect = 'waves';
      elReveal.value = 'waves';
    }
    sim.revealProgress = 0;
    sim.seed = (sim.seed + 137) >>> 0;
    updateCliPreview();
    if (!sim.running) renderNow();
  });

  btnPause.addEventListener('click', () => {
    sim.running = !sim.running;
    btnPause.textContent = sim.running ? 'Pausar' : 'Continuar';
    btnPause.classList.toggle('active', !sim.running);
  });

  document.querySelectorAll('[data-sample]').forEach((btn) => {
    btn.addEventListener('click', () => {
      const k = btn.getAttribute('data-sample');
      if (SAMPLES[k]) {
        elInput.value = SAMPLES[k];
        fitTerminal();
        sim.revealProgress = 0;
        if (!sim.running) renderNow();
      }
    });
  });

  // Ajusta a fonte do terminal para o banner caber na largura disponível
  const termWrap = elOut.parentElement;
  const TERM_FS_MAX = 13;
  const TERM_FS_MIN = 5;
  const MONO_ADVANCE = 0.6; // largura do caractere do JetBrains Mono em em

  function fitTerminal() {
    const lines = (elInput.value || 'Termprism').split('\n');
    let cols = 1;
    for (let i = 0; i < lines.length; i++) {
      if (lines[i].length > cols) cols = lines[i].length;
    }
    const cs = getComputedStyle(termWrap);
    const avail = termWrap.clientWidth - parseFloat(cs.paddingLeft) - parseFloat(cs.paddingRight);
    if (avail <= 0) return;
    const fit = Math.floor((avail / (cols * MONO_ADVANCE)) * 10) / 10;
    const size = Math.max(TERM_FS_MIN, Math.min(TERM_FS_MAX, fit));
    elOut.style.setProperty('--term-fs', size + 'px');
  }

  elInput.addEventListener('input', () => {
    if (elInput.value.length > MAX_SIM_INPUT_CHARS) {
      elInput.value = elInput.value.slice(0, MAX_SIM_INPUT_CHARS);
    }
    fitTerminal();
  });
  if (window.ResizeObserver) {
    new ResizeObserver(fitTerminal).observe(termWrap);
  } else {
    window.addEventListener('resize', fitTerminal);
  }

  function updateRuntimeLabel() {
    if (!elRuntimeStatus) return;
    if (wasmAvailable && useWasm) {
      elRuntimeStatus.textContent = 'Motor: WebAssembly Nativo (emcc C99 Q16.16)';
      elRuntimeStatus.classList.add('is-wasm');
    } else if (wasmAvailable) {
      elRuntimeStatus.textContent = 'Motor: Fallback JS Q16.16 (WASM pausado manualmente)';
      elRuntimeStatus.classList.remove('is-wasm');
    } else {
      elRuntimeStatus.textContent = 'Motor: Fallback JS Q16.16 (execute make wasm para ativar emcc)';
      elRuntimeStatus.classList.remove('is-wasm');
    }
    if (btnToggleWasm) {
      btnToggleWasm.hidden = !wasmAvailable;
      btnToggleWasm.textContent = useWasm ? 'WASM: Ativo' : 'WASM: Desligado';
      btnToggleWasm.classList.toggle('active', wasmAvailable && useWasm);
    }
  }

  if (btnToggleWasm) {
    btnToggleWasm.addEventListener('click', () => {
      if (!wasmAvailable) return;
      useWasm = !useWasm;
      updateRuntimeLabel();
      renderNow();
    });
  }

  function renderViaWasm(text, state) {
    const M = window.Module;
    if (!wasmAvailable || !useWasm || !M || !wasmRenderHtml) return null;
    try {
      M._termprism_wasm_set_frequency(state.freqFixed | 0);
      M._termprism_wasm_set_gradient_angle(state.angleFixed | 0);
      M._termprism_wasm_set_quantization_level(state.quant | 0);
      if (state.matte > 0) {
        M._termprism_wasm_set_matte_mode(1);
        M._termprism_wasm_set_matte_intensity(Math.round(state.matte * E.FIXED_ONE) | 0);
      } else {
        M._termprism_wasm_set_matte_mode(0);
      }
      if (state.useCustomGrad) {
        M._termprism_wasm_set_custom_gradient(
          state.c1[0] | 0, state.c1[1] | 0, state.c1[2] | 0,
          state.c2[0] | 0, state.c2[1] | 0, state.c2[2] | 0
        );
      } else {
        M._termprism_wasm_set_palette_offsets(state.off[0] | 0, state.off[1] | 0, state.off[2] | 0);
      }
      const progClamped = Math.max(0, Math.min(1, state.revealProgress));
      const revQ16 = Math.round(progClamped * E.FIXED_ONE) | 0;
      return wasmRenderHtml(
        text,
        state.mode | 0,
        0,
        0,
        state.phase | 0,
        state.revealEffect || 'none',
        revQ16,
        state.seed >>> 0
      );
    } catch (_err) {
      return null;
    }
  }

  function initWasmBridge() {
    fetch('wasm/termprism.js', { method: 'HEAD', cache: 'no-store' })
      .then((res) => {
        const ct = (res.headers.get('content-type') || '').toLowerCase();
        if (!res.ok || ct.includes('text/html')) {
          throw new Error('WASM artifact not built');
        }
        return new Promise((resolve, reject) => {
          window.Module = {
            locateFile: function (path) {
              return 'wasm/' + path;
            },
            onRuntimeInitialized: function () {
              resolve(window.Module);
            },
            onAbort: function () {
              reject(new Error('WASM runtime aborted'));
            }
          };
          const script = document.createElement('script');
          script.src = 'wasm/termprism.js';
          script.async = true;
          script.onerror = function () {
            reject(new Error('Failed to load wasm/termprism.js'));
          };
          document.body.appendChild(script);
        });
      })
      .then((M) => {
        if (!M || typeof M._termprism_wasm_init !== 'function') return;
        M._termprism_wasm_init();
        if (typeof M.cwrap === 'function') {
          wasmRenderHtml = M.cwrap('termprism_wasm_render_html', 'string', [
            'string', 'number', 'number', 'number', 'number', 'string', 'number', 'number'
          ]);
        } else {
          wasmRenderHtml = function (txt, mode, w, h, ph, rev, prog, seed) {
            return M.ccall('termprism_wasm_render_html', 'string',
              ['string', 'number', 'number', 'number', 'number', 'string', 'number', 'number'],
              [txt, mode, w, h, ph, rev, prog, seed]
            );
          };
        }
        wasmAvailable = true;
        updateRuntimeLabel();
        renderNow();
      })
      .catch(() => {
        wasmAvailable = false;
        updateRuntimeLabel();
      });
  }

  function unescapeEntities(s) {
    return s
      .replace(/&lt;/g, '<')
      .replace(/&gt;/g, '>')
      .replace(/&quot;/g, '"')
      .replace(/&#39;/g, "'")
      .replace(/&amp;/g, '&');
  }

  function renderWasmSafeToElement(targetEl, htmlStr) {
    const frag = document.createDocumentFragment();
    const spanRe = /<span style="color:rgb\((\d{1,3}),(\d{1,3}),(\d{1,3})\)">([^<]*)<\/span>|([^<]+)/g;
    let match;
    let matchedLen = 0;
    while ((match = spanRe.exec(htmlStr)) !== null) {
      matchedLen += match[0].length;
      if (match[5] !== undefined) {
        frag.appendChild(document.createTextNode(unescapeEntities(match[5])));
      } else {
        const r = Math.min(255, Math.max(0, Number(match[1])));
        const g = Math.min(255, Math.max(0, Number(match[2])));
        const b = Math.min(255, Math.max(0, Number(match[3])));
        const span = document.createElement('span');
        span.style.color = `rgb(${r},${g},${b})`;
        span.textContent = unescapeEntities(match[4]);
        frag.appendChild(span);
      }
    }
    if (matchedLen !== htmlStr.length) {
      targetEl.textContent = htmlStr;
      return;
    }
    targetEl.replaceChildren(frag);
  }

  function renderNow() {
    const raw = elInput.value || 'Termprism';
    const text = raw.length > MAX_SIM_INPUT_CHARS ? raw.slice(0, MAX_SIM_INPUT_CHARS) : raw;
    const state = {
      mode: sim.mode,
      phase: sim.phase | 0,
      freqFixed: Math.round((sim.freq / 10) * E.FIXED_ONE),
      angleFixed: elAngleToggle.checked ? (sim.angle << 16) : -E.FIXED_ONE,
      opacityFixed: 0,
      quant: sim.quant,
      matte: sim.matte,
      useCustomGrad: sim.useCustomGrad,
      c1: sim.c1,
      c2: sim.c2,
      off: sim.off,
      revealEffect: sim.revealEffect,
      revealProgress: sim.revealProgress,
      seed: sim.seed
    };
    const wasmHtml = renderViaWasm(text, state);
    if (wasmHtml !== null) {
      renderWasmSafeToElement(elOut, wasmHtml);
    } else {
      E.renderToElement(elOut, text, state);
    }
  }

  let lastTs = performance.now();
  const prefersReduced = window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  if (prefersReduced) {
    sim.running = false;
    sim.revealProgress = 1;
    btnPause.textContent = 'Continuar';
  }

  applyPreset('cyberpunk');
  elReveal.value = 'waves';
  try {
    const qp = new URLSearchParams(window.location.search || '');
    const qPreset = qp.get('preset');
    const qMode = qp.get('mode');
    const qReveal = qp.get('reveal');
    const qWr = qp.get('wr');
    const qSpeed = parseFloat(qp.get('speed') || '');
    const qFreq = parseFloat(qp.get('freq') || '');
    if (qPreset && E.PRESETS && Object.prototype.hasOwnProperty.call(E.PRESETS, qPreset)) {
      applyPreset(qPreset);
    }
    if (qMode !== null && /^([0-9]|1[0-5])$/.test(qMode)) {
      elMode.value = qMode;
      readControlsToCustom();
    }
    if (qReveal && Array.from(elReveal.options).some((opt) => opt.value === qReveal)) {
      sim.revealEffect = qReveal;
      elReveal.value = qReveal;
      sim.revealProgress = qReveal === 'none' ? 1 : 0;
    }
    if (qWr === '1' || qWr === 'true') {
      sim.alwaysReveal = true;
      elAlwaysReveal.checked = true;
    }
    if (Number.isFinite(qSpeed) && qSpeed >= 0.2 && qSpeed <= 10) {
      sim.speed = qSpeed;
      elSpeed.value = String(qSpeed);
      syncLabels();
    }
    if (Number.isFinite(qFreq) && qFreq >= 0.2 && qFreq <= 10) {
      sim.freq = qFreq;
      elFreq.value = String(qFreq);
      syncLabels();
    }
    const qC1 = normalizeHex(qp.get('c1') || '');
    const qC2 = normalizeHex(qp.get('c2') || '');
    if (qC1 && qC2) {
      applyHexPair(qC1, qC2);
    }
  } catch (_err) {
    // Ignore invalid query strings
  }
  syncHexUi();
  updateCliPreview();
  updateRuntimeLabel();
  fitTerminal();
  renderNow();
  initWasmBridge();

  function tick(now) {
    const dt = Math.min(0.05, Math.max(0.001, (now - lastTs) / 1000));
    lastTs = now;
    if (sim.running) {
      const speedFixed = (sim.speed / 10) * E.FIXED_ONE;
      sim.phase = (sim.phase + Math.round(speedFixed * dt * 16)) | 0;
      if (sim.revealEffect !== 'none') {
        const revSpeed = Math.max(0.35, sim.speed * 0.25);
        sim.revealProgress += dt * revSpeed;
        if (sim.revealProgress > 1.35) {
          if (sim.alwaysReveal) {
            sim.revealProgress = 0;
            sim.seed = (sim.seed + 19) >>> 0;
          } else {
            sim.revealProgress = 1;
          }
        }
      }
      renderNow();
    }
      requestAnimationFrame(tick);
    }
    requestAnimationFrame(tick);
  }

  initStoryTabs();
  initPreTabs('[data-code-tab]', 'data-code-tab', 'arch-code-pre', CODE_SNIPPETS, 'cli');
  initPreTabs('[data-os-tab]', 'data-os-tab', 'install-code-pre', INSTALL_SNIPPETS, 'linux');
  initSimulator();
})();
