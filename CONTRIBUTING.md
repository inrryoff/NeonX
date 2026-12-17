# Guia de Contribuição, Arquitetura e Desenvolvimento — Termprism 🌈

Bem-vindo(a) ao **Termprism**! Este documento centraliza tudo o que você precisa para contribuir com o projeto — desde reportar bugs e melhorar textos até entender a arquitetura interna da engine em C puro, programar novos shaders e seguir os padrões obrigatórios de segurança e performance.

## 📑 Sumário

- [Parte 1 — Para Usuários e Contribuidores (Sem Código C)](#-parte-1--para-usuários-e-contribuidores)
  - [1. Reportando Bugs e Problemas Conhecidos](#1-reportando-bugs-e-problemas-conhecidos)
  - [2. Melhorando a Documentação (PRs de Docs)](#2-melhorando-a-documentação-prs-de-docs)
  - [3. Sugerindo Presets, Paletas e Melhorias](#3-sugerindo-presets-paletas-e-melhorias)
  - [4. Fluxo de Pull Request e Tags de Automação](#4-fluxo-de-pull-request-e-tags-de-automação)
- [Parte 2 — Para Desenvolvedores (Arquitetura & Programação)](#-parte-2--para-desenvolvedores)
  - [1. Arquitetura do Termprism](#1-arquitetura-do-termprism)
  - [2. Desenvolvendo no Termprism (Guia Prático)](#2-desenvolvendo-no-termprism-guia-prático)
  - [3. Boas Práticas de Programação do Termprism](#3-boas-práticas-de-programação-do-termprism)

---

# 🤝 Parte 1 — Para Usuários e Contribuidores

Você não precisa saber programar em C para ajudar o Termprism a evoluir. Contribuições de uso real, testes em terminais diferentes, documentação e novas ideias de visuais são essenciais!

## 1. Reportando Bugs e Problemas Conhecidos

Antes de abrir uma **Issue**, confira os comportamentos esperados e casos conhecidos abaixo:

| Sintoma / Situação | Causa Esperada ou Solução Rápida |
| --- | --- |
| **O terminal exibe um aviso de uso e fecha** | O Termprism protege contra travamento em TTY interativo quando não recebe dados via pipe (`\|`) ou arquivo. Use `echo "Olá" \| tprism` ou `tprism banner.txt`. |
| **Saída sai sem cores ao redirecionar (`>` ou `\|`)** | Quando `STDOUT` não é um terminal (ex.: `tprism --help > ajuda.txt`), o Termprism desativa escapes ANSI automaticamente para não sujar arquivos com códigos de cor. |
| **Cores estranhas em terminais antigos ou SSH simples** | O modo padrão usa TrueColor 24-bit. Se seu terminal não suportar 24-bit, teste `--256` (`-2`) ou `--basic` (`-b`). |
| **Texto animado em múltiplas linhas no Windows / Termux** | Verifique se a codificação está em UTF-8 (`LANG=C.UTF-8` ou `en_US.UTF-8`). |

Se o problema persistir, abra uma **Issue** no GitHub incluindo:
1. **Sistema e terminal:** Linux/Windows/macOS/Android-Termux + qual emulador de terminal usou.
2. **Versão instalada:** saída exata de `tprism -v --no-ansi`.
3. **Comando reproduzível:** ex.: `cat banner.txt | tprism -m 11 --preset matrix`.
4. **Comportamento observado vs. esperado** (prints ou texto copiado ajudam muito).

## 2. Melhorando a Documentação (PRs de Docs)

Encontrou algo difícil de entender, um erro de português/inglês, um exemplo quebrado ou uma flag faltando nos manuais?

- **`README.md`:** guia principal de instalação, uso rápido, presets e demonstrações.
- **`CONTRIBUTING.md`:** este guia (documentação para contribuidores e desenvolvedores).
- **`CHANGELOG.md`:** histórico técnico de versões (evite editar seções antigas; novas releases são geradas pelo fluxo de release).
- **Internacionalização (`src/core/msgs.c`):** o projeto mantém traduções enxutas em **Português (`pt`)** e **Inglês (`en`)** — revisões de clareza nos textos de `--help` também são bem-vindas.

Ao enviar um PR apenas de documentação, você pode incluir `[skip ci]` na mensagem do commit se quiser evitar builds completos desnecessários (ou deixar o CI rodar normalmente para validar).

## 3. Sugerindo Presets, Paletas e Melhorias

Quer ver um novo tema visual no `--preset`? Você pode testar combinações diretamente no terminal e sugerir na Issue/PR:

```bash
# Exemplo testando um gradiente customizado no modo onda (4)
cat banner.txt | tprism -m 4 --c1 "#00ffcc" --c2 "#7b2cbf" -s 1.2 -f 0.8
```

Envie na sugestão:
- **Nome do preset** (curto e sem espaços, ex.: `ocean_deep`).
- **Modo de shader (`-m 0..15`)**, velocidade (`-s`), frequência (`-f`), ângulo (`-A`).
- **Cores HEX (`--c1` e `--c2`)** ou comportamento visual desejado.

## 4. Fluxo de Pull Request e Tags de Automação

1. Faça um **Fork** do repositório e crie uma branch a partir da `main`:
   ```bash
   git checkout -b fix/corrige-documentacao
   ```
2. Faça commits claros descrevendo o motivo da alteração:
   - `docs: melhora exemplos de stream mode no README`
   - `feat: adiciona novo modo de shader espiral`
   - `fix: corrige parsing de cor hexadecimal curta`
3. Abra o **Pull Request** contra `main` explicando o que foi alterado e como testar.

> **Nota sobre tags especiais nos commits da `main` (para mantenedores):**
> - `[skip ci]`: pula pipelines de CI/CD.
> - `version: [release]` (ou `[release patch]` / `[release minor]` / `[release major]`): dispara o workflow de release oficial multiplataforma.
> - `diff: [2.3.0..new]`: define manualmente o intervalo Git analisado pela IA para gerar o `CHANGELOG.md` e as notas da release.
> - `bot: [Skip bot]`: compila e publica a release normalmente, mas pula a atualização automática de `CHANGELOG.md` e `README.md` pelo bot.

---

# ⚙️ Parte 2 — Para Desenvolvedores

## 1. Arquitetura do Termprism

O Termprism foi projetado como uma **engine de renderização procedural 2D para terminal**, e não como um colorizador linha a linha. Todo o quadro é calculado, convertido em escapes ANSI compactos em memória e emitido de uma única vez.

### Princípios Fundamentais de Design

1. **Aritmética de Ponto Fixo Q16.16 (Zero FPU):**
   Todo cálculo matemático (`sin`, distância euclidiana, rotação, opacidade, interpolação RGB e avanço de fase) usa inteiros de 32/64 bits no formato **Q16.16** (`1.0 == FIXED_ONE == 65536`), com tabelas trigonométricas (`LUT_SIZE = 4096`) geradas por série de Taylor inteira de 7ª ordem. Isso garante determinismo exato entre x86, ARM, Windows, Termux e WebAssembly sem depender de FPU.
2. **Desacoplamento por Driver (`RenderDriver`):**
   O núcleo (`render_core.c`) não conhece `stdout`, terminais ou ponteiros JS. Ele chama apenas os callbacks da struct `RenderDriver` (`set_color`, `reset_color`, `put_char`, `ctx`, `color_mode`), permitindo usar exatamente o mesmo motor matemático no CLI nativo, nos testes unitários e no WebAssembly (`main_wasm.c`).
3. **Inteligência de TTY:**
   - **Proteção de entrada:** se `STDIN` for um TTY sem dados redirecionados, o programa mostra o uso e encerra sem travar aguardando EOF.
   - **Sanitização de saída:** se `STDOUT` não for um TTY (pipe ou arquivo), força `COLOR_NONE` automaticamente (exceto quando explicitado conforme regras da CLI).
4. **Zero Alocações e Zero `wcslen` no Loop Quente:**
   - **Length Caching:** `load_input_data` preenche `Content` armazenando `lines[i]` e `line_lens[i]` em um único `pool` contíguo (`fstat` pré-aloca arquivos regulares), eliminando `wcslen` a cada frame.
   - **Pool Persistente (`RenderPool`):** quadros com `>= 16` linhas (ou quando `-j <N>` é usado) dividem linhas em fatias entre até `8` threads automáticas (ou até `64` com `-j`), usando buffers dinâmicos por fatia (`SliceBuf`) e emissão atômica via `writev`.
   - **Cache de Cor + Conversor Rápido:** cada linha mantém `last_r/g/b` para omitir escapes `\033[38;2;...m` repetidos em pixels consecutivos (e espaços), convertendo bytes RGB com `fast_u8_to_ascii` sem `snprintf`.

### Estrutura Completa de Arquivos

```text
Termprism/
├── src/
│   ├── headers/                  # Contratos e API pública/interna (.h)
│   │   ├── termprism.h           # Cabeçalho mestre único (inclui todo o núcleo)
│   │   ├── cli.h                 # Struct de opções e parser de argumentos CLI
│   │   ├── math_fixed.h          # Macros Q16.16, LUTs, parsers numéricos e tempo
│   │   ├── msgs.h                # Chaves e helpers de i18n (pt / en)
│   │   ├── render.h              # struct termprism_options + modos buffered/stream
│   │   ├── render_core.h         # Configuradores de estado e renderização de linha/pixel
│   │   ├── render_driver.h       # Interface abstrata RenderDriver e ColorMode
│   │   ├── shader_effects.h      # Assinaturas puras dos shaders procedurais
│   │   ├── shaders.h             # MAX_ANIM_MODE e shaders_set_preset()
│   │   ├── style.h               # Cores/macros da interface de ajuda e banner
│   │   └── terminal.h            # Content, sleep_us, sinais e detecção de TTY
│   ├── core/                     # Implementação do motor (.c)
│   │   ├── cli.c                 # Validação de flags (-m, -s, -f, -j, -q, --c1/--c2...)
│   │   ├── math_fixed.c          # LUT de seno, isqrt64, fast_dist, parsers e fase temporal
│   │   ├── msgs.c                # Mensagens localizadas em Português e Inglês
│   │   ├── render.c              # Leitura 128 KiB, RenderPool, SliceBuf, writev e stream -L
│   │   ├── render_core.c         # termprism_get_color(), termprism_render_line(), gradiente, -q e matte
│   │   ├── shader_effects.c      # Fórmulas Q16.16 dos 16 modos de shader (0..15)
│   │   ├── shaders.c             # Tabela presets[] (31 presets) e aplicação em termprism_options
│   │   └── terminal.c            # Termios/VT Windows, nanosleep, sigint e detect_color_mode
│   ├── main.c                    # Entrypoint CLI nativo, orquestração e lifecycle
│   └── main_wasm.c               # Ponte Emscripten / bindings WebAssembly
├── tools/
│   └── calc.c                    # Utilitário auxiliar de conversão decimal <-> Q16.16
├── tests/
│   ├── unit/
│   │   ├── test_comprehensive.c  # Testes unitários do core, CLI, presets, -j, -q e tempo
│   │   └── test_math.c           # Verificação exata dos 361 ângulos da LUT de seno e isqrt64
│   ├── fuzz/
│   │   └── fuzz_parser.c         # Harness dual (libFuzzer + FUZZ_STANDALONE)
│   └── integration_test.sh       # 35 testes ponta a ponta do binário compilado
├── scripts/
│   ├── resolve_version.sh        # Cálculo dinâmico SemVer (beta / STABLE)
│   └── update_readme_release.py  # Automação de CHANGELOG/README/notes via GitHub Models + Gemini
├── .github/workflows/            # Pipelines tests.yml, release.yml e beta-release.yml
├── Makefile                      # Build nativa, release, sanitizers, fuzz, calc, WASM e Zig
├── build.sh                      # Script interativo e flags não-interativas de CI
├── CHANGELOG.md                  # Registro histórico das versões
├── CONTRIBUTING.md               # Guia unificado de contribuição, arquitetura e código
└── README.md                     # Documentação voltada ao usuário final
```

### Fluxo de Dados Passo a Passo

```text
  STDIN (pipe/arquivo)
         │
         ├──► [Modo Buffered / -S] load_input_data() em blocos de 128 KiB
         │       └─ Pré-aloca via fstat, decodifica ASCII/UTF-8 em 1 passada,
         │          sanitiza ESC (0x1B) e grava lines[] + line_lens[] em Content.
         │
         └──► [Modo Stream -L] run_stream_mode() em blocos de 64 KiB + poll(..., 0)
                 └─ Acumula linhas completas sem bloquear em rajadas; usa execução
                    inline (< 16 linhas) ou escala para RenderPool em rajadas.
                                       │
                                       ▼
                     Avanço de fase por tempo real monotônico
                     (termprism_compute_elapsed_phase: -s desacoplado de -F)
                                       │
                                       ▼
                    RenderPool (divide linhas em fatias entre 1..N threads)
                                       │
                                       ▼
              termprism_render_line() ──► termprism_get_color() ──► shader_effects.c
               │    ▲                                              │
               │    └──── gradiente/paleta + matte + opacidade + quantização (-q 1..5)
               ▼
         RenderDriver (cli_set_color / wasm_set_color com cache last_r/g/b)
               │
               ├──► CLI Nativo: SliceBuf por fatia + writev() atômico no STDOUT
               └──► WASM:       Buffer HTML/ANSI via WasmDriverCtx para JS
```

---

## 2. Desenvolvendo no Termprism (Guia Prático)

### Compilação Local e Alvos do `Makefile` / `build.sh`

```bash
# Build nativa de desenvolvimento (detecta clang automaticamente ou usa gcc)
make

# Build de release otimizada com versão STABLE
make release

# Rodar toda a suíte: unitários + LUT matemática + fuzz smoke + 35 testes de integração
make test

# Rodar com AddressSanitizer + UndefinedBehaviorSanitizer (ASan + UBSan)
make sanitize

# Fuzzing contínuo com libFuzzer (Linux + clang)
make fuzz

# Compilar ferramenta auxiliar de conversão Q16.16 (gera tools/calc)
make calc

# Cross-compile para todas as 8 arquiteturas (requer Zig 0.13.0) + WASM (requer Emscripten)
./build.sh --zig-all --wasm

# Limpar artefatos de build
make clean
```

### Usando o Core como Biblioteca C (`termprism.h`)

Inclua apenas `"termprism.h"` e implemente os três callbacks do `RenderDriver`:

```c
#include "termprism.h"

typedef struct {
    int last_r, last_g, last_b;
} MeuCtx;

static void meu_set_color(RenderDriver *self, int r, int g, int b) {
    MeuCtx *ctx = (MeuCtx *)self->ctx;
    if (ctx->last_r == r && ctx->last_g == g && ctx->last_b == b) return;
    ctx->last_r = r; ctx->last_g = g; ctx->last_b = b;
    /* Emitir código de cor no seu buffer/canvas */
}

static void meu_reset_color(RenderDriver *self) {
    MeuCtx *ctx = (MeuCtx *)self->ctx;
    ctx->last_r = ctx->last_g = ctx->last_b = -1;
}

static void meu_put_char(RenderDriver *self, wchar_t c) {
    (void)self;
    /* Escrever caractere c na saída */
}

void exemplo_render(void) {
    termprism_init_lut();
    termprism_set_frequency(19660); /* ~0.3 em Q16.16 */

    MeuCtx ctx = { -1, -1, -1 };
    RenderDriver driver = {
        .set_color   = meu_set_color,
        .reset_color = meu_reset_color,
        .put_char    = meu_put_char,
        .ctx         = &ctx,
        .color_mode  = COLOR_TRUE
    };

    wchar_t texto[] = L"Termprism Engine";
    termprism_render_line(texto, 16, 0, 0, 0, 8 << FIXED_SHIFT, 0, 16 << FIXED_SHIFT, &driver);

    /* Para múltiplos contextos isolados em paralelo (thread-safe): */
    TermprismContext s1, s2;
    termprism_context_init(&s1);
    termprism_context_init(&s2);
    struct termprism_options o1 = {0}, o2 = {0};
    shaders_ctx_set_preset("matrix", &o1, &s1);
    shaders_ctx_set_preset("fire", &o2, &s2);
    termprism_ctx_render_line(&s1, texto, 16, 0, 0, o1.anim_mode, 8 << FIXED_SHIFT, 0, 16 << FIXED_SHIFT, &driver);
    termprism_ctx_render_line(&s2, texto, 16, 0, 0, o2.anim_mode, 8 << FIXED_SHIFT, 0, 16 << FIXED_SHIFT, &driver);
}
```

### Como Adicionar um Novo Modo de Shader (`-m`)

Siga exatamente esta sequência de arquivos para manter CLI, Core, WASM e Testes sincronizados:

1. **`src/headers/shader_effects.h`:** declare a função pura do shader recebendo coordenadas e fase em `int32_t` (Q16.16):
   ```c
   int32_t shader_meu_efeito_fixed(int32_t x, int32_t y, int32_t phase);
   ```
2. **`src/core/shader_effects.c`:** implemente a matemática exclusivamente com inteiros `int32_t`/`int64_t` e helpers como `termprism_fast_sin_fixed` e `termprism_fast_dist_fixed`.
3. **`src/core/render_core.c`:** adicione o novo `case` no `switch (mode)` dentro de `termprism_get_color(...)`, ajustando `p` e `intensity` (em `[0, FIXED_ONE]`).
4. **`src/headers/shaders.h`:** atualize `#define MAX_ANIM_MODE 16` (incrementando o limite máximo aceito por `-m` e validado em `cli.c`).
5. **`src/core/msgs.c`:** atualize o texto de ajuda (`pt` e `en`) listando o novo modo.
6. **`tests/unit/test_comprehensive.c` e `tests/integration_test.sh`:** adicione casos cobrindo o novo modo e teste com `make test` e `make sanitize`.

### Como Criar e Calibrar um Novo Preset

1. Compile o utilitário de conversão Q16.16:
   ```bash
   make calc
   ./tools/calc
   ```
   Use-o para converter valores legíveis (ex.: velocidade `0.25`, frequência `0.8`, ângulo `45.0`) nos inteiros exatos `Q16.16` esperados pelo core.
2. Em `src/core/shaders.c`, adicione uma entrada na tabela `presets[]`:
   - Se o preset usar gradiente de 2 cores (`--c1` / `--c2`), defina `custom_palette = false`, `use_gradient = true` e preencha `(gr, gg, gb)` e `(gr2, gg2, gb2)`.
   - Se usar paleta senoidal contínua de 3 canais, defina `custom_palette = true`, `use_gradient = false` e informe os offsets de fase `(off_r, off_g, off_b)`.
   - Atenção ao `angle`: modos com geometria própria centrada (`10`, `11`, `12`, `13`, `14`, `15`) normalmente devem usar `angle = -65536` (`-1` em Q16.16, ângulo desativado) para não sobrepor a forma do shader com rampa linear.
3. Valide visualmente em múltiplos textos/banners (`banner.txt`) e rode `make test`.

---

## 3. Boas Práticas de Programação do Termprism

Estas regras são verificadas por flags rígidas do compilador (`-Wall -Wextra -Wconversion -Wsign-conversion -Wformat=2`), `ASan + UBSan` e `libFuzzer`:

1. **Proibido `float` e `double` em `src/`:**
   Toda lógica de produção em `src/` deve operar 100% em inteiros e ponto fixo **Q16.16** (`FIXED_ONE = 65536`).
2. **Proteja multiplicações Q16.16 contra overflow em `int32_t`:**
   Nunca escreva `(a * b) >> FIXED_SHIFT` com `int32_t` — valores acima de `±1.0` (`65536`) causam overflow imediato e comportamento indefinido (UB). Promova sempre para `int64_t` ou use `FIXED_MUL(a, b)`:
   ```c
   int32_t prod = FIXED_MUL(a, b);
   /* ou explicitamente: */
   int32_t val = (int32_t)(((int64_t)a * (int64_t)b) >> FIXED_SHIFT);
   ```
3. **Evite deslocamento à esquerda (`<<`) em valores negativos:**
   Em C, `negativo << k` é *Undefined Behavior* detectado pelo UBSan. Sempre normalize o sinal ou multiplique via `int64_t` por `FIXED_ONE` quando o operando puder ser negativo.
4. **Divisões seguras e limites explícitos:**
   Nunca divida sem checar `divisor == 0`. Para proporções em Q16.16, promova o numerador antes de dividir: `((int64_t)num << FIXED_SHIFT) / den`. Sempre aplique clamping nos canais RGB (`[0, 255]`) e intensidades (`[0, FIXED_ONE]`).
5. **Reutilize os parsers e funções trigonométricas do núcleo:**
   Em vez de usar `atoi`/`strtol`/`atof`, utilize `termprism_str_to_fixed`, `termprism_parse_scaled_rate`, `termprism_str_to_int` e `termprism_parse_hex_color` (`src/headers/math_fixed.h`), que já possuem proteção contra overflow e estão cobertos por fuzzing em `tests/fuzz/fuzz_parser.c`.
6. **Preserve a velocidade do Loop Quente (`render.c` e `render_core.c`):**
   - Nunca chame `wcslen`, `malloc` ou `snprintf` por pixel/frame dentro do loop de renderização.
   - Use `content->line_lens[i]` pré-calculado.
   - Mantenha a compatibilidade entre drivers: se alterar estado por linha (`last_r/g/b`), garanta que `reset_color` limpe o cache ao fim da linha (tanto no driver nativo quanto no `main_wasm.c`).
7. **Portabilidade e Higiene de Warnings:**
   Todo código novo deve compilar com **0 avisos** em Linux (`clang`/`gcc`), Windows (MinGW/Zig), macOS e Emscripten (`wasm`), isolando APIs específicas de SO atrás de `#ifdef _WIN32` / `#ifdef __APPLE__`.

---

**Obrigado por contribuir para o Termprism!** 🚀