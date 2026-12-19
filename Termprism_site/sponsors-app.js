(function () {
  'use strict';

  var SPONSOR_URL = 'https://github.com/sponsors/inrryoff';
  var grid = document.getElementById('sponsors-grid');
  var statusEl = document.getElementById('sponsors-count');
  var updatedEl = document.getElementById('sponsors-updated');

  if (!grid) return;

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

  function formatDate(iso) {
    if (!iso || typeof iso !== 'string') return '';
    var d = new Date(iso);
    if (Number.isNaN(d.getTime())) return '';
    try {
      return d.toLocaleDateString('pt-BR', {
        day: '2-digit',
        month: 'short',
        year: 'numeric'
      });
    } catch (_err) {
      return '';
    }
  }

  function el(tag, className, text) {
    var node = document.createElement(tag);
    if (className) node.className = className;
    if (typeof text === 'string') node.textContent = text;
    return node;
  }

  function renderEmptyState() {
    grid.replaceChildren();
    var card = el('div', 'sponsor-empty');
    card.appendChild(el('h3', 'sponsor-empty-title', 'Ainda não há patrocinadores por aqui'));
    card.appendChild(
      el(
        'p',
        'sponsor-empty-desc',
        'Seja o primeiro a apoiar o Termprism. Assim que a contribuição for confirmada, sua foto de perfil e o apoio escolhido aparecem automaticamente aqui.'
      )
    );
    var cta = el('a', 'btn-primary', 'Patrocinar no GitHub');
    cta.href = SPONSOR_URL;
    cta.target = '_blank';
    cta.rel = 'noopener noreferrer';
    card.appendChild(cta);
    grid.appendChild(card);
  }

  function renderSponsorCard(item) {
    var login = typeof item.login === 'string' && item.login.trim() ? item.login.trim() : 'apoiador';
    var name = typeof item.name === 'string' && item.name.trim() ? item.name.trim() : login;
    var profileUrl = safeHttpsUrl(item.profileUrl, 'https://github.com/' + encodeURIComponent(login));
    var avatarUrl = safeHttpsUrl(item.avatarUrl, '');
    var tierName = typeof item.tierName === 'string' && item.tierName.trim() ? item.tierName.trim() : 'Apoio ao Termprism';
    var amount = typeof item.amountUsd === 'number' && Number.isFinite(item.amountUsd) && item.amountUsd > 0
      ? '$' + item.amountUsd
      : '';
    var kindLabel = item.isOneTime === true ? 'Pagamento único' : 'Apoio mensal';
    var dateStr = formatDate(item.createdAt);

    var card = el('article', 'sponsor-card');

    var head = el('div', 'sponsor-card-head');
    if (avatarUrl) {
      var img = el('img', 'sponsor-avatar');
      img.src = avatarUrl;
      img.alt = 'Foto de perfil de @' + login;
      img.width = 56;
      img.height = 56;
      img.loading = 'lazy';
      img.decoding = 'async';
      head.appendChild(img);
    } else {
      head.appendChild(el('div', 'sponsor-avatar sponsor-avatar-fallback', login.slice(0, 1).toUpperCase()));
    }

    var identity = el('div', 'sponsor-identity');
    var nameLink = el('a', 'sponsor-name', name);
    nameLink.href = profileUrl;
    nameLink.target = '_blank';
    nameLink.rel = 'noopener noreferrer';
    identity.appendChild(nameLink);
    identity.appendChild(el('span', 'sponsor-handle', '@' + login));
    head.appendChild(identity);
    card.appendChild(head);

    var tierBox = el('div', 'sponsor-tier-box');
    tierBox.appendChild(el('span', 'sponsor-tier-label', tierName));
    if (amount) {
      tierBox.appendChild(el('span', 'sponsor-tier-amount', amount));
    }
    card.appendChild(tierBox);

    var metaText = dateStr ? kindLabel + ' · ' + dateStr : kindLabel;
    card.appendChild(el('p', 'sponsor-meta', metaText));

    return card;
  }

  function renderSponsors(data) {
    var list = data && Array.isArray(data.sponsors) ? data.sponsors : [];
    var count = list.length;

    if (statusEl) {
      if (count === 0) {
        statusEl.textContent = 'Nenhum patrocinador ainda';
      } else if (count === 1) {
        statusEl.textContent = '1 patrocinador apoiando o projeto';
      } else {
        statusEl.textContent = count + ' patrocinadores apoiando o projeto';
      }
    }

    if (updatedEl && data && data.updatedAt) {
      var formatted = formatDate(data.updatedAt);
      if (formatted) {
        updatedEl.textContent = 'Atualizado em ' + formatted;
      }
    }

    if (count === 0) {
      renderEmptyState();
      return;
    }

    grid.replaceChildren();
    var frag = document.createDocumentFragment();
    list.forEach(function (item) {
      if (item && typeof item === 'object') {
        frag.appendChild(renderSponsorCard(item));
      }
    });
    grid.appendChild(frag);
  }

  fetch('./sponsors.json', { cache: 'no-store' })
    .then(function (resp) {
      if (!resp.ok) throw new Error('HTTP ' + resp.status);
      return resp.json();
    })
    .then(renderSponsors)
    .catch(function () {
      if (statusEl) statusEl.textContent = 'Nenhum patrocinador ainda';
      renderEmptyState();
    });
})();
