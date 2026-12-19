#!/usr/bin/env python3
"""Transpila páginas Markdown em MD_to_html/pages/*.md para HTML estático em Termprism_site/."""

from __future__ import annotations

import datetime
import html
import re
from pathlib import Path
from xml.etree import ElementTree as ET

ROOT = Path(__file__).resolve().parent.parent
SRC_DIR = ROOT / 'MD_to_html'
PAGES_DIR = SRC_DIR / 'pages'
LAYOUT_PATH = SRC_DIR / 'layout.html'
OUT_DIR = ROOT / 'Termprism_site'
SITE_BASE = 'https://termprism.web.app'

NAV_ITEMS = [
    ('index', '/', 'Início'),
    ('simulador', '/simulador', 'Simulador'),
    ('galeria', '/galeria', 'Galeria'),
    ('arquitetura', '/arquitetura', 'Arquitetura'),
    ('guia', '/guia', 'Guia'),
    ('patrocinadores', '/patrocinadores', 'Patrocinadores'),
    ('instalar', '/instalar', 'Instalar'),
]


def parse_frontmatter(raw: str) -> tuple[dict[str, str], str]:
    meta: dict[str, str] = {}
    if not raw.startswith('---\n'):
        return meta, raw
    end = raw.find('\n---\n', 4)
    if end == -1:
        return meta, raw
    block = raw[4:end]
    body = raw[end + 5:]
    for line in block.splitlines():
        if ':' not in line:
            continue
        k, v = line.split(':', 1)
        meta[k.strip()] = v.strip().strip('"').strip("'")
    return meta, body


def render_inline(text: str) -> str:
    placeholders: list[str] = []

    def stash(html_fragment: str) -> str:
        idx = len(placeholders)
        placeholders.append(html_fragment)
        return f'\x00{idx}\x00'

    # Inline code first so contents are never parsed
    text = re.sub(r'`([^`]+)`', lambda m: stash(f'<code>{html.escape(m.group(1))}</code>'), text)
    text = html.escape(text)
    # Images
    text = re.sub(
        r'!\[([^\]]*)\]\(([^)]+)\)',
        lambda m: f'<img src="{html.escape(m.group(2), quote=True)}" alt="{m.group(1)}" loading="lazy" />',
        text,
    )
    # Links
    text = re.sub(
        r'\[([^\]]+)\]\(([^)]+)\)',
        lambda m: f'<a href="{html.escape(m.group(2), quote=True)}">{m.group(1)}</a>',
        text,
    )
    # Bold & italic
    text = re.sub(r'\*\*([^*]+)\*\*', r'<strong>\1</strong>', text)
    text = re.sub(r'(?<!\*)\*([^*]+)\*(?!\*)', r'<em>\1</em>', text)

    for idx, frag in enumerate(placeholders):
        text = text.replace(f'\x00{idx}\x00', frag)
    return text


def md_to_html(md: str) -> str:
    lines = md.replace('\r\n', '\n').split('\n')
    out: list[str] = []
    i = 0
    n = len(lines)

    while i < n:
        line = lines[i]
        stripped = line.strip()

        if not stripped:
            i += 1
            continue

        # Fenced code block
        if stripped.startswith('```'):
            lang = stripped[3:].strip()
            code_lines: list[str] = []
            i += 1
            while i < n and not lines[i].strip().startswith('```'):
                code_lines.append(lines[i])
                i += 1
            i += 1
            cls = f' class="language-{html.escape(lang, quote=True)}"' if lang else ''
            out.append(f'<pre><code{cls}>{html.escape(chr(10).join(code_lines))}</code></pre>')
            continue

        # Horizontal rule
        if re.match(r'^(-{3,}|\*{3,}|_{3,})$', stripped):
            out.append('<hr />')
            i += 1
            continue

        # Heading
        m_head = re.match(r'^(#{1,4})\s+(.*)$', stripped)
        if m_head:
            lvl = len(m_head.group(1))
            out.append(f'<h{lvl}>{render_inline(m_head.group(2).strip())}</h{lvl}>')
            i += 1
            continue

        # Blockquote
        if stripped.startswith('>'):
            q_lines: list[str] = []
            while i < n and lines[i].strip().startswith('>'):
                q_lines.append(re.sub(r'^>\s?', '', lines[i].strip()))
                i += 1
            out.append(f'<blockquote><p>{render_inline(" ".join(q_lines))}</p></blockquote>')
            continue

        # Pipe table
        if '|' in stripped and i + 1 < n and re.match(r'^\|?[\s:|-]+\|?$', lines[i + 1].strip()) and '-' in lines[i + 1]:
            def split_row(r: str) -> list[str]:
                r = r.strip().strip('|')
                return [c.strip() for c in r.split('|')]

            headers = split_row(stripped)
            i += 2
            rows: list[list[str]] = []
            while i < n and '|' in lines[i].strip() and lines[i].strip():
                rows.append(split_row(lines[i]))
                i += 1
            thead = ''.join(f'<th>{render_inline(h)}</th>' for h in headers)
            tbody = ''.join(
                '<tr>' + ''.join(f'<td>{render_inline(c)}</td>' for c in row) + '</tr>'
                for row in rows
            )
            out.append(f'<div class="table-wrap"><table><thead><tr>{thead}</tr></thead><tbody>{tbody}</tbody></table></div>')
            continue

        # Unordered list
        if re.match(r'^[-*]\s+', stripped):
            items: list[str] = []
            while i < n and re.match(r'^[-*]\s+', lines[i].strip()):
                items.append(render_inline(re.sub(r'^[-*]\s+', '', lines[i].strip())))
                i += 1
            out.append('<ul>' + ''.join(f'<li>{it}</li>' for it in items) + '</ul>')
            continue

        # Ordered list
        if re.match(r'^\d+\.\s+', stripped):
            items = []
            while i < n and re.match(r'^\d+\.\s+', lines[i].strip()):
                items.append(render_inline(re.sub(r'^\d+\.\s+', '', lines[i].strip())))
                i += 1
            out.append('<ol>' + ''.join(f'<li>{it}</li>' for it in items) + '</ol>')
            continue

        # Paragraph
        p_lines: list[str] = []
        while i < n and lines[i].strip() and not (
            lines[i].strip().startswith(('```', '#', '>', '|'))
            or re.match(r'^([-*]\s+|\d+\.\s+|-{3,}|\*{3,})', lines[i].strip())
        ):
            p_lines.append(lines[i].strip())
            i += 1
        out.append(f'<p>{render_inline(" ".join(p_lines))}</p>')

    return '\n          '.join(out)


