#!/bin/bash
# integration_test.sh - Testes de integração portáteis para Termprism
# Focado em Termux, Linux, macOS e Windows (via Git Bash/MSYS2)

# * Termprism — Terminal Shader Engine
# * Copyright (C) 2026  inrryoff
# *
# * This program is free software: you can redistribute it and/or modify
# * it under the terms of the GNU General Public License as published by
# * the Free Software Foundation, either version 3 of the License, or
# * (at your option) any later version.
# *
# * This program is distributed in the hope that it will be useful,
# * but WITHOUT ANY WARRANTY; without even the implied warranty of
# * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# * GNU General Public License for more details.
# *
# * You should have received a copy of the GNU General Public License
# * along with this program. If not, see <https://www.gnu.org/licenses/>.

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd -- "$SCRIPT_DIR/.." && pwd)"
cd -- "$PROJECT_DIR" || exit 1

BIN_DIR="${BIN_DIR:-./build}"
PROJECT_NAME="tprism"

# Cores para saída
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Detectar binário
if [[ "$OSTYPE" == "msys"* || "$OSTYPE" == "cygwin"* || "$OSTYPE" == "win32"* ]]; then
    BIN="${BIN_DIR}/${PROJECT_NAME}.exe"
else
    BIN="${BIN_DIR}/${PROJECT_NAME}"
fi

if [[ ! -f "$BIN" ]]; then
    echo -e "${RED}✗ Erro: Binário não encontrado em $BIN${NC}"
    exit 1
fi

FAILURES=0

test_cmd() {
    local label="$1"
    local cmd="$2"
    echo -n "Testing $label... "
    if eval "$cmd" > /dev/null 2>&1; then
        echo -e "${GREEN}PASS${NC}"
    else
        echo -e "${RED}FAIL${NC}"
        FAILURES=$((FAILURES + 1))
    fi
}

echo -e "${YELLOW}--- Iniciando Testes de Integração Termprism ---${NC}"

# 1. Informações Básicas
test_cmd "Help flag" "$BIN --help"
test_cmd "Version flag" "$BIN --version"

# 2. Modos de Renderização Estáticos (Evita loops infinitos no teste)
test_cmd "Static mode (-S)" "echo 'TEST' | $BIN -S"
test_cmd "Static mode with mode 10" "echo 'TEST' | $BIN -m 10 -S"
test_cmd "Static mode with mode 12 (Tunnel)" "echo 'TEST' | $BIN -m 12 -S"
test_cmd "Static mode with mode 15 (Scanline)" "echo 'TEST' | $BIN -m 15 -S"
test_cmd "Quantized mode" "echo 'TEST' | $BIN --quantized -S"
test_cmd "Quantized levels (-q 1..5)" "echo 'TEST' | $BIN -q 1 -S && echo 'TEST' | $BIN -q 5 -S"
test_cmd "Quantized level > 5 returns error" "! bash -c \"echo 'TEST' | $BIN -q 6 -S\""
test_cmd "Angle and Opacity" "echo 'TEST' | $BIN -A 45 -o 0.5 -S"
test_cmd "No ANSI disables escape codes" "test \"\$(printf 'PLAIN_TEXT\n' | $BIN --no-ansi -S | tr -d '\r\n')\" = 'PLAIN_TEXT'"

