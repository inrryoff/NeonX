# 🛠️ Guia do Desenvolvedor — NeonX

Bem-vindo(a)! Este documento explica como a arquitetura do NeonX é estruturada e como você pode compilar e modificar o código.

---

## 📁 Estrutura do Projeto

A organização de pastas separa de forma modular as implementações, as interfaces públicas/privadas e os artefatos de build.

```text
NeonX/
├── src/
│   ├── core/                # Núcleo da lógica de processamento (.c)
│   │   ├── cli.c            # Parser de flags CLI e inicialização de opções
│   │   ├── math_fixed.c     # Matemática procedural Q16.16, LUTs e parsers unificados
│   │   ├── msgs.c           # Internacionalização enxuta (pt e en)
│   │   ├── render.c         # Gerenciamento de buffers de renderização TTY
│   │   ├── render_core.c    # Algoritmos core de desenho e cor de pixel
│   │   ├── shader_effects.c # Fórmulas matemáticas dos 16 modos de shader
│   │   ├── shaders.c        # Configurações de presets e mapeamento de offsets
│   │   └── terminal.c       # Manipulação de estado e escapes ANSI do terminal
│   ├── headers/             # Cabeçalhos, APIs e definições de dados (.h)
│   │   ├── neonx.h          # API Pública Unificada da Engine
│   │   └── ...              # Cabeçalhos internos de suporte do core
│   ├── main.c               # Ponto de entrada CLI e orquestração nativa
│   └── main_wasm.c          # Ponte e bindings Emscripten para WebAssembly
├── tools/                   # Ferramentas auxiliares (calc.c para presets Q16.16)
├── tests/                   # Testes unitários (`unit/`), fuzzing (`fuzz/`) e integração
├── build/                   # Artefatos e binários finais compilados
├── ARCHITECTURE.md          # Explicação detalhada dos fluxos de dados do motor
├── Makefile                 # Compilação local direta (e alvos opcionais WASM/Zig)
├── build.sh                 # Script automatizado para compilações e suíte de testes
├── CHANGELOG.md             # Registro de alterações ao longo das versões
└── README.md                # Documentação e instruções gerais de uso
```

## 🚀 Compilação via `Makefile` ou `build.sh`

```bash
# Compilação local rápida
make
make test

# Ou usando o script interativo
./build.sh
```

### Para testar
```bash
./build.sh --test
# ou
make sanitize
```

### Comandos disponíveis para CI/CD
| Flag | Uso |
| --- | --- |
| `--native` | Compilação rápida para o sistema local (via `clang` ou `gcc`). |
| `--wasm` | Compilação rápida para WebAssembly (`wasm`). |
| `--test` | Compila e executa os testes unitários e de integração. |

## 📦 Usando a biblioteca NeonX (Core)

O NeonX oferece o cabeçalho `src/headers/neonx.h` como interface única para integração.

```c
#include "neonx.h"
```

## 🌐 WebAssembly (Uso na Web)
O motor de cores do NeonX roda no navegador via WASM. A arquitetura é baseada no `RenderDriver` (`src/headers/render_driver.h`), permitindo que a mesma lógica de renderização procedural seja utilizada tanto no CLI quanto na Web.

## 🏗️ Performance e Otimizações
Se você estiver contribuindo para o núcleo (`core`), atente-se ao sistema de **Length Caching** na estrutura `Content`. Todas as strings de entrada têm seu comprimento pré-calculado em `load_input_data` para evitar o custo de `wcslen` durante o loop de animação.
