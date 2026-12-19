#!/usr/bin/env python3
"""Sincroniza patrocinadores, planos (tiers) e badge JSON a partir do GitHub Sponsors.

Estratégia:
- Apoiadores (mural):
  1. Se SPONSORS_TOKEN (PAT com read:user) estiver definido, usa GraphQL
     viewer.sponsorshipsAsMaintainer (inclui ativos e pagamentos únicos).
  2. Fallback: GITHUB_TOKEN via GraphQL user.sponsors (ativos públicos).
- Planos / Tiers (seção "Formas de apoiar"):
  1. Tenta GraphQL user.sponsorsListing.tiers (requer token).
  2. Fallback: lê diretamente as páginas públicas /sponsors/<login>?frequency=...
     para manter títulos, valores, descrições e links sincronizados mesmo sem PAT.
- Preserva os dados existentes em sponsors.json se alguma consulta falhar.
"""

from __future__ import annotations

import html as html_lib
import json
import os
import re
import sys
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

OWNER_LOGIN = os.environ.get("SPONSORS_LOGIN", "inrryoff").strip() or "inrryoff"
SITE_DIR = Path("Termprism_site")
SPONSORS_JSON = SITE_DIR / "sponsors.json"
BADGE_JSON = SITE_DIR / "sponsors-badge.json"
GRAPHQL_URL = "https://api.github.com/graphql"
USER_AGENT = "termprism-sponsors-sync"

QUERY_MAINTAINER = """
query($after: String) {
  viewer {
    sponsorshipsAsMaintainer(first: 100, after: $after, activeOnly: false, includePrivate: false) {
      pageInfo {
        hasNextPage
        endCursor
      }
      nodes {
        createdAt
        isOneTimePayment
        sponsorEntity {
          __typename
          ... on User { login name avatarUrl url }
          ... on Organization { login name avatarUrl url }
        }
        tier {
          name
          monthlyPriceInDollars
          isOneTime
        }
      }
    }
  }
}
"""

QUERY_PUBLIC = """
query($login: String!, $after: String) {
  user(login: $login) {
    sponsors(first: 100, after: $after) {
      pageInfo {
        hasNextPage
        endCursor
      }
      nodes {
        __typename
        ... on User { login name avatarUrl url }
        ... on Organization { login name avatarUrl url }
      }
    }
  }
}
"""

QUERY_TIERS = """
query($login: String!) {
  user(login: $login) {
    sponsorsListing {
      tiers(first: 50, orderBy: { field: MONTHLY_PRICE_IN_CENTS, direction: ASC }) {
        nodes {
          id
          name
          description
          monthlyPriceInDollars
          isOneTime
          isCustomAmount
        }
      }
    }
  }
}
"""


def _safe_https(url: str | None) -> str:
    if not url or not isinstance(url, str):
        return ""
    value = url.strip()
    return value if value.startswith("https://") else ""


def _strip_tags(fragment: str) -> str:
    text = re.sub(r"<br\s*/?>", " ", fragment, flags=re.I)
    text = re.sub(r"<[^>]+>", " ", text)
    return " ".join(html_lib.unescape(text).split())


def _split_markdown_tier(raw_desc: str, fallback_title: str) -> tuple[str, str]:
    lines = [ln.strip() for ln in (raw_desc or "").splitlines() if ln.strip()]
    title = ""
    body_lines: list[str] = []
    for ln in lines:
        if not title and ln.startswith("#"):
            title = re.sub(r"^#+\s*", "", ln).strip()
        else:
            cleaned = re.sub(r"^[-*]\s+", "", ln)
            cleaned = re.sub(r"\*\*(.+?)\*\*", r"\1", cleaned)
            cleaned = re.sub(r"\*(.+?)\*", r"\1", cleaned)
            cleaned = re.sub(r"`(.+?)`", r"\1", cleaned)
            cleaned = re.sub(r"\[([^\]]+)\]\([^)]+\)", r"\1", cleaned)
            cleaned = " ".join(cleaned.split())
            if cleaned:
                body_lines.append(cleaned)
    return (title or fallback_title), " ".join(body_lines)


def _graphql(token: str, query: str, variables: dict[str, object]) -> dict[str, object]:
    payload = json.dumps({"query": query, "variables": variables}).encode("utf-8")
    req = urllib.request.Request(
        GRAPHQL_URL,
        data=payload,
        headers={
            "Authorization": f"Bearer {token}",
            "Content-Type": "application/json",
            "User-Agent": USER_AGENT,
        },
        method="POST",
    )
    with urllib.request.urlopen(req, timeout=25) as resp:
        data = json.loads(resp.read().decode("utf-8"))
    if data.get("errors"):
        messages = "; ".join(str(err.get("message", err)) for err in data["errors"])
        raise RuntimeError(f"GraphQL error: {messages}")
    return data.get("data") or {}


