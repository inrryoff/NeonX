# Guia de Contribuição, Arquitetura e Biblioteca C — Termprism 🌈

Bem-vindo(a) ao **Termprism**! Este guia reúne tudo o que você precisa para contribuir com segurança — desde reportar bugs e sugerir presets até navegar pela arquitetura em C puro, entender o papel de cada função e integrar o motor como biblioteca via `termprism.h`.

## 📑 Sumário

- [Parte 1 — Para Usuários e Contribuidores (Sem Código C)](#parte-1--para-usuários-e-contribuidores-sem-código-c)
  - [1. Reportando Bugs e Problemas Conhecidos](#1-reportando-bugs-e-problemas-conhecidos)
  - [2. Melhorando a Documentação (PRs de Docs)](#2-melhorando-a-documentação-prs-de-docs)
  - [3. Sugerindo Presets, Paletas e Melhorias](#3-sugerindo-presets-paletas-e-melhorias)
  - [4. Fluxo de Pull Request e Tags de Automação](#4-fluxo-de-pull-request-e-tags-de-automação)
- [Parte 2 — Para Desenvolvedores (Arquitetura, API C & Guias)](#parte-2--para-desenvolvedores-arquitetura-api-c--guias)
  - [1. Arquitetura do Termprism](#1-arquitetura-do-termprism)
    - [Princípios Fundamentais de Design](#princípios-fundamentais-de-design)
    - [Estrutura Completa de Arquivos](#estrutura-completa-de-arquivos)
    - [Fluxo de Dados Passo a Passo](#fluxo-de-dados-passo-a-passo)
    - [Mapa de Funções por Módulo](#mapa-de-funções-por-módulo)
  - [2. Usando o Termprism como Biblioteca C (`termprism.h`)](#2-usando-o-termprism-como-biblioteca-c-termprismh)
    - [Compilação e Linkagem](#compilação-e-linkagem)
    - [Exemplo Completo (Contexto Isolado + RevealEngine)](#exemplo-completo-contexto-isolado--revealengine)
    - [Referência Completa das Funções Exportadas por `termprism.h`](#referência-completa-das-funções-exportadas-por-termprismh)
  - [3. Desenvolvendo no Termprism (Guia Prático)](#3-desenvolvendo-no-termprism-guia-prático)
  - [4. Boas Práticas de Programação do Termprism](#4-boas-práticas-de-programação-do-termprism)

---

# Parte 1 — Para Usuários e Contribuidores (Sem Código C)

Você não precisa programar em C para ajudar o Termprism a evoluir. Testes em emuladores de terminal diferentes, ajustes de documentação e novas combinações visuais fazem diferença direta no projeto.

## 1. Reportando Bugs e Problemas Conhecidos

Antes de abrir uma **Issue** usando os formulários em [`.github/ISSUE_TEMPLATE/`](./.github/ISSUE_TEMPLATE/bug_report.yml), confira os comportamentos esperados abaixo:

| Sintoma / Situação | Causa Esperada ou Solução Rápida |
| --- | --- |
| **O terminal exibe um aviso de uso e fecha** | O Termprism evita travamento em TTY interativo quando não recebe dados via pipe (`\|`) ou arquivo. Use `echo "Olá" \| tprism` ou `tprism banner.txt`. |
| **Saída em pipe (`\|`) ou redirecionamento (`>`)** | Comandos informativos (`--help`, `-v`) desativam escapes ANSI quando `STDOUT` não é um TTY; já a renderização preserva cores em pipes por padrão (use `--no-ansi`, `NO_COLOR=1` ou `TERM=dumb` para texto puro). |
| **Cores estranhas em terminais antigos ou SSH simples** | O padrão é TrueColor 24-bit. Se seu terminal não suportar 24-bit, teste `--256` (`-2`) ou `--basic` (`-b`). |
| **Texto animado em múltiplas linhas no Windows / Termux** | Confirme que o locale está em UTF-8 (`LANG=C.UTF-8` ou `en_US.UTF-8`). |

Se o problema persistir, abra uma **Issue** incluindo:
1. **Sistema e terminal:** Linux/Windows/macOS/Android-Termux + emulador usado.
2. **Versão instalada:** saída de `tprism -v --no-ansi`.
3. **Comando reproduzível:** ex.: `cat banner.txt | tprism -m 10 --preset matrix`.
4. **Comportamento observado vs. esperado.**

## 2. Melhorando a Documentação (PRs de Docs)

- **`README.md`:** porta de entrada do projeto (instalação, comparativo, exemplos, flags e presets).
- **`CONTRIBUTING.md`:** este guia de contribuição, arquitetura, mapa de funções e API da biblioteca C.
- **`CHANGELOG.md`:** histórico técnico de versões (evite editar entradas passadas manualmente).
- **Internacionalização (`src/core/msgs.c`):** textos de ajuda e erros em Português (`pt`) e Inglês (`en`).

Commits exclusivos de documentação podem incluir `[skip ci]` na mensagem quando não alterarem código C/JS/workflows.

## 3. Sugerindo Presets, Paletas e Melhorias

Você pode experimentar novas combinações diretamente no CLI ou no [Simulador Web](https://termprism.web.app/simulador.html):

```bash
# Testando gradiente customizado no modo onda (-m 4)
cat banner.txt | tprism -m 4 --c1 "#00ffcc" --c2 "#7b2cbf" -s 1.2 -f 0.8
```

Ao sugerir um preset via [Feature Request](./.github/ISSUE_TEMPLATE/feature_request.yml), informe:
- **Nome curto** sem espaços (ex.: `ocean_deep`).
- **Modo (`-m 0..15`)**, velocidade (`-s`), frequência (`-f`) e ângulo (`-A`).
- **Cores HEX (`--c1` e `--c2`)** ou paleta desejada.

## 4. Fluxo de Pull Request e Tags de Automação

1. Faça um **Fork** e crie uma branch a partir da `main`:
   ```bash
   git checkout -b fix/melhora-documentacao
   ```
2. Use commits claros (`docs:`, `feat:`, `fix:`, `refactor:`).
3. Antes de abrir o PR, valide testes e complexidade (`make test WERROR=1`, `make sanitize`, `lizard .`).

> **Tags especiais nos commits da `main` (mantenedores):**
> - `[skip ci]`: pula pipelines de CI/CD.
> - `version: [release]` (`[release patch]` / `[release minor]` / `[release major]`): dispara o workflow `release.yml`.
> - `diff: [3.0.0..new]`: define o intervalo Git analisado em `update_readme_release.py`.
> - `bot: [Skip bot]`: publica a release sem reescrever `CHANGELOG.md` / `README.md`.

---

# Parte 2 — Para Desenvolvedores (Arquitetura, API C & Guias)

## 1. Arquitetura do Termprism

O Termprism funciona como uma **engine de renderização procedural 2D para terminal**, e não como um colorizador linha a linha. Cada quadro é calculado em memória com inteiros Q16.16, convertido em escapes ANSI compactos e emitido em lote.

### Princípios Fundamentais de Design

1. **Aritmética de Ponto Fixo Q16.16 (Zero FPU em `src/`):**
   Toda matemática (`sin`, distância euclidiana, rotação, opacidade, interpolação RGB e avanço de fase) usa inteiros de 32/64 bits no formato **Q16.16** (`1.0 == FIXED_ONE == 65536`), com tabela trigonométrica (`LUT_SIZE = 4096`) gerada por CORDIC inteiro. Isso garante saída bit a bit idêntica em x86, ARM, Android, Windows e WebAssembly.
2. **Desacoplamento por Driver (`RenderDriver`):**
   `render_core.c` e `reveal.c` não conhecem `stdout` nem DOM JS. Eles invocam exclusivamente os callbacks de `RenderDriver` (`set_color`, `reset_color`, `put_char`, `ctx`, `color_mode`), permitindo reaproveitar o mesmo motor no CLI nativo, nos testes unitários e no bridge WASM (`main_wasm.c`).
3. **Inteligência de TTY:**
   - Se `STDIN` for um TTY interativo sem pipe ou arquivo posicional, `tprism` exibe o uso e encerra sem bloquear em `read()`.
   - Mensagens de ajuda/versão removem escapes quando `STDOUT` não é um TTY (`isatty`), enquanto pipes renderizados mantêm cores ANSI (desligáveis via `--no-ansi`, `NO_COLOR=1` ou `TERM=dumb`).
   - Escape de cursor e autowrap (`\033[?25l` / `\033[?7l`) são gerenciados apenas quando `termprism_tty_escapes_active()` está ativo e restaurados em `cleanup_and_exit()`.
4. **Zero Alocações e Zero `wcslen` no Loop Quente:**
   - `load_input_data()` pré-aloca via `fstat` e grava `Content.lines[]` e `Content.line_lens[]` em um `pool` único contínuo.
   - `RenderPool` divide quadros grandes (`>= 64` linhas no modo buffered, ou lotes de `>= 48` linhas e `>= 2048` chars no modo `-L`, ou qualquer entrada com `-j <N>`) em fatias paralelas (`SliceBuf`) despachadas via `writev()` (POSIX) / `termprism_write_all_fd()` (Windows).
   - O cache `last_r/g/b` omite escapes `\033[38;2;...m` redundantes e converte bytes RGB via `fast_u8_to_ascii()` sem `snprintf`.
5. **Motor de Revelação (`RevealEngine`) + Ponte WebAssembly:**
   Os 14 efeitos de revelação (`waves` .. `vhstape`) operam em uma grade `RevealEngine` determinística dirigida por tempo virtual monotônico (`reveal_virtual_ms()`), suportando loop contínuo (`-wr`) e troca aleatória (`-R`), compilada também em `Termprism_site/wasm/` via Emscripten com fallback JS Q16.16 em `Termprism_site/engine.js`.

### Estrutura Completa de Arquivos

A árvore abaixo reflete exatamente os arquivos versionados no repositório:

```text
Termprism/
├── assets/
│   ├── gifs/                         # Suíte de 64 GIFs (showcases, 31 presets, 14 reveals, 16 modos)
│   └── imgs/
│       └── termprism-ico.png         # Ícone oficial exibido no README e no site
├── banner.txt                        # Banner ASCII usado em demos e testes de integração
├── CHANGELOG.md                      # Histórico técnico das versões publicadas
├── CONTRIBUTING.md                   # Este guia (contribuição, arquitetura, funções e API C)
├── LICENSE                           # GNU General Public License v3.0 (GPLv3)
├── Makefile                          # Alvos native, release, test, sanitize, fuzz, calc, wasm, zig e android
├── README.md                         # Documentação principal voltada ao usuário final
├── build.sh                          # Script interativo e de CI (--test, --native, --wasm, --zig-all, --android, --all)
├── firebase.json                     # Configuração do Firebase Hosting (Termprism_site, headers e cache)
├── firebase.assets.json              #
├── .firebaserc                       # Vinculação com o projeto Firebase "termprism"
├── .gitignore                        # Exclusões de builds, zips, wasm compilado e temporários
├── .github/
│   ├── ISSUE_TEMPLATE/
│   │   ├── bug_report.yml            # Formulário estruturado para reporte de bugs
│   │   └── feature_request.yml       # Formulário para sugestões de presets, shaders e melhorias
│   └── workflows/
│       ├── tests.yml                 # CI multiplataforma (Linux/Windows/macOS), sanitize, Android NDK e libFuzzer
│       ├── release.yml               # Build de 11 pacotes multiplataforma + SHA256SUMS + GitHub Release
│       ├── beta-release.yml          # Pipeline automatizada de builds e notas beta
│       ├── bot.yml                   # Automação de CHANGELOG/README/release notes (GitHub Models + Gemini)
│       └── firebase-hosting.yml      # Deploy automático de Termprism_site/ para termprism.web.app
├── scripts/
│   ├── resolve_version.sh            # Cálculo dinâmico SemVer (beta / STABLE) a partir do histórico Git
│   └── update_readme_release.py      # Atualização automatizada de CHANGELOG.md, README.md e release notes
│   ├── build_site.py                 # Compila Markdown para HTML facil
│   ├── serve_site.py                 # Inicia o servidor local para testes
├── MD_to_html/
│   ├── pages/
│   │   ├── guia.md                  # guia de como compilar o markdown para HTML
│   ├── layout.html                   # layout base para o site compilado partir de markdown
├── src/
│   ├── main.c                        # Entrypoint do CLI nativo, orquestração e lifecycle
│   ├── main_wasm.c                   # Ponte Emscripten (HTML/ANSI/RGBA, cache de frame e RevealEngine)
│   ├── headers/                      # Contratos públicos e internos (.h)
│   │   ├── termprism.h               # Cabeçalho guarda-chuva da biblioteca (inclui os 11 módulos abaixo)
│   │   ├── cli.h                     # Parser de flags CLI e g_max_lines_limit
│   │   ├── math_fixed.h              # Macros Q16.16, LUTs, aritmética wrapping e parsers seguros
│   │   ├── msgs.h                    # IDs de mensagens e i18n (pt / en)
│   │   ├── render.h                  # struct termprism_options e pontos de entrada buffered/stream
│   │   ├── render_core.h             # TermprismContext e API de renderização/configuração (ctx e global)
│   │   ├── render_driver.h           # Interface abstrata RenderDriver e enum ColorMode
│   │   ├── render_internal.h         # Contrato interno entre render.c, render_pool.c, render_stream.c e input_loader.c
│   │   ├── reveal.h                  # RevealEngine, RevealEffectType e API dos 14 efeitos de revelação
│   │   ├── shader_effects.h          # Assinaturas puras dos shaders procedurais em Q16.16
│   │   ├── shaders.h                 # MAX_ANIM_MODE e aplicação dos 31 presets temáticos
│   │   ├── style.h                   # Macros de cores/estilos ANSI usados no CLI de ajuda/erro
│   │   └── terminal.h                # Content, sleep_us(), TTY, sinais e detecção de ColorMode
│   └── core/                         # Implementação do motor e do CLI (.c)
│       ├── cli.c                     # Parser modularizado de argumentos (-m, -s, -f, -j, -q, -e, -wr, --c1/--c2...)
│       ├── input_loader.c            # Leitura em blocos de 128 KiB, decodificação ASCII/UTF-8 e sanitização de ESC
│       ├── math_fixed.c              # CORDIC LUT, isqrt64, fast_dist, parsers numéricos/HEX e fase temporal
│       ├── msgs.c                    # Mensagens localizadas em Português e Inglês + detecção de locale
│       ├── render.c                  # Loop do modo buffered/estático, pacing de FPS e flags globais de subsistema
│       ├── render_core.c             # TermprismContext, eval_cell_color(), modos 0..15, matte, opacidade e -q
│       ├── render_pool.c             # RenderPool multithread, SliceBuf, drivers ANSI 16/256/TrueColor e writev()
│       ├── render_stream.c           # Modo stream -L (leitura incremental 64 KiB + lotes multithread)
│       ├── reveal.c                  # Máquina de estados RevealEngine, 14 schedules, overlays e tinting
│       ├── shader_effects.c          # Fórmulas Q16.16 dos shaders (sunset, matrix, pulse, waves, plasma, tunnel...)
│       ├── shaders.c                 # Tabela dos 31 presets e aplicação em TermprismContext
│       └── terminal.c                # Termios/VT Windows, nanosleep, SIGINT, ajuda/versão e detect_color_mode()
├── Termprism_site/                   # Site estático e laboratório WASM (publicado no Firebase Hosting)
│   ├── index.html                    # Página inicial e visão geral do projeto
│   ├── galeria.html                  # Suíte de 64 GIFs + galeria ADM com Firebase
│   ├── simulador.html                # Laboratório interativo em tempo real (shaders, presets e reveal)
│   ├── arquitetura.html              # Explicação visual da engine Q16.16 e pipeline
│   ├── instalar.html                 # Guia interativo de instalação por plataforma
│   ├── 404.html                      # Página de erro 404 customizada
│   ├── styles.css                    # Folha de estilos principal do site
│   ├── app.js                        # UI modularizada (navegação, cópia, abas, simulador e ponte WASM)
│   ├── firebase-config.js            # Configuração pública Firebase do projeto termprism
│   ├── gallery-app.js                # Módulo ESM da galeria e upload exclusivo ADM
│   ├── engine.js                     # Fallback puro JS Q16.16 quando termprism.wasm ainda não foi gerado
│   ├── _headers                      # Cabeçalhos extras para hospedagem compatível
│   ├── robots.txt                    # Diretivas de indexação para termprism.web.app
│   ├── sitemap.xml                   # Sitemap XML das páginas públicas
│   ├── assets/                       # Imagens otimizadas (hero-prism.webp/jpg, studio-craft.webp/jpg, termprism-ico.png)
│   └── wasm/                         # (Gerado via `make wasm`, não versionado) termprism.js + termprism.wasm
├── tests/
│   ├── integration_test.sh           # Suíte ponta a ponta com 52 testes reais do binário tprism
│   ├── fuzz/
│   │   └── fuzz_parser.c             # Harness dual (libFuzzer e modo FUZZ_STANDALONE)
│   └── unit/
│       ├── test_comprehensive.c      # Testes unitários do core, CLI, presets, reveal (-wr/-R), -j, -q e tempo
│       └── test_math.c               # Verificação dos 361 ângulos da LUT de seno e termprism_isqrt64()
└── tools/
    └── calc.c                        # Conversor interativo decimal <-> Q16.16 para calibração de presets/shaders
```

### Fluxo de Dados Passo a Passo

```text
  main.c :: main()
    ├─ init_system_context() → termprism_cli_parse_arguments() → apply_runtime_options()
    ├─ resolve_phase_and_reveal() → redirect_input_file() → load_input_data()
    │
    ▼
  STDIN / Arquivo (input_loader.c)
    ├─ termprism_decode_block()
    │    ├─ ASCII rápido: decode_ascii_step() (filtra 0x1B e grava pool contíguo)
    │    └─ Multibyte:   decode_utf8_step() / decode_mbrtowc_step()
    │
    ├──► [Modo Buffered / Estático -S] (render.c :: run_buffered_mode)
    │      ├─ setup_buffered_pool() + init_buffered_reveal()
    │      └─ run_buffered_frame_loop():
    │           ├─ termprism_compute_elapsed_phase()
    │           ├─ step_buffered_reveal() → reveal_engine_step() / rotate_reveal_cycle()
    │           ├─ termprism_dispatch_pool_slices() → render_slice_range()
    │           ├─ termprism_flush_pool_slices() (flush_slices_writev / flush_slices_win32)
    │           └─ pace_buffered_frame() (mantém FPS sem rajadas após atraso)
    │
    └──► [Modo Stream -L] (render_stream.c :: run_stream_mode)
           ├─ flush_preloaded_stream() (despacha linhas já carregadas antes do fallback)
           └─ Loop incremental:
                ├─ fill_stream_raw_buffer() (64 KiB + poll não-bloqueante POSIX)
                ├─ find_stream_decode_end() + termprism_decode_block()
                └─ process_stream_batch() → render_stream_slice_range() → termprism_flush_pool_slices()
                                              │
                                              ▼
                       reveal_render_line() (reveal.c) OU termprism_ctx_render_line() (render_core.c)
                                              │
                                              └─► termprism_ctx_eval_cell_color() → shader_effects.c
                                                    (paleta/gradiente + matte + opacidade + quantização -q)
                                              │
                                              ▼
                                        RenderDriver
                                          ├─ CLI Nativo: cli_set_color() / cli_put_char() → SliceBuf → STDOUT
                                          └─ WebAssembly: wasm_set_color() / wasm_put_char() → HTML / RGBA / ANSI
```

### Mapa de Funções por Módulo

Esta referência resume o que cada arquivo e suas funções fazem após a modularização (`CCN <= 15` em todo o projeto):

| Módulo | Funções Públicas / Principais | Helpers Internos e Papel |
| --- | --- | --- |
| **`src/main.c`** | `main` | `init_system_context` (locale, LUT e `msgs_init`), `handle_info_commands` (`-h`/`-v`), `run_spin_tool` (`--spin`), `redirect_input_file` (abre arquivo posicional em `stdin`), `apply_runtime_options`, `resolve_phase_and_reveal`, `init_content_storage`. |
| **`src/core/cli.c`** | `termprism_cli_init_options`, `termprism_cli_parse_arguments` | `handle_bool_flag` (tabela de flags simples), `handle_color_mode_flag` (`--no-ansi`, `-2`, `-b`), `handle_simple_flag`, `handle_max_lines_arg`, `handle_phase_arg`, `handle_quantized_arg`, `handle_fo_arg`, `handle_effect_arg`, `handle_text_arg`, `handle_color_arg`, `handle_numeric_flag_dispatch`, `handle_numeric_argument`, `apply_*_arg`, `looks_like_numeric_token`, `print_error_msg`. |
| **`src/core/math_fixed.c`** | `termprism_init_lut`, `termprism_random_phase`, `termprism_isqrt64`, `termprism_fast_dist_fixed`, `termprism_fast_sin_fixed`, `termprism_str_to_fixed`, `termprism_parse_scaled_rate`, `termprism_str_to_int`, `termprism_parse_hex_color`, `termprism_compute_elapsed_phase` | `cordic_sin_init` (gera tabela de 4096 pontos em ponto fixo), `secure_random_u32` (entropia via SO + fallback temporal), `skip_ws_and_sign`, `parse_fixed_int_part`, `parse_fixed_frac_part`, `parse_u64_digits`, `finalize_signed_range`. |
| **`src/core/msgs.c`** | `msgs_init`, `msgs_set_language`, `get_msg`, `MSG_F` | `msgs_detect_windows_locale`, `strip_ansi` (limpa escapes SGR quando `disable_ansi` ou pipe informativo está ativo). |
| **`src/core/shader_effects.c`** | `shader_sunset_fixed`, `shader_matrix_fixed`, `shader_pulse_fixed`, `shader_waves_fixed`, `shader_plasma_fixed`, `shader_tunnel_fixed`, `shader_diamond_fixed`, `shader_turbulence_fixed`, `shader_scanline_fixed` | `pseudo_rand` (ruído determinístico por célula para modo Matrix). Todos retornam posição/intensidade em Q16.16. |
| **`src/core/render_core.c`** | `termprism_context_init`, `termprism_default_context`, `termprism_ctx_get_color`, `termprism_ctx_eval_cell_color`, `termprism_ctx_render_line`, `termprism_ctx_set_*`, wrappers globais `termprism_*`, `apply_border_opacity_fixed` | `precalc_gradient_angle_ctx` (pré-computa `cos`/`sin` do ângulo `-A`), `compute_shader_low_modes` (modos 0..9), `compute_shader_high_modes` (modos 10..15), `shader_vertical_band`, `shader_horizontal_band`, `sample_raw_palette`, `quantize_channel`, `clamp_channel`, `clamp_rgb`, `apply_matte_filter`, `apply_line_opacity`, `render_uncolored_line`, `is_visible_cell`. |
| **`src/core/shaders.c`** | `shaders_ctx_set_preset`, `shaders_set_preset` | `find_preset_entry` (busca por nome na tabela `presets[]` com 31 temas), `apply_preset_options` (configura `anim_mode`, paleta ou gradiente e ângulo padrão). |
| **`src/core/reveal.c`** | `reveal_parse_effect`, `reveal_effect_name`, `reveal_pick_random`, `reveal_engine_init`, `reveal_engine_free`, `reveal_virtual_ms`, `reveal_engine_step`, `reveal_render_line` | Inicialização: `reveal_measure_grid`, `reveal_alloc_grid`, `reveal_populate_grid` + 14 `init_*_schedule` (incl. `burn_min_dist` e `burn_find_max_dist`).<br>Passo temporal: `step_cell_visible`, 14 `active_*`, 9 `pick_*_glyph`, `overlay_rain_matrix_particles`, `overlay_hbeam_row`, `overlay_vbeam_col`, `overlay_beam_particles`, `overlay_vhs_particles`, `overlay_space_particles`.<br>Saída: `apply_reveal_tint` (`tint_ember_rgb`, `tint_rgb_mix`, `g_tint_targets`), `clamp_rgb_chan`, `render_reveal_cell`. |
| **`src/core/input_loader.c`** | `load_input_data`, `termprism_ensure_input_pool`, `termprism_detect_utf8_locale`, `termprism_decode_utf8_seq`, `termprism_decode_block` | `utf8_cont_valid`, `utf8_cp_valid`, `append_decoded_wchar`, `commit_decode_line`, `flush_line_if_full`, `ensure_ascii_pool_avail`, `decode_ascii_step`, `append_surrogate_pair`, `decode_utf8_step`, `decode_mbrtowc_step`, `loader_commit_line_cb`, `abort_load_oom`. |
| **`src/core/render.c`** | `run_buffered_mode`, `cleanup_and_exit`, `termprism_tty_escapes_active`, `termprism_set_tty_escapes_active`, `termprism_utf8_fast_active`, `termprism_set_utf8_fast_active` | `get_time_us`, `compute_content_width`, `setup_buffered_pool`, `build_buffered_frame_header`, `init_buffered_reveal`, `rotate_reveal_cycle`, `step_buffered_reveal`, `pace_buffered_frame`, `buffered_should_stop`, `run_buffered_frame_loop`. |
| **`src/core/render_pool.c`** | `termprism_write_all_fd`, `termprism_slice_ensure`, `termprism_detect_cpu_threads`, `termprism_detect_worker_threads`, `termprism_ensure_pool_workers`, `termprism_dispatch_pool_slices`, `termprism_flush_pool_slices`, `termprism_destroy_render_pool` | `writev_all_fd`, `slice_append_bytes`, `fast_u8_to_ascii`, `rgb_to_ansi16_code`, `cli_set_color`, `cli_reset_color`, `cli_put_char`, `render_slice_range`, `render_stream_slice_range`, `render_worker_proc`, `pool_slices_have_oom`, `flush_slices_writev`, `flush_slices_win32`. |
| **`src/core/render_stream.c`** | `run_stream_mode` | `ensure_stream_line_slots`, `stream_commit_line_cb`, `select_stream_threads`, `process_stream_batch`, `flush_preloaded_stream`, `fill_stream_raw_buffer`, `find_stream_decode_end`, `commit_stream_tail_line`, `take_pending_carry`, `alloc_stream_buffers`. |
| **`src/core/terminal.c`** | `detect_color_mode`, `sleep_us`, `free_content`, `print_version`, `show_help`, `terminal_setup_signals` | `is_stdout_terminal`, `handle_sigint` (restaura cursor `\033[?25h`, autowrap `\033[?7h` e SGR ao receber `Ctrl+C`). |
| **`src/main_wasm.c`** | `termprism_wasm_init`, `termprism_wasm_free_cache`, `termprism_wasm_get_color`, `termprism_wasm_set_*`, `termprism_apply_colors`, `termprism_wasm_render_html`, `termprism_wasm_render_canvas` | `wasm_ctx_ensure`, `wasm_append_bytes`, `wasm_append_u8_ascii`, `wasm_utf8_cont_ok`, `wasm_decode_utf8_seq_n`, `wasm_decode_utf8_multi`, `wasm_decode_utf8_cp`, `wasm_encode_utf8_cp`, `wasm_set_color`, `wasm_reset_color`, `wasm_put_char`, `wasm_free_content_cache`, `wasm_free_parse_buf`, `wasm_ensure_pool_room`, `wasm_commit_parsed_line`, `wasm_parse_utf8_content`, `wasm_prepare_frame_cache`, `wasm_ensure_render_buffer`, `wasm_step_reveal_progress`, `wasm_emit_rendered_lines`, `wasm_render_internal`. |
| **`Termprism_site/engine.js`** | `window.TermprismEngine` (`computeShader`, `revealSample`, `renderHtmlFrame`, `renderToElement`) | `fixedMul`, `fastSinFixed`, `distPts`, `cellHash`, `clamp255`, `lerpChan`, `quantizeChannel`, `computeShaderLowMode`, `computeShaderHighMode`, `evalBaseShaderRgb`, `applyShaderOpacity`, `applyShaderPostFx`, `mixRgbTint`, `applyEmberTint`, `applyRevealTint`, `pickRamp`, `revealRainMatrixBlank`, `revealVhsBlank`, `revealBlankOverlay`, `REVEAL_SCHEDULE_FNS`, `REVEAL_ACTIVE_FNS`, `escapeHtml`. |
| **`Termprism_site/app.js`** | IIFE de inicialização modularizada | `initMobileNav`, `initCopyButtons`, `initStoryTabs`, `initPreTabs`, `initSimulator` (com `applyPreset`, `readControlsToCustom`, `updateCliPreview`, `fitTerminal`, `initWasmBridge`, `renderViaWasm`, `renderNow`, `tick`). |
| **`tools/calc.c`** | `main` | Loop interativo no terminal para converter escalares decimais em inteiros Q16.16 e vice-versa. |

---

## 2. Usando o Termprism como Biblioteca C (`termprism.h`)

O cabeçalho guarda-chuva [`src/headers/termprism.h`](./src/headers/termprism.h) (compatível com C11 e C++ via `extern "C"`) expõe todo o núcleo da engine sem impor saída para `stdout`. Basta implementar os 3 callbacks de `RenderDriver` e escolher qual subconjunto do motor você precisa linkar.

### Compilação e Linkagem

| Perfil de Integração | Arquivos `.c` Necessários | O que disponibiliza |
| --- | --- | --- |
| **Motor Puro (zero dependências de SO/TTY)** | `src/core/math_fixed.c`<br>`src/core/shader_effects.c`<br>`src/core/render_core.c`<br>`src/core/reveal.c` | Ponto fixo Q16.16, parsers, `TermprismContext`, modos `0..15`, `RevealEngine` (14 efeitos) e `RenderDriver`. |
| **Motor + Presets Temáticos** | Perfil acima + `src/core/shaders.c` | Adiciona `shaders_ctx_set_preset()` e `shaders_set_preset()` com os 31 presets. |
| **Runtime Completo (CLI/Buffers/TTY)** | Todos os arquivos de `src/core/*.c` (exceto `main.c`) | Adiciona parser CLI (`cli.h`), i18n (`msgs.h`), `terminal.h` e pipelines `run_buffered_mode` / `run_stream_mode` (`render.h`). |

Exemplo gerando uma biblioteca estática (`libtermprism.a`) e compilando seu programa:

```bash
# 1. Compilar objetos do motor + presets em C11 sem dependências externas
mkdir -p build/lib
for f in math_fixed shader_effects render_core reveal shaders; do
  cc -std=c11 -O2 -Isrc/headers -c "src/core/$f.c" -o "build/lib/$f.o"
done
ar rcs build/libtermprism.a build/lib/*.o

# 2. Linkar no seu aplicativo (C ou C++)
cc -std=c11 -O2 -Isrc/headers meu_app.c build/libtermprism.a -lm -o meu_app
```

### Exemplo Completo (Contexto Isolado + `RevealEngine`)

```c
#include "termprism.h"
#include <stdio.h>
#include <wchar.h>

typedef struct {
    int last_r, last_g, last_b;
} TermCtx;

static void meu_set_color(RenderDriver *self, int r, int g, int b) {
    TermCtx *c = (TermCtx *)self->ctx;
    if (c->last_r == r && c->last_g == g && c->last_b == b) return;
    c->last_r = r; c->last_g = g; c->last_b = b;
    printf("\033[38;2;%d;%d;%dm", r, g, b);
}

static void meu_reset_color(RenderDriver *self) {
    TermCtx *c = (TermCtx *)self->ctx;
    c->last_r = c->last_g = c->last_b = -1;
    printf("\033[0m");
}

static void meu_put_char(RenderDriver *self, wchar_t ch) {
    (void)self;
    printf("%lc", (wint_t)ch);
}

int main(void) {
    /* 1. Inicialize a LUT trigonométrica uma única vez */
    termprism_init_lut();

    /* 2. Crie contextos isolados (seguro para múltiplas threads/instâncias) */
    TermprismContext ctx;
    termprism_context_init(&ctx);

    struct termprism_options opts = {0};
    shaders_ctx_set_preset("cyberpunk", &opts, &ctx);
    termprism_ctx_set_quantization_level(&ctx, 2);

    TermCtx dctx = { -1, -1, -1 };
    RenderDriver driver = {
        .set_color   = meu_set_color,
        .reset_color = meu_reset_color,
        .put_char    = meu_put_char,
        .ctx         = &dctx,
        .color_mode  = COLOR_TRUE
    };

    /* 3. Renderização direta de uma linha com shader */
    wchar_t titulo[] = L"Termprism Library";
    int32_t cx = 8 << FIXED_SHIFT;
    int32_t max_dist = termprism_fast_dist_fixed(cx, 0);
    termprism_ctx_render_line(&ctx, titulo, 17, 0, 0, opts.anim_mode, cx, 0, max_dist, &driver);
    putchar('\n');

    /* 4. Animação com RevealEngine passo a passo */
    wchar_t *linhas[] = { titulo };
    size_t lens[] = { 17 };
    Content content = { .lines = linhas, .line_lens = lens, .count = 1, .max_line_len = 17 };

    RevealEngine eng;
    if (reveal_engine_init(&eng, &content, REVEAL_DECRYPT, 42U, ctx.gradient_angle_fixed, true)) {
        uint64_t v_ms = reveal_virtual_ms(400000ULL, 2 * FIXED_ONE); /* 0.4s em velocidade 2.0 */
        reveal_engine_step(&eng, v_ms);
        reveal_render_line(&eng, &ctx, 0, 0, 0, opts.anim_mode, cx, 0, max_dist, &driver);
        putchar('\n');
        reveal_engine_free(&eng);
    }
    return 0;
}
```

### Referência Completa das Funções Exportadas por `termprism.h`

Abaixo estão **todas as funções e utilitários exportados** pelos 11 cabeçalhos incluídos em `termprism.h` e como utilizá-los.

#### A. Driver Abstrato (`render_driver.h`)

- **`enum ColorMode`**: `COLOR_TRUE` (24-bit RGB), `COLOR_256` (paleta xterm 256), `COLOR_BASIC` (16 cores ANSI) e `COLOR_NONE` (sem chamadas de cor; apenas `put_char`).
- **`struct RenderDriver`**: conecta o motor ao seu destino de saída:
  - `set_color(self, r, g, b)`: chamado quando a cor do pixel muda (`0..255`).
  - `reset_color(self)`: chamado ao final da linha para restaurar atributos e limpar seu cache `last_r/g/b`.
  - `put_char(self, wchar_t c)`: emite o caractere já resolvido para aquela célula.
  - `ctx` / `color_mode`: ponteiro livre para estado do caller e modo de cor ativo.

#### B. Contexto, Shaders e Renderização (`render_core.h`)

**Ciclo de vida e avaliação:**
- `void termprism_context_init(TermprismContext *ctx)`: zera e aplica os valores padrão seguros em uma instância `TermprismContext` própria (ideal para threads ou múltiplas animações simultâneas).
- `const TermprismContext *termprism_default_context(void)`: retorna ponteiro somente leitura para o contexto global usado pelas funções sem sufixo `_ctx_`.
- `void termprism_ctx_get_color(const TermprismContext *ctx, int32_t x, int32_t y, int mode, int32_t cx, int32_t cy, int32_t phase, int *r, int *g, int *b)`: calcula a cor RGB bruta `(r, g, b)` na coordenada `(x, y)` em Q16.16 para o modo `0..15` e centro `(cx, cy)`.
- `void termprism_ctx_eval_cell_color(const TermprismContext *ctx, int32_t rx, int32_t ry, int mode, int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed, int32_t phase, int *r, int *g, int *b)`: pipeline completo da célula — chama `termprism_ctx_get_color()`, aplica filtro fosco (`matte`), opacidade radial/vertical e quantização (`-q`), retornando RGB final clampado em `[0, 255]`.
- `void termprism_ctx_render_line(const TermprismContext *ctx, wchar_t *line, size_t line_len, int32_t y_fixed, int32_t phase, int mode, int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed, RenderDriver *driver)`: percorre todos os `line_len` caracteres da linha, avalia a cor apenas de caracteres visíveis (ignorando espaços/\t/\n para economizar escapes) e envia para `driver`.

**Configuradores por contexto (`TermprismContext *ctx`):**
- `termprism_ctx_set_frequency(ctx, freq)`: define frequência espacial em Q16.16 (ex.: `19660` ≈ `0.3`).
- `termprism_ctx_set_gradient_angle(ctx, angle)`: define rotação do gradiente em graus Q16.16 (`0..360 << 16`, ou `< 0` para desligar e usar o vetor padrão do shader).
- `termprism_ctx_set_opacity(ctx, op)`: opacidade/suavização de borda em Q16.16 (`0..FIXED_ONE`).
- `termprism_ctx_set_vertical_opacity(ctx, enable)`: ativa/desativa fading vertical topo/base nas bordas.
- `termprism_ctx_set_palette_offsets(ctx, off_r, off_g, off_b)`: ajusta deslocamento de fase (Q16.16) dos 3 canais da paleta senoidal.
- `termprism_ctx_reset_palette(ctx)`: restaura offsets padrão da paleta arco-íris e desliga `custom_gradient_enabled`.
- `termprism_ctx_set_custom_gradient(ctx, r1, g1, b1, r2, g2, b2)`: ativa interpolação linear entre duas cores RGB (`0..255`).
- `termprism_ctx_set_quantization(ctx, enable)`: liga (`level = 2`) ou desliga (`level = 0`) a quantização de cores.
- `termprism_ctx_set_quantization_level(ctx, level)`: escolhe agressividade da quantização (`0` desligado, `1` suave .. `5` máximo).
- `termprism_ctx_set_matte_mode(ctx, enabled)`: liga/desliga efeito fosco (dessaturação para cinza neutro).
- `termprism_ctx_set_matte_intensity(ctx, intensity)`: intensidade do efeito fosco em Q16.16 (`0..FIXED_ONE`).

**Wrappers de contexto global (`render_core.h`):**
Todas as funções acima têm equivalente direto no contexto global padrão para uso single-thread rápido:
- `termprism_get_color(...)` e `termprism_render_line(...)`
- `termprism_set_frequency(freq)`, `termprism_set_gradient_angle(angle)`, `termprism_set_opacity(op)`, `termprism_set_vertical_opacity(enable)`, `termprism_set_palette_offsets(...)`, `termprism_reset_palette()`, `termprism_set_custom_gradient(...)`, `termprism_set_quantization(enable)`, `termprism_set_quantization_level(level)`, `termprism_set_matte_mode(enabled)`, `termprism_set_matte_intensity(intensity)`.
- `apply_border_opacity_fixed(x, y, cx, cy, max_dist, op, &r, &g, &b)`: aplica atenuação radial direta sobre `r/g/b` em função da distância ao centro `(cx, cy)`.

#### C. Presets Temáticos (`shaders.h`)

- `MAX_ANIM_MODE`: constante com o índice máximo de modo de animação válido (`15`).
- `bool shaders_ctx_set_preset(const char *preset, struct termprism_options *opts, TermprismContext *ctx)`: aplica um dos 31 presets (ex.: `"cyberpunk"`, `"matrix"`, `"dracula"`, `"fire"`, `"crt"`) diretamente em `opts` e no contexto isolado `ctx`. Retorna `false` se o nome não existir.
- `bool shaders_set_preset(const char *preset, struct termprism_options *opts)`: mesma lógica aplicando no contexto global padrão.

#### D. Motor Temporal de Revelação (`reveal.h`)

- `bool reveal_parse_effect(const char *name, RevealEffectType *out_effect)`: converte texto (ex.: `"waves"`, `"matrix"`, `"vhstape"`, `"none"`) em `RevealEffectType` sem diferenciar maiúsculas/minúsculas.
- `const char *reveal_effect_name(RevealEffectType effect)`: retorna o nome canônico em string do efeito informado.
- `RevealEffectType reveal_pick_random(uint32_t seed)`: seleciona deterministicamente um efeito válido (`REVEAL_WAVES..REVEAL_VHSTAPE`) usando `seed`.
- `bool reveal_engine_init(RevealEngine *eng, const Content *content, RevealEffectType effect, uint32_t seed, int32_t angle_fixed, bool unicode_glyphs)`: aloca a grade interna do efeito para o texto em `content`, calcula o cronograma de entrada (`start_ms`/`settle_ms`) e executa o passo `t = 0`.
- `void reveal_engine_free(RevealEngine *eng)`: libera todos os buffers alocados por `reveal_engine_init()` e zera `eng`.
- `uint64_t reveal_virtual_ms(uint64_t elapsed_us, int32_t speed_fixed)`: converte tempo real em microssegundos para milissegundos virtuais escalados pela velocidade `speed_fixed` (Q16.16).
- `void reveal_engine_step(RevealEngine *eng, uint64_t virtual_ms)`: avança (ou reinicia, quando chamado com `virtual_ms == 0`) toda a grade `RevealEngine`, atualizando glifos transitórios, intensidades, partículas e a flag `eng->completed`.
- `void reveal_render_line(const RevealEngine *eng, const TermprismContext *ctx, int row_y, int32_t y_fixed, int32_t phase, int mode, int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed, RenderDriver *driver)`: combina a cor do shader em `ctx` com o tinting e o glifo atual do efeito de revelação para a linha `row_y`, emitindo via `driver`.

#### E. Matemática Q16.16, LUTs e Parsers Seguros (`math_fixed.h`)

- **Inicialização & Trigonometria:**
  - `termprism_init_lut(void)`: preenche a tabela de seno (`4096` entradas) via CORDIC inteiro. **Chame antes de usar shaders ou `termprism_fast_sin_fixed`.**
  - `termprism_fast_sin_fixed(int32_t x_fixed)`: seno rápido por LUT para ângulo em radianos Q16.16 (retorno em `[-65536, 65536]`).
  - `termprism_isqrt64(uint64_t n)`: raiz quadrada inteira exata de 64 bits (sem `libm`).
  - `termprism_fast_dist_fixed(int32_t dx, int32_t dy)`: norma euclidiana `sqrt(dx² + dy²)` segura contra overflow em `int32_t`.
  - `termprism_random_phase(void)` e `termprism_compute_elapsed_phase(base_phase, speed_fixed, elapsed_us)`: gera semente inicial aleatória de fase e avança a fase de animação com wrap modular seguro.
- **Helpers inline de aritmética modular e distância:**
  - `FIXED_MUL(a, b)`: multiplicação Q16.16 segura via `int64_t`.
  - `termprism_wrap_add(a, b)`, `termprism_wrap_sub(a, b)`, `termprism_wrap_add3(a, b, c)`: soma/subtração com wrap sem *Undefined Behavior* de signed overflow.
  - `termprism_abs_diff_u64(a, b)` e `termprism_dist_pts_u32(x1, y1, x2, y2)`: distância euclidiana entre dois pontos inteiros usada pelos efeitos de revelação.
- **Parsers seguros (validados por libFuzzer):**
  - `termprism_str_to_fixed(s, &ok)`: converte decimal (`"1.25"`, `"-0.5"`) para Q16.16 sem `atof`.
  - `termprism_parse_scaled_rate(s, &ok)`: valida taxas entre `0.001` e `10.0` convertendo para a escala interna (`x * 0.1` em Q16.16) usada por `-s` e `-f`.
  - `termprism_str_to_int(s, min_val, max_val, &out)`: parsing estrito de inteiro em faixa fechada `[min_val, max_val]`.
  - `termprism_parse_hex_color(hex, &r, &g, &b)`: aceita `"#RRGGBB"` ou `"RRGGBB"` e preenche RGB `[0..255]`.

#### F. Shaders Procedurais Diretos (`shader_effects.h`)

Úteis caso queira amostrar diretamente a fórmula de um shader específico sem passar por `termprism_ctx_get_color()` (todos recebem coordenadas/fase em Q16.16):
- `shader_sunset_fixed(x, y, phase)`: gradiente vertical quente ondulante (modo `1`).
- `shader_waves_fixed(x, y, phase)`: ondas senoidais diagonais interferentes (modo `4`).
- `shader_plasma_fixed(x, y, phase)`: composição trigonométrica múltipla estilo plasma clássico (modo `6`).
- `shader_tunnel_fixed(x, y, cx, cy, phase)`: anéis concêntricos em perspectiva ao redor de `(cx, cy)` (modo `12`).
- `shader_diamond_fixed(x, y, cx, cy, phase)`: padrão geométrico em distância de Manhattan rotacionada (modo `13`).
- `shader_turbulence_fixed(x, y, phase)`: turbulência fractal inteira multicamada (modo `14`).
- `shader_matrix_fixed(x, y, phase, *intensity)`: colunas digitais com gotas e brilho modulando `*intensity` (modo `10`).
- `shader_pulse_fixed(x, y, cx, cy, phase, *intensity)`: pulsação radial a partir do centro modulando `*intensity` (modo `11`).
- `shader_scanline_fixed(x, y, phase, *intensity)`: varredura de feixe estilo CRT/radar modulando `*intensity` (modo `15`).

#### G. CLI, Runtime Nativo, Terminal e Mensagens (`cli.h`, `render.h`, `terminal.h`, `msgs.h`, `style.h`)

Use quando estiver vinculando todos os `.c` de `src/core/` para construir ferramentas CLI ou front-ends completos:

- **`cli.h`:**
  - `extern int g_max_lines_limit`: limite de linhas em modo buffered antes de fazer fallback automático para stream (`10000` por padrão).
  - `termprism_cli_init_options(opts, color_mode)`: inicializa `struct termprism_options` com todos os defaults oficiais (`60 FPS`, modo `0`, `speed = 2.0`, `freq = 3.0`, etc.).
  - `termprism_cli_parse_arguments(argc, argv, opts)`: processa todas as flags oficiais; retorna `0` se tudo OK ou código de saída não-zero em erro/flag informativa (`-h`/`-v`).
- **`render.h`:**
  - `load_input_data(opts, content)`: lê `stdin` em blocos de 128 KiB preenchendo `Content` (se ultrapassar `g_max_lines_limit`, habilita `opts->stream_mode = true` preservando o restante em `pending_bytes`).
  - `run_buffered_mode(opts, content)`: executa renderização frame-a-frame completa (estática `-S` ou animada em `FPS` com suporte a `RevealEngine` e `RenderPool` multithread).
  - `run_stream_mode(opts, content)`: executa pipeline incremental `-L` linha a linha / lote por lote.
  - `cleanup_and_exit(content, exit_code)`: restaura cursor, autowrap e cores do TTY quando necessário e libera `content`.
- **`terminal.h`:**
  - `detect_color_mode(void)`: inspeciona `COLORTERM`, `TERM`, `NO_COLOR` e plataforma para escolher `COLOR_TRUE`, `COLOR_256`, `COLOR_BASIC` ou `COLOR_NONE`.
  - `terminal_setup_signals(Content *c)`: registra handler de `SIGINT` (`Ctrl+C`) para restauração limpa do terminal.
  - `sleep_us(microseconds)`: pausa precisa multiplataforma (`nanosleep` no POSIX, `Sleep` no Windows).
  - `free_content(Content *c)`: libera `lines`, `line_lens`, `pool` e `pending_bytes`.
  - `print_version(disable_ansi)` / `show_help(disable_ansi)`: imprimem versão/ajuda respeitando o idioma ativo e `disable_ansi`.
- **`msgs.h` e `style.h`:**
  - `msgs_init(void)` / `msgs_set_language(lang_code)`: detecta locale do ambiente ou força `"pt"` / `"en"`.
  - `get_msg(id)` / `MSG(id)` / `MSG_F(id, disable_ansi)`: obtém strings localizadas com ou sem escapes ANSI de `style.h` (`LOGO_TERMPRISM`, `MSG_ERRO`, `MSG_COMMAND`, etc.).

---

## 3. Desenvolvendo no Termprism (Guia Prático)

### Compilação Local e Alvos do `Makefile` / `build.sh`

```bash
# Build nativa de desenvolvimento (usa clang se disponível ou gcc)
make

# Build de release otimizada com versão STABLE
make release

# Rodar toda a suíte: unitários + LUT + fuzz smoke + 52 testes de integração
make test WERROR=1

# Rodar com AddressSanitizer + UndefinedBehaviorSanitizer (ASan + UBSan)
make sanitize

# Fuzzing contínuo com libFuzzer (Linux + clang)
make fuzz

# Compilar ferramenta auxiliar de conversão Q16.16 (gera tools/calc)
make calc

# Compilar WebAssembly via emcc e publicar em Termprism_site/wasm/
make wasm

# Cross-compile para todas as plataformas (nativo + WASM + 8 alvos Zig + Android NDK)
./build.sh --all

# Testar o site e o simulador WASM localmente (porta 8080)
python3 -m http.server 8080 --directory Termprism_site

# Analisar complexidade ciclomática (meta do repositório: 0 avisos, CCN <= 15)
lizard .

# Limpar artefatos de build
make clean
```

### Como Adicionar um Novo Modo de Shader (`-m`)

Siga exatamente esta sequência para manter CLI, Core, WASM e Testes sincronizados:

1. **`src/headers/shader_effects.h`:** declare a função pura recebendo coordenadas e fase em `int32_t` (Q16.16):
   ```c
   int32_t shader_meu_efeito_fixed(int32_t x, int32_t y, int32_t phase);
   ```
2. **`src/core/shader_effects.c`:** implemente a matemática usando apenas inteiros `int32_t`/`int64_t` e helpers (`termprism_fast_sin_fixed`, `termprism_fast_dist_fixed`).
3. **`src/core/render_core.c`:** adicione o novo `case` em `compute_shader_high_modes()` (ou `compute_shader_low_modes()`) mantendo `CCN <= 15`.
4. **`src/headers/shaders.h`:** atualize `#define MAX_ANIM_MODE 16`.
5. **`src/core/msgs.c`:** atualize o texto de ajuda (`pt` e `en`) listando o novo modo.
6. **`Termprism_site/engine.js` e `Termprism_site/simulador.html`:** espelhe a fórmula Q16.16 no fallback JS e adicione a opção na UI web.
7. **`tests/unit/test_comprehensive.c` e `tests/integration_test.sh`:** adicione casos cobrindo o novo modo e valide com `make test WERROR=1 && make sanitize`.

### Como Criar e Calibrar um Novo Preset

1. Compile o conversor Q16.16:
   ```bash
   make calc
   ./tools/calc
   ```
   Converta valores legíveis (`0.25`, `0.8`, `45.0`) para os inteiros exatos Q16.16 esperados pelo core.
2. Em `src/core/shaders.c`, adicione uma entrada na tabela `presets[]`:
   - Gradiente de 2 cores (`--c1`/`--c2`): `custom_palette = false`, `use_gradient = true`, preenchendo `(gr, gg, gb)` e `(gr2, gg2, gb2)`.
   - Paleta senoidal contínua de 3 canais: `custom_palette = true`, `use_gradient = false`, preenchendo `(off_r, off_g, off_b)`.
   - Modos com geometria própria centrada (`10..15`) normalmente usam `angle = -65536` (`-1.0`, ângulo desligado) para não sobrepor a forma do shader com rampa linear.
3. Espelhe o preset em `Termprism_site/app.js` e rode `make test WERROR=1`.

---

## 4. Boas Práticas de Programação do Termprism

Estas regras são validadas pelo compilador (`-Wall -Wextra -Wconversion -Wsign-conversion -Wformat=2 -Werror`), `ASan + UBSan`, `libFuzzer` e `lizard`:

1. **Proibido `float` e `double` em `src/`:** toda lógica de produção opera 100% em inteiros e ponto fixo **Q16.16** (`FIXED_ONE = 65536`).
2. **Proteja multiplicações Q16.16 contra overflow em `int32_t`:** promova sempre para `int64_t` ou use `FIXED_MUL(a, b)`.
3. **Evite deslocamento à esquerda (`<<`) em valores negativos:** em C, `negativo << k` é *Undefined Behavior*. Use `uint32_t` ou multiplique em `int64_t` por `FIXED_ONE`.
4. **Divisões seguras e clamping explícito:** cheque `divisor == 0` antes de dividir; mantenha canais RGB em `[0, 255]` e intensidades em `[0, FIXED_ONE]`.
5. **Reutilize os parsers do núcleo:** em vez de `atoi`/`strtol`/`atof`, use `termprism_str_to_fixed`, `termprism_parse_scaled_rate`, `termprism_str_to_int` e `termprism_parse_hex_color`, já cobertos por `tests/fuzz/fuzz_parser.c`.
6. **Preserve a velocidade do Loop Quente (`render*.c` e `reveal.c`):** nunca chame `wcslen`, `malloc` ou `snprintf` por pixel/frame; reutilize `content->line_lens[i]`, `SliceBuf` e `last_r/g/b`.
7. **Mantenha baixa complexidade ciclomática (`CCN <= 15`):** antes de enviar um PR, rode `lizard .` e extraia helpers coesos sempre que uma função se aproximar do limite.
8. **Portabilidade com 0 warnings:** o código deve compilar limpo em Linux (`clang`/`gcc`), Windows (MinGW/Zig), macOS, Android NDK e Emscripten (`wasm`).

---

**Obrigado por contribuir para o Termprism!** 🚀
