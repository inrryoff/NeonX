# Changelog – NeonX

Todas as funcionalidades e melhorias do **NeonX** (versão C, multiplataforma) estão documentadas abaixo.

# [3.0.7-STABLE] – 2026

> Comparação base: `v3.0.6..v3.0.7`

### Adicionado

- **Site / Autenticação:** Implementação de sistema de login via GitHub OAuth utilizando Firebase Auth, incluindo os novos arquivos `auth.js`, `auth-config.js` e `consent.js` para gestão de sessão e consentimento do usuário.
- **Site / Patrocinadores:** Criação de uma página dedicada (`patrocinadores.html`) e integração dinâmica via `sponsors-app.js` para exibir o mural de apoiadores.
- **Documentação / LLMs:** Adicionado arquivo `llms.txt` no diretório do site para fornecer contexto estruturado a modelos de linguagem e assistentes de IA.
- **CI/CD / Workflows:** Novo workflow `sponsors.yml` para sincronização automática de patrocinadores via GitHub GraphQL API e geração de badges dinâmicos.
- **CI/CD / Bot:** Implementação de um bot personalizado para o Termprism, com suporte a tokens de GitHub App, identidades customizáveis e criação automática de Pull Requests para atualizações de documentação.
- **Scripts / Automação:** Adicionado `scripts/update_sponsors.py` para processamento de dados de financiamento e atualização do mural de patrocinadores.
- **Financiamento:** Configuração oficial de suporte através do arquivo `.github/FUNDING.yml`.

### Otimizado

- **Site / Performance:** Melhoria na política de cache no arquivo `_headers`, diferenciando arquivos estáticos pesados de partes dinâmicas que mudam a cada deploy.
- **Site / SEO:** Ajustes em metatags e acessibilidade no `layout.html` e `index.html`, além da inclusão de um `sitemap.xml` atualizado e `robots.txt`.
- **Build / Site:** Refatoração do script `build_site.py` para suportar a nova estrutura de páginas e integração de patrocinadores.
- **Mídia:** Redução de redundância de arquivos através da substituição de imagens duplicadas por links simbólicos (symlinks).

### Corrigido

- **Site / Segurança:** Ajuste na política de Content Security Policy (CSP) que apresentava conflito com o fluxo de autenticação do Firebase/OAuth.
- **CI/CD / Workflows:** Correção na lógica de gatilhos dos workflows `beta-release.yml`, `release.yml` e `firebase-hosting.yml` para respeitar tags de skip como `[skip bot]`, `[skip deploy]` e `[skip ci]`.
- **Site / Links:** Correção de referências HTML e links quebrados no guia de instalação e na arquitetura do projeto.
- **Build / Scripts:** Ajuste no `update_readme_release.py` para garantir a formatação correta das notas de release no README e CHANGELOG.

### Alterado

- **CI/CD / Deploy:** O workflow de deploy para o Firebase agora utiliza um sistema de "gate" que verifica se houve alterações reais nos arquivos do site antes de iniciar o processo de publicação.
- **Documentação / CONTRIBUTING:** Atualização das instruções de configuração do Firebase e scripts de contribuição no `CONTRIBUTING.md`.
- **CLI / Feedback:** Alteração da mensagem de saída em funções de teste de `Hello` para `Goodbye` no componente de log.
- **Estrutura de Arquivos:** Migração de diretórios de documentação e ajuste de layouts base para suportar o novo design responsivo do site.

# [3.0.7-beta.34] – 2026

> Comparação base: `v3.0.6..v3.0.7-beta.34`

### Adicionado

- **Site / SEO:** Implementação de metadados estruturados JSON-LD (`TechArticle`) e tags Open Graph/Twitter Card para melhorar o compartilhamento em redes sociais e a indexação em motores de busca.
- **Site / Acessibilidade:** Adição de "skip links" para navegação via teclado e atributos `tabindex` para melhorar a experiência de usuários com tecnologias assistivas.
- **Site / Documentação:** Criação do arquivo `Termprism_site/llms.txt` para fornecer contexto otimizado a modelos de linguagem e assistentes de IA.
- **Site / Assets:** Inclusão de novas imagens otimizadas em formato WebP (`hero-prism.webp` e `studio-craft.webp`).
- **Build / Firebase:** Novo arquivo de configuração `firebase.assets.json` para gerenciamento granular de recursos de hospedagem.

### Otimizado

- **Workflows / CI:** Refatoração da lógica de controle dos bots nos workflows `beta-release.yml`, `bot.yml` e `release.yml`. Agora é possível forçar a execução do bot via commit message usando a tag `[force bot]`.
- **Workflows / Deploy:** Otimização do workflow `firebase-hosting.yml` com a implementação de um "gate" que verifica alterações específicas em diretórios (`Termprism_site/`) ou arquivos de configuração antes de disparar o deploy, economizando recursos de CI.
- **Workflows / Testes:** Adição de filtros no `tests.yml` para ignorar execuções desnecessárias quando as tags `[skip tests]` ou `[skip ci]` estiverem presentes no commit.
- **Site / Performance:** Substituição de imagens duplicadas por links simbólicos e conversão de mídias para formatos mais eficientes, reduzindo o footprint do repositório.

### Corrigido

- **Workflows / Git:** Parametrização do nome e e-mail do bot de release utilizando variáveis de ambiente (`BOT_NAME`, `BOT_EMAIL`), removendo valores hardcoded e permitindo maior flexibilidade.
- **Documentação / Links:** Correção de caminhos e referências no `MD_to_html/README.md` e `CONTRIBUTING.md` para refletir a nova estrutura de diretórios do projeto.
- **Scripts:** Ajuste no `scripts/build_site.py` para garantir a transpilação correta de Markdown para HTML com suporte a slugs e metadados de navegação.

### Alterado

- **Documentação / Guia:** Reformulação completa do `MD_to_html/pages/guia.md`. O conteúdo deixou de ser focado apenas na edição do site para se tornar um **Guia de Contribuição Técnico**, detalhando regras do núcleo em C (ponto fixo Q16.16, complexidade ciclomática CCN <= 15), fluxos de `make` e instruções para criação de novos shaders e presets.
- **Estrutura de Projeto:** Reorganização dos arquivos de documentação técnica e scripts de auxílio (`build_site.py`, `serve_site.py`) dentro do `CONTRIBUTING.md`.
- **CLI / Feedback:** Alteração da mensagem de log de 'Hello' para 'Goodbye' em funções de saída de texto (fmt).

### Removido

- **Site / Mídia:** Eliminação de arquivos de imagem duplicados em favor de uma estrutura baseada em simlinks para reduzir o tamanho do build final.

# [3.0.6-STABLE] – 2026

> Comparação base: `v3.0.5..v3.0.6`

### Adicionado

- **Build / Scripts:** Introdução do script `scripts/build_site.py` para transpilação de arquivos Markdown em `MD_to_html/pages/` para HTML estático puro, utilizando o template `MD_to_html/layout.html`.
- **Build / Scripts:** Novo script `scripts/serve_site.py` para servidor de desenvolvimento local com suporte a URLs limpas (sem extensão `.html`) e redirecionamentos automáticos.
- **Documentação:** Adicionada página de "Guia do Site" (`guia.md`) detalhando o novo fluxo de documentação estática e arquitetura de rotas.
- **Documentação:** Criação do arquivo `llms.txt` para fornecer contexto estruturado sobre o projeto para assistentes de IA.
- **GitHub / Workflow:** Novo arquivo de configuração `.github/ISSUE_TEMPLATE/config.yml` para desabilitar issues em branco e direcionar usuários para o GitHub Discussions.
- **GitHub / Workflow:** Adicionado suporte a **GitHub Apps** nos workflows de CI/CD para automação de commits e releases com identidades personalizadas.
- **GitHub / Workflow:** Implementação do arquivo `.github/FUNDING.yml` para habilitar o botão de patrocínio (Sponsor) no repositório.
- **Site / Infraestrutura:** Adicionado arquivo `_redirects` para garantir compatibilidade de URLs limpas em provedores de hospedagem estática (Cloudflare Pages/Netlify).
- **Site / Assets:** Inclusão de novos recursos visuais (`hero-prism.webp` e `studio-craft.webp`) para enriquecer a interface do site.

### Otimizado

- **Site / Performance:** Migração do parser de Markdown do lado do cliente para o tempo de build, resultando em zero impacto de processamento no navegador.
- **Site / Assets:** Centralização de ícones e imagens em um subdomínio de assets dedicado (`termprism-assets.web.app`) e atualização das políticas de Cache-Control no arquivo `_headers`.
- **Site / Assets:** Redução de redundância de mídia através do uso de links simbólicos para arquivos de imagem.
- **Site / UX:** Refatoração do `app.js` para melhorar a inicialização do menu móvel e do sistema de feedback visual dos botões de cópia de código.
- **Site / Acessibilidade:** Melhoria nas tags de acessibilidade e semântica HTML em todas as páginas do site.

### Corrigido

