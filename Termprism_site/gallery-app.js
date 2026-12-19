import { assetUrl } from './assets-config.js';

const gfontsLink = document.getElementById('gfonts-css');
if (gfontsLink && gfontsLink.media !== 'all') {
  gfontsLink.media = 'all';
}

const SHOWCASE_GIFS = [
  {
    id: 'showcase-hero',
    title: 'Termprism Principal · Waves + Cyberpunk',
    subtitle: 'Entrada procedural caractere a caractere em ponto fixo Q16.16',
    cli: 'cat banner.txt | tprism -e waves --preset cyberpunk',
    src: assetUrl('gifs/showcase-hero.gif')
  },
  {
    id: 'showcase-presets',
    title: 'Grade de Presets · Cyberpunk, Matrix, Dracula & Fire',
    subtitle: 'Paletas senoidais e gradientes duplos calibrados',
    cli: 'tprism banner.txt --preset matrix',
    simUrl: '/simulador?preset=matrix&reveal=none',
    src: assetUrl('gifs/showcase-presets.gif')
  },
  {
    id: 'showcase-reveal',
    title: 'Matriz de Revelação · Decrypt, Matrix, Burn & VHS',
    subtitle: 'Ciclos determinísticos em tempo virtual monotônico',
    cli: 'tprism banner.txt -wr -R -s 2.5',
    simUrl: '/simulador?preset=cyberpunk&reveal=decrypt&wr=1&speed=2.5',
    src: assetUrl('gifs/showcase-reveal.gif')
  }
];

const PRESETS = [
  ['cyberpunk', 'Modo 0 · Arco-íris 45°'], ['retro', 'Modo 4 · Ondas quentes'],
  ['matrix', 'Modo 10 · Cascata verde 90°'], ['sunset', 'Modo 1 · Pôr-do-sol'],
  ['vaporwave', 'Modo 3 · Rosa e roxo'], ['ocean', 'Modo 6 · Plasma oceânico'],
  ['forest', 'Modo 2 · Verde floresta'], ['blood', 'Modo 8 · Vinheta vermelha'],
  ['hacker', 'Modo 0 · Terminal verde'], ['synthwave', 'Modo 3 · Neon roxo/rosa'],
  ['dracula', 'Modo 1 · Roxo para rosa'], ['aurora', 'Modo 5 · Radial boreal'],
  ['neon_tokyo', 'Modo 4 · Rosa e violeta'], ['fire', 'Modo 3 · Chama 120°'],
  ['lava', 'Modo 8 · Brasa laranja'], ['ice', 'Modo 11 · Pulso glacial'],
  ['galaxy', 'Modo 5 · Radial espacial'], ['toxic', 'Modo 10 · Matrix radioativa'],
  ['midnight', 'Modo 0 · Azul noturno'], ['rose', 'Modo 1 · Carmesim e rosa'],
  ['vapor2', 'Modo 6 · Plasma pastel'], ['wormhole', 'Modo 12 · Túnel azul/roxo'],
  ['vortex', 'Modo 12 · Túnel rosa'], ['diamond', 'Modo 13 · Losango ciano'],
  ['prism', 'Modo 13 · Prismático'], ['chaos', 'Modo 14 · Turbulência fria'],
  ['acid', 'Modo 14 · Turbulência ácida'], ['nebula', 'Modo 14 · Turbulência galáctica'],
  ['radar', 'Modo 15 · Sonar verde'], ['scanner', 'Modo 15 · Scanner azul 45°'],
  ['crt', 'Modo 15 · Fósforo âmbar CRT']
];

const REVEALS = [
  ['waves', 'Ondas luminosas'], ['beams', 'Feixes cruzados'],
  ['rain', 'Gotas verticais'], ['decrypt', 'Decodificação em cifra'],
  ['matrix', 'Cascata katakana'], ['wipe', 'Varredura angular'],
  ['scattered', 'Surgimento aleatório'], ['burn', 'Ignição em brasa'],
  ['expand', 'Expansão radial'], ['middleout', 'Abertura central'],
  ['sweep', 'Camada fantasma'], ['print', 'Impressão sequencial'],
  ['rings', 'Anéis concêntricos'], ['vhstape', 'Glitch estilo VHS']
];

