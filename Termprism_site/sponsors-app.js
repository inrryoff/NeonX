(function () {
  'use strict';

  var SPONSOR_URL = 'https://github.com/sponsors/inrryoff';
  var toggleBtn = document.getElementById('sponsor-toggle-btn');
  var closeBtn = document.getElementById('sponsor-close-btn');
  var embedPanel = document.getElementById('sponsor-embed-panel');
  var grid = document.getElementById('sponsors-grid');
  var statusEl = document.getElementById('sponsors-count');
  var updatedEl = document.getElementById('sponsors-updated');
  var tiersGrid = document.getElementById('sponsor-tiers-grid');
  var tiersSubEl = document.getElementById('sponsors-tiers-sub');
  var tierFilterButtons = document.querySelectorAll('[data-tier-filter]');
  var allTiers = [];
  var activeTierFilter = 'all';
  var lastSponsorsData = null;

  function prefersReducedMotion() {
    try {
      return window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
    } catch (_err) {
      return false;
    }
  }

  var sponsorIframe = document.getElementById('sponsor-embed-iframe');
  var sponsorFrameWrap = document.getElementById('sponsor-embed-frame-wrap');
  var sponsorConsentGate = document.getElementById('sponsor-consent-gate');
  var sponsorAllowBtn = document.getElementById('sponsor-allow-embed-btn');

  function syncSponsorIframeConsent() {
    if (!sponsorIframe || !sponsorFrameWrap || !sponsorConsentGate) return;
    var allowed = Boolean(window.tpConsent && typeof window.tpConsent.hasExternal === 'function' && window.tpConsent.hasExternal());
    if (allowed) {
      var targetSrc = sponsorIframe.getAttribute('data-src');
      if (targetSrc && sponsorIframe.getAttribute('src') !== targetSrc) {
        sponsorIframe.setAttribute('src', targetSrc);
      }
      sponsorFrameWrap.hidden = false;
      sponsorConsentGate.hidden = true;
    } else {
      if (sponsorIframe.hasAttribute('src')) {
        sponsorIframe.removeAttribute('src');
      }
      sponsorFrameWrap.hidden = true;
      sponsorConsentGate.hidden = false;
    }
  }

  if (sponsorAllowBtn) {
    sponsorAllowBtn.addEventListener('click', function () {
      if (window.tpConsent && typeof window.tpConsent.setExternal === 'function') {
        window.tpConsent.setExternal(true);
      }
      syncSponsorIframeConsent();
    });
  }

  document.addEventListener('tp:consentchange', syncSponsorIframeConsent);
  syncSponsorIframeConsent();

  function setSponsorPanelOpen(open, shouldScroll) {
    if (!toggleBtn || !embedPanel) return;
    toggleBtn.setAttribute('aria-expanded', open ? 'true' : 'false');
    embedPanel.hidden = !open;
    if (open) syncSponsorIframeConsent();
    if (open && shouldScroll) {
      embedPanel.scrollIntoView({
        behavior: prefersReducedMotion() ? 'auto' : 'smooth',
        block: 'nearest'
      });
    }
  }

  if (toggleBtn && embedPanel) {
    toggleBtn.addEventListener('click', function () {
      var isOpen = toggleBtn.getAttribute('aria-expanded') === 'true';
      setSponsorPanelOpen(!isOpen, !isOpen);
    });
    if (closeBtn) {
      closeBtn.addEventListener('click', function () {
        setSponsorPanelOpen(false, false);
        toggleBtn.focus();
      });
    }
    document.addEventListener('keydown', function (event) {
      if (event.key === 'Escape' && !embedPanel.hidden) {
        setSponsorPanelOpen(false, false);
        toggleBtn.focus();
      }
    });
    document.addEventListener('click', function (event) {
      var trigger = event.target && event.target.closest ? event.target.closest('[data-open-sponsor-card]') : null;
      if (!trigger) return;
      event.preventDefault();
      setSponsorPanelOpen(true, true);
    });
    if (window.location.hash === '#patrocinar') {
      setSponsorPanelOpen(true, true);
    }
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

  function getAuthUser() {
    if (window.tpAuth && typeof window.tpAuth.getUser === 'function') {
      return window.tpAuth.getUser();
    }
    return null;
  }

  function appendAvatar(container, avatarUrl, altText, imgClass, fallbackClass, initial, size) {
    if (!avatarUrl) {
      container.appendChild(el('div', fallbackClass, initial));
      return;
    }
    var img = el('img', imgClass);
    img.src = avatarUrl;
    img.alt = altText;
    img.width = size;
    img.height = size;
    img.loading = 'lazy';
    img.decoding = 'async';
    img.referrerPolicy = 'no-referrer';
    img.addEventListener('error', function () {
      if (img.parentNode === container) {
        container.replaceChild(el('div', fallbackClass, initial), img);
      }
    });
    container.appendChild(img);
  }

  function renderEmptyState() {
    if (!grid) return;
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
    var cta = el('a', 'btn-primary', 'Patrocinar o projeto');
    cta.href = SPONSOR_URL;
    cta.target = '_blank';
    cta.rel = 'noopener noreferrer';
    cta.setAttribute('data-open-sponsor-card', '');
    card.appendChild(cta);
    grid.appendChild(card);
  }

  function renderPersonalBanner(item, authUser) {
    var login = typeof item.login === 'string' && item.login.trim()
      ? item.login.trim()
      : (authUser && authUser.handle ? authUser.handle : 'apoiador');
    var name = typeof item.name === 'string' && item.name.trim()
      ? item.name.trim()
      : (authUser && authUser.displayName ? authUser.displayName : login);
    var profileUrl = safeHttpsUrl(item.profileUrl, 'https://github.com/' + encodeURIComponent(login));
    var avatarUrl = safeHttpsUrl(item.avatarUrl, safeHttpsUrl(authUser && authUser.photoURL, ''));
    var tierName = typeof item.tierName === 'string' && item.tierName.trim() ? item.tierName.trim() : 'Apoio ao Termprism';
    var amount = typeof item.amountUsd === 'number' && Number.isFinite(item.amountUsd) && item.amountUsd > 0
      ? '$' + item.amountUsd
      : '';
    var kindLabel = item.isOneTime === true ? 'Pagamento único' : 'Apoio mensal';
    var dateStr = formatDate(item.createdAt);

    var banner = el('article', 'sponsor-personal-banner');
    banner.setAttribute('aria-label', 'Destaque pessoal do patrocinador ' + name);

    var left = el('div', 'sponsor-personal-main');
    appendAvatar(
      left,
      avatarUrl,
      'Foto de perfil de @' + login,
      'sponsor-personal-avatar',
      'sponsor-personal-avatar sponsor-avatar-fallback',
      login.slice(0, 1).toUpperCase(),
      72
    );

    var copy = el('div', 'sponsor-personal-copy');
    copy.appendChild(el('span', 'sponsor-personal-kicker', 'Você é patrocinador · em destaque para sua conta'));
    copy.appendChild(el('h3', 'sponsor-personal-title', 'Obrigado, ' + name + ' (@' + login + ')!'));
    copy.appendChild(
      el(
        'p',
        'sponsor-personal-desc',
        'Seu apoio ajuda a manter o Termprism aberto, rápido e evoluindo. Este banner exclusivo aparece no topo só para você.'
      )
    );

    var metaRow = el('div', 'sponsor-personal-meta');
    metaRow.appendChild(el('span', '', dateStr ? kindLabel + ' · ' + dateStr : kindLabel));
    var sep = el('span', 'sponsor-personal-sep', '·');
    sep.setAttribute('aria-hidden', 'true');
    metaRow.appendChild(sep);
    var link = el('a', 'sponsor-personal-link', 'Ver perfil no GitHub ↗');
    link.href = profileUrl;
    link.target = '_blank';
    link.rel = 'noopener noreferrer';
    metaRow.appendChild(link);
    copy.appendChild(metaRow);
    left.appendChild(copy);
    banner.appendChild(left);

    var side = el('div', 'sponsor-personal-tier');
    side.appendChild(el('span', 'sponsor-personal-tier-tag', 'Seu plano'));
    side.appendChild(el('strong', 'sponsor-tier-label', tierName));
    if (amount) {
      side.appendChild(el('span', 'sponsor-personal-amount', item.isOneTime === true ? amount : amount + '/mês'));
    }
    banner.appendChild(side);

    return banner;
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
    appendAvatar(
      head,
      avatarUrl,
      'Foto de perfil de @' + login,
      'sponsor-avatar',
      'sponsor-avatar sponsor-avatar-fallback',
      login.slice(0, 1).toUpperCase(),
      56
    );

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
    lastSponsorsData = data || { sponsors: [], tiers: [] };
    var list = data && Array.isArray(data.sponsors) ? data.sponsors : [];
    var validList = list.filter(function (item) {
      return item && typeof item === 'object';
    });
    var count = validList.length;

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

    if (!grid) return;

    if (count === 0) {
      renderEmptyState();
      return;
    }

    var authUser = getAuthUser();
    var authHandle = authUser && typeof authUser.handle === 'string'
      ? authUser.handle.trim().toLowerCase()
      : '';

    var personalMatch = null;
    var others = [];
    validList.forEach(function (item) {
      var login = typeof item.login === 'string' ? item.login.trim().toLowerCase() : '';
      if (!personalMatch && authHandle && login && login === authHandle) {
        personalMatch = item;
      } else {
        others.push(item);
      }
    });

    grid.replaceChildren();
    var frag = document.createDocumentFragment();
    if (personalMatch) {
      frag.appendChild(renderPersonalBanner(personalMatch, authUser));
    }
    others.forEach(function (item) {
      frag.appendChild(renderSponsorCard(item));
    });
    grid.appendChild(frag);
  }

  function renderTiersEmpty() {
    if (!tiersGrid) return;
    tiersGrid.replaceChildren();
    var box = el('div', 'sponsor-empty');
    box.appendChild(el('h3', 'sponsor-empty-title', 'Nenhum plano encontrado nesta categoria'));
    box.appendChild(
      el(
        'p',
        'sponsor-empty-desc',
        'Os planos são sincronizados automaticamente do GitHub Sponsors. Você também pode conferir todas as opções diretamente lá.'
      )
    );
    var cta = el('a', 'btn-primary', 'Abrir no GitHub Sponsors');
    cta.href = SPONSOR_URL;
    cta.target = '_blank';
    cta.rel = 'noopener noreferrer';
    box.appendChild(cta);
    tiersGrid.appendChild(box);
  }

  function renderTierCard(item) {
    var amount = typeof item.amountUsd === 'number' && Number.isFinite(item.amountUsd) && item.amountUsd > 0
      ? '$' + item.amountUsd
      : '';
    var isOneTime = item.isOneTime === true;
    var kindLabel = isOneTime ? 'Único' : 'Mensal';
    var priceLabel = isOneTime ? amount : (amount ? amount + '/mês' : '');
    var title = typeof item.title === 'string' && item.title.trim() ? item.title.trim() : 'Apoio ao Termprism';
    var description = typeof item.description === 'string' ? item.description.trim() : '';
    var fallbackUrl = SPONSOR_URL + '?frequency=' + (isOneTime ? 'one-time' : 'recurring');
    var href = safeHttpsUrl(item.url, fallbackUrl);

    var card = el('a', 'sponsor-tier-card');
    card.href = href;
    card.target = '_blank';
    card.rel = 'noopener noreferrer';

    var top = el('div', 'sponsor-tier-top');
    top.appendChild(el('span', 'sponsor-tier-price', priceLabel || 'Apoiar'));
    top.appendChild(el('span', 'sponsor-tier-kind', kindLabel));
    card.appendChild(top);

    card.appendChild(el('h3', '', title));
    if (description) {
      card.appendChild(el('p', '', description));
    }

    return card;
  }

  function renderTiers() {
    if (!tiersGrid) return;
    var filtered = allTiers.filter(function (item) {
      if (!item || typeof item !== 'object') return false;
      if (activeTierFilter === 'recurring') return item.isOneTime !== true;
      if (activeTierFilter === 'one-time') return item.isOneTime === true;
      return true;
    });

    if (tiersSubEl) {
      if (allTiers.length === 0) {
        tiersSubEl.textContent = 'Planos gerenciados diretamente no GitHub Sponsors.';
      } else {
        var recurringCount = allTiers.filter(function (t) { return t && t.isOneTime !== true; }).length;
        var oneTimeCount = allTiers.length - recurringCount;
        tiersSubEl.textContent =
          'Sincronizados automaticamente do GitHub Sponsors (' +
          recurringCount + ' mensais · ' + oneTimeCount + ' únicos).';
      }
    }

    if (filtered.length === 0) {
      renderTiersEmpty();
      return;
    }

    tiersGrid.replaceChildren();
    var frag = document.createDocumentFragment();
    filtered.forEach(function (item) {
      frag.appendChild(renderTierCard(item));
    });
    tiersGrid.appendChild(frag);
  }

  Array.prototype.forEach.call(tierFilterButtons, function (btn) {
    btn.addEventListener('click', function () {
      var mode = btn.getAttribute('data-tier-filter') || 'all';
      activeTierFilter = mode;
      Array.prototype.forEach.call(tierFilterButtons, function (other) {
        var selected = other === btn;
        other.classList.toggle('is-active', selected);
        other.setAttribute('aria-pressed', selected ? 'true' : 'false');
      });
      renderTiers();
    });
  });

  document.addEventListener('tp:authchange', function () {
    if (lastSponsorsData) renderSponsors(lastSponsorsData);
  });

  if (!grid && !tiersGrid) return;

  fetch('./sponsors.json', { cache: 'no-store' })
    .then(function (resp) {
      if (!resp.ok) throw new Error('HTTP ' + resp.status);
      return resp.json();
    })
    .then(function (data) {
      renderSponsors(data);
      allTiers = data && Array.isArray(data.tiers) ? data.tiers : [];
      renderTiers();
    })
    .catch(function () {
      if (statusEl) statusEl.textContent = 'Nenhum patrocinador ainda';
      renderEmptyState();
      renderTiers();
    });
})();