# 3. Multithreading / Stress com múltiplas linhas e -j forçado
test_cmd "Multithreaded 250-line render" "seq 1 250 | $BIN -S | sed \$'s/\033\\\\[[0-9;?]*[a-zA-Z]//g' | grep -q '250'"
test_cmd "Forced -j 8 on 1-line short text" "echo 'SHORT' | $BIN -j 8 -S | sed \$'s/\033\\\\[[0-9;?]*[a-zA-Z]//g' | grep -q 'SHORT'"
test_cmd "Forced -j 4 on multiline text" "seq 1 10 | $BIN -j 4 -S | sed \$'s/\033\\\\[[0-9;?]*[a-zA-Z]//g' | grep -q '10'"
test_cmd "Invalid -j 0 returns error" "! bash -c \"echo 'TEST' | $BIN -j 0 -S\""
test_cmd "Max lines > 32767 accepted" "seq 1 5 | $BIN -max-lines 50000 -S"
test_cmd "Stream mode (-L) UTF-8 -j 1 vs -j 4 parity" "diff <(seq 1 400 | sed 's/^/█▓▒░ /' | $BIN -L -j 1 -P 0 --preset ice) <(seq 1 400 | sed 's/^/█▓▒░ /' | $BIN -L -j 4 -P 0 --preset ice)"
test_cmd "Stream mode (-L) partial-line carry across reads" "bash -c '(printf \"parte1_\"; sleep 0.02; printf \"█parte2\\n\") | $BIN -L -P 0 --no-ansi' | grep -qx 'parte1_█parte2'"

# 4. Presets
test_cmd "Preset Cyberpunk" "echo 'TEST' | $BIN --preset cyberpunk -S"
test_cmd "Preset Matrix" "echo 'TEST' | $BIN --preset matrix -S"
test_cmd "Preset Fire" "echo 'TEST' | $BIN --preset fire -S"

# 5. Ferramentas
test_cmd "Spin tool" "$BIN --spin"

# 6. Parâmetros Numéricos e Bounds Checking (Segfault check)
test_cmd "Mode 2 colors every banner line" "test \$(cat banner.txt | $BIN -m 2 -S | grep -o \$'\\033\\[38;2;' | wc -l) -ge 8"
test_cmd "High FPS" "echo 'TEST' | $BIN -F 120 -d 0.1"
test_cmd "Min Speed/Freq (0.001)" "echo 'TEST' | $BIN -s 0.001 -f 0.001 -S"
test_cmd "Fractional Speed/Freq (0.25 / 1.5)" "echo 'TEST' | $BIN -s 0.25 -f 1.5 -S"
test_cmd "Max Frequency (10.0)" "echo 'TEST' | $BIN -f 10.0 -s 10.0 -d 0.1"
test_cmd "Speed > 10.0 returns error" "! bash -c \"echo 'TEST' | $BIN -s 10.1 -S\""
test_cmd "Freq < 0.001 returns error" "! bash -c \"echo 'TEST' | $BIN -f 0 -S\""
test_cmd "Custom Width" "echo 'TEST' | $BIN -c 200 -S"
test_cmd "Missing --lang arg returns error" "! $BIN --lang"
test_cmd "Missing --preset arg returns error" "! $BIN --preset"
test_cmd "Out-of-range --fo returns error" "! bash -c \"echo 'TEST' | $BIN --fo 1.5 -S\""

# 7. Color Modes, Positional File, Gradient Pair e Transição Buffered->Stream sem perda
test_cmd "Basic color mode (-b) emits 16-color SGR only" "out=\$(printf 'COLOR_BASIC_TEST\n' | $BIN -b -S); echo \"\$out\" | grep -Eq \$'\\033\\[(3|9)[0-7]m' && ! echo \"\$out\" | grep -q \$'\\033\\[38;2;'"
test_cmd "256 color mode (--256) emits 256-color SGR only" "out=\$(printf 'COLOR_256_TEST\n' | $BIN --256 -S); echo \"\$out\" | grep -q \$'\\033\\[38;5;' && ! echo \"\$out\" | grep -q \$'\\033\\[38;2;'"
test_cmd "Positional file (tprism banner.txt -S)" "$BIN banner.txt -S --no-ansi | grep -q '.'"
test_cmd "Missing positional file returns error" "! $BIN __arquivo_inexistente_termprism__.txt -S"
test_cmd "Partial --color1 without --color2 returns error" "! bash -c \"echo 'TEST' | $BIN --color1 '#FF0000' -S\""
test_cmd "Buffered-to-stream fallback (-max-lines 100) preserves all 500 lines" "test \"\$(seq 1 500 | $BIN -max-lines 100 -P 0 --no-ansi 2>/dev/null | wc -l)\" -eq 500 && test \"\$(seq 1 500 | $BIN -max-lines 100 -P 0 --no-ansi 2>/dev/null | sed -n '100p')\" = '100' && test \"\$(seq 1 500 | $BIN -max-lines 100 -P 0 --no-ansi 2>/dev/null | tail -n 1)\" = '500'"

