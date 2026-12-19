<!-- ────────────────────────────────────────────────
     NeonX — Colorizador de Terminal Profissional
     Termprism — Colorizador de Terminal Profissional
     Termprism — Terminal Shader Engine
     README v3.0.6-STABLE
     ──────────────────────────────────────────────── -->

<div align="center">

<h1>
  Termprism
</h1>

**Engine procedural de shaders para terminal em C puro — 60–360 FPS, Zero FPU (Q16.16), Multithread e WebAssembly.**

[![Versão](https://img.shields.io/badge/version-3.0.6--STABLE-blue?style=flat-square)](https://github.com/inrryoff/Termprism/releases)
[![Galeria de GIFs](https://img.shields.io/badge/Galeria-GIFs_%26_M%C3%ADdia-00e5b0?style=flat-square&logo=firebase&logoColor=04120e)](https://termprism.web.app/galeria.html)
[![Demonstração Web](https://img.shields.io/badge/Termprism_Web-Demo%20%7C%20Wiki%20%7C%20Web%20%7C%20Simulador-0a0a0f?style=flat-square&logo=webassembly&logoColor=00ffcc)](https://termprism.web.app/simulador.html)
[![Plataformas](https://img.shields.io/badge/platform-Linux%20%7C%20macOS%20%7C%20Android%20%7C%20Windows%20%7C%20WASM-brightgreen?style=flat-square)](#-instalação-oficial-pré-compilada)
[![Testes CI](https://img.shields.io/github/actions/workflow/status/inrryoff/Termprism/tests.yml?branch=main&label=CI%20tests&style=flat-square)](https://github.com/inrryoff/Termprism/actions/workflows/tests.yml)
[![Deploy Firebase](https://img.shields.io/github/actions/workflow/status/inrryoff/Termprism/firebase-hosting.yml?branch=main&label=firebase%20hosting&style=flat-square)](https://github.com/inrryoff/Termprism/actions/workflows/firebase-hosting.yml)
[![Licença](https://img.shields.io/badge/license-GPL%20v3-blue?style=flat-square)](./LICENSE)
[![Patrocinadores](https://img.shields.io/endpoint?url=https%3A%2F%2Ftermprism.web.app%2Fsponsors-badge.json&style=flat-square&logo=githubsponsors&logoColor=white)](https://github.com/sponsors/inrryoff)

<sub>&nbsp;</sub>
[![Escrito em C11](https://img.shields.io/badge/C11-Puro_%E2%80%A2_Zero_FPU-00599C?style=for-the-badge&logo=c&logoColor=white)](#-por-que-c-puro-e-ponto-fixo-q1616)
[![WebAssembly](https://img.shields.io/badge/WebAssembly-WASM_Engine-654FF0?style=for-the-badge&logo=webassembly&logoColor=white)](https://termprism.web.app/simulador.html)
[![Desenvolvido no Termux](https://img.shields.io/badge/Developed_on-Termux-0F172A?style=for-the-badge&logo=android&logoColor=3DDC84)](#-a-história-do-termprism)

<br>

[🌐 **Testar no Simulador**](https://termprism.web.app/simulador.html) ·
[🎬 **Sessão de GIFs**](#-sessão-de-gifs-31-presets--14-revelações--16-modos) ·
[🖼️ **Galeria no Site**](https://termprism.web.app/galeria.html) ·
[📦 **Instalar Agora**](#-instalação-já-compilada-oficial) ·
[🧩 **Biblioteca C (`termprism.h`)**](./CONTRIBUTING.md#2-usando-o-termprism-como-biblioteca-c-termprismh) ·
[🤝 **Contribuir**](./CONTRIBUTING.md)

<br>

<img src="./Termprism_site/assets/gifs/showcase-hero.gif" alt="Termprism — Efeito waves com preset cyberpunk em ação" width="760">

</div>

---

## ✨ O que é o Termprism?

O **Termprism** é uma **engine de renderização procedural 2D para terminal** escrita do zero em **C11 puro**, sem dependências externas e 100% livre de ponto flutuante (`float`/`double`). Em vez de colorir texto linha por linha como ferramentas tradicionais, ele calcula **quadros inteiros em memória** usando aritmética de ponto fixo **Q16.16** e emite sequências ANSI compactas em uma única operação atômica.

| Pilar | O que entrega na prática |
| --- | --- |
| 🎨 **16 Modos de Shader** | Gradientes lineares, ondas, plasma, matrix com scanlines, túnel, diamante, turbulência e varredura CRT (`-m 0..15`). |
| ✨ **14 Efeitos de Revelação** | Entrada cinematográfica caractere a caractere (`waves`, `decrypt`, `matrix`, `burn`, `rings`, `vhstape`...) com loop `-wr`. |
| 🎭 **31 Presets Prontos** | Temas calibrados (`cyberpunk`, `dracula`, `matrix`, `synthwave`, `aurora`, `crt`...) combinando modo, paleta e ângulo. |
| ⚡ **Multi-plataforma + API C** | Binário nativo para Linux, Android/Termux, macOS, Windows, módulo **WebAssembly** e biblioteca C via `termprism.h`. |

---

## 🆚 Por que o Termprism?

> **Não é mais um `lolcat` — é uma engine gráfica para texto.**

Reimplementações clássicas do `lolcat` em Go, Rust ou C mantiveram o gargalo original: renderização **linha por linha** (`line-by-line`). Em banners ASCII de múltiplas linhas com animação contínua, cada linha dispara ciclos separados de escrita e sincronização no terminal — transformando segundos em dezenas de segundos no startup do shell.

O Termprism trata o terminal como um **canvas 2D sincronizado** (`\033[?2026h` ... `\033[?2026l`), com `RenderPool` multithread, cache de cor por célula (`last_r/g/b`), leitura em blocos de 128 KiB e emissão via `writev()`.

<div align="center">
  <img src="./Termprism_site/assets/gifs/showcase-presets.gif" alt="Presets Termprism — Cyberpunk, Matrix, Dracula e Fire" width="760">
</div>

<details>
<summary><strong>📊 Comparativo técnico completo (Termprism vs lolcat / lolcat-c / grc)</strong></summary>

| Recurso | `lolcat` (Ruby) | `lolcat-c` (C) | `grc` (Python) | **Termprism** |
| --- | :---: | :---: | :---: | :---: |
| Modos de shader procedural | 1 | 1 | — | **16** |
| Efeitos de revelação de texto | ✗ | ✗ | ✗ | **14 (`-e` / `-wr` / `-R`)** |
| Presets temáticos | ✗ | ✗ | ✗ | **31** |
| Cores HEX customizáveis | hue apenas | ✗ | via regex | **`--color1` / `--color2`** |
| Quantização & Modo fosco | ✗ | ✗ | ✗ | **`-q 1..5` & `--fo`** |
| Controle de FPS e Duração | `-s speed` | ✗ | ✗ | **`-F [1..360]` & `-d`** |
| Ângulo do gradiente | ✗ | ✗ | ✗ | **`-A [0–360°]`** |
| Modo stream (`tail -f`) | parcial | ✗ | parcial | **`-L` dedicado** |
| WebAssembly | ✗ | ✗ | ✗ | **✓ (`termprism.wasm`)** |
| Windows nativo | ✗ | recompilação | ✗ | **✓ x64 + x86** |
| Android / Termux (Bionic) | ✗ | ✗ | ✗ | **✓ ARM64 + ARM32** |
| Idiomas nativos | ✗ | ✗ | ✗ | **Português & Inglês** |
| Biblioteca C embutível | ✗ | ✗ | ✗ | **`termprism.h` + `TermprismContext`** |
| Aritmética determinística | `float` | `float` | — | **Ponto Fixo Q16.16 (Zero FPU)** |
| Dependências externas | Ruby + gems | zero | Python | **zero** |

</details>

> 🌐 **[Ver comparativo completo com análise detalhada](https://termprism.web.app)**

---

## 🎬 Sessão de GIFs (31 Presets · 14 Revelações · 16 Modos)

Todos os 61 GIFs abaixo foram renderizados quadro a quadro diretamente pelo motor **Q16.16 em C** sem dithering artificial — veja também na **[Galeria Interativa do Site](https://termprism.web.app/galeria.html)**.

<div align="center">
  <img src="./Termprism_site/assets/gifs/showcase-reveal.gif" alt="Efeitos de revelação Decrypt, Matrix, Burn e VHS em ação" width="760">
</div>

<details>
<summary><strong>🎨 Galeria dos 31 Presets Temáticos (--preset)</strong></summary>

<table>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/cyberpunk.gif" alt="--preset cyberpunk" width="230"><br><sub><b>--preset cyberpunk</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/retro.gif" alt="--preset retro" width="230"><br><sub><b>--preset retro</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/matrix.gif" alt="--preset matrix" width="230"><br><sub><b>--preset matrix</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/sunset.gif" alt="--preset sunset" width="230"><br><sub><b>--preset sunset</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/vaporwave.gif" alt="--preset vaporwave" width="230"><br><sub><b>--preset vaporwave</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/ocean.gif" alt="--preset ocean" width="230"><br><sub><b>--preset ocean</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/forest.gif" alt="--preset forest" width="230"><br><sub><b>--preset forest</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/blood.gif" alt="--preset blood" width="230"><br><sub><b>--preset blood</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/hacker.gif" alt="--preset hacker" width="230"><br><sub><b>--preset hacker</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/synthwave.gif" alt="--preset synthwave" width="230"><br><sub><b>--preset synthwave</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/dracula.gif" alt="--preset dracula" width="230"><br><sub><b>--preset dracula</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/aurora.gif" alt="--preset aurora" width="230"><br><sub><b>--preset aurora</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/neon_tokyo.gif" alt="--preset neon_tokyo" width="230"><br><sub><b>--preset neon_tokyo</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/fire.gif" alt="--preset fire" width="230"><br><sub><b>--preset fire</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/lava.gif" alt="--preset lava" width="230"><br><sub><b>--preset lava</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/ice.gif" alt="--preset ice" width="230"><br><sub><b>--preset ice</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/galaxy.gif" alt="--preset galaxy" width="230"><br><sub><b>--preset galaxy</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/toxic.gif" alt="--preset toxic" width="230"><br><sub><b>--preset toxic</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/midnight.gif" alt="--preset midnight" width="230"><br><sub><b>--preset midnight</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/rose.gif" alt="--preset rose" width="230"><br><sub><b>--preset rose</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/vapor2.gif" alt="--preset vapor2" width="230"><br><sub><b>--preset vapor2</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/wormhole.gif" alt="--preset wormhole" width="230"><br><sub><b>--preset wormhole</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/vortex.gif" alt="--preset vortex" width="230"><br><sub><b>--preset vortex</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/diamond.gif" alt="--preset diamond" width="230"><br><sub><b>--preset diamond</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/prism.gif" alt="--preset prism" width="230"><br><sub><b>--preset prism</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/chaos.gif" alt="--preset chaos" width="230"><br><sub><b>--preset chaos</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/acid.gif" alt="--preset acid" width="230"><br><sub><b>--preset acid</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/nebula.gif" alt="--preset nebula" width="230"><br><sub><b>--preset nebula</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/radar.gif" alt="--preset radar" width="230"><br><sub><b>--preset radar</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/scanner.gif" alt="--preset scanner" width="230"><br><sub><b>--preset scanner</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/presets/crt.gif" alt="--preset crt" width="230"><br><sub><b>--preset crt</b></sub></td>
  </tr>
</table>

</details>

<details>
<summary><strong>✨ Galeria dos 14 Efeitos de Revelação (-e / --effect)</strong></summary>

<table>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/waves.gif" alt="-e waves" width="230"><br><sub><b>-e waves</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/beams.gif" alt="-e beams" width="230"><br><sub><b>-e beams</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/rain.gif" alt="-e rain" width="230"><br><sub><b>-e rain</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/decrypt.gif" alt="-e decrypt" width="230"><br><sub><b>-e decrypt</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/matrix.gif" alt="-e matrix" width="230"><br><sub><b>-e matrix</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/wipe.gif" alt="-e wipe" width="230"><br><sub><b>-e wipe</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/scattered.gif" alt="-e scattered" width="230"><br><sub><b>-e scattered</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/burn.gif" alt="-e burn" width="230"><br><sub><b>-e burn</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/expand.gif" alt="-e expand" width="230"><br><sub><b>-e expand</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/middleout.gif" alt="-e middleout" width="230"><br><sub><b>-e middleout</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/sweep.gif" alt="-e sweep" width="230"><br><sub><b>-e sweep</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/print.gif" alt="-e print" width="230"><br><sub><b>-e print</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/rings.gif" alt="-e rings" width="230"><br><sub><b>-e rings</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/reveal/vhstape.gif" alt="-e vhstape" width="230"><br><sub><b>-e vhstape</b></sub></td>
  </tr>
</table>

</details>

<details>
<summary><strong>🌀 Galeria dos 16 Modos de Shader (-m 0..15)</strong></summary>

<table>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-0.gif" alt="-m 0 · Gradiente Horizontal" width="230"><br><sub><b>-m 0 · Gradiente Horizontal</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-1.gif" alt="-m 1 · Sunset Vertical" width="230"><br><sub><b>-m 1 · Sunset Vertical</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-2.gif" alt="-m 2 · Fase Uniforme" width="230"><br><sub><b>-m 2 · Fase Uniforme</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-3.gif" alt="-m 3 · Gradiente Vertical" width="230"><br><sub><b>-m 3 · Gradiente Vertical</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-4.gif" alt="-m 4 · Ondas Senoidais" width="230"><br><sub><b>-m 4 · Ondas Senoidais</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-5.gif" alt="-m 5 · Radial Concêntrico" width="230"><br><sub><b>-m 5 · Radial Concêntrico</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-6.gif" alt="-m 6 · Plasma Clássico" width="230"><br><sub><b>-m 6 · Plasma Clássico</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-7.gif" alt="-m 7 · Plasma Dual" width="230"><br><sub><b>-m 7 · Plasma Dual</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-8.gif" alt="-m 8 · Vinheta Vertical" width="230"><br><sub><b>-m 8 · Vinheta Vertical</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-9.gif" alt="-m 9 · Espiral Trigonométrica" width="230"><br><sub><b>-m 9 · Espiral Trigonométrica</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-10.gif" alt="-m 10 · Matrix Digital" width="230"><br><sub><b>-m 10 · Matrix Digital</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-11.gif" alt="-m 11 · Pulso Radial" width="230"><br><sub><b>-m 11 · Pulso Radial</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-12.gif" alt="-m 12 · Túnel em Perspectiva" width="230"><br><sub><b>-m 12 · Túnel em Perspectiva</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-13.gif" alt="-m 13 · Diamante Manhattan" width="230"><br><sub><b>-m 13 · Diamante Manhattan</b></sub></td>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-14.gif" alt="-m 14 · Turbulência Fractal" width="230"><br><sub><b>-m 14 · Turbulência Fractal</b></sub></td>
  </tr>
  <tr>
    <td align="center" width="240"><img src="./Termprism_site/assets/gifs/modes/mode-15.gif" alt="-m 15 · Scan Line CRT" width="230"><br><sub><b>-m 15 · Scan Line CRT</b></sub></td>
  </tr>
</table>

</details>

---

## 🆕 Novidades da v3.0.6-STABLE

- **Site estático e URLs limpas** — Novo pipeline de build em Python (`build_site.py` e `serve_site.py`) que transpila Markdown em HTML estático, com suporte a rotas sem `.html`.
- **Performance, assets e segurança** — Centralização de mídia em subdomínio dedicado, novos visuais em WebP, políticas de cache otimizadas e `Content-Security-Policy` refinada.
- **Galeria mais leve sem Firebase** — Remoção das dependências e regras do Firestore/Storage, tornando a galeria totalmente estática e desacoplada de backend.
- **UI, UX e acessibilidade** — Redesenho de cabeçalho e rodapé, melhorias no menu móvel e botões de cópia de código, além de ajustes semânticos em todo o site.
- **Documentação e suporte a IA** — Adição do Guia do Site, criação do `llms.txt` para assistentes de IA e atualização do `CONTRIBUTING.md` e `README.md`.
- **Automação e fluxos no GitHub** — Suporte a GitHub Apps nos workflows de CI/CD, novas tags de controle de release, patrocínio (`FUNDING.yml`) e ajustes nos templates de issues.

---

## 📦 Instalando e Compilando você mesmo

```bash
git clone https://github.com/inrryoff/Termprism.git
cd Termprism
make
sudo make install
```

### Ou utilize o build.sh (recomendado)

```bash
# Clone o repositório
git clone https://github.com/inrryoff/Termprism.git
cd Termprism

# Compile usando o builder Shell
./build.sh
# E siga instruções no menu.
# Se quiser fazer testes, use --test
```

---

## 📦 Instalação já compilada (oficial)
Escolha sua plataforma abaixo ou use o [Guia Interativo de Instalação](https://termprism.web.app/instalar.html) para baixar os pacotes verificados de [Releases](https://github.com/inrryoff/Termprism/releases/latest):

### 🐧 Linux

<details>
<summary><strong>🐧 Linux (x64, x86, ARM64, ARM32)</strong></summary>

```bash
case "$(uname -m)" in
  x86_64|amd64)  arch=x64 ;;
  i*86|x86)      arch=x86 ;;
  aarch64|arm64) arch=arm64 ;;
  arm*)          arch=arm32 ;;
  *) echo "Arquitetura não suportada: $(uname -m)" >&2 && exit 1 ;;
esac

curl -LO "https://github.com/inrryoff/Termprism/releases/latest/download/termprism_linux-${arch}.zip"
unzip -o "termprism_linux-${arch}.zip"
sudo mv tprism /usr/local/bin/
sudo chmod +x /usr/local/bin/tprism
rm -f "termprism_linux-${arch}.zip"
```

</details>

### 🤖 Android

<details>
<summary><strong>🤖 Android Bionic (ARM64 & ARM32)</strong></summary>

```bash
case "$(uname -m)" in
  aarch64|arm64) arch=arm64 ;;
  arm*)          arch=arm32 ;;
  *) echo "Arquitetura não suportada: $(uname -m)" >&2 && exit 1 ;;
esac

curl -LO "https://github.com/inrryoff/Termprism/releases/latest/download/termprism_android-${arch}.zip"
unzip -o "termprism_android-${arch}.zip"
mv tprism "$PREFIX/bin/"
chmod +x "$PREFIX/bin/tprism"
rm -f "termprism_android-${arch}.zip"
```

> Ou compile direto no Termux: `pkg install clang make git && git clone https://github.com/inrryoff/Termprism.git && cd Termprism && make install`

</details>

### 🍏 MacOS

<details>
<summary><strong>🍏 MacOS (Apple Silicon & Intel)</strong></summary>

```bash
case "$(uname -m)" in
  arm64|aarch64) arch=arm64 ;;
  x86_64)        arch=x64 ;;
  *) echo "Arquitetura não suportada: $(uname -m)" >&2 && exit 1 ;;
esac

curl -LO "https://github.com/inrryoff/Termprism/releases/latest/download/termprism_macos-${arch}.zip"
unzip -o "termprism_macos-${arch}.zip"
sudo mv tprism /usr/local/bin/
sudo chmod +x /usr/local/bin/tprism
sudo xattr -d com.apple.quarantine /usr/local/bin/tprism
rm -f "termprism_macos-${arch}.zip"
```

</details>

### 🖥️ Windows

<details>
<summary><strong>🖥️ Windows (CMD & PowerShell — x64 / x86)</strong></summary>

**CMD (Prompt como Administrador):**
```cmd
set arch=x64
if /I "%PROCESSOR_ARCHITECTURE%"=="x86" if not defined PROCESSOR_ARCHITEW6432 set arch=x86
curl.exe -LO "https://github.com/inrryoff/Termprism/releases/latest/download/termprism_windows-%arch%.zip"
tar -xf "termprism_windows-%arch%.zip"
move /Y tprism.exe C:\Windows\System32\
del "termprism_windows-%arch%.zip"
```

**PowerShell (como Administrador):**
```powershell
$arch = if ([Environment]::Is64BitOperatingSystem) { "x64" } else { "x86" }
curl.exe -LO "https://github.com/inrryoff/Termprism/releases/latest/download/termprism_windows-$arch.zip"
Expand-Archive "termprism_windows-$arch.zip" -DestinationPath . -Force
Move-Item -Path ".\tprism.exe" -Destination "C:\Windows\System32\" -Force
Remove-Item "termprism_windows-$arch.zip" -Force
```

</details>

### 🌐 WebAssembly

<details>
<summary><strong>🌐 WebAssembly (Pacote WASM)</strong></summary>

```bash
curl -LO "https://github.com/inrryoff/Termprism/releases/latest/download/termprism_wasm.zip"
unzip -o termprism_wasm.zip
python3 -m http.server 8080
```

</details>

### 🛠️ Compilando do Código-Fonte

```bash
git clone https://github.com/inrryoff/Termprism.git
cd Termprism
make && sudo make install
```

Ou utilize o assistente unificado:

```bash
./build.sh          # Menu interativo
./build.sh --test   # Compila, roda unitários, LUT, fuzz smoke e 52 testes de integração
```

---

## 🚀 Guia Rápido de Uso

```bash
# 1. Animação padrão em arquivo ou pipe
tprism banner.txt
cat banner.txt | tprism

# 2. Gradiente customizado por 5 segundos no modo ondas (-m 4)
cat banner.txt | tprism -m 4 -d 5 -c1 "#FF0055" -c2 "#00FFCC"

# 3. Efeitos de revelação + loop contínuo alternando efeitos aleatórios
tprism banner.txt -e decrypt
tprism banner.txt -wr -R -s 2.5 --preset cyberpunk

# 4. Logs em tempo real sem bloquear o stream (-L)
tail -f access.log | tprism --preset dracula -L

# 5. Frame estático (-S) com quantização de paleta (-q 3)
echo "Termprism Engine" | tprism --preset synthwave -S -q 3
```

---

## ⚙️ Flags Disponíveis

<details>
<summary><strong>Ver todas as flags da CLI</strong></summary>

| Flag | Descrição | Padrão |
| --- | --- | --- |
| `-m [0-15]` | Modo de shader procedural (`0..15`) | `0` |
| `-s [0.001-10]` | Velocidade da animação | `2.0` |
| `-f [0.001-10]` | Frequência espacial das ondas/cores | `3.0` |
| `-d [seg]` | Duração total em segundos (`0` = infinito) | `0` |
| `-max-lines, -mxl [n]` | Limite de linhas antes de ativar fallback para stream | `10000` |
| `-A [graus]` | Ângulo de rotação do gradiente (`0–360`) | desligado |
| `-p, -P [seed]` | Seed fixa para saída determinística | aleatória |
| `-S` | Modo estático (renderiza apenas 1 quadro) | desligado |
| `-c [largura]` | Força largura de referência do gradiente | automática |
| `-o [0-1]` | Suavidade / opacidade radial de borda | `0.0` |
| `-O [0-1]` | Fading vertical (topo/base) | desligado |
| `-F [fps]` | Taxa de quadros por segundo (`1–360`) | `60` |
| `-j [threads]` | Força nº de threads (`1–64`) | automático |
| `-L` | Modo stream (incremental para pipes contínuos) | desligado |
| `-e, --effect [nome]` | Efeito de revelação inicial (14 opções) | desligado |
| `-R, --random-effect` | Seleciona um efeito de revelação aleatório | desligado |
| `-wr, --always-reveal` | Mantém a revelação em ciclo contínuo (com `-R`, alterna efeitos) | desligado |
| `--fo [0-1]` | Modo fosco (reduz saturação / vivacidade) | desligado |
| `--preset [nome]` | Aplica um dos 31 presets temáticos | — |
| `--color1, -c1 [hex]` | Cor inicial do gradiente (`#RRGGBB`) | — |
| `--color2, -c2 [hex]` | Cor final do gradiente (`#RRGGBB`) | — |
| `--quantized, -q [1-5]` | Quantização de cores (`1` suave .. `5` retrô; sem arg = `2`) | desligado |
| `-2, --256` | Força paleta ANSI de 256 cores | automático |
| `-b, --basic` | Força paleta ANSI básica de 16 cores | automático |
| `--no-ansi` | Desativa escapes ANSI (saída em texto limpo) | desligado |
| `--spin` | Gera paleta ANSI bruta contínua para scripts | desligado |
| `--lang [pt\|en]` | Força idioma das mensagens e ajuda | automático |
| `-v, --version` | Exibe a versão instalada | — |
| `-h, --help` | Exibe ajuda completa | — |

> 🌐 **[Experimente todos os shaders, presets e efeitos ao vivo no Simulador Web →](https://termprism.web.app/simulador.html)**

</details>

---

## 🌐 Idiomas Suportados

Detectado automaticamente pelo ambiente ou forçado via `--lang`:

| Código | Idioma | Exemplo |
| :---: | --- | --- |
| `pt` | Português | `tprism --lang pt -h` |
| `en` | English | `tprism --lang en -h` |

---

## 🧩 Termprism como Biblioteca C (`termprism.h`)

Inclua `"termprism.h"`, inicialize a tabela trigonométrica com `termprism_init_lut()` e conecte seus callbacks em `RenderDriver`:

```c
#include "termprism.h"

TermprismContext ctx;
termprism_init_lut();
termprism_context_init(&ctx);

struct termprism_options opts = {0};
shaders_ctx_set_preset("cyberpunk", &opts, &ctx);

RenderDriver driver = {
    .set_color   = my_set_color,
    .reset_color = my_reset_color,
    .put_char    = my_put_char,
    .ctx         = my_context,
    .color_mode  = COLOR_TRUE
};

int32_t cx = 8 << FIXED_SHIFT;
termprism_ctx_render_line(&ctx, L"Hello, Termprism!", 17, 0, 0, opts.anim_mode, cx, 0, cx, &driver);
```

📚 **[Veja o guia completo de compilação, `RevealEngine` e referência de todas as funções de `termprism.h` →](./CONTRIBUTING.md#2-usando-o-termprism-como-biblioteca-c-termprismh)**

---

## 📖 A História do Termprism

O Termprism nasceu de uma frustração real: usar um banner ASCII de 5 linhas na abertura do shell levava cerca de **25 segundos** com ferramentas tradicionais baseadas em renderização linha a linha — cinco operações sequenciais que multiplicavam o atraso a cada linha do banner.

A solução não era acelerar mais um colorizador sequencial, e sim construir uma **engine procedural de quadros completos** do zero em C puro, diretamente no **Termux (Android)**.

### Por que C puro e Ponto Fixo Q16.16?

- **Zero dependências externas:** apenas libc e POSIX/Win32 nativos.
- **Determinismo absoluto sem FPU:** cada seno, distância euclidiana e interpolação RGB em `src/` usa inteiros Q16.16 (`65536 = 1.0`), produzindo exatamente o mesmo resultado em ARM, x86, Windows e WebAssembly.

---

## ❤️ Patrocinadores

Ainda não há patrocinadores por aqui — [patrocine o Termprism](https://github.com/sponsors/inrryoff) e apareça na [página de patrocinadores](https://termprism.web.app/patrocinadores).

---

## 🔗 Links

- 🌐 **Site, Simulador & Galeria:** [termprism.web.app](https://termprism.web.app) · [Simulador](https://termprism.web.app/simulador.html) · [Galeria](https://termprism.web.app/galeria) · [Arquitetura](https://termprism.web.app/arquitetura.html) · [Instalar](https://termprism.web.app/instalar) · [Patrocinadores](https://termprism.web.app/patrocinadores)
- ⭐ **Repositório GitHub:** [inrryoff/Termprism](https://github.com/inrryoff/Termprism)
- 🤝 **Guia de Contribuição & API C:** [CONTRIBUTING.md](./CONTRIBUTING.md)
- 📋 **Histórico de Versões:** [CHANGELOG.md](./CHANGELOG.md)
- 👨🏻‍💻 **Autor:** [@inrryoff](https://github.com/inrryoff) · [Telegram](https://t.me/inrryoff)

---

## 📄 Licença

Este projeto é distribuído sob a licença **GNU General Public License v3.0 (GPLv3)** — consulte [LICENSE](./LICENSE).

<div align="center">
  <sub>Feito com ☕ e C puro, no ritmo do terminal.</sub>
  <br>
  <sub>© 2026-presente, inrryoff</sub>
</div>