def _fetch_maintainer_sponsors(token: str) -> list[dict[str, object]]:
    items: list[dict[str, object]] = []
    seen: set[tuple[str, str, str]] = set()
    after: str | None = None

    while True:
        data = _graphql(token, QUERY_MAINTAINER, {"after": after})
        conn = (data.get("viewer") or {}).get("sponsorshipsAsMaintainer") or {}
        for node in conn.get("nodes") or []:
            if not isinstance(node, dict):
                continue
            entity = node.get("sponsorEntity") or {}
            login = str(entity.get("login") or "").strip()
            if not login:
                continue
            tier = node.get("tier") or {}
            tier_name = str(tier.get("name") or "").strip() or "Apoio ao Termprism"
            amount = tier.get("monthlyPriceInDollars")
            created_at = str(node.get("createdAt") or "").strip()
            is_one_time = bool(node.get("isOneTimePayment") or tier.get("isOneTime"))
            dedup_key = (login.lower(), tier_name.lower(), created_at)
            if dedup_key in seen:
                continue
            seen.add(dedup_key)
            items.append(
                {
                    "login": login,
                    "name": str(entity.get("name") or login).strip(),
                    "avatarUrl": _safe_https(entity.get("avatarUrl")),
                    "profileUrl": _safe_https(entity.get("url")) or f"https://github.com/{login}",
                    "tierName": tier_name,
                    "amountUsd": int(amount) if isinstance(amount, (int, float)) and amount > 0 else None,
                    "isOneTime": is_one_time,
                    "createdAt": created_at or None,
                }
            )
        page_info = conn.get("pageInfo") or {}
        if not page_info.get("hasNextPage"):
            break
        after = page_info.get("endCursor")
        if not after:
            break

    items.sort(key=lambda x: str(x.get("createdAt") or ""), reverse=True)
    return items


def _fetch_public_sponsors(token: str) -> list[dict[str, object]]:
    items: list[dict[str, object]] = []
    seen: set[str] = set()
    after: str | None = None

    while True:
        data = _graphql(token, QUERY_PUBLIC, {"login": OWNER_LOGIN, "after": after})
        conn = (data.get("user") or {}).get("sponsors") or {}
        for entity in conn.get("nodes") or []:
            if not isinstance(entity, dict):
                continue
            login = str(entity.get("login") or "").strip()
            if not login or login.lower() in seen:
                continue
            seen.add(login.lower())
            items.append(
                {
                    "login": login,
                    "name": str(entity.get("name") or login).strip(),
                    "avatarUrl": _safe_https(entity.get("avatarUrl")),
                    "profileUrl": _safe_https(entity.get("url")) or f"https://github.com/{login}",
                    "tierName": "GitHub Sponsor",
                    "amountUsd": None,
                    "isOneTime": False,
                    "createdAt": None,
                }
            )
        page_info = conn.get("pageInfo") or {}
        if not page_info.get("hasNextPage"):
            break
        after = page_info.get("endCursor")
        if not after:
            break

    return items


def _fetch_tiers_graphql(token: str) -> list[dict[str, object]]:
    data = _graphql(token, QUERY_TIERS, {"login": OWNER_LOGIN})
    listing = (data.get("user") or {}).get("sponsorsListing") or {}
    nodes = (listing.get("tiers") or {}).get("nodes") or []
    tiers: list[dict[str, object]] = []
    for node in nodes:
        if not isinstance(node, dict) or node.get("isCustomAmount"):
            continue
        amount = node.get("monthlyPriceInDollars")
        if not isinstance(amount, (int, float)) or amount <= 0:
            continue
        is_one_time = bool(node.get("isOneTime"))
        fallback_title = str(node.get("name") or f"${int(amount)}").strip()
        title, description = _split_markdown_tier(str(node.get("description") or ""), fallback_title)
        freq = "one-time" if is_one_time else "recurring"
        tiers.append(
            {
                "id": str(node.get("id") or f"{freq}-{int(amount)}"),
                "title": title,
                "description": description,
                "amountUsd": int(amount),
                "isOneTime": is_one_time,
                "url": f"https://github.com/sponsors/{OWNER_LOGIN}?frequency={freq}",
            }
        )
    tiers.sort(key=lambda t: (bool(t.get("isOneTime")), int(t.get("amountUsd") or 0)))
    return tiers


def _parse_tiers_html(raw: str, is_one_time: bool) -> list[dict[str, object]]:
    freq = "one-time" if is_one_time else "recurring"
    chunks = re.split(r'(?=<h[34][^>]*>[^<]*\$\d+)', raw)
    tiers: list[dict[str, object]] = []
    for chunk in chunks[1:]:
        m_price = re.search(r'<h[34][^>]*>[^<]*\$(\d+)[^<]*</h[34]>', chunk)
        if not m_price:
            continue
        amount = int(m_price.group(1))
        m_tid = re.search(r'tier_id(?:=|%3D)(\d+)', chunk)
        tier_id = m_tid.group(1) if m_tid else f"{freq}-{amount}"
        m_body = re.search(r'<div class="markdown-body[^"]*"[^>]*>(.*?)</div>', chunk, flags=re.S)
        body_html = m_body.group(1) if m_body else ""
        m_title = re.search(r'<h[1-6][^>]*>(.*?)</h[1-6]>', body_html, flags=re.S)
        title = _strip_tags(m_title.group(1)) if m_title else f"${amount}"
        if m_title:
            body_html = body_html.replace(m_title.group(0), "", 1)
        desc = _strip_tags(body_html)
        if m_tid:
            url = f"https://github.com/sponsors/{OWNER_LOGIN}/sponsorships?tier_id={tier_id}&preview=false"
        else:
            url = f"https://github.com/sponsors/{OWNER_LOGIN}?frequency={freq}"
        tiers.append(
            {
                "id": str(tier_id),
                "title": title,
                "description": desc,
                "amountUsd": amount,
                "isOneTime": is_one_time,
                "url": url,
            }
        )
    tiers.sort(key=lambda t: int(t.get("amountUsd") or 0))
    return tiers


