---
title: Guia do Site e Markdown
description: Como editar páginas em Markdown, gerar HTML estático sem custo de desempenho e testar URLs limpas localmente.
kicker: Documentação Estática
slug: guia
nav: guia
---

Esta página foi escrita em **Markdown** (`site_src/pages/guia.md`) e convertida em HTML estático puro durante o build. O navegador recebe apenas HTML e CSS prontos — **zero parser Markdown em runtime e zero impacto no desempenho**.

## Como adicionar ou editar páginas

1. Crie ou edite um arquivo `.md` dentro de `site_src/pages/`.
2. Preencha o cabeçalho (`title`, `description`, `kicker`, `slug`).
3. Gere o HTML estático e atualize o `sitemap.xml`:

```bash
python3 scripts/build_site.py
```

## Preview local com URLs limpas (sem `.html`)

O servidor embutido do Python (`http.server`) não remove `.html` sozinho. Use o servidor local do projeto:

```bash
python3 scripts/serve_site.py
```

Abra `http://127.0.0.1:8080/galeria`, `/arquitetura` ou `/guia`. Acessos com `.html` no final são redirecionados automaticamente com status `301` para a rota limpa.

## Rotas principais

| Rota | Origem | Função |
| --- | --- | --- |
| `/` | `index.html` | Página inicial |
| `/simulador` | `simulador.html` | Laboratório interativo |
| `/galeria` | `galeria.html` | Galeria estática (sem Firebase) |
| `/arquitetura` | `arquitetura.html` | Esteira, execução e estrutura |
| `/guia` | `site_src/pages/guia.md` | Página gerada de Markdown |
| `/instalar` | `instalar.html` | Instalação do `tprism` |

> Em produção, `firebase.json` usa `"cleanUrls": true` e `_redirects` cobre Cloudflare Pages / Netlify com redirecionamento 301 automático.
