---
title: Guia de Contribuição
description: Passo a passo prático para compilar, testar e contribuir com código, shaders, presets e documentação no Termprism.
kicker: Para Desenvolvedores
slug: guia
nav: guia
---

Quer abrir seu primeiro Pull Request no Termprism? Este guia reúne o fluxo real do repositório — da primeira compilação até a validação usada no CI.

## 1. Primeiros passos

Faça um fork, clone o repositório e crie uma branch a partir da `main`:

```bash
git checkout -b feat/meu-ajuste
make
make test WERROR=1
```

## 2. Comandos do dia a dia

| Comando | O que faz |
| --- | --- |
| `make` | Build nativa de desenvolvimento (`clang` ou `gcc`) |
| `make release` | Build otimizada de release |
| `make test WERROR=1` | Testes unitários, matemática, fuzz smoke e integração CLI |
| `make sanitize` | Executa testes com ASan e UBSan |
| `make fuzz` | Fuzzing contínuo do parser (Linux + `clang`) |
| `make calc` | Compila a ferramenta auxiliar `tools/calc` (Q16.16) |
| `make wasm` | Gera a build WebAssembly em `Termprism_site/wasm/` |
| `./build.sh --all` | Cross-compile para todas as plataformas suportadas |
| `lizard .` | Verifica complexidade ciclomática (`CCN <= 15`) |
| `make clean` | Remove artefatos de build |

## 3. Regras do núcleo em C

- **Sem ponto flutuante em `src/`:** toda lógica de produção usa inteiros e ponto fixo **Q16.16** (`FIXED_ONE = 65536`).
- **Proteja multiplicações:** promova para `int64_t` ou use `FIXED_MUL(a, b)` para evitar overflow em `int32_t`.
- **Sem shift em negativos:** evite `valor_negativo << k` (comportamento indefinido em C). Use `uint32_t` ou multiplicação em `int64_t`.
- **Valide divisões e limites:** cheque `divisor == 0` e mantenha canais RGB em `[0, 255]`.
- **Reutilize os parsers seguros:** prefira `termprism_str_to_fixed`, `termprism_parse_scaled_rate`, `termprism_str_to_int` e `termprism_parse_hex_color`.
- **Preserve o loop quente:** em `render*.c` e `reveal.c`, evite `malloc`, `wcslen` ou `snprintf` por pixel ou por frame.
- **Baixa complexidade:** mantenha cada função com `CCN <= 15` e compilação limpa com `-Werror`.

## 4. Adicionando um novo modo de shader (`-m`)

1. Declare a função pura em `src/headers/shader_effects.h` recebendo `int32_t` (Q16.16).
2. Implemente em `src/core/shader_effects.c` usando apenas inteiros e helpers (`termprism_fast_sin_fixed`, `termprism_fast_dist_fixed`).
3. Conecte o novo `case` em `src/core/render_core.c`.
4. Atualize `MAX_ANIM_MODE` em `src/headers/shaders.h`.
5. Atualize o texto de ajuda (`pt` e `en`) em `src/core/msgs.c`.
6. Espelhe a fórmula em `Termprism_site/engine.js` e a opção em `Termprism_site/simulador.html`.
7. Cubra o novo modo em `tests/unit/test_comprehensive.c` e `tests/integration_test.sh`.

## 5. Criando um novo preset

1. Compile e rode o conversor Q16.16:

```bash
make calc
./tools/calc
```

2. Adicione a entrada na tabela `presets[]` em `src/core/shaders.c` (gradiente de duas cores ou paleta senoidal; modos geométricos costumam usar `angle = -65536`).
3. Espelhe o preset em `Termprism_site/app.js` e valide com `make test WERROR=1`.

## 6. Fluxo de Pull Request

- Use mensagens claras (`feat:`, `fix:`, `docs:`, `refactor:`).
- Antes de abrir o PR, rode `make test WERROR=1`, `make sanitize` e `lizard .`.
- Para detalhes da API C (`termprism.h`), consulte o [CONTRIBUTING.md](https://github.com/inrryoff/Termprism/blob/main/CONTRIBUTING.md).

> Quer criar ou editar páginas extras do site usando Markdown? Consulte `MD_to_html/README.md` e rode `python3 scripts/build_site.py`.
