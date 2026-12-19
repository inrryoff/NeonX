# Conteúdo em Markdown (`site_src/`)

Qualquer arquivo `.md` em `site_src/pages/` é transpilado para HTML estático puro em `Termprism_site/<slug>.html` usando `site_src/layout.html`.

```bash
# Compilar páginas Markdown → HTML estático e atualizar sitemap.xml
python3 scripts/build_site.py

# Testar localmente com URLs limpas (sem .html)
python3 scripts/serve_site.py
```

Por acontecer em tempo de build, o navegador carrega apenas HTML/CSS finais — sem nenhum script de parser Markdown no cliente.
