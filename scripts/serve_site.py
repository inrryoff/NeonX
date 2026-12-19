#!/usr/bin/env python3
"""Servidor local estático com URLs limpas (sem .html) para Termprism_site/."""

from __future__ import annotations

import functools
import http.server
import os
import sys
from pathlib import Path
from urllib.parse import urlsplit

ROOT = Path(__file__).resolve().parent.parent
SITE_DIR = ROOT / 'Termprism_site'


class CleanUrlHandler(http.server.SimpleHTTPRequestHandler):
    def do_GET(self) -> None:
        parsed = urlsplit(self.path)
        path = parsed.path

        # Redirect explicit .html requests to clean URL
        if path == '/index.html':
            self.send_response(301)
            self.send_header('Location', '/' + (f'?{parsed.query}' if parsed.query else ''))
            self.end_headers()
            return
        if path.endswith('.html') and path != '/404.html':
            clean = path[:-5] or '/'
            self.send_response(301)
            self.send_header('Location', clean + (f'?{parsed.query}' if parsed.query else ''))
            self.end_headers()
            return

        # Rewrite clean routes to matching .html file
        candidate = SITE_DIR / path.lstrip('/')
        if path == '/':
            self.path = '/index.html'
        elif not candidate.exists() and not candidate.suffix:
            html_file = SITE_DIR / f'{path.lstrip("/")}.html'
            if html_file.is_file():
                self.path = f'{path}.html'
            else:
                self.send_response(404)
                not_found = SITE_DIR / '404.html'
                body = not_found.read_bytes() if not_found.is_file() else b'404 Not Found'
                self.send_header('Content-Type', 'text/html; charset=utf-8')
                self.send_header('Content-Length', str(len(body)))
                self.end_headers()
                self.wfile.write(body)
                return

        super().do_GET()


def main() -> None:
    port = int(sys.argv[1]) if len(sys.argv) > 1 else int(os.environ.get('PORT', '8080'))
    handler = functools.partial(CleanUrlHandler, directory=str(SITE_DIR))
    with http.server.ThreadingHTTPServer(('127.0.0.1', port), handler) as server:
        print(f'Servindo {SITE_DIR} em http://127.0.0.1:{port} (URLs limpas ativas)')
        server.serve_forever()


if __name__ == '__main__':
    main()
