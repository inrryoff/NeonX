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
O NeonX utiliza o script `build.sh`:
```bash
./build.sh --native
```
Gera o binário em `build/neonx`.

### Testes
Sempre rode os testes antes de enviar uma alteração:
```bash
./build.sh --test
```

### Padrões de Código
- **Linguagem:** C puro (C99/C11).
- **Arquitetura:** Leia o `ARCHITECTURE.md` antes de modificar o núcleo.
- **Matemática:** Use as macros e funções de ponto fixo em `src/headers/math_fixed.h`. **Não utilize `float` ou `double` no núcleo**.
- **API:** Utilize sempre o cabeçalho mestre `src/headers/neonx.h` para expor novas funcionalidades.
- **Performance:** Respeite o sistema de **Length Caching**. Evite chamadas a `wcslen` dentro de loops de renderização.
- **Commits:** Seja claro no que mudou (ex: `feat: adiciona preset ocean`, `fix: corrige bug no parser`).

**Obrigado por fazer parte da comunidade NeonX!** 🚀

