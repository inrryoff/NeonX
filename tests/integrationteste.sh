#!/bin/bash
# integration_test.sh - Testes de integração portáteis para NeonX
# Focado em Termux, Linux, macOS e Windows (via Git Bash/MSYS2)

# * NeonX — Terminal Shader Engine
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

BIN_DIR="./build"
PROJECT_NAME="neonx"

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

echo -e "${YELLOW}--- Iniciando Testes de Integração NeonX ---${NC}"

# 1. Informações Básicas
test_cmd "Help flag" "$BIN --help"
test_cmd "Version flag" "$BIN --version"

# 2. Modos de Renderização Estáticos (Evita loops infinitos no teste)
test_cmd "Static mode (-S)" "echo 'TEST' | $BIN -S"
test_cmd "Static mode with mode 10" "echo 'TEST' | $BIN -m 10 -S"
test_cmd "Static mode with mode 12 (Tunnel)" "echo 'TEST' | $BIN -m 12 -S"
test_cmd "Static mode with mode 15 (Scanline)" "echo 'TEST' | $BIN -m 15 -S"
test_cmd "Quantized mode" "echo 'TEST' | $BIN --quantized -S"
test_cmd "Angle and Opacity" "echo 'TEST' | $BIN -A 45 -o 0.5 -S"

# 3. Presets
test_cmd "Preset Cyberpunk" "echo 'TEST' | $BIN --preset cyberpunk -S"
test_cmd "Preset Matrix" "echo 'TEST' | $BIN --preset matrix -S"
test_cmd "Preset Fire" "echo 'TEST' | $BIN --preset fire -S"

# 4. Ferramentas
test_cmd "Spin tool" "$BIN --spin"

# 5. Parâmetros Numéricos e Bounds Checking (Segfault check)
test_cmd "High FPS" "echo 'TEST' | $BIN -F 120 -d 0.1"
test_cmd "High Frequency" "echo 'TEST' | $BIN -f 10.0 -d 0.1"
test_cmd "Custom Width" "echo 'TEST' | $BIN -c 200 -S"
test_cmd "Missing --lang arg returns error" "! $BIN --lang"
test_cmd "Missing --preset arg returns error" "! $BIN --preset"

# 6. Internacionalização (pt e en)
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