- **GitHub / Workflow:** Correção de erro de sintaxe no arquivo `.github/ISSUE_TEMPLATE/bug_report.yml` através do ajuste no formato de blocos de texto (`placeholder`).
- **GitHub / Workflow:** Ajuste nos links simbólicos (symlinks) para apontarem corretamente para arquivos em vez de diretórios.
- **Site / Segurança:** Atualização da política de `Content-Security-Policy` (CSP) para remover a necessidade de `'wasm-unsafe-eval'` em páginas que não utilizam o simulador e permitir carregamento de imagens via HTTPS.
- **Site / SEO:** Correção de links internos em todas as páginas (`404.html`, `index.html`, etc.) para utilizar caminhos relativos sem a extensão `.html`, melhorando a indexação e o sitemap.

### Alterado

- **Site / UI:** Redesenho das seções de rodapé e cabeçalho para incluir novos links de navegação (Guia, Releases, Telegram) e padronização visual dos badges no README.md.
- **Site / Galeria:** Simplificação do `gallery-app.js` e `galeria.html`, removendo dependências diretas do Firebase Firestore em favor de uma estrutura mais leve e estática.
- **GitHub / Workflow:** Atualização dos workflows `beta-release.yml`, `release.yml` e `bot.yml` para suportar novas tags de controle como `[force bot]` e melhor gerenciamento de Pull Requests automáticos.
- **Documentação:** Atualização do `CONTRIBUTING.md` com novas instruções sobre a configuração do Firebase e fluxos de contribuição.
- **README:** Atualização das instruções de instalação para diferentes plataformas, alteração da cor do badge de licença de vermelho para azul e modificação do texto do badge de demonstração.

### Removido

- **Site / Firebase:** Exclusão dos arquivos de regras de segurança `firestore.rules` e `storage.rules`, além da remoção do script de configuração `firebase-config.js`, reduzindo o acoplamento com serviços de backend.

# [3.0.5-STABLE] – 2026

> Comparação base: `v3.0.4..v3.0.5`

### Adicionado
- **Galeria Web (`Termprism_site/galeria.html`, `gallery-app.js`, `styles.css`):** adicionada a página de Galeria no site oficial com integração ao Firebase (`firebase-config.js`), regras de segurança do Firestore (`firestore.rules`) e Storage (`storage.rules`), além de configuração no `firebase.json` e atualização do `Termprism_site/sitemap.xml`.
- **Documentação da API C (`CONTRIBUTING.md`):** adicionada seção dedicada ao uso do Termprism como biblioteca C (`termprism.h`), incluindo instruções de compilação/linkagem, exemplo completo de contexto isolado com `RevealEngine`, referência das funções exportadas e mapa atualizado da estrutura de arquivos.

### Corrigido
- **Navegação do Site (`Termprism_site/`):** adicionados links para a página da Galeria nas páginas `index.html`, `arquitetura.html`, `instalar.html`, `simulador.html` e `404.html`.
- **Documentação (`CONTRIBUTING.md`):** corrigida a formatação de links internos no sumário e ajustadas referências de exemplos e templates de issues.

### Alterado
- **Núcleo em C e Testes (`src/core/`, `src/main.c`, `src/main_wasm.c`, `tests/unit/test_comprehensive.c`):** atualizados os módulos `cli.c`, `input_loader.c`, `render.c`, `render_pool.c`, `render_stream.c`, `reveal.c`, `main.c`, `main_wasm.c` e a suíte de testes unitários `test_comprehensive.c`.
- **Simulador Web (`Termprism_site/app.js`, `Termprism_site/engine.js`):** atualizados os scripts da aplicação web e da engine JavaScript.
- **Documentação (`README.md`):** atualizado o link da demonstração web.

### Removido
- **Ativos do Site (`Termprism_site/assets/`):** removidos os arquivos `hero-prism.webp` e `studio-craft.webp`.

# [3.0.4-STABLE] – 2026

> Comparação base: `v3.0.3..v3.0.4`

### Adicionado

- **CI/CD / Workflow:** Implementação do workflow `firebase-hosting.yml` via GitHub Actions para automação do deploy do site oficial. O gatilho é acionado por pushes na branch `main` que contenham alterações no diretório `Termprism_site/` ou em arquivos de configuração do Firebase.
- **Infraestrutura / Firebase:** Inclusão dos arquivos de configuração `.firebaserc` e `firebase.json`, definindo o projeto `termprism` como destino, configurando o diretório público para `Termprism_site` e estabelecendo políticas de cabeçalhos de segurança (`X-Content-Type-Options`, `X-Frame-Options`) e estratégias de cache para ativos estáticos (CSS, JS e imagens).
- **Build / Git:** Adição da entrada `.firebase/` ao arquivo `.gitignore` para evitar o versionamento de arquivos temporários da CLI do Firebase.

### Alterado

- **Documentação / Site:** Migração da URL canônica e dos metadados de SEO (Open Graph e Twitter Card) de `termprism-web.netlify.app` para o novo domínio oficial `termprism.web.app` em todas as páginas HTML (`index.html`, `arquitetura.html`, `instalar.html`, `simulador.html`).
- **SEO / Indexação:** Atualização das referências de localização no arquivo `sitemap.xml` e do caminho do sitemap no arquivo `robots.txt` para refletir o novo domínio no Firebase.

### Removido

- **Configuração:** Exclusão do arquivo `.env.example`, removendo a definição de porta padrão (`PORT=3000`) que não é mais necessária para o novo fluxo de hospedagem estática.

# [3.0.3-STABLE] – 2026

> Comparação base: `v3.0.1..v3.0.3`

### Adicionado

- **Core / Renderização:** Introdução do `RevealEngine` em `src/core/reveal.c`, implementando 14 novos efeitos de revelação temporal (como `waves`, `matrix`, `decrypt`, `burn`, `rings`, `vhstape`) com suporte a loop (`-wr`) e modo aleatório (`-R`).
- **Core / Input:** Novo componente `src/core/input_loader.c` dedicado ao carregamento de dados em blocos de 128 KiB, realizando decodificação UTF-8 e sanitização de sequências de escape ANSI em uma única passada.
- **Infraestrutura Web:** Adicionado suporte completo a WebAssembly via `src/main_wasm.c`, permitindo a execução da engine no navegador com drivers de saída para HTML, ANSI e Canvas RGBA.
- **Site Oficial:** Lançamento do `Termprism_site` contendo simulador interativo, documentação de arquitetura, instalador e laboratório de shaders em tempo real.
- **Gestão de Projeto:** Criados templates de Issue para Relato de Bug e Solicitação de Funcionalidade (`.github/ISSUE_TEMPLATE/`) para padronizar contribuições.
- **Ambiente:** Adicionado arquivo `.env.example` para configuração de porta do servidor local e integração com Node.js/Express para desenvolvimento web.

### Otimizado

- **Arquitetura de Renderização:** Refatoração do motor em módulos especializados: `render_pool.c` (gerenciamento de threads), `render_stream.c` (processamento de fluxo contínuo) e `render_core.c` (lógica de pixel/cor).
- **Paralelismo:** Otimização do `RenderPool` para escalonamento dinâmico: agora utiliza multithreading automático para quadros com mais de 64 linhas ou fluxos de stream que excedam 48 linhas e 2048 caracteres.
- **Performance de E/S:** Implementação de emissão atômica via `writev()` em conjunto com `SliceBuf` por fatia de renderização, reduzindo o overhead de chamadas de sistema no terminal.
- **Build System:** Makefile atualizado para suportar compilação cruzada para Android NDK e integração aprimorada com o compilador Zig 0.13.0.

### Corrigido

- **Comportamento de TTY:** Ajustada a lógica de escapes ANSI; comandos informativos (`--help`, `-v`) agora detectam automaticamente se a saída é um terminal para omitir cores, enquanto a renderização de shaders preserva cores em pipes para permitir composição de comandos.
- **Estabilidade de Stream:** Melhoria na detecção de fim de linha e tratamento de buffers parciais no modo `-L` (stream), evitando bloqueios em entradas de dados lentas via `poll()`.

### Alterado

- **Documentação Técnica:** `CONTRIBUTING.md` extensivamente atualizado com diagramas de fluxo de dados, detalhes da arquitetura de "Zero Alocações" e novas diretrizes para o loop quente de renderização.
- **Estrutura de Headers:** Criação de `src/headers/render_internal.h` para isolar o contrato interno entre o carregador de entrada e os drivers de renderização.
- **CLI:** A flag de versão e ajuda agora respeita de forma mais rigorosa o estado do terminal, garantindo que a saída não "suje" arquivos de texto quando redirecionada.

### Removido

- **Código Monolítico:** Grande parte da lógica central que residia em `src/core/render.c` foi movida para arquivos especializados (`render_pool.c`, `render_stream.c`, `input_loader.c`), reduzindo a complexidade do orquestrador principal.

# [3.0.3-beta.29] – 2026

> Comparação base: `v3.0.2..v3.0.3-beta.29`

### Adicionado

