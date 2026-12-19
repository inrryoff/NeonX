(function () {
  'use strict';

  var OWNER_HANDLE = 'inrryoff';
  var gateEl = document.getElementById('admin-gate');
  var gateMsgEl = document.getElementById('admin-gate-msg');
  var workspaceEl = document.getElementById('admin-workspace');
  var statSponsors = document.getElementById('admin-stat-sponsors');
  var statTiers = document.getElementById('admin-stat-tiers');
  var statContributors = document.getElementById('admin-stat-contributors');
  var simCountInput = document.getElementById('admin-sim-count');
  var simBannerCheck = document.getElementById('admin-sim-banner');
  var openSimLink = document.getElementById('admin-open-sim');
  var form = document.getElementById('admin-contrib-form');
  var listEl = document.getElementById('admin-contrib-list');
  var feedbackEl = document.getElementById('admin-feedback');
  var copyJsonBtn = document.getElementById('admin-copy-json');
  var downloadJsonBtn = document.getElementById('admin-download-json');

  var contributors = [];

  function el(tag, className, text) {
    var node = document.createElement(tag);
    if (className) node.className = className;
    if (typeof text === 'string') node.textContent = text;
    return node;
  }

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

  function isOwner() {
    var user = window.tpAuth && typeof window.tpAuth.getUser === 'function' ? window.tpAuth.getUser() : null;
    if (!user || typeof user.handle !== 'string') return false;
    return user.handle.trim().toLowerCase() === OWNER_HANDLE;
  }

  function showFeedback(msg) {
    if (!feedbackEl) return;
    feedbackEl.textContent = msg;
    window.setTimeout(function () {
      if (feedbackEl.textContent === msg) feedbackEl.textContent = '';
    }, 2800);
  }

  function updateSimLink() {
    if (!openSimLink) return;
    var n = parseInt(simCountInput && simCountInput.value ? simCountInput.value : '10', 10);
    if (!Number.isFinite(n) || n < 1) n = 1;
    if (n > 24) n = 24;
    if (simCountInput) simCountInput.value = String(n);
    var url = '/patrocinadores?simular=' + n;
    if (simBannerCheck && simBannerCheck.checked) url += '&banner=1';
    openSimLink.href = url;
  }

  function buildJsonString() {
    var payload = {
      updatedAt: new Date().toISOString().slice(0, 10),
      contributors: contributors
    };
    return JSON.stringify(payload, null, 2) + '\n';
  }

  function renderContributorsList() {
    if (statContributors) statContributors.textContent = String(contributors.length);
    if (!listEl) return;
    listEl.replaceChildren();
    if (!contributors.length) {
      listEl.appendChild(el('p', 'sponsors-wall-sub', 'Nenhum contribuidor cadastrado ainda.'));
      return;
    }
    var frag = document.createDocumentFragment();
    contributors.forEach(function (item, idx) {
      var row = el('div', 'admin-contrib-row');
      var info = el('div', 'admin-contrib-info');
      info.appendChild(el('strong', '', item.name + ' (@' + item.login + ')'));
      info.appendChild(el('span', 'sponsors-wall-sub', item.role));
      row.appendChild(info);

      var actions = el('div', 'admin-contrib-actions');
      var upBtn = el('button', 'tool-btn', '↑');
      upBtn.type = 'button';
      upBtn.disabled = idx === 0;
      upBtn.setAttribute('aria-label', 'Mover para cima');
      upBtn.addEventListener('click', function () {
        var tmp = contributors[idx - 1];
        contributors[idx - 1] = contributors[idx];
        contributors[idx] = tmp;
        renderContributorsList();
      });

      var rmBtn = el('button', 'tool-btn admin-btn-danger', 'Remover');
      rmBtn.type = 'button';
      rmBtn.addEventListener('click', function () {
        contributors.splice(idx, 1);
        renderContributorsList();
        showFeedback('Contribuidor removido da prévia. Baixe o JSON para salvar no GitHub.');
      });

      actions.appendChild(upBtn);
      actions.appendChild(rmBtn);
      row.appendChild(actions);
      frag.appendChild(row);
    });
    listEl.appendChild(frag);
  }

  function syncAccess() {
    var allowed = isOwner();
    if (gateEl) gateEl.hidden = allowed;
    if (workspaceEl) workspaceEl.hidden = !allowed;
    if (!allowed && gateMsgEl) {
      var user = window.tpAuth && typeof window.tpAuth.getUser === 'function' ? window.tpAuth.getUser() : null;
      if (user && user.handle) {
        gateMsgEl.textContent = 'Você entrou como @' + user.handle + '. Este painel é exclusivo para @' + OWNER_HANDLE + '.';
      } else {
        gateMsgEl.textContent = 'Faça login com a conta GitHub @' + OWNER_HANDLE + ' no botão do canto superior esquerdo para acessar o painel.';
      }
    }
  }

  if (simCountInput) simCountInput.addEventListener('input', updateSimLink);
  if (simBannerCheck) simBannerCheck.addEventListener('change', updateSimLink);
  updateSimLink();

  if (form) {
    form.addEventListener('submit', function (ev) {
      ev.preventDefault();
      var rawLogin = (document.getElementById('contrib-login').value || '').trim().replace(/^@/, '');
      var rawName = (document.getElementById('contrib-name').value || '').trim();
      var rawRole = (document.getElementById('contrib-role').value || '').trim();
      var rawUrl = (document.getElementById('contrib-url').value || '').trim();
      if (!rawLogin || !/^[A-Za-z0-9-]+$/.test(rawLogin)) {
        showFeedback('Informe um @login válido do GitHub (letras, números e hífen).');
        return;
      }
      if (!rawRole) {
        showFeedback('Informe o papel ou área de contribuição.');
        return;
      }
      var safeHighlight = rawUrl ? safeHttpsUrl(rawUrl, '') : '';
      if (rawUrl && !safeHighlight) {
        showFeedback('O link opcional precisa começar com https://');
        return;
      }
      var entry = {
        login: rawLogin,
        name: rawName || rawLogin,
        role: rawRole,
        avatarUrl: 'https://github.com/' + encodeURIComponent(rawLogin) + '.png?size=96',
        profileUrl: 'https://github.com/' + encodeURIComponent(rawLogin),
        highlightUrl: safeHighlight
      };
      var existingIdx = contributors.findIndex(function (c) {
        return c.login.toLowerCase() === rawLogin.toLowerCase();
      });
      if (existingIdx >= 0) contributors[existingIdx] = entry;
      else contributors.push(entry);
      form.reset();
      renderContributorsList();
      showFeedback('Lista atualizada! Clique em "Baixar contributors.json" e faça commit no GitHub.');
    });
  }

  if (copyJsonBtn) {
    copyJsonBtn.addEventListener('click', function () {
      var jsonStr = buildJsonString();
      if (!navigator.clipboard) {
        showFeedback('Não foi possível copiar automaticamente; use "Baixar contributors.json".');
        return;
      }
      navigator.clipboard.writeText(jsonStr).then(function () {
        showFeedback('JSON copiado para a área de transferência!');
      }).catch(function () {
        showFeedback('Não foi possível copiar; use "Baixar contributors.json".');
      });
    });
  }

  if (downloadJsonBtn) {
    downloadJsonBtn.addEventListener('click', function () {
      var blob = new Blob([buildJsonString()], { type: 'application/json;charset=utf-8' });
      var url = URL.createObjectURL(blob);
      var a = document.createElement('a');
      a.href = url;
      a.download = 'contributors.json';
      document.body.appendChild(a);
      a.click();
      a.remove();
      window.setTimeout(function () { URL.revokeObjectURL(url); }, 1000);
      showFeedback('Arquivo contributors.json baixado!');
    });
  }

  fetch('./sponsors.json', { cache: 'no-store' })
    .then(function (r) { return r.ok ? r.json() : null; })
    .then(function (data) {
      if (!data) return;
      if (statSponsors) statSponsors.textContent = String(Array.isArray(data.sponsors) ? data.sponsors.length : 0);
      if (statTiers) statTiers.textContent = String(Array.isArray(data.tiers) ? data.tiers.length : 0);
    })
    .catch(function () {});

  fetch('./contributors.json', { cache: 'no-store' })
    .then(function (r) { return r.ok ? r.json() : null; })
    .then(function (data) {
      contributors = data && Array.isArray(data.contributors) ? data.contributors.slice() : [];
      renderContributorsList();
    })
    .catch(function () {
      contributors = [];
      renderContributorsList();
    });

  document.addEventListener('tp:authchange', syncAccess);
  syncAccess();
})();
