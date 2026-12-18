import { initializeApp } from 'https://www.gstatic.com/firebasejs/11.4.0/firebase-app.js';
import {
  getAuth,
  onAuthStateChanged,
  sendEmailVerification,
  signInWithEmailAndPassword,
  signOut
} from 'https://www.gstatic.com/firebasejs/11.4.0/firebase-auth.js';
import {
  collection,
  deleteDoc,
  doc,
  getDocs,
  initializeFirestore,
  limit,
  orderBy,
  query,
  serverTimestamp,
  setDoc
} from 'https://www.gstatic.com/firebasejs/11.4.0/firebase-firestore.js';
import {
  deleteObject,
  getDownloadURL,
  getStorage,
  ref as storageRef,
  uploadBytesResumable
} from 'https://www.gstatic.com/firebasejs/11.4.0/firebase-storage.js';
import { ADMIN_EMAIL, firebaseConfig } from './firebase-config.js';

const gfontsLink = document.getElementById('gfonts-css');
if (gfontsLink && gfontsLink.media !== 'all') {
  gfontsLink.media = 'all';
}

const navToggle = document.querySelector('[data-nav-toggle]');
const mobileNav = document.getElementById('mobile-nav');
if (navToggle && mobileNav) {
  navToggle.addEventListener('click', () => {
    const open = mobileNav.getAttribute('data-open') === 'true';
    mobileNav.setAttribute('data-open', open ? 'false' : 'true');
    navToggle.setAttribute('aria-expanded', open ? 'false' : 'true');
  });
}

const app = initializeApp(firebaseConfig);
const auth = getAuth(app);
const db = initializeFirestore(app, { experimentalAutoDetectLongPolling: true });
const storage = getStorage(app);