- **Site / SEO:** Inclusão de meta tags abrangentes para SEO e redes sociais (OpenGraph e Twitter Cards), incluindo `keywords`, `author`, `canonical URL` e `theme-color` em todas as páginas.
- **Site / Performance:** Implementação de suporte a imagens em formato WebP com fallback para JPG via elemento `<picture>`, visando redução de payload.
- **Site / Infraestrutura:** Criação do arquivo `_headers` para configuração de políticas de cache agressivas (`immutable` para assets, `stale-while-revalidate` para JS/CSS) e cabeçalhos de segurança (`X-Content-Type-Options`, `X-Frame-Options`, `Referrer-Policy`).
- **Site / Indexação:** Adição dos arquivos `robots.txt` e `sitemap.xml` para melhoria da rastreabilidade por motores de busca.
- **Site / Acessibilidade:** Implementação de atributos `aria-selected` e `role="tab"` nos botões de alternância de capítulos e snippets de código para melhor suporte a leitores de tela.

### Otimizado

- **Site / Carregamento:** Adição do atributo `defer` em todos os scripts (`engine.js`, `app.js`) e técnica de carregamento assíncrono de fontes do Google (usando `media="print"` com troca para `all` via JS) para reduzir o bloqueio de renderização e melhorar o CLS (*Cumulative Layout Shift*).
- **Site / Imagens:** Definição explícita de `width`, `height`, `fetchpriority="high"` e `decoding="async"` nas imagens principais para otimizar o LCP (*Largest Contentful Paint*).
- **Site / Conteúdo:** Preenchimento de conteúdo estático padrão nos parágrafos da seção "Evolução" para evitar saltos de layout antes da execução do JavaScript.

### Corrigido

- **Site / HTML:** Correção de erro de sintaxe na meta tag `google-site-verification` que possuía um caractere de quebra inesperado (`verific>ation`).
- **Site / Semântica:** Ajuste na hierarquia de títulos, alterando tags `<h3>` para `<h2>` em seções principais de arquitetura para melhor estrutura de documentos (SEO/Acessibilidade).

### Alterado

- **Site / UX:** Atualização dos snippets de código iniciais para exibir exemplos reais de uso da CLI (`tprism -e waves`) e da biblioteca C imediatamente no carregamento da página.

# [3.0.2-STABLE] – 2026

> Comparação base: `v3.0.1..v3.0.2`

### Adicionado

- **Core / Renderização:** Introdução do `render_pool.c` e `render_stream.c`, desacoplando a lógica de multithreading e o modo de fluxo contínuo (`-L`) do orquestrador principal.
- **Core / Input:** Novo componente `input_loader.c` especializado no carregamento de dados em blocos de 128 KiB, com decodificação UTF-8 em passada única e sanitização de sequências de escape ANSI (ESC 0x1B) para evitar corrupção de memória.
- **Motor de Revelação:** Implementação da máquina de estados `RevealEngine` em `reveal.c`, suportando 14 efeitos (como `waves`, `matrix`, `burn`, `vhstape`) com tempo virtual monotônico e suporte a loops (`-wr`).
- **WebAssembly:** Adição do `main_wasm.c` para integração com Emscripten, permitindo a renderização de shaders diretamente no navegador via Canvas RGBA ou HTML/ANSI.
- **Infraestrutura de Site:** Criação do diretório `Termprism_site/` contendo um simulador interativo completo, arquitetura documentada e laboratório de shaders em tempo real.
- **Templates de Comunidade:** Inclusão de modelos de Issue estruturados (`bug_report.yml` e `feature_request.yml`) para melhorar a triagem de problemas e sugestões.
- **Ambiente:** Adição de `.env.example` e suporte a Node.js/Express para execução do servidor de desenvolvimento local do simulador web.

### Otimizado

- **Renderização Multithread:** Refinamento do `RenderPool` para escalonamento dinâmico: agora exige no mínimo 32 linhas por thread (quadros >= 64 linhas) ou lotes de 48 linhas/2048 caracteres no modo stream para reduzir o overhead de sincronização.
- **Loop Quente:** Eliminação total de chamadas `snprintf` e `wcslen` no ciclo de renderização, utilizando `fast_u8_to_ascii` e cache de comprimento de linha (`line_lens`) pré-calculado no `input_loader`.
- **Gerenciamento de Memória:** Implementação de `SliceBuf` por fatia de renderização e emissão atômica via `writev()`, minimizando syscalls de escrita no terminal.
- **Cache de Cores:** Otimização do driver ANSI para omitir sequências de escape repetidas (`last_r/g/b`), reduzindo drasticamente o volume de dados trafegados no STDOUT.

### Corrigido

- **Comportamento de TTY:** Ajuste na lógica de sanitização de saída; comandos informativos (`--help`, `-v`) agora desativam cores automaticamente se o `STDOUT` não for um terminal, enquanto a renderização de shaders preserva ANSI em pipes para permitir composição de comandos.
- **Estabilidade de Stream:** Correção no tratamento de sinais e limpeza de cursor/autowrap ao encerrar processos em modo stream ou via SIGINT.

### Alterado

- **Arquitetura de Headers:** Criação do `render_internal.h` para definir o contrato compartilhado entre os módulos de renderização, pool e carregamento de entrada.
- **Build System:** Atualização do `Makefile` e `build.sh` para suportar cross-compilação para Android NDK e geração de artefatos WebAssembly (`make wasm`).
- **Documentação de Contribuição:** `CONTRIBUTING.md` extensivamente atualizado com diagramas de fluxo de dados, regras de "Zero Alocação" e guia de arquitetura interna.

# [3.0.1-STABLE] – 2026

> Comparação base: `v3.0.0..v3.0.1`

### Adicionado
- **Site / Simulador Web (`Termprism_site/app.js`, `Termprism_site/styles.css`):** Adicionada a função `fitTerminal()` com `ResizeObserver` (e fallback para `resize`) para ajustar dinamicamente a variável CSS `--term-fs` do `#term-output` conforme a largura disponível, além de regras responsivas em `@media (max-width: 680px)` para telas menores.
- **Resolução de Versão (`scripts/resolve_version.sh`):** Adicionadas as opções `--sync` e `--no-sync` e as funções `pick_highest_stable_tag`, `pick_highest_beta_tag` e `pick_highest_any_tag` para seleção de versão baseada nas tags Git.

### Corrigido
- **Instalação e Versionamento (`Makefile`, `build.sh`, `scripts/resolve_version.sh`):** Corrigido o cálculo de versão para utilizar as tags Git como fonte única de verdade (modo `auto` por padrão), garantindo que o binário compilado e instalado via `make install` corresponda exatamente à base de código utilizada e exiba a versão instalada na saída do comando.
- **Layout Responsivo (`Termprism_site/styles.css`, `Termprism_site/app.js`):** Ajustada a largura do banner ASCII em `SAMPLES.banner` e aplicadas correções de grid (`minmax(0, 1fr)`) e barras de código CLI (`min-width: 0`, `flex: 1 1 auto`) para evitar estouro horizontal no simulador web.

### Alterado
- **Build e CI/CD (`Makefile`, `build.sh`, `.github/workflows/tests.yml`, `.github/workflows/bot.yml`):** Atualizado o modo padrão de resolução de versão para `--mode=auto` (com suporte explícito a `BETA=1` / `--beta`), atualizado o fallback base para `3.0.0` e exportada a variável `VERSION` no `Makefile`.
- **`.gitignore`:** Atualizada a lista de arquivos ignorados, removendo as entradas `GEMINI.md` e `MakeTermprism.sh`.

### Removido
- **Dependência de `version.txt` (`Makefile`, `build.sh`, `.github/workflows/bot.yml`, `.github/workflows/release.yml`, `.github/workflows/tests.yml`):** Removida a geração, leitura e validação do arquivo `version.txt` nos scripts de build e nos workflows de release, bot e testes.

# [3.0.0-STABLE] – 2026

> Comparação base: `v2.4.12..v3.0.0`

### Adicionado
- **Site do Projeto (`Termprism_site/`):** adicionada a nova interface web do projeto composta por `Termprism_site/index.html`, `Termprism_site/styles.css`, `Termprism_site/app.js` e `Termprism_site/engine.js`.
- **Suporte a Android NDK (Termux Bionic) no CI/CD:** adicionada a detecção automática de `ANDROID_NDK_HOME` (com fallback para `nttld/setup-ndk@v1` r27c) nos workflows `.github/workflows/release.yml`, `.github/workflows/beta-release.yml` e `.github/workflows/tests.yml`, habilitando a compilação cruzada para `android-arm64` e `android-arm32` com validação via `readelf -l` (`/system/bin/linker` e `/system/bin/linker64`) e geração dos pacotes `termprism_android-arm64.zip` e `termprism_android-arm32.zip`.

### Corrigido
- **Cross-Compile Android (Bionic) e Empacotamento:** corrigidos problemas de compilação cruzada para Android Bionic, separada a compilação de Android ARM (Bionic) e Linux ARM (musl) e corrigida a geração de arquivos `.zip` vazios nas releases.
- **Condição de Publicação nos Workflows:** ajustada a condição dos jobs de release em `.github/workflows/release.yml` e `.github/workflows/beta-release.yml` para verificar `!cancelled()` e `needs.build.result == 'success'`.