const MODES = [
  [0, 'Gradiente Horizontal'], [1, 'Sunset Vertical'], [2, 'Fase Uniforme'], [3, 'Gradiente Vertical'],
  [4, 'Ondas Senoidais'], [5, 'Radial Concêntrico'], [6, 'Plasma Clássico'], [7, 'Plasma Dual'],
  [8, 'Vinheta Vertical'], [9, 'Espiral Trigonométrica'], [10, 'Matrix Digital'], [11, 'Pulso Radial'],
  [12, 'Túnel em Perspectiva'], [13, 'Diamante Manhattan'], [14, 'Turbulência Fractal'], [15, 'Scan Line CRT']
];

const GALLERY_GIFS = [
  ...PRESETS.map(([name, sub]) => ({
    cat: 'preset',
    tag: 'Preset',
    name,
    sub,
    cli: `cat banner.txt | tprism --preset ${name}`,
    simUrl: `/simulador?preset=${encodeURIComponent(name)}&reveal=none`,
    src: assetUrl(`gifs/presets/${name}.gif`)
  })),
  ...REVEALS.map(([name, sub]) => ({
    cat: 'reveal',
    tag: 'Revelação',
    name,
    sub,
    cli: `cat banner.txt | tprism -e ${name} --preset cyberpunk`,
    simUrl: `/simulador?preset=cyberpunk&reveal=${encodeURIComponent(name)}&wr=1`,
    src: assetUrl(`gifs/reveal/${name}.gif`)
  })),
  ...MODES.map(([num, label]) => ({
    cat: 'mode',
    tag: 'Modo Q16.16',
    name: `Modo ${num} · ${label}`,
    sub: `Shader procedural -m ${num}`,
    cli: `cat banner.txt | tprism -m ${num}`,
    simUrl: `/simulador?mode=${num}&reveal=none`,
    src: assetUrl(`gifs/modes/mode-${num}.gif`)
  }))
];

const FEATURED_IMAGES = [
  {
    id: 'official-prism',
    title: 'Prisma Óptico Espectral',
    category: 'showcase',
    description: 'Arte conceitual da engine Q16.16 e refração cromática do Termprism.',
    imageUrl: assetUrl('hero-prism.webp'),
    cliCommand: 'cat banner.txt | tprism -e waves --preset cyberpunk',
    simUrl: '/simulador?preset=cyberpunk&reveal=waves'
  },
  {
    id: 'official-craft',
    title: 'Engenharia em C Puro',
    category: 'showcase',
    description: 'Ambiente minimalista representando o núcleo sem FPU desenvolvido no Termux.',
    imageUrl: assetUrl('studio-craft.webp'),
    cliCommand: 'tprism banner.txt --preset matrix -S',
    simUrl: '/simulador?preset=matrix&reveal=none'
  }
];

function el(tag, className, text) {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text !== undefined) node.textContent = text;
  return node;
}

let activeFilter = 'all';
let searchTerm = '';

const showcaseGrid = document.getElementById('showcase-grid');
const catalogGrid = document.getElementById('gif-catalog-grid');
const imageGrid = document.getElementById('image-suite-grid');
const lbModal = document.getElementById('lightbox-modal');
const lbImg = document.getElementById('lb-img');
const lbTitle = document.getElementById('lb-title');
const lbMeta = document.getElementById('lb-meta');
const lbDesc = document.getElementById('lb-desc');
const lbCopyBtn = document.getElementById('lb-copy-btn');
const lbDownloadBtn = document.getElementById('lb-download-btn');
const lbTryBtn = document.getElementById('lb-try-btn');

