(function () {
  'use strict';

  var STORAGE_KEY = 'tp_cookie_consent_v1';
  var bannerEl = null;
  var modalEl = null;
  var extCheckbox = null;

  function readConsent() {
    try {
      var raw = window.localStorage.getItem(STORAGE_KEY);
      if (!raw) return null;
      var parsed = JSON.parse(raw);
      if (!parsed || typeof parsed !== 'object' || parsed.version !== 1) return null;
      return {
        version: 1,
        necessary: true,
        external: parsed.external === true,
        updatedAt: typeof parsed.updatedAt === 'string' ? parsed.updatedAt : ''
      };
    } catch (_err) {
      return null;
    }
  }

  function dispatchConsent(consent) {
    try {
      var ev = new CustomEvent('tp:consentchange', { detail: consent });
      document.dispatchEvent(ev);
    } catch (_err) {
      // Ignore if CustomEvent unavailable
    }
  }

  function saveConsent(externalAllowed) {
    var payload = {
      version: 1,
      necessary: true,
      external: externalAllowed === true,
      updatedAt: new Date().toISOString()
    };
    try {
      window.localStorage.setItem(STORAGE_KEY, JSON.stringify(payload));
    } catch (_err) {
      // Storage blocked: still apply in memory for current view
    }
    hideBanner();
    hideModal();
    dispatchConsent(payload);
    return payload;
  }

  function el(tag, className, text) {
    var node = document.createElement(tag);
    if (className) node.className = className;
    if (typeof text === 'string') node.textContent = text;
    return node;
  }

  function hideBanner() {
    if (bannerEl) bannerEl.hidden = true;
  }

  function showBanner() {
    if (!bannerEl) buildBanner();
    bannerEl.hidden = false;
  }

  function hideModal() {
    if (modalEl) modalEl.hidden = true;
  }

  function openPreferences() {
    if (!modalEl) buildModal();
    var current = readConsent();
    if (extCheckbox) extCheckbox.checked = current ? current.external === true : false;
    modalEl.hidden = false;
    var closeBtn = modalEl.querySelector('.tp-modal-close');
    if (closeBtn) closeBtn.focus();
  }

  function buildBanner() {
    bannerEl = el('div', 'tp-consent-banner');
    bannerEl.setAttribute('role', 'region');
    bannerEl.setAttribute('aria-label', 'Preferências de cookies');

    var inner = el('div', 'tp-consent-inner');
    var copy = el('div', 'tp-consent-copy');
    copy.appendChild(el('strong', 'tp-consent-title', 'Privacidade e cookies'));
    copy.appendChild(
      el(
        'p',
        'tp-consent-text',
        'Não usamos anúncios nem rastreadores. Armazenamos apenas sua preferência (essencial) e, se você permitir, carregamos o card externo do GitHub Sponsors.'
      )
    );
    inner.appendChild(copy);

    var actions = el('div', 'tp-consent-actions');
    var btnConfig = el('button', 'tp-consent-btn-ghost', 'Configurar');
    btnConfig.type = 'button';
    btnConfig.addEventListener('click', openPreferences);

    var btnReject = el('button', 'btn-secondary tp-consent-btn', 'Rejeitar opcionais');
    btnReject.type = 'button';
    btnReject.addEventListener('click', function () { saveConsent(false); });

    var btnAccept = el('button', 'btn-primary tp-consent-btn', 'Aceitar todos');
    btnAccept.type = 'button';
    btnAccept.addEventListener('click', function () { saveConsent(true); });

    actions.appendChild(btnConfig);
    actions.appendChild(btnReject);
    actions.appendChild(btnAccept);
    inner.appendChild(actions);
    bannerEl.appendChild(inner);
    document.body.appendChild(bannerEl);
  }

  function buildModal() {
    modalEl = el('div', 'tp-modal');
    modalEl.hidden = true;
    modalEl.setAttribute('role', 'dialog');
    modalEl.setAttribute('aria-modal', 'true');
    modalEl.setAttribute('aria-labelledby', 'tp-consent-modal-title');

    var card = el('div', 'tp-modal-card tp-modal-sm tp-consent-modal-card');
    var head = el('div', 'tp-modal-head');
    var title = el('h2', 'tp-consent-modal-title', 'Preferências de cookies');
    title.id = 'tp-consent-modal-title';
    head.appendChild(title);

    var closeBtn = el('button', 'tp-modal-close', '×');
    closeBtn.type = 'button';
    closeBtn.setAttribute('aria-label', 'Fechar preferências de cookies');
    closeBtn.addEventListener('click', hideModal);
    head.appendChild(closeBtn);
    card.appendChild(head);

    var list = el('div', 'tp-consent-list');
    var rowNec = el('div', 'tp-consent-row');
    var necCopy = el('div', 'tp-consent-row-copy');
    necCopy.appendChild(el('strong', '', 'Essenciais (sempre ativos)'));
    necCopy.appendChild(el('p', '', 'Guardam sua escolha de cookies e, caso você clique em Entrar, mantêm sua sessão de login com o GitHub.'));
    rowNec.appendChild(necCopy);
    rowNec.appendChild(el('span', 'tp-consent-locked', 'Ativo'));
    list.appendChild(rowNec);

    var rowExt = el('label', 'tp-consent-row tp-consent-row-toggle');
    var extCopy = el('div', 'tp-consent-row-copy');
    extCopy.appendChild(el('strong', '', 'Conteúdo externo (GitHub Sponsors)'));
    extCopy.appendChild(el('p', '', 'Permite carregar o card incorporado direto de github.com. Se desativado, mostramos um botão para abrir no GitHub.'));
    extCheckbox = document.createElement('input');
    extCheckbox.type = 'checkbox';
    extCheckbox.className = 'switch-input';
    extCheckbox.setAttribute('aria-label', 'Permitir conteúdo externo do GitHub Sponsors');
    rowExt.appendChild(extCopy);
    rowExt.appendChild(extCheckbox);
    list.appendChild(rowExt);
    card.appendChild(list);

    var foot = el('div', 'tp-consent-modal-foot');
    var btnReject = el('button', 'btn-secondary tp-consent-btn', 'Rejeitar opcionais');
    btnReject.type = 'button';
    btnReject.addEventListener('click', function () { saveConsent(false); });
    var btnSave = el('button', 'btn-primary tp-consent-btn', 'Salvar preferências');
    btnSave.type = 'button';
    btnSave.addEventListener('click', function () { saveConsent(Boolean(extCheckbox && extCheckbox.checked)); });
    foot.appendChild(btnReject);
    foot.appendChild(btnSave);
    card.appendChild(foot);

    modalEl.appendChild(card);
    modalEl.addEventListener('click', function (ev) { if (ev.target === modalEl) hideModal(); });
    document.body.appendChild(modalEl);
  }

  document.addEventListener('keydown', function (ev) {
    if (ev.key === 'Escape' && modalEl && !modalEl.hidden) hideModal();
  });

  document.addEventListener('click', function (ev) {
    var btn = ev.target && ev.target.closest ? ev.target.closest('[data-open-cookie-prefs]') : null;
    if (!btn) return;
    ev.preventDefault();
    openPreferences();
  });

  window.tpConsent = {
    get: readConsent,
    hasExternal: function () {
      var c = readConsent();
      return Boolean(c && c.external === true);
    },
    setExternal: function (allowed) { return saveConsent(allowed === true); },
    openPreferences: openPreferences
  };

  function init() {
    if (!readConsent()) showBanner();
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