### Alterado
- **Renomeação do Projeto para Termprism:** atualizado o nome oficial do projeto de NeonX para **Termprism** em todo o código-fonte (`src/core/*`, `src/headers/*`, `src/main.c`, `src/main_wasm.c`), testes (`tests/*`), ferramentas (`tools/calc.c`), scripts (`scripts/*`), `Makefile`, `build.sh`, `banner.txt`, `CONTRIBUTING.md`, `.gitignore` e workflows do GitHub Actions.
- **Header Principal e Binários:** renomeado o arquivo de cabeçalho `src/headers/neonx.h` para `src/headers/termprism.h`, o binário principal para `tprism` (e `tprism.exe` no Windows) e os pacotes de distribuição para o prefixo `termprism_*.zip`.

### Removido
- **Páginas Web Legadas:** removidos os arquivos `index.html` e `comparativo.html` da raiz do repositório.
- **Alvos de Arquitetura x86 e x64:** removido o suporte às arquiteturas x86 e x64 conforme registrado no histórico de commits.

# [2.4.15-STABLE] – 2026

> Comparação base: `v2.4.14..v2.4.15`

### Adicionado

- **CI/CD / Android:** Implementada lógica de detecção automática do Android NDK (Termux Bionic) nos workflows de release e testes, com fallback automático para a versão `r27c` via `nttld/setup-ndk`.
- **CI/CD / Testes:** Novo step de validação de cross-compilação para Android no Linux, garantindo a integridade dos binários via `readelf` (verificação de linkers `/system/bin/linker` e `linker64`).
- **Build / Scripts:** Adicionada dependência do pacote `binutils` no ambiente de build para suporte a ferramentas de inspeção de binários.

### Otimizado

- **Build / Android:** Refinamento do processo de compilação Android, incluindo a limpeza preventiva de bibliotecas estáticas (`libneonx_core.a`) antes do arquivamento para evitar artefatos residuais.
- **Build / Scripts:** Melhoria na robustez da função `create_zip` no `build.sh`, com verificações de erro rigorosas em cada etapa (cópia, chmod, compressão e movimentação) e validação de integridade do arquivo final.

### Corrigido

- **CI/CD / Release:** Ajustada a lógica de execução dos jobs de anúncio/bot para garantir que falhas ou cancelamentos em etapas não críticas não interrompam o fluxo principal de release.
- **Build / Makefile:** Garantida a permissão de execução (`chmod +x`) nos binários gerados via cross-compilação Android.

### Alterado

- **Build / Arquitetura:** Removido o suporte para arquiteturas Android `x86` e `x64` no `Makefile` e `build.sh`, focando exclusivamente em `arm64` e `arm32` para dispositivos móveis.
- **CI/CD / Workflow:** Atualizado o comando de build global para incluir a flag `--android` por padrão durante as etapas de compilação de todas as plataformas.

### Removido

- **Build / Android:** Suporte aos targets `android-x64` e `android-x86` e suas respectivas referências no template de build e geração de pacotes.

# [2.4.14-STABLE] – 2026

> Comparação base: `v2.4.13..v2.4.14`

### Corrigido
- **Script de Build (`build.sh`):** adicionada permissão de execução (`chmod +x "$final_bin"`) ao binário final na função `compile_android_tool()` antes da geração do pacote `.zip` via `create_zip`.

# [2.4.13-STABLE] – 2026

> Comparação base: `v2.4.12..v2.4.13`

### Adicionado
- **Makefile (Cross-compile Android NDK):** Adicionados os alvos `android-arm64`, `android-arm32`, `android-x64`, `android-x86` e `android-all` utilizando o Android NDK (Bionic libc) via `ANDROID_BUILD_TEMPLATE`, com detecção automática de `ANDROID_NDK` e flags dedicadas (`ANDROID_CFLAGS`, `ANDROID_LDFLAGS`, `ANDROID_API`).
- **Script de Build (`build.sh`):** Adicionadas as funções `find_android_ndk`, `compile_android_tool` e `compile_android_all`, além da flag `--android` na CLI e da opção `11. Android / Termux (Bionic) via NDK` no menu interativo.

### Corrigido
- **Inicialização de Locale no Android (`src/main.c`):** Adicionado fallback em `init_system_context` sob `#ifdef __ANDROID__` para tentar `setlocale(LC_ALL, "C.UTF-8")` e, em caso de falha, `setlocale(LC_ALL, "en_US.UTF-8")`.

### Alterado
- **Makefile e `build.sh` (`all-platforms` / `--all`):** O alvo `all-platforms` do `Makefile`, a flag `--all` e a opção `12. Compilar Todas as Plataformas` do `build.sh` passaram a incluir a compilação para Android (`android-all` / `compile_android_all`).
- **Menu Interativo (`build.sh`):** As opções 5 e 6 foram renomeadas para `Linux ARM64 (Musl) via Zig` e `Linux ARM32 (Musl) via Zig`, refletindo a separação entre os builds Linux Musl via Zig e Android Bionic via NDK.

# [2.4.12-STABLE] – 2026

> Comparação base: `v2.4.11..v2.4.12`

### Adicionado
- **Motor de Efeitos de Revelação (`reveal.c`, `reveal.h`):** Implementado o módulo `RevealEngine` para animações de revelação de caracteres no terminal, com suporte aos efeitos `waves`, `beams`, `rain`, `decrypt`, `matrix`, `wipe`, `scattered`, `burn`, `expand`, `middleout`, `sweep`, `print`, `rings` e `vhstape` (além de `none`).
- **Opções de CLI (`cli.c`):** Adicionadas as flags `-e` / `--effect [nome]` para seleção de efeito de revelação, `-R` / `--random-effect` para escolha aleatória de efeito e `-wr` / `--always-reveal` para execução contínua em loop.
- **Mensagens e Documentação de Ajuda (`msgs.c`, `msgs.h`):** Incluídas as descrições das novas flags na saída de ajuda (PT-BR e EN) e a mensagem de erro `MSG_ERR_INVALID_EFFECT` para efeitos inválidos informados via CLI.
- **Avaliação de Cor por Célula (`render_core.c`, `render_core.h`):** Adicionada a função `neonx_ctx_eval_cell_color` para calcular a cor final de cada célula aplicando filtros *matte*, opacidade por linha e *clamp* RGB.
- **Testes (`test_comprehensive.c`, `integration_test.sh`, `fuzz_parser.c`):** Adicionados casos de teste unitários, de integração e de *fuzzing* para validação dos efeitos de revelação e do parser de argumentos.

### Alterado
- **Pipeline de Renderização (`render.c`, `render.h`):** Integrado o `RevealEngine` ao `RenderPool` e ao `run_buffered_mode`, passando a despachar linhas via `reveal_render_line` quando um efeito está ativo, com suporte a avanço por tempo virtual (`reveal_virtual_ms`), modo estático e reinício de ciclo com sorteio de novo efeito quando `-wr` e `-R` são combinados.
- **Sistema de Build (`Makefile`, `build.sh`):** Incluído `src/core/reveal.c` na compilação da biblioteca `libneonx_core`, nos alvos de *cross-compilation* com `zig cc`, no build WASM e nos binários de testes unitários e de *fuzzing*.

# [2.4.12-beta.20] – 2026

> Comparação base: `v2.4.11..v2.4.12-beta.20`

### Adicionado

- **Reveal Engine:** Implementação de um novo sistema de efeitos de revelação de caracteres (`src/core/reveal.c` e `src/headers/reveal.h`), introduzindo transições visuais complexas ao renderizar texto.
- **Efeitos de Revelação:** Suporte inicial para 8 novos efeitos: `waves`, `beams`, `rain`, `decrypt`, `matrix`, `wipe`, `scattered` e `burn`.
- **CLI:** Novas flags de linha de comando `--effect` (ou `-e`) para selecionar um efeito específico e `--random-effect` (ou `-R`) para escolha aleatória de transição.
- **Sistema de Mensagens:** Adicionadas strings de erro e ajuda (`MSG_ERR_INVALID_EFFECT`) para suportar a validação dos novos parâmetros de efeito em Português e Inglês.
- **Testes:** Inclusão de testes abrangentes em `tests/unit/test_comprehensive.c` cobrindo a nova lógica de revelação e integração de fuzzer em `tests/fuzz/fuzz_parser.c`.

### Otimizado

- **Renderização de Células:** Refatoração da lógica de cálculo de cor em `src/core/render_core.c` com a criação da função `neonx_ctx_eval_cell_color`, centralizando o processamento de filtros matte, opacidade e clamping de RGB.
- **Pipeline de Renderização:** Otimização do loop principal em `src/core/render.c` para integrar o `RevealEngine` de forma condicional, minimizando o overhead quando nenhum efeito está ativo.

### Alterado

- **Build System:** Atualização do `Makefile` e `build.sh` para incluir o novo módulo `reveal.c` na compilação nativa, WebAssembly (WASM) e builds via Zig CC.
- **Lógica de Execução:** O modo bufferizado (`run_buffered_mode`) agora encerra automaticamente a execução após a conclusão de um efeito de revelação, caso nenhuma duração específica tenha sido definida pelo usuário.
- **Estrutura de Dados:** Expansão da struct `RenderPool` e `neonx_options` para suportar o estado e as configurações do motor de revelação.

### Corrigido