def render_nav(active_key: str) -> str:
    links: list[str] = []
    for key, href, label in NAV_ITEMS:
        curr = ' aria-current="page"' if key == active_key else ''
        links.append(f'<a href="{href}"{curr}>{label}</a>')
    return '\n        '.join(links)


def write_sitemap(extra_slugs: list[str]) -> None:
    base_routes = [
        ('/', 'weekly', '1.0'),
        ('/simulador', 'weekly', '0.9'),
        ('/galeria', 'weekly', '0.9'),
        ('/arquitetura', 'monthly', '0.8'),
        ('/instalar', 'weekly', '0.9'),
        ('/patrocinadores', 'weekly', '0.7'),
    ]
    seen = {r[0] for r in base_routes}
    for slug in sorted(extra_slugs):
        route = f'/{slug}'
        if route not in seen:
            base_routes.append((route, 'weekly', '0.8'))
            seen.add(route)

    lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">',
    ]
    lastmod = datetime.date.today().isoformat()
    for route, freq, prio in base_routes:
        lines.extend([
            '  <url>',
            f'    <loc>{SITE_BASE}{route}</loc>',
            f'    <lastmod>{lastmod}</lastmod>',
            f'    <changefreq>{freq}</changefreq>',
            f'    <priority>{prio}</priority>',
            '  </url>',
        ])
    lines.append('</urlset>')
    sm_path = OUT_DIR / 'sitemap.xml'
    sm_path.write_text('\n'.join(lines) + '\n', encoding='utf-8')
    ET.parse(sm_path)


def main() -> None:
    layout = LAYOUT_PATH.read_text(encoding='utf-8')
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    generated_slugs: list[str] = []

    for md_path in sorted(PAGES_DIR.glob('*.md')):
        raw = md_path.read_text(encoding='utf-8')
        meta, body = parse_frontmatter(raw)
        slug = re.sub(r'[^a-z0-9_-]', '', (meta.get('slug') or md_path.stem).lower())
        if not slug:
            continue
        title = meta.get('title') or slug.replace('-', ' ').title()
        desc = meta.get('description') or ''
        kicker = meta.get('kicker') or 'Documentação'
        nav_key = meta.get('nav') or slug
        canonical = f'{SITE_BASE}/{slug}'
        content_html = md_to_html(body)

        page_html = (
            layout
            .replace('{{TITLE}}', html.escape(title))
            .replace('{{DESCRIPTION}}', html.escape(desc))
            .replace('{{KICKER}}', html.escape(kicker))
            .replace('{{CANONICAL_URL}}', html.escape(canonical, quote=True))
            .replace('{{NAV_LINKS}}', render_nav(nav_key))
            .replace('{{CONTENT}}', content_html)
        )
        out_path = OUT_DIR / f'{slug}.html'
        out_path.write_text(page_html, encoding='utf-8')
        generated_slugs.append(slug)
        print(f'Gerado: {out_path.relative_to(ROOT)} -> /{slug}')

    write_sitemap(generated_slugs)
    print(f'Sitemap atualizado com {len(generated_slugs)} pagina(s) Markdown.')


if __name__ == '__main__':
    main()