function openLightbox({ title, meta, desc, src, cli, simUrl }) {
  lbTitle.textContent = title || '';
  lbMeta.textContent = meta || '';
  lbDesc.textContent = desc || cli || '';
  lbImg.src = src || '';
  lbImg.alt = title || '';
  lbDownloadBtn.href = src || '#';
  if (lbTryBtn) {
    lbTryBtn.hidden = !simUrl;
    lbTryBtn.href = simUrl || '/simulador';
  }
  if (cli) {
    lbCopyBtn.hidden = false;
    lbCopyBtn.textContent = 'Copiar comando CLI';
    lbCopyBtn.onclick = () => {
      if (!navigator.clipboard) return;
      navigator.clipboard.writeText(cli).then(() => {
        lbCopyBtn.textContent = 'Copiado!';
        window.setTimeout(() => { lbCopyBtn.textContent = 'Copiar comando CLI'; }, 1500);
      }).catch(() => {});
    };
  } else {
    lbCopyBtn.hidden = true;
  }
  lbModal.hidden = false;
}

function makeTryLink(simUrl, label = 'Testar agora') {
  const link = el('a', 'try-mini', label);
  link.href = simUrl || '/simulador';
  link.addEventListener('click', (e) => e.stopPropagation());
  return link;
}

function makeCopyBtn(text, label = 'Copiar CLI') {
  const btn = el('button', 'copy-mini', label);
  btn.type = 'button';
  btn.addEventListener('click', (e) => {
    e.stopPropagation();
    if (!navigator.clipboard) return;
    navigator.clipboard.writeText(text).then(() => {
      btn.textContent = 'Copiado';
      btn.classList.add('copied');
      window.setTimeout(() => {
        btn.textContent = label;
        btn.classList.remove('copied');
      }, 1500);
    }).catch(() => {});
  });
  return btn;
}

function renderShowcases() {
  showcaseGrid.textContent = '';
  for (const item of SHOWCASE_GIFS) {
    const card = el('article', 'gallery-card');
    const mediaBtn = el('button', 'gallery-media-btn');
    mediaBtn.type = 'button';
    mediaBtn.setAttribute('aria-label', `Ampliar ${item.title}`);
    const img = el('img', '');
    img.src = item.src;
    img.alt = item.title;
    img.loading = 'lazy';
    img.decoding = 'async';
    mediaBtn.appendChild(img);
    mediaBtn.addEventListener('click', () => openLightbox({
      title: item.title,
      meta: 'Destaque',
      desc: item.subtitle,
      src: item.src,
      cli: item.cli,
      simUrl: item.simUrl
    }));

    const body = el('div', 'gallery-card-body');
    body.appendChild(el('h3', '', item.title));
    body.appendChild(el('p', 'gallery-card-sub', item.subtitle));
    const cliBar = el('div', 'gallery-cli-bar');
    cliBar.appendChild(el('code', '', item.cli));
    const actions = el('div', 'gallery-card-actions');
    if (item.simUrl) actions.appendChild(makeTryLink(item.simUrl, 'Testar'));
    actions.appendChild(makeCopyBtn(item.cli, 'Copiar'));
    cliBar.appendChild(actions);
    body.appendChild(cliBar);
    card.append(mediaBtn, body);
    showcaseGrid.appendChild(card);
  }
}