- **Permissões de Script:** Correção do modo do arquivo `build.sh` de `100644` para `100755` (executável).
- **Consistência de Renderização:** Garantia de que o estado de "limpeza de linha" ANSI (`\033[K`) seja mantido corretamente ao alternar entre o renderizador padrão e o motor de revelação.

# [2.4.11-STABLE] – 2026

> Comparação base: `v2.4.10..v2.4.11`

### Adicionado
- **CLI / Flags de paleta de cores (`src/core/cli.c`, `src/core/msgs.c`):** adicionadas as opções `-2` / `--256` para forçar a saída na paleta de 256 cores (`COLOR_256`) e `-b` / `--basic` para forçar a paleta ANSI básica de 16 cores (`COLOR_BASIC`), com atualização correspondente no texto de ajuda (`MSG_HELP_TEXT`) em português e inglês.
- **CLI / Entrada por arquivo posicional (`src/core/cli.c`, `src/core/msgs.c`):** adicionado suporte para informar o arquivo de entrada diretamente como argumento posicional (`opts->input_file`, incluindo `-` para entrada padrão) e atualizada a sintaxe de uso exibida na ajuda.
- **CLI / Validação de gradiente (`src/core/cli.c`, `src/core/msgs.c`):** adicionada validação que exige o uso conjunto de `--color1` (`-c1`) e `--color2` (`-c2`), exibindo a nova mensagem de erro `MSG_ERR_GRADIENT_PAIR` (código 400) e retornando código `3` quando apenas uma das opções é fornecida.
- **Renderizador / Modo básico de 16 cores (`src/core/render.c`):** implementada a função `rgb_to_ansi16_code` e o tratamento de `COLOR_BASIC` em `cli_set_color` para converter valores RGB em códigos ANSI de 16 cores (`30`–`37` e `90`–`97`).
- **Core / Isolamento de contexto (`src/core/render_core.c`, `src/headers/render_core.h`, `src/core/render.c`, `CONTRIBUTING.md`):** introduzida a estrutura `NeonxContext` com `neonx_context_init`, `neonx_default_context` e funções com prefixo `neonx_ctx_*` (como `neonx_ctx_render_line`, `neonx_ctx_set_vertical_opacity`, `neonx_ctx_set_matte_mode` e `neonx_ctx_set_matte_intensity`), permitindo múltiplos contextos de renderização isolados e atualizando `CONTRIBUTING.md` com exemplo de uso.
- **Testes (`tests/unit/test_comprehensive.c`, `tests/integration_test.sh`):** adicionados novos casos de teste unitários e ajustes nos testes de integração para cobrir as novas funcionalidades e validações.

### Corrigido
- **Renderizador / Leitura de entrada em buffer (`src/core/render.c`):** corrigido o controle de leitura em `load_input_data` para considerar `carry + bytes_read < raw_chunk` ao preencher o buffer e preservar bytes pendentes (`pending_bytes` / `pending_len`) quando o limite é atingido antes

# [2.4.10-STABLE] – 2026

> Comparação base: `v2.4.9..v2.4.10`

### Alterado
- **Workflows de CI/CD (`bot.yml`, `release.yml`, `beta-release.yml`):** adicionado o input booleano opcional `is_workflow_call` (padrão `false`) ao `bot.yml` e atualizado o parâmetro para `true` nas chamadas provenientes de `release.yml` e `beta-release.yml`. As condições de execução do job `🤖 NeonX AI Bot` e da etapa de commit no `bot.yml` passaram a verificar `inputs.is_workflow_call` em vez de `github.event_name == 'workflow_call'`.

# [2.4.8-STABLE] – 2026

> Comparação base: `v2.4.7..v2.4.8`

### Adicionado
- **Workflows / NeonX Bot:** criado o workflow `.github/workflows/bot.yml` para desacoplar a geração automatizada de `CHANGELOG.md`, `README.md` e notas de release por IA dos workflows de build e publicação, com suporte a `push`, `workflow_dispatch` e `workflow_call` nos modos `update-current`, `release` e `beta`.

### Corrigido
- **Workflows / Cross-Compile Zig:** corrigida a compilação cruzada para Linux ARM nos workflows `.github/workflows/release.yml` e `.github/workflows/beta-release.yml` ao substituir a action `goto-bus-stop/setup-zig@v2` (Zig `0.13.0`) por `mlugg/setup-zig@v2` com Zig `0.14.1`.

### Alterado
- **Workflows / Beta Release:** reestruturado `.github/workflows/beta-release.yml` nos jobs `build`, `bot` e `publish`, integrando a chamada ao `.github/workflows/bot.yml`, adicionando os inputs `diff_range` e `skip_bot`, suporte às diretivas `[skip bot]` e `diff:[...]` na mensagem de commit, além de fallback de notas (`release_notes.md`) e criação da tag beta antes da publicação.
- **Workflows / CI-CD:** habilitada a variável de ambiente `WERROR: '1'` nos passos `./build.sh --test` e `./build.sh --zig-all --wasm` dos workflows `.github/workflows/release.yml` e `.github/workflows/beta-release.yml`. Em `.github/workflows/tests.yml`, `WERROR` passou a ser configurado condicionalmente no passo `./build.sh --test` (`1` em runners Linux e `0` nos demais sistemas).
- **Scripts & Documentação:** atualizados `scripts/update_readme_release.py`, `.github/workflows/release.yml` e `README.md` para suportar o fluxo desacoplado de geração de changelog e notas em múltiplos modos de execução automatizada.

# [2.4.7-STABLE] – 2026

> Comparação base: `v2.4.6..v2.4.7`

### Corrigido
- **Build / Compilação Cruzada (Linux ARM):** corrigida a compilação cruzada com Zig
 em Linux ARM utilizando `mlugg` com a versão `0.14.1` do Zig.

# [2.4.5-STABLE] – 2026

> Comparação base: `v2.4.4..v2.4.5`

### Adicionado

- **Build System / CI:** Introduzida a variável de ambiente `WERROR`. Quando definida como `1`, o compilador trata todos os avisos como erros (`-Werror`), garantindo maior rigor na qualidade do código durante os testes automatizados no Linux.

### Otimizado

- **Segurança (Hardening):** Refinada a aplicação da flag `-fstack-clash-protection`. O sistema agora evita a aplicação desta flag em arquiteturas ARM quando utilizando o compilador Clang, prevenindo incompatibilidades conhecidas, enquanto mantém a proteção ativa em arquiteturas x86/x64 e outros compiladores compatíveis.

### Corrigido

- **Compilação ARM (Linux):** Resolvidos avisos de compilação em arquiteturas ARM64 e ARM32 através da supressão seletiva de `-Wno-deprecated-non-prototype` nos templates de build do Zig e no script de automação.
- **Compatibilidade de Build:** Ajustada a lógica do `Makefile` e `build.sh` para detectar corretamente o ambiente de compilação (Clang vs GCC e arquitetura do host) antes de aplicar flags de proteção de pilha e controle de fluxo (`-fcf-protection`).

### Alterado

- **Workflow de Testes (GitHub Actions):** Atualizado o job de testes para executar `make clean test` com a flag `WERROR=1` especificamente em runners Linux, forçando a interrupção do build caso novos warnings sejam introduzidos.
- **Templates de Build:** Atualizados os templates de compilação cruzada para `linux-arm64` e `linux-arm32`, removendo a flag `-fstack-clash-protection` da arquitetura ARM32 para garantir a estabilidade do binário final.

# [2.4.4-STABLE] – 2026

> Comparação base: `v2.4.3..v2.4.4`

### Otimizado

- **Arquitetura de Documentação:** Centralização completa dos guias de arquitetura (`ARCHITECTURE.md`) e desenvolvimento (`DEVELOPMENT.md`) dentro do arquivo `CONTRIBUTING.md`. Esta mudança visa facilitar a manutenção e garantir que novos desenvolvedores encontrem todas as diretrizes técnicas, padrões de código e fluxos de trabalho em um único ponto de referência.
- **Processo de Release:** Refinamento dos metadados de automação para o ciclo de vida do projeto, incluindo novas tags de commit para controle fino do CI/CD (ex: `bot: [Skip bot]`, `diff: [range]`) e lógica de versionamento dinâmico via `resolve_version.sh`.

### Alterado

- **Documentação Técnica:** Expansão profunda do guia de contribuição, agora detalhando o funcionamento interno da engine, incluindo:
    - **Aritmética de Ponto Fixo:** Explicação sobre o uso de Q16.16 (Zero FPU) e tabelas trigonométricas (LUT) via série de Taylor.
    - **Renderização por Driver:** Detalhamento da interface `RenderDriver` que desacopla o núcleo matemático da saída (CLI/WASM).
    - **Gerenciamento de Memória:** Descrição da estratégia de zero alocações no loop principal e uso de `Length Caching` para strings.
    - **Paralelismo:** Documentação do funcionamento do `RenderPool` e processamento de fatias de linhas via threads.
- **Estrutura de Arquivos:** Atualização do mapa do repositório refletindo a organização atual entre `src/core`, `src/headers`, `tools` e `tests`.
- **README.md:** Ajuste pontual na versão e referências de documentação.

### Removido

- **Arquivos Redundantes:** Exclusão dos arquivos `ARCHITECTURE.md` e `DEVELOPMENT.md`, cujos conteúdos foram integrados e expandidos no novo `CONTRIBUTING.md`.

