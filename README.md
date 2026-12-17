<!-- ────────────────────────────────────────────────
     NeonX — Colorizador de Terminal Profissional
     README v2.4.12-STABLE
     ──────────────────────────────────────────────── -->

<div align="center">

<h1>
  <img src="https://raw.githubusercontent.com/inrryoff/NeonX/main/assets/imgs/neonx-ico.png" width="32" align="top" alt="">
  NeonX
</h1>

**Um Shader Engine de Terminal Profissional
rápido, bonito e multi‑plataforma**

[![Versão](https://img.shields.io/badge/version-2.4.12--STABLE-blue?style=flat-square)](https://github.com/inrryoff/NeonX/releases)
[![NeonX Web](https://img.shields.io/badge/NeonX-Web_Demo-0a0a0f?style=flat-square&logo=terminal&logoColor=00ffcc)](https://neonx-web.netlify.app/)
[![Plataformas](https://img.shields.io/badge/platform-Linux%20%7C%20macOS%20%7C%20Android%20%7C%20Windows%20%7C%20WASM-brightgreen?style=flat-square)]()
[![Licença](https://img.shields.io/badge/license-GPL%20v3-red?style=flat-square)](./LICENSE)
[![Testes](https://img.shields.io/github/actions/workflow/status/inrryoff/NeonX/tests.yml?branch=main&label=tests&style=flat-square)](https://github.com/inrryoff/NeonX/actions/workflows/tests.yml)

<br>

![Escrito em C](https://img.shields.io/badge/PURO-00599C?style=for-the-badge&logo=c&logoColor=white)
![WebAssembly](https://img.shields.io/badge/WebAssembly-654FF0?style=for-the-badge&logo=webassembly&logoColor=white)
![Desenvolvido no Termux](https://img.shields.io/badge/Developed_on-Termux-blue?style=for-the-badge&logo=termux&logoColor=white)

</div>

---

## ✨ O que é o NeonX?

O **NeonX** transforma textos comuns em animações coloridas diretamente no terminal ou no navegador.  
Escrito do zero em **C puro**, ele usa matemática de ponto fixo e shaders procedurais para garantir **desempenho máximo** e **consumo mínimo de recursos**.

<div align="center">
  <img src="./assets/gifs/1.gif" alt="NeonX em ação — animação no terminal" width="720">
</div>

---

## 🆚 Comparando o NeonX

> **Por que mais um colorizador de terminal?**
> Porque nenhum dos existentes resolvia o problema raiz — e o NeonX não é um colorizer: é uma **engine de renderização procedural para terminal**.

### O problema que os outros não resolveram

Todas as alternativas ao lolcat original — versões em Go, Rust, C — ficaram mais rápidas, mas mantiveram a mesma arquitetura: renderização **linha a linha**. Um banner de 5 linhas = 5 operações sequenciais. O resultado prático: 25 segundos para abrir o terminal com um banner ASCII animado.

O NeonX calcula e emite o frame **inteiro de uma vez**, tratando o terminal como um canvas 2D, não como um fluxo de linhas.

---

### Comparativo de recursos

<details>
<summary>Ver Tabela</summary>

| Recurso | lolcat (Ruby) | lolcat-c (C) | grc (Python) | **NeonX** |
|---|:---:|:---:|:---:|:---:|
| Modos de animação | 1 | 1 | — | **16** |
| Presets temáticos | ✗ | ✗ | ✗ | **31** |
| Cores hex customizáveis | hue apenas | ✗ | via regex | **`--color1` / `--color2`** |
| Controle de FPS | `-s speed` | ✗ | ✗ | **`-F [fps]`** |
| Ângulo do gradiente | ✗ | ✗ | ✗ | **`-A [0–360°]`** |
| Modo stream (`tail -f`) | parcial | ✗ | parcial | **`-L` dedicado** |
| WebAssembly | ✗ | ✗ | ✗ | **✓** |
| Windows nativo | ✗ | recompilação | ✗ | **✓ x64 + x86** |
| Android / Termux | ✗ | ✗ | ✗ | **✓ ARM64 + ARM32** |
| Internacionalização | ✗ | ✗ | ✗ | **2 idiomas (pt / en)** |
| API como biblioteca C | ✗ | sem API pública | ✗ | **`neonx.h`** |
| Aritmética de ponto fixo | ✗ | ✗ | ✗ | **Q16.16** |
| Fallback 256 cores | ✗ | ✗ | ✗ | **✓ automático** |
| Dependências externas | Ruby + gems | zero | Python | **zero** |
| Status de manutenção | inativo (2020) | manutenção mínima | baixa atividade | **ativo** |
</details>

<div align="center">
  <img src="./assets/gifs/2.gif" alt="NeonX vs alternativas — diferença visual em tempo real" width="720">
</div>

---

### Diferenças técnicas principais

**Aritmética de ponto fixo Q16.16**
Todos os shaders do NeonX usam inteiros de 32 bits — sem `float`, sem `double`. Isso garante comportamento idêntico em qualquer arquitetura, incluindo ambientes WASM sem FPU dedicada. O lolcat e suas reimplementações usam ponto flutuante.

**16 modos de shader vs 1**
O lolcat implementa um único algoritmo senoidal. O NeonX oferece 16 modos distintos: gradiente horizontal, sunset vertical, ondas, plasma, matrix com scanlines, radial, tunnel, diamante, turbulência, scan line e outros — cada um com matemática procedural própria.

**31 presets temáticos**
Associam automaticamente modo de shader + paleta RGB + ângulo. Exemplos: `cyberpunk`, `matrix`, `dracula`, `rose`, `toxic`, `hacker`. Nenhuma outra ferramenta da categoria oferece presets nomeados.

---

### Quando usar o NeonX vs as alternativas

<details>
<summary>Ver Tabela</summary>

| Situação | Recomendação |
|---|---|
| Só quer arco-íris rápido, sem configuração | `lolcat-c` (jaseg) |
| Colorir saída de comandos específicos (ip, df, dig) | `grc` |
| Banner ASCII animado no terminal | **NeonX** |
| Logs em tempo real com estética (`tail -f`) | **NeonX** com `-L` |
| Precisão multiplataforma (WASM, ARM, Windows) | **NeonX** |
| Integrar colorização como biblioteca C | **NeonX** via `neonx.h` |
| Personalização total de cor, ângulo e FPS | **NeonX** |
</details>

---

> 🌐 **[Ver comparativo completo com análise detalhada →](https://neonx-web.netlify.app/comparativo?v=2)**

---


## 🆕 Novidades da v2.4.12-STABLE

- **Novo Motor de Revelação** — Implementação do `RevealEngine` com 14 efeitos de animação, incluindo Matrix, VHS, Burn e Decrypt.
- **Novas Opções de CLI** — Adição das flags `-e` para seleção de efeitos, `-R` para sorteio aleatório e `-wr` para execução contínua em loop.
- **Pipeline de Renderização Integrado** — Atualização do núcleo de renderização para suportar animações por tempo virtual e despacho dinâmico de linhas.
- **Avaliação Avançada de Cores** — Nova função para cálculo de cor por célula com suporte a filtros matte, opacidade por linha e clamp RGB.
- **Expansão da Suíte de Testes** — Inclusão de testes unitários, de integração e fuzzing para garantir a estabilidade dos novos efeitos e do parser.
- **Sistema de Build Atualizado** — Integração do módulo de revelação nos alvos de compilação nativa, Cross-Compilation (Zig) e WebAssembly.

---

## 📦 Instalando e Compilando você mesmo

```bash
git clone https://github.com/inrryoff/NeonX.git
cd NeonX
make
sudo make install
```

### Ou utilize o build.sh (recomendado)

```bash
# Clone o repositório
git clone https://github.com/inrryoff/NeonX.git
cd NeonX

# Compile usando o builder Shell
./build.sh
# E siga instruções no menu.
# Se quiser fazer testes, use --test
```

---

## 📦 Instalação já compilada (oficial)

Escolha sua plataforma e siga as instruções para instalar a **versão mais recente** automaticamente:

### 🐧 Linux
<details>
<summary>Visualizar instruções</summary>

```bash
# 1. Detecte a arquitetura da CPU e baixe a versão mais recente
case "$(uname -m)" in
  x86_64|amd64) arch=x64 ;;
  i*86|x86)     arch=x86 ;;
  aarch64|arm64) arch=arm64 ;;
  arm*)         arch=arm32 ;;
  *) echo "Arquitetura não suportada: $(uname -m)" >&2 && exit 1 ;;
esac
curl -LO "https://github.com/inrryoff/NeonX/releases/latest/download/neonx_linux-${arch}.zip"

# 2. Extraia e instale
unzip -o "neonx_linux-${arch}.zip"
sudo mv neonx /usr/local/bin/
sudo chmod +x /usr/local/bin/neonx
rm -f "neonx_linux-${arch}.zip"
```
</details>

### 🤖 Android (Termux)
<details>
<summary>Visualizar instruções</summary>

```bash
# 1. Detecte a arquitetura da CPU e baixe a versão nativa Android (Bionic)
case "$(uname -m)" in
  aarch64|arm64) arch=arm64 ;;
  arm*)          arch=arm32 ;;
  x86_64|amd64)  arch=x64 ;;
  i*86|x86)      arch=x86 ;;
  *) echo "Arquitetura não suportada: $(uname -m)" >&2 && exit 1 ;;
esac
curl -LO "https://github.com/inrryoff/NeonX/releases/latest/download/neonx_android-${arch}.zip"

# 2. Extraia e instale no PATH do Termux
unzip -o "neonx_android-${arch}.zip"
mv neonx "$PREFIX/bin/"
chmod +x "$PREFIX/bin/neonx"
rm -f "neonx_android-${arch}.zip"
```

> Alternativamente, você pode compilar direto no Termux: `pkg install clang make git && git clone https://github.com/inrryoff/NeonX.git && cd NeonX && make && make install PREFIX="$PREFIX"`
</details>

### 🍏 macOS
<details>
<summary>Visualizar instruções</summary>

```bash
# 1. Detecte a arquitetura da CPU (Apple Silicon ou Intel) e baixe a versão mais recente
case "$(uname -m)" in
  arm64|aarch64) arch=arm64 ;;
  x86_64)        arch=x64 ;;
  *) echo "Arquitetura não suportada: $(uname -m)" >&2 && exit 1 ;;
esac
curl -LO "https://github.com/inrryoff/NeonX/releases/latest/download/neonx_macos-${arch}.zip"

# 2. Extraia e remova a quarentena
unzip -o "neonx_macos-${arch}.zip"
sudo mv neonx /usr/local/bin/
sudo chmod +x /usr/local/bin/neonx
sudo xattr -d com.apple.quarantine /usr/local/bin/neonx
rm -f "neonx_macos-${arch}.zip"
```
</details>

### 🪟 Windows (CMD & PowerShell)
<details>
<summary>Visualizar via CMD</summary>

```cmd
:: 1. Detecte x64/x86 e baixe a versão mais recente usando curl nativo do Windows
set arch=x64
if /I "%PROCESSOR_ARCHITECTURE%"=="x86" if not defined PROCESSOR_ARCHITEW6432 set arch=x86
curl.exe -LO "https://github.com/inrryoff/NeonX/releases/latest/download/neonx_windows-%arch%.zip"

:: 2. Extraia e mova para o System32 (necessário Admin)
tar -xf "neonx_windows-%arch%.zip"
move /Y neonx.exe C:\Windows\System32\
del "neonx_windows-%arch%.zip"
```
</details>

<details>
<summary>Visualizar via PowerShell</summary>

```powershell
# 1. Detecte x64/x86 e baixe a versão mais recente
$arch = if ([Environment]::Is64BitOperatingSystem) { "x64" } else { "x86" }
curl.exe -LO "https://github.com/inrryoff/NeonX/releases/latest/download/neonx_windows-$arch.zip"

# 2. Extraia e instale globalmente
Expand-Archive "neonx_windows-$arch.zip" -DestinationPath . -Force
Move-Item -Path ".\neonx.exe" -Destination "C:\Windows\System32\" -Force
Remove-Item "neonx_windows-$arch.zip" -Force
```
</details>

### 🌐 WebAssembly (WASM)
<details>
<summary>Visualizar instruções</summary>

O NeonX agora pode ser rodado diretamente no navegador como uma biblioteca.
```bash
# 1. Baixe o pacote WASM mais recente
curl -LO https://github.com/inrryoff/NeonX/releases/latest/download/neonx_wasm.zip

# 2. Extraia e rode um servidor local para testar
unzip -o neonx_wasm.zip
python3 -m http.server 8080
# Acesse http://localhost:8080 no seu navegador
```
</details>

---

## 📖 Guia de Uso

### Exemplos básicos

```bash
# Animação padrão
cat banner.txt | neonx

# Cores personalizadas
cat banner.txt | neonx -d 5 --color1 "#FF0000" --color2 "#FFA500"

# Logs em tempo real com preset
tail -f access.log | neonx --preset dracula -L

# Frame estático (via stdin ou passando arquivo direto)
echo "NeonX Engine" | neonx --preset synthwave -S
neonx banner.txt --preset matrix -S

# Efeitos de revelação de caracteres (14 estilos) e loop contínuo (-wr)
cat banner.txt | neonx -e waves
cat banner.txt | neonx -wr -R -s 2.5
```

<div align="center">
  <img src="./assets/gifs/3.gif" alt="Exemplos básicos de uso do NeonX" width="720">
</div>

---


## ⚙️ Flags disponíveis

<details>
<summary>Ver Tabela</summary>

| Flag | Descrição | Padrão |
|---|---|---|
| `-m [0-15]` | Modo de animação (0–15) | `0` |
| `-s [0.001-10]` | Velocidade (`1` = `0.1` interno, `10` = `1.0`) | `2.0` |
| `-f [0.001-10]` | Frequência (`1` = `0.1` interno, `10` = `1.0`) | `3.0` |
| `-d [seg]` | Duração total (`0` = infinito) | `0` |
| `-max-lines, -mxl [val]` | Limite máximo de linhas | `10000` |
| `-A [graus]` | Ângulo do gradiente (0–360), funciona em todos os modos | desligado |
| `-p, -P [valor]` | Seed fixa (determinística) | — |
| `-S` | Modo estático (apenas o primeiro frame) | desligado |
| `-c [largura]` | Força largura estática do gradiente | — |
| `-o [0-1]` | Opacidade horizontal / suavidade | `0.0` |
| `-O [0-1]` | Opacidade vertical (fading topo/base) | `0.0` |
| `-F [fps]` | Taxa de quadros por segundo (até 360) | `60` |
| `-j [threads]` | Força nº de threads (`1–64`), ignorando trava de texto curto | automático |
| `-L` | Modo stream (linha a linha, ideal para `tail -f`) | desligado |
| `-e, --effect [nome]` | Efeito de revelação inicial (`waves`, `beams`, `rain`, `decrypt`, `matrix`, `wipe`, `scattered`, `burn`, `expand`, `middleout`, `sweep`, `print`, `rings`, `vhstape`) | desligado |
| `-R, --random-effect` | Escolhe um efeito de revelação aleatório | desligado |
| `-wr, --always-reveal` | Mantém a animação de revelação rodando em loop contínuo (com `-R`, alterna efeito a cada ciclo) | desligado |
| `--fo [0-1]` | Modo fosco (reduz vivacidade) | `0` |
| `--preset [nome]` | Aplica um preset temático (ver tabela abaixo) | — |
| `--color1 [hex]` | Cor inicial do gradiente (ex: `#FF0000`) | — |
| `--color2 [hex]` | Cor final do gradiente (ex: `#FFA500`) | — |
| `-c1 [hex]`, `-c2 [hex]` | Atalhos para `--color1` e `--color2` | — |
| `--quantized, -q [1-5]` | Quantização de cores (`1`=suave até `5`=agressivo; sem arg=`2`) | desligado (24-bit) |
| `-2, --256` | Força paleta ANSI de 256 cores | automático |
| `-b, --basic` | Força paleta ANSI básica de 16 cores | automático |
| `--no-ansi` | Desativa cores ANSI na saída | desligado |
| `--spin` | Gera apenas códigos ANSI puros (para scripts) | desligado |
| `--lang [código]` | Força o idioma (`pt`, `en`) | automático |
| `-v, --version` | Mostra a versão do NeonX | — |
| `-h, --help` | Exibe este painel de ajuda interativo | — |
</details>

<div align="center">
  <img src="./assets/gifs/5.gif" alt="Demonstração das opções de linha de comando" width="720">
</div>

---

## 🎨 Presets

<details>
<summary>Ver Tabela</summary>

Os presets definem um **modo de animação**, **paleta de cores** e **ângulo** específicos.  
Presets marcados com ★ usam gradiente fixo entre duas cores exatas (sem paleta senoidal).

| Preset | Modo | Paleta | Ângulo |
|---|---|---|---|
| cyberpunk | 0 (horizontal) | Arco-íris tradicional | 45° |
| retro | 4 (ondas) | Tons quentes vermelho/laranja | — |
| matrix ★ | 10 (matrix) | Verde com scanlines | 90° |
| sunset ★ | 1 (sunset) | Tons quentes pôr-do-sol | — |
| vaporwave | 3 (vertical) | Rosa/roxo suave | — |
| ocean | 6 (plasma) | Azul/verde oceânico | 50° |
| forest ★ | 2 (fase) | Verde floresta | — |
| blood ★ | 8 (vinheta V) | Vermelho intenso | — |
| hacker ★ | 0 (horizontal) | Verde terminal clássico | — |
| synthwave | 3 (vertical) | Roxo/rosa neon | — |
| dracula ★ | 1 (sunset) | Roxo escuro / rosa neon | — |
| aurora | 5 (radial) | Verde e azul claro | — |
| neon_tokyo | 4 (ondas) | Rosa e roxo vibrante | — |
| lava ★ | 8 (vinheta V) | Vermelho escuro → laranja | — |
| ice ★ | 11 (pulse) | Azul e ciano gelado | — |
| fire ★ | 3 (vertical) | Vermelho → laranja | 120° |
| galaxy | 5 (radial) | Roxo e azul espacial | — |
| toxic ★ | 10 (matrix) | Verde radioativo | 90° |
| midnight ★ | 0 (horizontal) | Azul noturno escuro | 40° |
| rose ★ | 1 (sunset) | Tons de rosa e avermelhado | — |
| vapor2 | 6 (plasma) | Pastéis de azul e rosa | 50° |
| wormhole | 12 (tunnel) | Azul/roxo em profundidade | — |
| vortex | 12 (tunnel) | Rosa/roxo girando | — |
| diamond | 13 (diamante) | Ciano/verde em losango | — |
| prism | 13 (diamante) | Losangos simétricos | — |
| chaos ★ | 14 (turbulência) | Turbulência fria (azul/ciano) | — |
| acid ★ | 14 (turbulência) | Verde tóxico rápido | — |
| nebula ★ | 14 (turbulência) | Turbulência galáctica (violeta/ciano) | — |
| radar ★ | 15 (scan line) | Verde tipo radar | — |
| scanner ★ | 15 (scan line) | Azul com ângulo | 45° |
| crt ★ | 15 (scan line) | Amarelo/âmbar retro CRT | — |
</details>

<div align="center">
  <img src="./assets/gifs/4.gif" alt="Presets temáticos do NeonX em ação" width="720">
</div>

---

## 🌐 Idiomas suportados

Use o **código de dois caracteres** com `--lang`.  
**Exemplo:** `neonx --lang pt` (português), `neonx --lang en` (inglês).

| Código | Idioma |
|:---|:---|
| `pt` | Português |
| `en` | Inglês |

> O idioma é detectado automaticamente; `--lang` força um específico (`pt` ou `en`).

---

## 🏗️ NeonX como biblioteca

```c
#include "neonx.h"

RenderDriver driver = {
    .set_color   = my_set_color,
    .reset_color = my_reset_color,
    .put_char    = my_put_char,
    .ctx         = my_context
};

neonx_render_line(L"Hello", 5, y_fixed, phase, mode, cx, cy, max_dist, &driver);
```

Documentação completa de arquitetura e desenvolvimento em [CONTRIBUTING.md](./CONTRIBUTING.md#1-arquitetura-do-neonx).

---

## 🔗 Links

- ⭐ **Repositório** no [GitHub](https://github.com/inrryoff/NeonX)
- 👨🏻‍💻 **GitHub**: [@inrryoff](https://github.com/inrryoff)
- 👨🏻‍💻 **Telegram**: [@inrryoff](https://t.me/inrryoff)

---

## 📖 A História do NeonX

O NeonX nasceu de uma frustração específica, não de uma vontade de "fazer um lolcat melhor".

Eu uso um banner de boas-vindas no meu terminal — um ASCII art de 5 linhas. Com o lolcat e as ferramentas que eu testava na época, esse banner era renderizado **linha por linha**: cada linha aparecia individualmente, uma atrás da outra, como se o terminal estivesse digitando em câmera lenta. Um frame de 5 linhas multiplicava o tempo por 5. O resultado? **25 segundos para abrir o meu próprio terminal.**

Tentei várias alternativas — versões do lolcat em Go, Rust, C. Todas mais rápidas que o original em Ruby, sim, mas nenhuma resolvia o problema raiz: o rendering **line-by-line** e a falta de controle real sobre a animação. Um script em Python que encontrei reduziu para 15 segundos. Melhor, mas ainda inaceitável. Eu queria abrir o terminal e ver o banner inteiro animado em **5 segundos limpos** — não uma linha por vez.

Foi aí que percebi: nenhuma dessas ferramentas foi projetada para o que eu precisava. Elas são colorizers — pegam texto e jogam cor em cima. O problema que eu tinha exigia outra coisa: uma **engine de renderização procedural para terminal**, capaz de calcular e exibir um frame completo de uma vez.

Então decidi construir isso do zero, em C puro, desenvolvido no **Termux** (Android) — o que diz bastante sobre as restrições que eu tinha e as que o projeto precisava respeitar.

<div align="center">
  <img src="./assets/gifs/6.gif" alt="NeonX rodando no Termux — onde tudo começou" width="720">
</div>

---

### Por que C puro?

Sem dependências externas, zero overhead de runtime, portável para qualquer plataforma que tenha um compilador. Eu não tinha experiência prévia em C quando comecei — tive que aprender a linguagem enquanto construía o projeto. Foi um investimento real de tempo e dedicação.

A escolha de **aritmética de ponto fixo Q16.16** (sem `float` ou `double` em nenhum shader) garante comportamento consistente em qualquer plataforma — incluindo ambientes sem FPU dedicada, como alguns contextos WASM.

---

## 📄 Licença

Este projeto está licenciado sob a **GNU General Public License v3.0 (GPLv3)** — veja o arquivo [LICENSE](./LICENSE) para mais detalhes.

<div align="center">
  <sub>Feito com ☕ e C, no ritmo do terminal.</sub>
  <br>
  <sub>© 2026-presente, inrryoff</sub>
</div>