# 8. Efeitos de Revelação de Caracteres (-e / --effect, -R / --random-effect, -wr / --always-reveal)
for fx in waves beams rain decrypt matrix wipe scattered burn expand middleout sweep print rings vhstape; do
    test_cmd "Reveal effect --effect $fx" "test \"\$(printf 'REVEAL_OK_%s\n' '$fx' | $BIN -e '$fx' -s 10.0 -P 7 --no-ansi | tail -n 1)\" = 'REVEAL_OK_$fx'"
done
test_cmd "Random reveal effect (-R -P 7)" "echo 'RAND_FX' | $BIN -R -P 7 -s 10.0 | sed \$'s/\033\\[[0-9;?]*[a-zA-Z]//g' | grep -q 'RAND_FX'"
test_cmd "Always reveal default loop (-wr -d 0.35)" "printf 'LOOP_DEF\n' | $BIN -wr -d 0.35 -P 5 -s 10.0 --no-ansi | grep -q 'LOOP'"
test_cmd "Always reveal with effect (--always-reveal -e wipe -d 0.5)" "out=\$(printf 'LOOP_WIPE\n' | $BIN --always-reveal -e wipe -d 0.5 -s 10.0 -P 3 --no-ansi); echo \"\$out\" | grep -q 'LOOP_WIPE'"
test_cmd "Always reveal rotating random effects (-wr -R -s 10.0 -d 0.4)" "echo 'LOOP_RND' | $BIN -wr -R -s 10.0 -d 0.4 -P 9 | sed \$'s/\033\\[[0-9;?]*[a-zA-Z]//g' | grep -q 'LOOP_RND'"
test_cmd "Always reveal static snapshot (-wr -S)" "printf 'STATIC_WR\n' | $BIN -wr -S --no-ansi | grep -q 'STA'"
test_cmd "Reveal effect + 256 color (--256)" "out=\$(printf 'FX256\n' | $BIN -e beams --256 -s 10.0 -P 3); echo \"\$out\" | grep -q \$'\033\\[38;5;' && ! echo \"\$out\" | grep -q \$'\033\\[38;2;'"
test_cmd "Reveal effect + 16 basic color (-b)" "out=\$(printf 'FX16\n' | $BIN -e waves -b -s 10.0 -P 3); echo \"\$out\" | grep -Eq \$'\033\\[(3|9)[0-7]m' && ! echo \"\$out\" | grep -q \$'\033\\[38;2;'"
test_cmd "Reveal effect multithreaded (-j 4)" "seq 1 40 | $BIN -e rain -j 4 -s 10.0 -P 11 | sed \$'s/\033\\[[0-9;?]*[a-zA-Z]//g' | grep -q '40'"
test_cmd "Invalid reveal effect returns error" "! bash -c \"echo 'TEST' | $BIN --effect invalid_fx -S\""
test_cmd "Missing --effect value returns error" "! $BIN --effect"

# 9. Internacionalização (pt e en)
test_cmd "Language PT" "$BIN --lang pt --help | grep -qi 'Uso:'"
test_cmd "Language EN" "$BIN --lang en --help | grep -qi 'Usage:'"

echo -e "${YELLOW}--- Resumo dos Testes ---${NC}"
if [[ $FAILURES -eq 0 ]]; then
    echo -e "${GREEN}✓ Todos os testes passaram!${NC}"
    exit 0
else
    echo -e "${RED}✗ $FAILURES testes falharam.${NC}"
    exit 1
fi