# [2.4.3-STABLE] – 2026

> Comparação base: `v2.4.2..v2.4.3`

### Adicionado

- **Workflow de Release:** Introduzida a entrada `diff_range` no workflow do GitHub Actions, permitindo especificar manualmente o intervalo de comparação (ex: `v2.4.2..HEAD`) para geração de notas via IA.
- **Workflow de Release:** Adicionada a opção `skip_bot` (via input ou flag `[skip bot]` no commit) para permitir a compilação de binários sem disparar as atualizações automáticas de `README.md` e `CHANGELOG.md`.
- **Scripts de Automação:** Implementada lógica de resolução de tags Git no script `update_readme_release.py`, capaz de identificar automaticamente a última versão estável ou converter referências curtas (como "new" ou "2.4.2") em referências válidas do Git.

### Otimizado

- **Geração de Contexto para IA:** O script de atualização agora coleta o `diff` real do código (limitado a 18.000 caracteres) e estatísticas de arquivos (`--stat`), enviando um contexto técnico muito mais rico para o modelo de linguagem.
- **Filtros de Diff:** Refinados os filtros de exclusão no `diff` para ignorar arquivos binários, assets de imagem, arquivos `.wasm` e o próprio `CHANGELOG.md`, focando a análise apenas em mudanças lógicas.

### Alterado

- **Script de Release:** O `update_readme_release.py` foi extensivamente reescrito para suportar múltiplos provedores de IA (GitHub Models e Gemini) e agora gerencia a atualização do `CHANGELOG.md` de forma programática.
- **Gerenciamento de Versão:** O processo de commit automático do bot agora inclui explicitamente a atualização do `version.txt` e sincroniza as notas de release geradas entre o GitHub e os arquivos locais.

### Corrigido

- **Configuração do Ambiente:** Ajustado o `.gitignore` para garantir a exclusão correta de diretórios de cache do Python (`__pycache__`) e binários temporários de ferramentas internas (`tools/calc`).
- **Robustez do Workflow:** Melhorada a extração de mensagens de commit para evitar falhas quando o cabeçalho do commit contém caracteres especiais ou espaços inesperados na definição do `diff`.

# [2.3.0-STABLE] – 2026

### Adicionado
- **Renderização multithread com pool persistente (`RenderPool`):** `render.c` agora divide quadros grandes (`>= 16` linhas, mínimo de `8` linhas por thread, até `8` threads) entre trabalhadores persistentes via `pthreads` (Linux/Android/macOS) e `CreateThread` + `CONDITION_VARIABLE` (Windows), com emissão atômica por fatia via `writev` e controle opcional via variável `NEONX_THREADS`.
- **`Makefile` completo na raiz:** Suporte a compilação local automática (`clang` preferencial com fallback para `gcc` e detecção automática de Termux/Android), alvos `make`, `make release`, `make test`, `make sanitize` (`ASan + UBSan`), `make calc`, `make install` / `make uninstall`, `make clean`, além de alvos opcionais `make wasm` e `make zig-all` / `make zig-<plataforma>` com versionamento dinâmico via `scripts/resolve_version.sh` e rastreamento em `src/headers/*.h`.
- **Versionamento dinâmico SemVer + Workflows de Release e Beta (`.github/workflows/release.yml` e `.github/workflows/beta-release.yml`):**
  - `Makefile` e `build.sh` calculam a versão do binário dinamicamente a cada compilação sem depender de leitura do `version.txt` (`beta` por padrão; `<X.Y.Z>-STABLE` com `make release` ou `./build.sh --release`), gravando `version.txt` apenas ao final da build para o repositório (nunca incluído nos pacotes de release ou pre-release).
  - `release.yml` dispara automaticamente em commits na `main` com `[release]` (`[release patch]`, `[release minor]`, `[release major]`, inclusive `version: [release]`) ou manualmente via `workflow_dispatch`, auto-incrementa a tag SemVer (`v2.3.0 -> v2.3.1`), analisa o `git diff` real entre versões (com suporte a `diff: [<base>..new]` no commit ou `diff_range` manual e `[Skip bot]` / `skip_bot` para compilar a release pulando o bot), gera/atualiza `CHANGELOG.md`, `README.md` e `release_notes.md` via `scripts/update_readme_release.py` (priorizando **GitHub Models** com fallback para Gemini API e gerador local), valida testes/sanitizers, compila as 8 plataformas via Zig (`0.13.0`) + WASM (`3.1.64`) e publica a release oficial com `SHA256SUMS.txt`.
  - `beta-release.yml` gera builds `vX.Y.Z-beta.<run>` em pushes normais na `main` (ou via `workflow_dispatch`) e publica automaticamente como **Pre-release** no GitHub para testes públicos.
- **Flags CLI não-interativas no `build.sh`:** Adicionados `--zig-all` e `--all` com código de saída adequado em caso de falha, além de suporte ao menu interativo corrigido para rodar de qualquer diretório (`SCRIPT_DIR`).
- **Modularização do CLI (`src/core/cli.c` + `src/headers/cli.h`):** Extraído o parser de argumentos de `main.c` para módulo isolado com testes unitários dedicados em `tests/unit/test_comprehensive.c`.
- **Fuzzing contínuo (`tests/fuzz/fuzz_parser.c` + `make fuzz`):** Adicionado harness dual (`libFuzzer` no CI Linux com `clang -fsanitize=fuzzer,address,undefined` e `FUZZ_STANDALONE` no `make test` / `make sanitize`) cobrindo parsers numéricos, cores HEX, presets e shaders Q16.16, além de guia de segurança contra overflow Q16.16 no `CONTRIBUTING.md`.

- **Flag `-j [threads]` para multithreading forçado (`1–64`):** Permite especificar exatamente quantas threads trabalhadoras utilizar no `RenderPool` e ignora automaticamente a trava de texto curto (`MT_LINE_THRESHOLD` / `MIN_LINES_PER_THREAD`) sempre que `-j` estiver ativa.
- **Quantização de cores em 5 níveis (`--quantized` / `-q [1-5]`):** Níveis `1` (6 bits, mais suave) até `5` (2 bits, mais agressivo) via replicação de bits preservando toda a faixa `[0, 255]`; omitir a flag mantém 100% da qualidade original em RGB 24-bit (`neonx_set_quantization_level` também exportada no WASM).

### Otimizado
- **Leitura ultrarrápida de entrada (`load_input_data`):** Substituída a leitura caractere a caractere via `fgetws` + `wcsnlen` + `wcslen` por leitura em blocos de **128 KiB** (`read` / `_read`), pré-alocação do pool via `fstat` para arquivos regulares e decodificação direta em passada única (caminho rápido vetorizável para ASCII + decodificador UTF-8 inline sem lock de `stdio`, já sanitizando `0x1B` na mesma passada).
- **Modo stream híbrido (`run_stream_mode` / `-L`):** Substituída a leitura linha a linha via `fgetws` + `write()` unitário por leitura em bloco (`64 KiB` via `read()` + dreno não-bloqueante via `poll(..., 0)`), decodificação/emissão UTF-8 inline sem `wcrtomb`, emissão em lote via `writev` e alocação adaptativa de threads no `RenderPool` (1 thread inline sem custo de mutex/futex em streams intermitentes ou lotes `< 16` linhas, escalando automaticamente até `AUTO_MAX_RENDER_THREADS` em rajadas e respeitando `-j <N>` com clamping de fatias úteis).
- **Emissão de escapes ANSI sem `snprintf` por pixel:** Substituição por conversor inteiro rápido (`fast_u8_to_ascii`), buffers dinâmicos `SliceBuf` por fatia e escrita `wcrtomb` / UTF-8 inline thread-safe.
- **`render_core.c`:** Eliminação de quantização duplicada e multiplicação unitária redundante; clamping estrito de opacidade e intensidade mate para `[0, FIXED_ONE]`.

### Corrigido
- **Bug de linhas brancas no modo `-m 2`:** `cli_reset_color` (e `wasm_reset_color`) agora zeram `last_r = last_g = last_b = -1` no fim de cada linha, impedindo que o cache de cor pule a emissão ANSI das linhas seguintes em `banner.txt` e demais textos multilinha; também removido `\033[0m` duplicado ao fim das fatias.
- **Auditoria matemática de presets e modo `15` (`shader_scanline_fixed`):**
  - Corrigido o wrap cíclico vertical da faixa no modo `15` (`radar`, `scanner`, `crt`) para que a scanline não suma da tela após ~2s, além da continuidade de intensidade (`1.0 → 0.5`) sem faixa escura nas bordas.
  - Removidos ângulos conflitantes (`angle >= 0`) em presets de geometria própria/limitada (`wormhole` modo `12`, `prism` modo `13`, `nebula` modo `14`, `sunset` e `dracula` modo `1`) que sobrescreviam túneis, losangos e ondas com rampas lineares.
  - **Modo `-m 11` (`shader_pulse_fixed`):** Removido o deslocamento `phase << 1` (que acelerava os feixes de arco em `4×` contra os anéis de cor e causava overflow/flickering) passando a sincronizar `(dist - phase) >> 1` em 64 bits, preservando a modulação original de arcos escuros `[0.20, 1.00]`.
  - Corrigidas paletas e velocidades comprovadamente fora do tema ou estroboscópicas via simulação (`matrix`, `hacker` e `radar` sem magenta de `off_r == off_b`; `blood` sem ciano e com `speed` reduzido de `26214` para `13107`; `rose`, `acid`, `chaos`, `sunset`, `dracula`, `nebula`, `forest`, `ice`, `toxic`, `midnight`, `scanner` e `crt` via `use_gradient` exato e `acid` reduzido de strobe `9.16 Hz` para `speed = 13107`).
