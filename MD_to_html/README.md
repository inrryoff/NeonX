# Conteúdo em Markdown (`MD_to_html/`)

Qualquer arquivo `.md` em `MD_to_html/pages/` é transpilado para HTML estático puro em `Termprism_site/<slug>.html` usando `MD_to_html/layout.html`.

```bash
# Compilar páginas Markdown → HTML estático e atualizar sitemap.xml
python3 scripts/build_site.py

# Testar localmente com URLs limpas (sem .html)
python3 scripts/serve_site.py
```

Por acontecer em tempo de build, o navegador carrega apenas HTML/CSS finais — sem nenhum script de parser Markdown no cliente.
