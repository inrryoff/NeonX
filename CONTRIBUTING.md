# Guia de Contribuição - NeonX 🌈

Olá! Ficamos muito felizes que você queira ajudar o **NeonX**. Há várias formas técnicas de contribuir para o projeto!

---

## 💡 Como você pode ajudar?

### 1. Reportando Bugs e Sugerindo Ideias
Encontrou algo errado ou tem uma ideia para um novo preset ou shader? Abra uma **Issue** no GitHub! Descreva o que aconteceu e como podemos reproduzir e melhorar.

### 2. Melhorando a Documentação
Viu um erro de português/inglês ou algo difícil de entender? Sinta-se à vontade para enviar um Pull Request corrigindo os arquivos `.md`.

### 3. Código e Presets
Correções de bugs, otimizações em ponto fixo, novos shaders e novos presets são sempre bem-vindos via Pull Request.

---

## 🛠️ Guia para Desenvolvedores

Se você quer colocar a mão no código, aqui está o caminho das pedras:

### Compilação Local
O NeonX pode ser compilado diretamente com `make` ou via `./build.sh`:
```bash
make
# ou
./build.sh --native
```
Gera o binário em `build/neonx`.

### Testes e Sanitizers
Sempre rode os testes e sanitizers antes de enviar uma alteração:
```bash
make test
make sanitize
# ou
./build.sh --test
```
Em Linux com `clang`, também é possível executar o alvo contínuo de fuzzing:
```bash
make fuzz
```

### Matemática de Ponto Fixo Q16.16 (Boas Práticas)
Todo o núcleo do NeonX opera em ponto fixo **Q16.16** (`int32_t`, com escala `FIXED_ONE = 65536`) e **sem FPU** (`float`/`double` são proibidos em `src/`):
- **Evite overflow em multiplicações:** Nunca faça `(a * b) >> 16` em `int32_t` — valores acima de `±1.0` estouram `int32_t` rapidamente. Use sempre `FIXED_MUL(a, b)` ou cast intermediário para `int64_t`:
  ```c
  int32_t prod = (int32_t)(((int64_t)a * (int64_t)b) >> FIXED_SHIFT);
  ```
- **Divisões seguras:** Use `FIXED_DIV(a, b)` (promove o numerador com `(int64_t)a << FIXED_SHIFT` e protege contra `b == 0`).
- **Shifts em negativos:** Evite `<<` em inteiros negativos (comportamento indefinido em C). Prefira multiplicação segura por `FIXED_ONE` quando o sinal puder ser negativo, ou normalize o sinal antes.
- **Funções do núcleo:** Prefira `neonx_fast_sin_fixed`, `neonx_fast_dist_fixed`, `neonx_isqrt64` e os parsers unificados (`neonx_str_to_fixed`, `neonx_str_to_int`) em `src/headers/math_fixed.h`.

### Padrões de Código
- **Linguagem:** C puro (C99/C11), zero `float`/`double` em `src/`.
- **Arquitetura:** Leia o `ARCHITECTURE.md` antes de modificar o núcleo.
- **API:** Utilize sempre o cabeçalho mestre `src/headers/neonx.h` para expor novas funcionalidades.
- **Performance:** Respeite o sistema de **Length Caching**. Evite chamadas a `wcslen` dentro de loops de renderização.
- **Commits:** Seja claro no que mudou (ex: `feat: adiciona preset ocean`, `fix: corrige bug no parser`).

**Obrigado por fazer parte da comunidade NeonX!** 🚀