- **Escala e limites das flags `-s` e `-f`:** Aceitam agora valores de `0.001` até `10.0` (com conversão interna `/ 10`, mapeando `1.0` do usuário para `0.1` interno e `10.0` para `1.0`, mantendo precisão fracionária como `0.001`, `0.25`, `1.5`), atualizando mensagens de ajuda e validações.
- **Precisão da LUT de seno (`cordic_sin_init`):** Adicionado termo de 7ª ordem (`- x^7 / 5040`) na série de Taylor inteira e corrigida simetria ímpar + aritmética 64-bit em `neonx_fast_sin_fixed` e `neonx_fast_dist_fixed` (todos os 361/361 ângulos aprovados em `test_math.c`, que agora retorna código de erro real).
- **WASM (`main_wasm.c`) e parser (`main.c` / `math_fixed.c`):** Corrigido underflow de buffer em `main_wasm.c`, respeitado `--no-ansi` (`COLOR_NONE`) em `neonx_render_line`, e unificado `neonx_str_to_int` / `neonx_parse_scaled_rate` / `neonx_parse_hex_color` com validação estrita de limites (`-max-lines` até `1000000`, `--fo` dentro de `[0.0, 1.0]`).
- **Desacoplamento de velocidade (`-s`) e taxa de quadros (`-F`) + pacing real de FPS:** Em `run_buffered_mode` (`render.c`) e `neonx_compute_elapsed_phase` (`math_fixed.c`), a fase da animação agora avança pelo relógio monotônico real (`elapsed_us`) em vez de incrementar a cada frame — mantendo exatamente a mesma velocidade visual em 30, 60, 120, 240 ou 360 FPS (aumentar `-F` agora apenas suaviza o gradiente sem acelerar as cores) e usando deadline monotônico no `sleep_us` para descontar o tempo de renderização.
- **Portabilidade de cross-compilação, macOS e scripts:** Removidas flags ELF do host (`-Wl,-z,relro`, `-fcf-protection=full`, `-fstack-clash-protection`) dos alvos Windows/macOS/ARM no `build.sh` e `Makefile`; corrigida a detecção de núcleos de CPU no macOS (`sysctlbyname("hw.ncpu")` + `_DARWIN_C_SOURCE` em `render.c`) e substituído `usleep` por `nanosleep` em `terminal.c`; `build.sh` e `tests/integration_test.sh` agora resolvem automaticamente o diretório do projeto independente de onde forem executados, com 28 testes de integração.

### Removido / Simplificado
- **Remoção completa do módulo de integridade e criptografia:** Excluídos `integrity.c/.h`, `monocypher.c/.h`, `math_fixed_internal.h`, `tools/keygen.c`, `tools/sign_binary.c`, `tools/gen_config.c`, `verify.sh` e diretório `keys/`, além de strings obsoletas de verificação/doação, mantendo o código 100% livre sob **GPLv3**.
- **Internacionalização enxuta:** Idiomas reduzidos para **Português (`pt`)** e **Inglês (`en`)** em `msgs.c`.

# [2.2.7-STABLE] – 2026

### Adicionado
- **4 novos modos de shader (12–15):** O motor de renderização agora conta com 16 modos no total.
  - `12` — **Tunnel:** zoom radial com ilusão de profundidade e rotação ao redor do centro.
  - `13` — **Diamante:** distância de Manhattan (`|x-cx| + |y-cy|`) gerando padrão de losango.
  - `14` — **Turbulência:** três harmônicos senoidais sobrepostos em frequências distintas, efeito tipo Perlin inteiro.
  - `15` — **Scan Line:** faixa de luz que varre verticalmente com fundo em meio-tom.
- **10 novos presets temáticos:** `wormhole`, `vortex`, `diamond`, `prism`, `chaos`, `acid`, `nebula`, `radar`, `scanner`, `crt`. Total sobe para 31 presets.
- **Gradiente fixo por preset (`use_gradient`):** A struct `PresetConfig` agora suporta duas cores RGB exatas (`gr/gg/gb` e `gr2/gg2/gb2`) para interpolação direta sem paleta senoidal. Presets `fire` e `lava` usam esse mecanismo — eliminando qualquer possibilidade de cor fora do escopo definido.
- **Ferramenta `calc` (`tools/calc.c`):** Calculadora de ponto fixo Q16.16 para desenvolvimento de presets.
  - `./calc <valor>` — converte decimal para Q16.16.
  - `./calc <graus> --graus` — converte ângulo para campo `angle` do preset.
  - `./calc palets [nome|família]` — lista offsets senoidais por família de cor com HEX aproximado.
  - `./calc hex "#RRGGBB"` — converte HEX direto para campos `use_gradient` e sugere paleta senoidal mais próxima.
  - `./calc gen <família> [n]` — gera N variações calculadas via HSL para a família de cor, com HEX e offsets prontos.
- **Detecção automática de modo de cor:** `detect_color_mode()` em `terminal.c` lê `$COLORTERM` e `$TERM` e seleciona automaticamente entre true color (`\033[38;2;R;G;Bm`) e 256 cores (`\033[38;5;Nm`). Terminais sem suporte a true color usam o cubo 6×6×6 como fallback.

### Corrigido
- **`-A` funcionando em todos os modos:** O offset do ângulo (`grad_cos_fixed` / `grad_sin_fixed`) era aplicado apenas no `default` (modo 0). Agora é aplicado após o `switch`, afetando todos os 16 modos. Presets com modos de direção própria (3, 5, 7, 8, 11, 13) foram corrigidos para `angle = -65536` (desabilitado).
- **Gradiente do vaporwave:** O preset `vaporwave` usava ângulo `4915200` (75°) que distorcia o gradiente vertical do modo 3. Corrigido para `angle = -65536`.
- **Velocidade e cores do `fire`:** Speed reduzido de `26214` para `16384`. Cores corrigidas via `use_gradient` com vermelho `#DC1E00` → laranja `#FF9400` e ângulo de 120°, eliminando verde e roxo indesejados.
- **Cores do `lava`:** Corrigido via `use_gradient` com vermelho escuro `#780000` → laranja escuro `#DC3C00`, sem ciclar pelo espectro completo.

### Otimizado
- **`CliDriverCtx` persistente entre linhas no `run_buffered_mode`:** O contexto de cor (`last_r/g/b`) agora é mantido entre todas as linhas do mesmo frame, evitando reemissão desnecessária de escapes de cor no primeiro pixel de cada linha. Reduz o volume de dados enviados ao PTY em frames com cores estáveis.
- **`memcpy` direto para strings fixas no loop de render:** Substituição de `safe_append` (que chama `vsnprintf`) por `memcpy` direto para os bytes fixos `\r` e `\033[0m\033[K\n`, reduzindo overhead por linha.
- **Remoção de FPU do código de produção:** Todas as ocorrências de `float`/`double` foram eliminadas dos arquivos de produção.
  - `math_fixed.c`: `sin()` da libm substituído por série de Taylor em ponto fixo puro (CORDIC) para popular a LUT — sem dependência de `<math.h>` em runtime.
  - `render_core.c`: `precalc_gradient_angle` substituído por `neonx_fast_sin_fixed` + `FIXED_PI_2`.
  - `render.c`: todos os `FLOAT_TO_FIXED(float)` substituídos por shifts diretos.
  - `main.c`: `strtod` substituído por `secure_str_to_fixed` (parser inteiro puro); `0.2f` → constante `13107`.
  - `math_fixed.h`: macros `FLOAT_TO_FIXED` e `FIXED_TO_FLOAT` removidas.
- **Adição de `DEG_TO_RAD_FIXED` em `math_fixed.h`:** Constante inteira `1143` (π/180 × 65536) para conversão de graus sem FPU.

# [2.2.6-STABLE] – 2026

### Adicionado
- **Adição de Presets:** O arquivo `shaders.c` foi atualizado e para incluir novos Presets.
- **Adição de Ferramentas:** A pasta `tools/` agora tem um arquivo `gen_config.c` que substitui o script em python `sync_build.py`, que cuida da geração de IDs de build.

## [2.2.5-STABLE] – 2026

### Adicionado
- **Assinatura Efêmera Automática:** O sistema de build agora gera chaves criptográficas temporárias automaticamente caso não existam, garantindo que o binário esteja sempre assinado para verificações de integridade sem configuração manual.
- **Isolamento Arquitetural Modular:** O arquivo `build_config.h` foi movido definitivamente para o diretório `headers/`, limpando o escopo da raiz e eliminando riscos de conflito em diretivas de inclusão `-I`.