function renderGifCatalog() {
  catalogGrid.textContent = '';
  const term = searchTerm.trim().toLowerCase();
  const filtered = GALLERY_GIFS.filter((item) => {
    if (activeFilter !== 'all' && item.cat !== activeFilter) return false;
    if (!term) return true;
    return `${item.name} ${item.sub} ${item.cli} ${item.tag}`.toLowerCase().includes(term);
  });

  if (!filtered.length) {
    catalogGrid.appendChild(el('p', 'gallery-empty', 'Nenhum item corresponde ao filtro atual.'));
    return;
  }

  for (const item of filtered) {
    const card = el('article', 'gallery-card gallery-card-compact');
    const mediaBtn = el('button', 'gallery-media-btn');
    mediaBtn.type = 'button';
    mediaBtn.setAttribute('aria-label', `Ampliar ${item.name}`);
    const img = el('img', '');
    img.src = item.src;
    img.alt = item.name;
    img.loading = 'lazy';
    img.decoding = 'async';
    mediaBtn.appendChild(img);
    mediaBtn.addEventListener('click', () => openLightbox({
      title: item.name,
      meta: item.tag,
      desc: item.sub,
      src: item.src,
      cli: item.cli,
      simUrl: item.simUrl
    }));

    const body = el('div', 'gallery-card-body');
    const topRow = el('div', 'gallery-card-top');
    topRow.appendChild(el('span', 'gallery-tag', item.tag));
    const topActions = el('div', 'gallery-card-actions');
    if (item.simUrl) topActions.appendChild(makeTryLink(item.simUrl, 'Testar agora'));
    topActions.appendChild(makeCopyBtn(item.cli, 'CLI'));
    topRow.appendChild(topActions);
    body.appendChild(topRow);
    body.appendChild(el('h3', '', item.name));
    body.appendChild(el('p', 'gallery-card-sub', item.sub));
    card.append(mediaBtn, body);
    catalogGrid.appendChild(card);
  }
}

function renderImages() {
  imageGrid.textContent = '';
  for (const item of FEATURED_IMAGES) {
    const card = el('article', 'gallery-card');
    const mediaBtn = el('button', 'gallery-media-btn gallery-media-cover');
    mediaBtn.type = 'button';
    mediaBtn.setAttribute('aria-label', `Ampliar ${item.title}`);
    const img = el('img', '');
    img.src = item.imageUrl;
    img.alt = item.title;
    img.loading = 'lazy';
    img.decoding = 'async';
    img.referrerPolicy = 'no-referrer';
    mediaBtn.appendChild(img);
    mediaBtn.addEventListener('click', () => openLightbox({
      title: item.title,
      meta: item.category,
      desc: item.description,
      src: item.imageUrl,
      cli: item.cliCommand,
      simUrl: item.simUrl
    }));

    const body = el('div', 'gallery-card-body');
    const topRow = el('div', 'gallery-card-top');
    topRow.appendChild(el('span', 'gallery-tag', item.category));
    const topActions = el('div', 'gallery-card-actions');
    if (item.simUrl) topActions.appendChild(makeTryLink(item.simUrl, 'Testar agora'));
    if (item.cliCommand) topActions.appendChild(makeCopyBtn(item.cliCommand, 'CLI'));
    topRow.appendChild(topActions);
    body.appendChild(topRow);
    body.appendChild(el('h3', '', item.title));
    if (item.description) body.appendChild(el('p', 'gallery-card-sub', item.description));
    if (item.cliCommand) body.appendChild(el('code', 'gallery-cli', item.cliCommand));
    card.append(mediaBtn, body);
    imageGrid.appendChild(card);
  }
}

document.querySelectorAll('#gif-filter-bar .seg-btn').forEach((btn) => {
  btn.addEventListener('click', () => {
    document.querySelectorAll('#gif-filter-bar .seg-btn').forEach((b) => b.classList.remove('is-active'));
    btn.classList.add('is-active');
    activeFilter = btn.getAttribute('data-filter') || 'all';
    renderGifCatalog();
  });
});

document.getElementById('gif-search-input').addEventListener('input', (e) => {
  searchTerm = e.target.value || '';
  renderGifCatalog();
});

document.querySelectorAll('[data-close-lb]').forEach((b) =>
  b.addEventListener('click', () => { lbModal.hidden = true; })
);
lbModal.addEventListener('click', (e) => {
  if (e.target === lbModal) lbModal.hidden = true;
});
window.addEventListener('keydown', (e) => {
  if (e.key === 'Escape') lbModal.hidden = true;
});

renderShowcases();
renderGifCatalog();
renderImages();