const SHOWCASE_GIFS = [
  {
    id: 'showcase-hero',
    title: 'Termprism Principal · Waves + Cyberpunk',
    subtitle: 'Entrada procedural caractere a caractere em ponto fixo Q16.16',
    cli: 'cat banner.txt | tprism -e waves --preset cyberpunk',
    src: 'assets/gifs/showcase-hero.gif'
  },
  {
    id: 'showcase-presets',
    title: 'Grade de Presets · Cyberpunk, Matrix, Dracula & Fire',
    subtitle: 'Paletas senoidais e gradientes duplos calibrados',
    cli: 'tprism banner.txt --preset matrix',
    src: 'assets/gifs/showcase-presets.gif'
  },
  {
    id: 'showcase-reveal',
    title: 'Matriz de Revelação · Decrypt, Matrix, Burn & VHS',
    subtitle: 'Ciclos determinísticos em tempo virtual monotônico',
    cli: 'tprism banner.txt -wr -R -s 2.5',
    src: 'assets/gifs/showcase-reveal.gif'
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

const ALL_GIFS = [
  ...PRESETS.map(([name, sub]) => ({
    cat: 'preset',
    tag: 'Preset',
    name,
    sub,
    cli: `cat banner.txt | tprism --preset ${name}`,
    src: `assets/gifs/presets/${name}.gif`
  })),
  ...REVEALS.map(([name, sub]) => ({
    cat: 'reveal',
    tag: 'Revelação',
    name,
    sub,
    cli: `cat banner.txt | tprism -e ${name} --preset cyberpunk`,
    src: `assets/gifs/reveal/${name}.gif`
  })),
  ...MODES.map(([num, label]) => ({
    cat: 'mode',
    tag: 'Modo Q16.16',
    name: `Modo ${num} · ${label}`,
    sub: `Shader procedural -m ${num}`,
    cli: `cat banner.txt | tprism -m ${num}`,
    src: `assets/gifs/modes/mode-${num}.gif`
  }))
];

const OFFICIAL_IMAGES = [
  {
    id: 'official-prism',
    title: 'Prisma Óptico Espectral',
    category: 'showcase',
    mediaType: 'image',
    description: 'Arte conceitual oficial da engine Q16.16 e refração cromática do Termprism.',
    imageUrl: 'assets/hero-prism.webp',
    cliCommand: 'cat banner.txt | tprism -e waves --preset cyberpunk',
    staticItem: true
  },
  {
    id: 'official-craft',
    title: 'Engenharia em C Puro',
    category: 'showcase',
    mediaType: 'image',
    description: 'Ambiente minimalista representando o núcleo sem FPU desenvolvido no Termux.',
    imageUrl: 'assets/studio-craft.webp',
    cliCommand: 'tprism banner.txt --preset matrix -S',
    staticItem: true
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
let currentUser = null;
let dynamicItems = [];

const showcaseGrid = document.getElementById('showcase-grid');
const catalogGrid = document.getElementById('gif-catalog-grid');
const imageGrid = document.getElementById('image-suite-grid');
const authBtn = document.getElementById('adm-auth-btn');
const admPanel = document.getElementById('adm-panel');
const admEmailEl = document.getElementById('adm-user-email');
const verifyBanner = document.getElementById('adm-verify-banner');
const verifyMsg = document.getElementById('verify-status-msg');
const authModal = document.getElementById('adm-auth-modal');
const lbModal = document.getElementById('lightbox-modal');
const syncNote = document.getElementById('gallery-sync-note');

function openLightbox({ title, meta, desc, src, cli }) {
  document.getElementById('lb-meta').textContent = meta || '';
  document.getElementById('lb-title').textContent = title || '';
  document.getElementById('lb-desc').textContent = desc || '';
  const img = document.getElementById('lb-img');
  img.src = src;
  img.alt = title || '';
  const dl = document.getElementById('lb-download-btn');
  dl.href = src;
  const copyBtn = document.getElementById('lb-copy-btn');
  if (cli) {
    copyBtn.hidden = false;
    copyBtn.textContent = cli;
    copyBtn.onclick = async () => {
      try {
        await navigator.clipboard.writeText(cli);
        copyBtn.textContent = 'Comando copiado';
        setTimeout(() => { copyBtn.textContent = cli; }, 1400);
      } catch {}
    };
  } else {
    copyBtn.hidden = true;
  }
  lbModal.hidden = false;
}

function renderShowcases() {
  showcaseGrid.textContent = '';
  for (const item of SHOWCASE_GIFS) {
    const card = el('article', 'gallery-card');
    const mediaBtn = el('button', 'gallery-media-btn');
    mediaBtn.type = 'button';
    const img = el('img');
    img.src = item.src;
    img.alt = item.title;
    img.loading = 'lazy';
    img.referrerPolicy = 'no-referrer';
    mediaBtn.appendChild(img);
    mediaBtn.addEventListener('click', () =>
      openLightbox({ title: item.title, meta: 'Showcase oficial', desc: item.subtitle, src: item.src, cli: item.cli })
    );

    const body = el('div', 'gallery-card-body');
    body.appendChild(el('h3', '', item.title));
    body.appendChild(el('p', 'gallery-card-sub', item.subtitle));
    body.appendChild(el('code', 'gallery-cli', item.cli));
    card.append(mediaBtn, body);
    showcaseGrid.appendChild(card);
  }
}

function renderGifCatalog() {
  catalogGrid.textContent = '';
  const q = searchTerm.trim().toLowerCase();
  const list = ALL_GIFS.filter((item) => {
    if (activeFilter !== 'all' && item.cat !== activeFilter) return false;
    if (!q) return true;
    return item.name.toLowerCase().includes(q) || item.sub.toLowerCase().includes(q) || item.cli.toLowerCase().includes(q);
  });

  if (!list.length) {
    catalogGrid.appendChild(el('p', 'gallery-note', 'Nenhum GIF encontrado para este filtro.'));
    return;
  }

  for (const item of list) {
    const card = el('article', 'gallery-card');
    const mediaBtn = el('button', 'gallery-media-btn');
    mediaBtn.type = 'button';
    const img = el('img');
    img.src = item.src;
    img.alt = `${item.name} — ${item.sub}`;
    img.loading = 'lazy';
    img.referrerPolicy = 'no-referrer';
    mediaBtn.appendChild(img);
    mediaBtn.addEventListener('click', () =>
      openLightbox({ title: item.name, meta: `${item.tag} · ${item.sub}`, src: item.src, cli: item.cli })
    );

    const body = el('div', 'gallery-card-body');
    body.appendChild(el('span', 'gallery-kicker', item.tag));
    body.appendChild(el('h3', '', item.name));
    body.appendChild(el('p', 'gallery-card-sub', item.sub));
    body.appendChild(el('code', 'gallery-cli', item.cli));
    card.append(mediaBtn, body);
    catalogGrid.appendChild(card);
  }
}

function isAdminUser(u) {
  return Boolean(u && u.email && u.email.toLowerCase() === ADMIN_EMAIL.toLowerCase());
}

function renderImages() {
  imageGrid.textContent = '';
  const admin = isAdminUser(currentUser);
  const all = [...dynamicItems, ...OFFICIAL_IMAGES];

  for (const item of all) {
    const card = el('article', 'gallery-card');
    const mediaBtn = el('button', 'gallery-media-btn gallery-media-cover');
    mediaBtn.type = 'button';
    const img = el('img');
    img.src = item.imageUrl;
    img.alt = item.title;
    img.loading = 'lazy';
    img.referrerPolicy = 'no-referrer';
    mediaBtn.appendChild(img);
    mediaBtn.addEventListener('click', () =>
      openLightbox({
        title: item.title,
        meta: item.staticItem ? 'Acervo oficial' : `Galeria ADM · ${item.category}`,
        desc: item.description,
        src: item.imageUrl,
        cli: item.cliCommand || ''
      })
    );

    const body = el('div', 'gallery-card-body');
    const topRow = el('div', 'gallery-card-top');
    topRow.appendChild(el('span', 'gallery-kicker', item.staticItem ? 'Acervo oficial' : `${item.category} · ${item.mediaType}`));

    if (admin && !item.staticItem) {
      const delBtn = el('button', 'gallery-del-btn', 'Excluir');
      delBtn.type = 'button';
      delBtn.addEventListener('click', async () => {
        try {
          if (item.storagePath) {
            try { await deleteObject(storageRef(storage, item.storagePath)); } catch {}
          }
          await deleteDoc(doc(db, 'gallery_items', item.id));
          dynamicItems = dynamicItems.filter((x) => x.id !== item.id);
          renderImages();
        } catch (err) {
          syncNote.textContent = err && err.message ? err.message : 'Erro ao remover item.';
        }
      });
      topRow.appendChild(delBtn);
    }

    body.appendChild(topRow);
    body.appendChild(el('h3', '', item.title));
    if (item.description) body.appendChild(el('p', 'gallery-card-sub', item.description));
    if (item.cliCommand) body.appendChild(el('code', 'gallery-cli', item.cliCommand));
    card.append(mediaBtn, body);
    imageGrid.appendChild(card);
  }
}

async function fetchDynamicGallery() {
  syncNote.textContent = 'Sincronizando uploads da galeria...';
  try {
    const q = query(collection(db, 'gallery_items'), orderBy('createdAt', 'desc'), limit(48));
    const snap = await getDocs(q);
    dynamicItems = snap.docs.map((d) => ({ id: d.id, ...d.data() }));
    syncNote.textContent = dynamicItems.length ? '' : 'Acervo oficial exibido abaixo. Novos envios do ADM aparecem aqui automaticamente.';
  } catch {
    dynamicItems = [];
    syncNote.textContent = 'Exibindo acervo oficial local. Ative o Firestore no projeto termprism para sincronizar uploads dinâmicos.';
  }
  renderImages();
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

document.getElementById('refresh-gallery-btn').addEventListener('click', () => {
  void fetchDynamicGallery();
});

authBtn.addEventListener('click', async () => {
  if (currentUser) {
    await signOut(auth);
  } else {
    authModal.hidden = false;
  }
});

document.querySelectorAll('[data-close-auth]').forEach((b) =>
  b.addEventListener('click', () => { authModal.hidden = true; })
);
document.querySelectorAll('[data-close-lb]').forEach((b) =>
  b.addEventListener('click', () => { lbModal.hidden = true; })
);
window.addEventListener('keydown', (e) => {
  if (e.key === 'Escape') {
    authModal.hidden = true;
    lbModal.hidden = true;
  }
});

document.getElementById('adm-login-form').addEventListener('submit', async (e) => {
  e.preventDefault();
  const errBox = document.getElementById('login-error');
  errBox.hidden = true;
  const email = document.getElementById('login-email').value.trim();
  const pass = document.getElementById('login-pass').value;
  try {
    await signInWithEmailAndPassword(auth, email, pass);
    document.getElementById('login-pass').value = '';
    authModal.hidden = true;
  } catch (err) {
    errBox.hidden = false;
    errBox.textContent = err && err.message ? err.message : 'Falha ao autenticar no Firebase.';
  }
});

document.getElementById('send-verify-btn').addEventListener('click', async () => {
  if (!currentUser) return;
  try {
    await sendEmailVerification(currentUser);
    verifyMsg.textContent = 'E-mail de verificação enviado.';
  } catch (err) {
    verifyMsg.textContent = err && err.message ? err.message : 'Erro ao enviar verificação.';
  }
});

document.getElementById('reload-session-btn').addEventListener('click', async () => {
  if (!currentUser) return;
  await currentUser.reload();
  await currentUser.getIdToken(true);
  verifyBanner.hidden = Boolean(currentUser.emailVerified);
});

document.getElementById('adm-upload-form').addEventListener('submit', async (e) => {
  e.preventDefault();
  if (!isAdminUser(currentUser)) return;
  const fb = document.getElementById('pub-feedback');
  const progWrap = document.getElementById('pub-progress-wrap');
  const progBar = document.getElementById('pub-progress-bar');
  fb.hidden = true;

  const title = document.getElementById('pub-title').value.trim();
  const category = document.getElementById('pub-cat').value;
  let mediaType = document.getElementById('pub-type').value;
  const file = document.getElementById('pub-file').files[0];
  const extUrl = document.getElementById('pub-url').value.trim();
  const cliCommand = document.getElementById('pub-cli').value.trim();
  const description = document.getElementById('pub-desc').value.trim();

  if (title.length < 2) {
    fb.hidden = false;
    fb.textContent = 'Informe um título com pelo menos 2 caracteres.';
    return;
  }

  const itemId = `item_${Date.now()}_${Math.random().toString(36).slice(2, 8)}`;
  let imageUrl = '';
  let storagePath = '';

  try {
    if (file) {
      if (file.size > 10 * 1024 * 1024) throw new Error('Arquivo excede 10 MB.');
      if (file.type === 'image/gif') mediaType = 'gif';
      const safeName = file.name.replace(/[^a-zA-Z0-9._-]/g, '_').slice(0, 80);
      storagePath = `gallery/${itemId}_${safeName}`;
      const fref = storageRef(storage, storagePath);
      progWrap.hidden = false;
      imageUrl = await new Promise((resolve, reject) => {
        const task = uploadBytesResumable(fref, file, { contentType: file.type });
        task.on(
          'state_changed',
          (s) => {
            const pct = s.totalBytes ? Math.round((s.bytesTransferred / s.totalBytes) * 100) : 0;
            progBar.style.width = `${pct}%`;
          },
          reject,
          () => getDownloadURL(task.snapshot.ref).then(resolve).catch(reject)
        );
      });
    } else if (/^https:\/\/.+/.test(extUrl)) {
      imageUrl = extUrl;
      if (/\.gif(\?.*)?$/i.test(extUrl)) mediaType = 'gif';
    } else {
      throw new Error('Selecione um arquivo ou informe uma URL HTTPS válida.');
    }

    await setDoc(doc(db, 'gallery_items', itemId), {
      title,
      description,
      category,
      mediaType,
      imageUrl,
      storagePath,
      cliCommand,
      ownerId: currentUser.uid,
      createdAt: serverTimestamp(),
      updatedAt: serverTimestamp()
    });

    e.target.reset();
    progWrap.hidden = true;
    fb.hidden = false;
    fb.textContent = 'Mídia publicada na galeria oficial.';
    await fetchDynamicGallery();
  } catch (err) {
    progWrap.hidden = true;
    fb.hidden = false;
    fb.textContent = err && err.message ? err.message : 'Erro ao publicar.';
  }
});

onAuthStateChanged(auth, (u) => {
  currentUser = u;
  const admin = isAdminUser(u);
  authBtn.textContent = u ? (admin ? 'Sair (ADM)' : 'Sair') : 'Login ADM';
  admPanel.hidden = !admin;
  if (admin && u) {
    admEmailEl.textContent = u.email || '';
    verifyBanner.hidden = Boolean(u.emailVerified);
  }
  renderImages();
});

renderShowcases();
renderGifCatalog();
void fetchDynamicGallery();