## [2.2.4-STABLE] – 2026

### Adicionado
- **Sincronização de Fase do Motor:** Implementação de um sistema de sincronização técnica baseado em hashes de metadados para garantir fidelidade cromática absoluta em todas as plataformas.
- **Build ID Dinâmico:** Introdução de identificadores de build hexadecimais (`DX22`, `FX11`) para rastreamento de variantes de compilação e controle de qualidade.
- **Proteção TTY Inteligente:** Implementação de detecção automática de terminal (`isatty`) para prevenir execuções sem dados e limpar sequências ANSI em redirecionamentos (ex: `neonx --license > LICENSE.txt`).

### Otimizado
- **Filtro de Fidelidade Cromática:** Refinamento da lógica de cores para garantir estabilidade visual e prevenir glitches em builds não sincronizados.

## [2.2.3-STABLE] – 2026

### Adicionado
- **API Pública Unificada (`headers/neonx.h`):** Criação de um cabeçalho consolidado para facilitar o uso do NeonX Core como biblioteca em projetos externos, documentando as principais interfaces de renderização e matemática.
- **Documentação de Arquitetura:** Inclusão do arquivo `ARCHITECTURE.md` detalhando os princípios de design, fluxo de dados e estrutura do projeto.
- **Robustez na Inicialização:** Refatoração do carregamento da chave de integridade em `core/integrity.c` para mitigar riscos de race conditions e melhorar a segurança do estado global.

### Otimizado
- **Cache de Comprimento de Linhas:** Implementação de cache para comprimentos de strings na estrutura `Content`, eliminando chamadas redundantes a `wcslen` e `wcsnlen` durante o loop de animação, resultando em ganho significativo de performance.
- **Simplificação de Dependências:** Refatoração interna para utilizar o novo cabeçalho `neonx.h`, reduzindo o acoplamento e simplificando a manutenção.

### Alterado
- **Documentação Técnica:** Adicionados comentários sobre o tratamento de caracteres fora do BMP (Emojis) em sistemas Windows devido à natureza UTF-16 do `wchar_t`.

## [2.2.2-STABLE] – 2026

### Adicionado
- **Gradientes Customizados (v2.2.2):** Introdução das flags `--color1` e `--color2` (ou `--c1` / `--c2`), permitindo transições suaves entre cores hexadecimais arbitrárias (ex: `#FF0000` para `#FFA500`).
- **Paridade Total WASM:** A interface WebAssembly agora exporta as mesmas funcionalidades do CLI, incluindo suporte a presets (`neonx_wasm_set_preset`), controle de paleta (`neonx_wasm_set_palette_offsets`) e reset de estado.
- **Refatoração RenderDriver:** Unificação da arquitetura de saída entre CLI e WASM utilizando a abstração `RenderDriver`, garantindo que toda lógica de cor e caractere passe por uma interface agnóstica de plataforma.

### Alterado
- **Internacionalização:** Atualização das mensagens de ajuda em todos os 19 idiomas para incluir as novas opções de gradiente personalizado.
- **Versão Global:** Salto de versão para 2.2.2 em todos os componentes do ecossistema (CLI, Core e WASM).

## [2.2.1-STABLE] – 2026

### Adicionado
- **Suporte a Paletas Customizadas:** O motor de renderização agora supports offsets de fase RGB individuais por preset. Isso permite cores precisas e fiéis para temas como `Dracula` e `Synthwave`.
- **Novos Presets Estéticos:** Adição de 7 novos temas: `vaporwave`, `ocean`, `forest`, `blood`, `hacker`, `synthwave` e `dracula`.
- **Interface de Ajuda Expandida:** O menu `--help` agora lista dinamicamente todos os presets disponíveis em múltiplos idiomas.

### Corrigido
- **Blindagem do Parser de Argumentos:** Corrigida falha onde flags subsequentes (ex: `-L`) eram "engolidas" se passadas como valor para a flag `--preset`.
- **Validação de Presets:** O sistema agora valida se o nome do preset existe antes de iniciar a renderização, exibindo um erro amigável em caso de falha.
- **Ajuste Cromático do Tema Dracula:** O preset `dracula` foi reconfigurado para usar tons sombrios de roxo e rosa, eliminando cores quentes indesejadas.

## [2.2.0-STABLE] – 2026

### Adicionado
- **Sistema Centralizado de Estilos (`headers/style.h`):** Introdução de um arquivo dedicado para gerenciar macros de formatação ANSI, incluindo o novo logotipo dinâmico `LOGO_NEONX` e padronização visual das mensagens de erro e alertas.
- **Expansão Massiva de Internacionalização (i18n):** O suporte a idiomas foi expandido de 13 para 19 línguas (incluindo Polonês, Indonésio, Turco, entre outros).
- **Integração de Keygen Otimizada:** A ferramenta interna `tools/keygen.c` agora suporta extração direta do array C (`--print-hex`).
- **Refinamento do Build System:** A macro `GENERIC_NEONX_KEY` injetada dinamicamente pelo `build.sh` agora trata adequadamente a nova extração em múltiplas linhas do keygen.

## [2.1.9-STABLE] – 2026

### Corrigido
- **Segurança e Melhores Práticas (Format Strings):** Implementação de `__attribute__((format(printf, ...)))` em todas as funções wrapper de log/erro.
- **Limpeza de Código:** Remoção de diretivas `#pragma GCC diagnostic` manuais.
- **Estabilidade no Windows:** Adicionada a macro `_CRT_SECURE_NO_WARNINGS` globalmente.

## [2.1.8-INTERNAL] – 2026

### Corrigido
- **Linkedicao Windows (MSVC/Zig):** Ajuste na nomenclatura das bibliotecas estáticas de `.a` para `.lib`.
- **Avisos de Compilação:** Adicionada a flag `-Wno-format-nonliteral` no script de build.

## [2.1.7-INTERNAL] – 2026

### Corrigido
- **Compatibilidade macOS (Bash 3.2):** Refatoração do script `build.sh` para remover o uso de arrays associativos (`declare -A`).
- **Portabilidade de Build:** Correção na detecção do dispositivo nulo e tratamento de flags de endurecimento por plataforma.

## [2.1.6-STABLE] – 2026

### Corrigido
- **Overflow Crítico em `neonx_isqrt64`:** Corrigido o erro de truncamento na função de raiz quadrada que afetava cálculos de distância em coordenadas grandes.

### Adicionado
- **Suíte de Testes Abrangente:** Implementação de `tests/unit/test_comprehensive.c`.
- **Modo de Teste Verboso:** Nova flag `./build.sh --test-debug`.

## [2.1.5-STABLE] – 2026

### Adicionado
- **Aleatoriedade de Fase Aprimorada:** Nova função `neonx_random_phase()` com entropia real do sistema.
- **Alta Precisão Fracionária:** A fase inicial aproveita os 16 bits de precisão do sistema de ponto fixo.
- **Proteção contra Overflows:** Máscaras de bits (30 bits) para evitar estouros aritméticos.

### Alterado
- **Unificação de Flags de Fase:** As flags `-p` e `-P` agora são sinônimas.
- **Limpeza de Estruturas:** Removido o campo redundante `start_phase_fixed`.

## [2.1.4-STABLE] – 2026

### Corrigido
- **Bug de Opacidade (-o):** Correção de erro de escala na aritmética de ponto-fixo.

## [2.1.3-STABLE] – 2026

### Adicionado
- **Segurança e Robustez Numérica:** Substituição do parser manual por `secure_str_to_fixed`.
- **Gestão de Memória em Sinais:** O tratador de `SIGINT` agora libera explicitamente o buffer de conteúdo.

## [2.1.2-STABLE] – 2026

### Adicionado
- **Expansão de Testes i18n:** Novos casos de teste para Espanhol e Chinês.
- **CI/CD Robusto:** Validação de caracteres multi-byte em Linux, macOS e Windows.

### Alterado
- **Melhoria na Detecção de Idioma:** Isolamento correto do código de idioma com sufixos de codificação.
- **Ordem de Inicialização:** `setlocale(LC_ALL, "")` movida para o início de `init_system_context`.
- **Refatoração do Sistema de Assinatura:** `sign_binary` agora envia a assinatura via STDOUT.

## [2.1.1-STABLE] – 2026

### Adicionado
- **Arquitetura Modular (NeonX Core):** Motor dividido em `core/math_fixed.c`, `core/shader_effects.c` e `core/render_core.c`.
- **Suporte Robusto a WebAssembly (WASM):** Bridge WASM em `main_wasm.c` e interface HTML interativa.
- **Sistema de Assinatura Efêmera:** Chaves Ed25519 temporárias geradas automaticamente no build.
- **Novas Flags de CLI:** `-max-lines` e `-P`.

## [2.0.4-STABLE] – 2026

### Adicionado
- **Assinatura Ed25519 embutida** com verificação via Monocypher.
- **Motor de shaders em ponto-fixo** Q16.16 com 12 modos de animação.
- **Interface com o terminal** via `Content`, `sleep_us`, `free_content`, `handle_sigint`.
- **Sistema de mensagens i18n** com detecção automática via `LANG`.
- **Monocypher** integrado para funções criptográficas.