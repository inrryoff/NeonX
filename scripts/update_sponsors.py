#!/usr/bin/env python3
"""Sync public GitHub Sponsors into Termprism_site/sponsors.json and sponsors-badge.json.

Token priority:
1. SPONSORS_TOKEN (recommended PAT with read:user): fetches active AND one-time
   sponsorships including exact tier name, price, and avatar via sponsorshipsAsMaintainer.
2. GITHUB_TOKEN (fallback): fetches active public sponsors (avatar, login, name).
"""

from __future__ import annotations

import json
import os
import sys
import urllib.error
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

OWNER_LOGIN = os.environ.get("SPONSORS_LOGIN", "inrryoff").strip() or "inrryoff"
SITE_DIR = Path(__file__).resolve().parent.parent / "Termprism_site"
SPONSORS_JSON = SITE_DIR / "sponsors.json"
BADGE_JSON = SITE_DIR / "sponsors-badge.json"
GRAPHQL_URL = "https://api.github.com/graphql"

QUERY_MAINTAINER = """
query($after: String) {
  viewer {
    sponsorshipsAsMaintainer(
      includePrivate: false
      activeOnly: false
      first: 100
      after: $after
      orderBy: { field: CREATED_AT, direction: DESC }
    ) {
      pageInfo {
        hasNextPage
        endCursor
      }
      nodes {
        createdAt
        isActive
        isOneTimePayment
        sponsorEntity {
          __typename
          ... on User {
            login
            name
            avatarUrl(size: 160)
            url
          }
          ... on Organization {
            login
            name
            avatarUrl(size: 160)
            url
          }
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
        ... on User {
          login
          name
          avatarUrl(size: 160)
          url
        }
        ... on Organization {
          login
          name
          avatarUrl(size: 160)
          url
        }
      }
    }
  }
}
"""


def _safe_https(url: object) -> str:
    if isinstance(url, str) and url.startswith("https://"):
        return url
    return ""


def _graphql(token: str, query: str, variables: dict[str, object]) -> dict[str, object]:
    payload = json.dumps({"query": query, "variables": variables}).encode("utf-8")
    req = urllib.request.Request(
        GRAPHQL_URL,
        data=payload,
        headers={
            "Authorization": f"Bearer {token}",
            "Content-Type": "application/json",
            "Accept": "application/json",
            "User-Agent": "Termprism-Sponsors-Sync",
        },
        method="POST",
    )
    with urllib.request.urlopen(req, timeout=20) as resp:
        data = json.loads(resp.read().decode("utf-8"))
    if data.get("errors"):
        raise RuntimeError(str(data["errors"][0].get("message", "GraphQL error")))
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


def _write_outputs(sponsors: list[dict[str, object]]) -> None:
    count = len(sponsors)
    now_iso = datetime.now(timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z")

    SITE_DIR.mkdir(parents=True, exist_ok=True)
    existing_sponsors: list[object] = []
    if SPONSORS_JSON.is_file():
        try:
            existing_sponsors = json.loads(SPONSORS_JSON.read_text(encoding="utf-8")).get("sponsors") or []
        except (ValueError, OSError):
            existing_sponsors = []

    if existing_sponsors != sponsors or not SPONSORS_JSON.is_file():
        payload = {
            "updatedAt": now_iso,
            "count": count,
            "sponsors": sponsors,
        }
        SPONSORS_JSON.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        print(f"[sponsors-sync] {SPONSORS_JSON} atualizado ({count} patrocinador(es)).")
    else:
        print(f"[sponsors-sync] Sem mudanças nos patrocinadores ({count}).")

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

    if sponsors_token:
        try:
            sponsors = _fetch_maintainer_sponsors(sponsors_token)
            _write_outputs(sponsors)
            return 0
        except (urllib.error.URLError, RuntimeError, ValueError) as exc:
            print(f"[sponsors-sync] Aviso: falha com SPONSORS_TOKEN ({exc}).", file=sys.stderr)

    if gh_token:
        try:
            sponsors = _fetch_public_sponsors(gh_token)
            _write_outputs(sponsors)
            return 0
        except (urllib.error.URLError, RuntimeError, ValueError) as exc:
            print(f"[sponsors-sync] Aviso: falha com GITHUB_TOKEN ({exc}).", file=sys.stderr)

    print("[sponsors-sync] Nenhum token disponível ou API indisponível; mantendo arquivos atuais.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