def _fetch_tiers_public_html() -> list[dict[str, object]]:
    tiers: list[dict[str, object]] = []
    for freq, is_one_time in (("recurring", False), ("one-time", True)):
        url = f"https://github.com/sponsors/{urllib.parse.quote(OWNER_LOGIN)}?frequency={freq}"
        req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
        with urllib.request.urlopen(req, timeout=20) as resp:
            raw = resp.read().decode("utf-8", errors="ignore")
        tiers.extend(_parse_tiers_html(raw, is_one_time))
    return tiers


def _read_existing() -> dict[str, object]:
    if not SPONSORS_JSON.is_file():
        return {}
    try:
        data = json.loads(SPONSORS_JSON.read_text(encoding="utf-8"))
        return data if isinstance(data, dict) else {}
    except (ValueError, OSError):
        return {}


def _write_outputs(sponsors: list[dict[str, object]], tiers: list[dict[str, object]]) -> None:
    count = len(sponsors)
    now_iso = datetime.now(timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z")
    SITE_DIR.mkdir(parents=True, exist_ok=True)

    existing = _read_existing()
    existing_sponsors = existing.get("sponsors") if isinstance(existing.get("sponsors"), list) else []
    existing_tiers = existing.get("tiers") if isinstance(existing.get("tiers"), list) else []

    if existing_sponsors != sponsors or existing_tiers != tiers or not SPONSORS_JSON.is_file():
        payload = {
            "updatedAt": now_iso,
            "count": count,
            "sponsors": sponsors,
            "tiers": tiers,
        }
        SPONSORS_JSON.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        print(f"[sponsors-sync] {SPONSORS_JSON} atualizado ({count} patrocinador(es), {len(tiers)} plano(s)).")
    else:
        print(f"[sponsors-sync] Sem mudanças ({count} patrocinador(es), {len(tiers)} plano(s)).")

    badge = {
        "schemaVersion": 1,
        "label": "patrocinadores",
        "message": str(count),
        "color": "00e5b0" if count > 0 else "64748b",
    }
    badge_text = json.dumps(badge, ensure_ascii=False, indent=2) + "\n"
    if not BADGE_JSON.is_file() or BADGE_JSON.read_text(encoding="utf-8") != badge_text:
        BADGE_JSON.write_text(badge_text, encoding="utf-8")
        print(f"[sponsors-sync] {BADGE_JSON} atualizado ({count}).")


def main() -> int:
    sponsors_token = os.environ.get("SPONSORS_TOKEN", "").strip()
    gh_token = os.environ.get("GITHUB_TOKEN", "").strip()
    existing = _read_existing()

    sponsors: list[dict[str, object]] | None = None
    if sponsors_token:
        try:
            sponsors = _fetch_maintainer_sponsors(sponsors_token)
        except (urllib.error.URLError, RuntimeError, ValueError) as exc:
            print(f"[sponsors-sync] Aviso: falha com SPONSORS_TOKEN ({exc}).", file=sys.stderr)
    if sponsors is None and gh_token:
        try:
            sponsors = _fetch_public_sponsors(gh_token)
        except (urllib.error.URLError, RuntimeError, ValueError) as exc:
            print(f"[sponsors-sync] Aviso: falha com GITHUB_TOKEN ({exc}).", file=sys.stderr)
    if sponsors is None:
        sponsors = list(existing.get("sponsors") or []) if isinstance(existing.get("sponsors"), list) else []

    tiers: list[dict[str, object]] | None = None
    # Tenta primeiro a página pública (inclui tier_id exato e ambos mensais/únicos sem depender de escopo).
    try:
        public_tiers = _fetch_tiers_public_html()
        if public_tiers:
            tiers = public_tiers
    except (urllib.error.URLError, ValueError, OSError) as exc:
        print(f"[sponsors-sync] Aviso: falha ao ler planos públicos ({exc}).", file=sys.stderr)

    if tiers is None:
        for tok in (sponsors_token, gh_token):
            if not tok:
                continue
            try:
                gql_tiers = _fetch_tiers_graphql(tok)
                if gql_tiers:
                    tiers = gql_tiers
                    break
            except (urllib.error.URLError, RuntimeError, ValueError) as exc:
                print(f"[sponsors-sync] Aviso: falha ao ler tiers GraphQL ({exc}).", file=sys.stderr)

    if tiers is None:
        tiers = list(existing.get("tiers") or []) if isinstance(existing.get("tiers"), list) else []

    _write_outputs(sponsors, tiers)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
