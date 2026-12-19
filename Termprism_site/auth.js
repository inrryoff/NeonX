(function () {
  'use strict';

  var FIREBASE_VERSION = '10.14.1';
  var slot = document.getElementById('auth-slot');
  if (!slot) return;

  var cfg = window.TERMPRISM_FIREBASE_CONFIG || {};
  var isConfigured =
    typeof cfg.apiKey === 'string' &&
    cfg.apiKey.trim().length > 10 &&
    typeof cfg.appId === 'string' &&
    cfg.appId.trim().length > 5 &&
    typeof cfg.authDomain === 'string' &&
    cfg.authDomain.trim().length > 0;

  var authInstance = null;
  var authModule = null;
  var currentUser = null;
  var dropdownEl = null;
  var setupModalEl = null;
  var statusNote = '';

  function safeHttpsUrl(url, fallback) {
    if (typeof url !== 'string' || !url.trim()) return fallback;
    try {
      var parsed = new URL(url, window.location.origin);
      if (parsed.protocol === 'https:') return parsed.href;
    } catch (_err) {
      return fallback;
    }
    return fallback;
  }

  function el(tag, className, text) {
    var node = document.createElement(tag);
    if (className) node.className = className;
    if (typeof text === 'string') node.textContent = text;
    return node;
  }

  function githubSvg() {
    var svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
    svg.setAttribute('viewBox', '0 0 24 24');
    svg.setAttribute('fill', 'currentColor');
    svg.setAttribute('width', '16');
    svg.setAttribute('height', '16');
    svg.setAttribute('aria-hidden', 'true');
    var path = document.createElementNS('http://www.w3.org/2000/svg', 'path');
    path.setAttribute(
      'd',
      'M12 .5C5.65.5.5 5.65.5 12a11.5 11.5 0 0 0 7.86 10.92c.58.1.79-.25.79-.56v-2.17c-3.2.7-3.87-1.36-3.87-1.36-.52-1.33-1.28-1.68-1.28-1.68-1.05-.72.08-.7.08-.7 1.16.08 1.77 1.19 1.77 1.19 1.03 1.77 2.7 1.26 3.36.96.1-.75.4-1.26.73-1.55-2.55-.29-5.24-1.28-5.24-5.68 0-1.25.45-2.28 1.18-3.08-.12-.29-.51-1.46.11-3.04 0 0 .97-.31 3.16 1.18a10.96 10.96 0 0 1 5.76 0c2.19-1.49 3.16-1.18 3.16-1.18.62 1.58.23 2.75.11 3.04.74.8 1.18 1.83 1.18 3.08 0 4.41-2.69 5.39-5.26 5.67.41.36.78 1.06.78 2.14v3.18c0 .31.21.67.8.56A11.5 11.5 0 0 0 23.5 12C23.5 5.65 18.35.5 12 .5Z'
    );
    svg.appendChild(path);
    return svg;
  }

  function closeDropdown() {
    if (dropdownEl) dropdownEl.hidden = true;
    var trigger = slot.querySelector('.auth-avatar-btn');
    if (trigger) trigger.setAttribute('aria-expanded', 'false');
  }

  function openSetupModal() {
    if (!setupModalEl) {
      setupModalEl = el('div', 'tp-modal');
      setupModalEl.hidden = true;
      setupModalEl.setAttribute('role', 'dialog');
      setupModalEl.setAttribute('aria-modal', 'true');
      setupModalEl.setAttribute('aria-labelledby', 'tp-auth-setup-title');

      var card = el('div', 'tp-modal-card tp-modal-sm');
      var head = el('div', 'tp-modal-head');
      var h2 = el('h2', 'tp-consent-modal-title', 'Login com GitHub');
      h2.id = 'tp-auth-setup-title';
      head.appendChild(h2);
      var closeBtn = el('button', 'tp-modal-close', '×');
      closeBtn.type = 'button';
      closeBtn.setAttribute('aria-label', 'Fechar aviso de login');
      closeBtn.addEventListener('click', function () { setupModalEl.hidden = true; });
      head.appendChild(closeBtn);
      card.appendChild(head);

      var body = el('div', 'auth-setup-body');
      if (!isConfigured) {
        body.appendChild(el('p', 'tp-modal-meta', 'O login seguro via Firebase Auth (plano gratuito) ainda precisa ser ativado no projeto termprism.'));
      }
      if (!isConfigured) {
        var list = el('ol', 'auth-setup-steps');
        list.appendChild(el('li', '', 'No Firebase Console (projeto termprism), ative Authentication → GitHub.'));
        list.appendChild(el('li', '', 'Crie um OAuth App em GitHub → Developer settings usando o callback https://termprism.firebaseapp.com/__/auth/handler.'));
        list.appendChild(el('li', '', 'Cole apiKey e appId públicos em Termprism_site/auth-config.js.'));
        body.appendChild(list);
      }



      var foot = el('div', 'auth-setup-foot');
      var ghLink = el('a', 'btn-secondary tp-consent-btn', 'Abrir GitHub Sponsors');
      ghLink.href = 'https://github.com/sponsors/inrryoff';
      ghLink.target = '_blank';
      ghLink.rel = 'noopener noreferrer';
      var okBtn = el('button', 'btn-primary tp-consent-btn', 'Entendi');
      okBtn.type = 'button';
      okBtn.addEventListener('click', function () { setupModalEl.hidden = true; });
      foot.appendChild(ghLink);
      foot.appendChild(okBtn);
      body.appendChild(foot);
      card.appendChild(body);
      setupModalEl.appendChild(card);
      setupModalEl.addEventListener('click', function (ev) { if (ev.target === setupModalEl) setupModalEl.hidden = true; });
      document.body.appendChild(setupModalEl);
    }
    var errEl = setupModalEl.querySelector('.auth-setup-error');
    if (statusNote) {
      if (!errEl) {
        errEl = el('p', 'auth-setup-error', statusNote);
        var b = setupModalEl.querySelector('.auth-setup-body');
        if (b) b.insertBefore(errEl, b.querySelector('.auth-setup-foot'));
      } else {
        errEl.textContent = statusNote;
      }
    } else if (errEl) {
      errEl.remove();
    }
    setupModalEl.hidden = false;
  }

  function extractHandle(user) {
    if (!user) return '';
    if (user.reloadUserInfo && typeof user.reloadUserInfo.screenName === 'string' && user.reloadUserInfo.screenName.trim()) {
      return user.reloadUserInfo.screenName.trim();
    }
    if (Array.isArray(user.providerData)) {
      for (var i = 0; i < user.providerData.length; i++) {
        var pd = user.providerData[i];
        if (pd && pd.providerId === 'github.com' && pd.email) {
          return String(pd.email).split('@')[0];
        }
      }
    }
    return '';
  }

  function renderLoggedOut() {
    slot.replaceChildren();
    dropdownEl = null;
    var btn = el('button', 'auth-login-btn');
    btn.type = 'button';
    btn.setAttribute('aria-label', 'Entrar com GitHub');
    btn.title = 'Entrar com GitHub';
    btn.appendChild(githubSvg());
    btn.appendChild(el('span', 'auth-login-label', 'Entrar'));
    btn.addEventListener('click', handleSignIn);
    slot.appendChild(btn);
  }

  function renderLoggedIn(user) {
    slot.replaceChildren();
    var name = (user.displayName && user.displayName.trim()) || 'Conta GitHub';
    var handle = extractHandle(user);
    var photo = safeHttpsUrl(user.photoURL, '');
    var profileUrl = handle ? 'https://github.com/' + encodeURIComponent(handle) : 'https://github.com';

    var wrap = el('div', 'auth-menu-wrap');
    var avatarBtn = el('button', 'auth-avatar-btn');
    avatarBtn.type = 'button';
    avatarBtn.setAttribute('aria-label', 'Gerenciar conta de ' + name);
    avatarBtn.setAttribute('aria-haspopup', 'menu');
    avatarBtn.setAttribute('aria-expanded', 'false');

    if (photo) {
      var img = document.createElement('img');
      img.src = photo;
      img.alt = name;
      img.width = 36;
      img.height = 36;
      img.className = 'auth-avatar-img';
      img.referrerPolicy = 'no-referrer';
      avatarBtn.appendChild(img);
    } else {
      avatarBtn.appendChild(el('span', 'auth-avatar-fallback', name.slice(0, 1).toUpperCase()));
    }

    dropdownEl = el('div', 'auth-dropdown');
    dropdownEl.hidden = true;
    dropdownEl.setAttribute('role', 'menu');

    var head = el('div', 'auth-dropdown-head');
    if (photo) {
      var headImg = document.createElement('img');
      headImg.src = photo;
      headImg.alt = '';
      headImg.width = 40;
      headImg.height = 40;
      headImg.className = 'auth-dropdown-avatar';
      headImg.referrerPolicy = 'no-referrer';
      head.appendChild(headImg);
    }
    var meta = el('div', 'auth-dropdown-meta');
    meta.appendChild(el('strong', 'auth-dropdown-name', name));
    meta.appendChild(el('span', 'auth-dropdown-handle', handle ? '@' + handle : 'GitHub conectado'));
    head.appendChild(meta);
    dropdownEl.appendChild(head);
    dropdownEl.appendChild(el('div', 'auth-dropdown-divider'));

    var ghProfile = el('a', 'auth-dropdown-item', 'Perfil no GitHub');
    ghProfile.href = profileUrl;
    ghProfile.target = '_blank';
    ghProfile.rel = 'noopener noreferrer';
    ghProfile.setAttribute('role', 'menuitem');
    dropdownEl.appendChild(ghProfile);

    var cookieBtn = el('button', 'auth-dropdown-item', 'Preferências de cookies');
    cookieBtn.type = 'button';
    cookieBtn.setAttribute('role', 'menuitem');
    cookieBtn.addEventListener('click', function () {
      closeDropdown();
      if (window.tpConsent && typeof window.tpConsent.openPreferences === 'function') {
        window.tpConsent.openPreferences();
      }
    });
    dropdownEl.appendChild(cookieBtn);

    var logoutBtn = el('button', 'auth-dropdown-item auth-dropdown-logout', 'Sair da conta');
    logoutBtn.type = 'button';
    logoutBtn.setAttribute('role', 'menuitem');
    logoutBtn.addEventListener('click', handleSignOut);
    dropdownEl.appendChild(logoutBtn);

    avatarBtn.addEventListener('click', function () {
      var nextOpen = dropdownEl.hidden;
      dropdownEl.hidden = !nextOpen;
      avatarBtn.setAttribute('aria-expanded', nextOpen ? 'true' : 'false');
    });

    wrap.appendChild(avatarBtn);
    wrap.appendChild(dropdownEl);
    slot.appendChild(wrap);
  }

  function loadFirebase() {
    if (authInstance && authModule) return Promise.resolve();
    var appUrl = 'https://www.gstatic.com/firebasejs/' + FIREBASE_VERSION + '/firebase-app.js';
    var authUrl = 'https://www.gstatic.com/firebasejs/' + FIREBASE_VERSION + '/firebase-auth.js';
    return Promise.all([import(appUrl), import(authUrl)]).then(function (mods) {
      var appMod = mods[0];
      authModule = mods[1];
      var existing = appMod.getApps && appMod.getApps();
      var app = existing && existing.length ? existing[0] : appMod.initializeApp(cfg);
      authInstance = authModule.getAuth(app);
      authModule.onAuthStateChanged(authInstance, function (user) {
        currentUser = user || null;
        if (currentUser) renderLoggedIn(currentUser);
        else renderLoggedOut();
      });
    });
  }

  function handleSignIn() {
    statusNote = '';
    if (!isConfigured) {
      openSetupModal();
      return;
    }
    loadFirebase()
      .then(function () {
        var provider = new authModule.GithubAuthProvider();
        provider.addScope('read:user');
        return authModule.signInWithPopup(authInstance, provider);
      })
      .catch(function (err) {
        var code = err && err.code ? String(err.code) : '';
        if (code === 'auth/popup-closed-by-user' || code === 'auth/cancelled-popup-request') return;
        statusNote = 'Não foi possível concluir o login agora (' + (code || 'erro') + ').';
        openSetupModal();
      });
  }

  function handleSignOut() {
    closeDropdown();
    if (!authInstance || !authModule) return;
    authModule.signOut(authInstance).catch(function () {});
  }

  document.addEventListener('click', function (ev) {
    if (dropdownEl && !dropdownEl.hidden && !slot.contains(ev.target)) closeDropdown();
  });

  document.addEventListener('keydown', function (ev) {
    if (ev.key === 'Escape') {
      closeDropdown();
      if (setupModalEl && !setupModalEl.hidden) setupModalEl.hidden = true;
    }
  });

  renderLoggedOut();

  if (isConfigured) {
    loadFirebase().catch(function () {});
  }
})();
