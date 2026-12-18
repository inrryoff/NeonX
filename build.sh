#!/usr/bin/env bash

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

# =====================================================
# Termprism Builder
# =====================================================

set -e

touch .time_ref
find src -type f -newer .time_ref -exec touch {} +
rm -f .time_ref

set +e

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd -- "$SCRIPT_DIR" || { echo "Erro: não foi possível acessar o diretório do Termprism ($SCRIPT_DIR)." >&2; exit 1; }

if [[ "$OSTYPE" == "msys"* || "$OSTYPE" == "cygwin"* || "$OSTYPE" == "win32"* || "$(uname 2>/dev/null)" == *"MINGW"* ]]; then
    NULL_DEV="NUL"
    WINDOWS_HOST="true"
else
    NULL_DEV="/dev/null"
    WINDOWS_HOST="false"
fi

GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
RED='\033[0;31m'
NC='\033[0m'

print_info()    { echo -e "${CYAN}ℹ $1${NC}"; }
print_success() { echo -e "${GREEN}✓ $1${NC}"; }
print_warn()    { echo -e "${YELLOW}⚠ $1${NC}"; }
print_error()   { echo -e "${RED}✗ $1${NC}"; }

# Detect C compiler for native builds (clang preferred, gcc fallback)
CC_BIN="${CC:-}"
if [[ -z "$CC_BIN" ]]; then
    if command -v clang &> "$NULL_DEV"; then
        CC_BIN="clang"
    elif command -v gcc &> "$NULL_DEV"; then
        CC_BIN="gcc"
    else
        print_error "Nenhum compilador C (clang ou gcc) encontrado."
        exit 1
    fi
fi

BUILD_RELEASE="${RELEASE:-0}"
BUILD_BETA="${BETA:-0}"
for _arg in "$@"; do
    if [[ "$_arg" == "--release" ]]; then
        BUILD_RELEASE="1"
    elif [[ "$_arg" == "--beta" ]]; then
        BUILD_BETA="1"
    fi
done

if [[ -z "${VERSION:-}" ]]; then
    if [[ "$BUILD_RELEASE" == "1" ]]; then
        VERSION="$(sh "$SCRIPT_DIR/scripts/resolve_version.sh" --mode=release --bump="${BUMP:-patch}" 2>/dev/null || echo "3.0.0-STABLE")"
    elif [[ "$BUILD_BETA" == "1" ]]; then
        VERSION="$(sh "$SCRIPT_DIR/scripts/resolve_version.sh" --mode=beta --bump="${BUMP:-patch}" 2>/dev/null || echo "3.0.0-beta")"
    else
        VERSION="$(sh "$SCRIPT_DIR/scripts/resolve_version.sh" --mode=auto --bump="${BUMP:-patch}" 2>/dev/null || echo "3.0.0-beta")"
    fi
fi
print_info "Versão dinâmica calculada: $VERSION"

SRC_DIR="src"
CORE_DIR="$SRC_DIR/core"
TOOLS_DIR="tools"
OUTPUT_DIR="build"
ZIP_DIR="bzip"
PROJECT_NAME="termprism"
BIN_NAME="tprism"

BUILD_REPORT_KEYS=()
BUILD_REPORT_VALUES=()
update_build_report() {
    local label="$1"
    local status="$2"
    local found=false
    for i in "${!BUILD_REPORT_KEYS[@]}"; do
        if [[ "${BUILD_REPORT_KEYS[$i]}" == "$label" ]]; then
            BUILD_REPORT_VALUES[$i]="$status"
            found=true
            break
        fi
    done
    if [[ "$found" == false ]]; then
        BUILD_REPORT_KEYS+=("$label")
        BUILD_REPORT_VALUES+=("$status")
    fi
}

finish_report() {
    echo -e "\n${CYAN}╔════════════════════════════════════════════════════╗${NC}"
    echo -e "${CYAN}║           ${YELLOW}RELATÓRIO DE BUILD TERMPRISM${NC}             ${CYAN}║${NC}"
    echo -e "${CYAN}╠════════════════════════════════════════════════════╣${NC}"
    for i in "${!BUILD_REPORT_KEYS[@]}"; do
        local key="${BUILD_REPORT_KEYS[$i]}"
        local status="${BUILD_REPORT_VALUES[$i]}"
        if [[ "$status" == "SUCESSO" ]]; then
            printf "${CYAN}║${NC}  ├── %-26s: ${GREEN}%-14s${NC}    ${CYAN}║${NC}\n" "$key" "$status"
        else
            printf "${CYAN}║${NC}  ├── %-26s: ${RED}%-12s${NC}      ${CYAN}║${NC}\n" "$key" "$status"
        fi
    done
    echo -e "${CYAN}╠════════════════════════════════════════════════════╣${NC}"
    echo -e "${CYAN}║  🎉 Processo finalizado!                           ║${NC}"
    echo -e "${CYAN}╚════════════════════════════════════════════════════╝${NC}\n"
}

check_deps() {
    local deps=("$CC_BIN" "zig" "zip")
    for tool in "${deps[@]}"; do
        if ! command -v "$tool" &> "$NULL_DEV"; then
            print_warn "Ferramenta '$tool' não encontrada."
        fi
    done
}

clean_old_builds() {
    print_info "Realizando limpeza dos diretórios..."
    rm -rf "$OUTPUT_DIR" "$ZIP_DIR" 2> "$NULL_DEV" || true
    mkdir -p "$OUTPUT_DIR" "$ZIP_DIR"
}

create_temp_dir() {
    if command -v mktemp &> "$NULL_DEV"; then
        mktemp -d
    else
        local temp_dir="/tmp/termprism.$$"
        mkdir -p "$temp_dir"
        echo "$temp_dir"
    fi
}

create_zip() {
    local binary_path="$1"
    local label="$2"
    local is_windows="$3"

    if ! command -v zip &> "$NULL_DEV"; then return 1; fi

    local zip_name="${PROJECT_NAME}_${label}.zip"
    local tmp_dir=$(create_temp_dir)

    if [[ "$binary_path" == *".wasm" ]]; then
        local base_path="${binary_path%.wasm}"
        cp "$binary_path" "$tmp_dir/" || { rm -rf "$tmp_dir"; return 1; }
        [[ -f "${base_path}.js" ]] && cp "${base_path}.js" "$tmp_dir/"
        (cd "$tmp_dir" && zip -q "$zip_name" *) || { rm -rf "$tmp_dir"; return 1; }
    else
        local internal_bin_name="$BIN_NAME"
        [[ "$is_windows" == "true" ]] && internal_bin_name="${BIN_NAME}.exe"
        cp "$binary_path" "$tmp_dir/$internal_bin_name" || { rm -rf "$tmp_dir"; return 1; }
        chmod +x "$tmp_dir/$internal_bin_name" 2> "$NULL_DEV" || true
        (cd "$tmp_dir" && zip -q "$zip_name" *) || { rm -rf "$tmp_dir"; return 1; }
    fi

    mv "$tmp_dir/$zip_name" "$ZIP_DIR/" || { rm -rf "$tmp_dir"; return 1; }
    rm -rf "$tmp_dir"
    [[ -s "$ZIP_DIR/$zip_name" ]] || return 1
}

validate_native_binary() {
    local bin="$1"
    if [[ -f "$bin" ]]; then
        chmod +x "$bin"
        if "$bin" --help > "$NULL_DEV" 2>&1 || [[ $? -eq 0 || $? -eq 2 ]]; then return 0; fi
    fi
    return 1
}

compile_wasm() {
    local label="wasm"
    echo -e "${YELLOW}--------------------------------------------------${NC}"
    print_info "Iniciando build: WebAssembly ($label)"

    if ! command -v emcc &> "$NULL_DEV"; then
        export PATH="$PATH:/data/data/com.termux/files/usr/opt/emscripten"
    fi

    if ! command -v emcc &> "$NULL_DEV"; then
        update_build_report "$label" "FALHOU (SEM EMCC)"
        return 1
    fi

    local out_js="$OUTPUT_DIR/${PROJECT_NAME}.js"
    local out_wasm="$OUTPUT_DIR/${PROJECT_NAME}.wasm"
    emcc -O2 -s WASM=1 \
      -s EXPORTED_FUNCTIONS='[
        "_termprism_wasm_init",
        "_termprism_wasm_free_cache",
        "_termprism_wasm_get_color",
        "_termprism_wasm_set_frequency",
        "_termprism_wasm_set_gradient_angle",
        "_termprism_wasm_set_opacity",
        "_termprism_wasm_set_quantization",
        "_termprism_wasm_set_quantization_level",
        "_termprism_wasm_set_custom_gradient",
        "_termprism_wasm_reset_palette",
        "_termprism_wasm_set_palette_offsets",
        "_termprism_wasm_set_preset",
        "_termprism_apply_colors",
        "_termprism_wasm_render_html",
        "_termprism_wasm_render_canvas",
        "_termprism_wasm_set_vertical_opacity",
        "_termprism_wasm_set_matte_mode",
        "_termprism_wasm_set_matte_intensity",
        "_malloc",
        "_free"
      ]' \
      -s EXPORTED_RUNTIME_METHODS='["ccall", "cwrap", "UTF8ToString"]' \
      -s ALLOW_MEMORY_GROWTH=1 \
      -s NO_EXIT_RUNTIME=1 \
      $INCLUDE \
      "$CORE_DIR/math_fixed.c" \
      "$CORE_DIR/shader_effects.c" \
      "$CORE_DIR/render_core.c" \
      "$CORE_DIR/reveal.c" \
      "$CORE_DIR/shaders.c" \
      src/main_wasm.c \
      -o "$out_js"

    if [[ $? -ne 0 || ! -f "$out_js" ]]; then
        update_build_report "$label" "FALHOU"
        return 1
    fi

    mkdir -p "Termprism_site/wasm"
    cp -f "$out_js" "$out_wasm" "Termprism_site/wasm/" 2> "$NULL_DEV" || true

    if ! create_zip "$out_wasm" "$label" "false"; then
        update_build_report "$label" "FALHOU (ZIP)"
        return 1
    fi
    update_build_report "$label" "SUCESSO"
    print_success "Build $label concluída!"
}

find_android_ndk() {
    local cand=""
    for cand in "${ANDROID_NDK_HOME:-}" "${ANDROID_NDK_LATEST_HOME:-}" "${ANDROID_NDK_ROOT:-}"; do
        if [[ -n "$cand" && -d "$cand/toolchains/llvm/prebuilt" ]]; then
            echo "$cand"
            return 0
        fi
    done
    local base=""
    for base in "/usr/local/lib/android/sdk/ndk" "${ANDROID_HOME:-}/ndk" "${ANDROID_SDK_ROOT:-}/ndk"; do
        if [[ -d "$base" ]]; then
            cand="$(ls -1d "$base"/* 2>"$NULL_DEV" | sort -V | tail -n1)"
            if [[ -n "$cand" && -d "$cand/toolchains/llvm/prebuilt" ]]; then
                echo "$cand"
                return 0
            fi
        fi
    done
    return 1
}

compile_android_tool() {
    local triple="$1"
    local label="$2"
    local api="${ANDROID_API:-24}"

    echo -e "${YELLOW}--------------------------------------------------${NC}"
    print_info "Iniciando build Android NDK: $label"

    local ndk_root
    ndk_root="$(find_android_ndk)"
    if [[ -z "$ndk_root" ]]; then
        print_error "Android NDK não encontrado (defina ANDROID_NDK_HOME)."
        update_build_report "$label" "FALHOU (SEM NDK)"
        return 1
    fi

    local host_tag="linux-x86_64"
    if [[ "$OSTYPE" == "darwin"* ]]; then
        host_tag="darwin-x86_64"
    elif [[ "$WINDOWS_HOST" == "true" ]]; then
        host_tag="windows-x86_64"
    fi

    local ndk_bin="$ndk_root/toolchains/llvm/prebuilt/$host_tag/bin"
    local cc="$ndk_bin/${triple}${api}-clang"
    local ar="$ndk_bin/llvm-ar"
    if [[ ! -x "$cc" || ! -x "$ar" ]]; then
        print_error "Compilador NDK ausente: $cc"
        update_build_report "$label" "FALHOU"
        return 1
    fi

    local final_bin="$OUTPUT_DIR/${BIN_NAME}_${label}"
    local obj_math="$OUTPUT_DIR/math_fixed_${label}.o"
    local obj_seff="$OUTPUT_DIR/shader_effects_${label}.o"
    local obj_rend="$OUTPUT_DIR/render_core_${label}.o"
    local obj_rev="$OUTPUT_DIR/reveal_${label}.o"
    local core_a="$OUTPUT_DIR/libtermprism_core_${label}.a"

    local ndk_cflags="-O3 -fno-math-errno -DNDEBUG -fPIE -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wno-unused-result $BASE_WARN_CFLAGS -Wno-unused-command-line-argument"
    local ndk_ldflags="-fPIE -pie -Wl,-z,relro,-z,now -Wl,--as-needed -lm"

    rm -f "$core_a"
    "$cc" -c "$CORE_DIR/math_fixed.c" -o "$obj_math" $ndk_cflags $INCLUDE && \
    "$cc" -c "$CORE_DIR/shader_effects.c" -o "$obj_seff" $ndk_cflags $INCLUDE && \
    "$cc" -c "$CORE_DIR/render_core.c" -o "$obj_rend" $ndk_cflags $INCLUDE && \
    "$cc" -c "$CORE_DIR/reveal.c" -o "$obj_rev" $ndk_cflags $INCLUDE && \
    "$ar" rcs "$core_a" "$obj_math" "$obj_seff" "$obj_rend" "$obj_rev" 2> "$NULL_DEV" && \
    "$cc" $INCLUDE "$SRC_DIR"/main.c "$CORE_DIR"/cli.c "$CORE_DIR"/msgs.c "$CORE_DIR"/render.c "$CORE_DIR"/input_loader.c "$CORE_DIR"/render_pool.c "$CORE_DIR"/render_stream.c "$CORE_DIR"/shaders.c "$CORE_DIR"/terminal.c \
        -o "$final_bin" \
        "$core_a" \
        $ndk_cflags \
        -DVERSION="\"$VERSION\"" \
        $ndk_ldflags

    if [[ $? -ne 0 ]]; then
        update_build_report "$label" "FALHOU"
        return 1
    fi

    chmod +x "$final_bin"
    if ! create_zip "$final_bin" "$label" "false"; then
        update_build_report "$label" "FALHOU (ZIP)"
        return 1
    fi
    update_build_report "$label" "SUCESSO"
    print_success "Build $label concluída!"
}

compile_tool() {
    local target="$1"
    local bin_out="$2"
    local label="$3"
    local is_native="$4"

    echo -e "${YELLOW}--------------------------------------------------${NC}"
    print_info "Iniciando build: $label"

    local final_bin="$OUTPUT_DIR/${bin_out}_${label}"
    [[ "$label" == "native" || "$label" == "Cortex-A75" ]] && final_bin="$OUTPUT_DIR/${bin_out}"

    local is_windows="false"
    local is_macos="false"
    local active_perf_flags="$PERF_FLAGS"
    local target_math_lib="$MATH_LIB"
    local active_hardening_cflags="$BASE_WARN_CFLAGS"
    local active_hardening_ldflags=""
    local thread_flags="-pthread"

    if [[ "$is_native" == "true" ]]; then
        active_hardening_cflags="$HARDENING_CFLAGS"
        active_hardening_ldflags="$HARDENING_LDFLAGS"
        if [[ "$WINDOWS_HOST" == "true" ]]; then
            is_windows="true"
        elif [[ "$OSTYPE" == "darwin"* ]]; then
            is_macos="true"
        fi
    else
        if [[ "$label" == *"windows"* ]]; then
            is_windows="true"
        elif [[ "$label" == *"macos"* ]]; then
            is_macos="true"
        elif [[ "$label" == *"linux"* ]]; then
            active_hardening_ldflags="-Wl,-z,relro,-z,now -Wl,--as-needed"
            if [[ "$label" == "linux-x64" || "$label" == "linux-x86" ]]; then
                active_hardening_cflags="$active_hardening_cflags -fstack-clash-protection -fcf-protection=full"
            elif [[ "$label" == "linux-arm64" ]]; then
                active_hardening_cflags="$active_hardening_cflags -fstack-clash-protection -Wno-deprecated-non-prototype"
            elif [[ "$label" == "linux-arm32" ]]; then
                active_hardening_cflags="$active_hardening_cflags -Wno-deprecated-non-prototype"
            fi
        fi
    fi

    if [[ "$is_windows" == "true" ]]; then
        active_perf_flags="${active_perf_flags//-flto/} -D_CRT_SECURE_NO_WARNINGS"
        active_hardening_cflags="$active_hardening_cflags -D_CRT_SECURE_NO_WARNINGS"
        active_hardening_ldflags=""
        target_math_lib="-lbcrypt"
        thread_flags=""
        final_bin="${final_bin}.exe"
    elif [[ "$is_macos" == "true" ]]; then
        active_perf_flags="${active_perf_flags//-D_FORTIFY_SOURCE=2/}"
        active_hardening_ldflags=""
        target_math_lib="-lm"
        thread_flags="-pthread"
    fi

    local obj_math="$OUTPUT_DIR/math_fixed_${label}.o"
    local obj_seff="$OUTPUT_DIR/shader_effects_${label}.o"
    local obj_rend="$OUTPUT_DIR/render_core_${label}.o"
    local obj_rev="$OUTPUT_DIR/reveal_${label}.o"
    local core_lib_name="libtermprism_core_${label}.a"
    local core_a="$OUTPUT_DIR/$core_lib_name"

    if [[ "$is_native" == "true" ]]; then
        "$CC_BIN" -c "$CORE_DIR/math_fixed.c" -o "$obj_math" $TUNE_FLAGS $active_perf_flags $SAN_FLAGS $active_hardening_cflags $INCLUDE && \
        "$CC_BIN" -c "$CORE_DIR/shader_effects.c" -o "$obj_seff" $TUNE_FLAGS $active_perf_flags $SAN_FLAGS $active_hardening_cflags $INCLUDE && \
        "$CC_BIN" -c "$CORE_DIR/render_core.c" -o "$obj_rend" $TUNE_FLAGS $active_perf_flags $SAN_FLAGS $active_hardening_cflags $INCLUDE && \
        "$CC_BIN" -c "$CORE_DIR/reveal.c" -o "$obj_rev" $TUNE_FLAGS $active_perf_flags $SAN_FLAGS $active_hardening_cflags $INCLUDE && \
        ar rcs "$core_a" "$obj_math" "$obj_seff" "$obj_rend" "$obj_rev" 2> "$NULL_DEV" && \
        "$CC_BIN" $INCLUDE "$SRC_DIR"/main.c "$CORE_DIR"/cli.c "$CORE_DIR"/msgs.c "$CORE_DIR"/render.c "$CORE_DIR"/input_loader.c "$CORE_DIR"/render_pool.c "$CORE_DIR"/render_stream.c "$CORE_DIR"/shaders.c "$CORE_DIR"/terminal.c \
            -o "$final_bin" \
            "$core_a" \
            $TUNE_FLAGS $active_perf_flags $SAN_FLAGS $thread_flags \
            -DVERSION="\"$VERSION\"" \
            $target_math_lib $active_hardening_cflags $active_hardening_ldflags
    else
        zig cc -c "$CORE_DIR/math_fixed.c" -o "$obj_math" -target "$target" $active_perf_flags $SAN_FLAGS $active_hardening_cflags $INCLUDE && \
        zig cc -c "$CORE_DIR/shader_effects.c" -o "$obj_seff" -target "$target" $active_perf_flags $SAN_FLAGS $active_hardening_cflags $INCLUDE && \
        zig cc -c "$CORE_DIR/render_core.c" -o "$obj_rend" -target "$target" $active_perf_flags $SAN_FLAGS $active_hardening_cflags $INCLUDE && \
        zig cc -c "$CORE_DIR/reveal.c" -o "$obj_rev" -target "$target" $active_perf_flags $SAN_FLAGS $active_hardening_cflags $INCLUDE && \
        zig ar rcs "$core_a" "$obj_math" "$obj_seff" "$obj_rend" "$obj_rev" 2> "$NULL_DEV" && \
        zig cc $INCLUDE "$SRC_DIR"/main.c "$CORE_DIR"/cli.c "$CORE_DIR"/msgs.c "$CORE_DIR"/render.c "$CORE_DIR"/input_loader.c "$CORE_DIR"/render_pool.c "$CORE_DIR"/render_stream.c "$CORE_DIR"/shaders.c "$CORE_DIR"/terminal.c \
            -o "$final_bin" -target "$target" \
            "$core_a" \
            $active_perf_flags $thread_flags \
            -DVERSION="\"$VERSION\"" \
            $target_math_lib $active_hardening_cflags $active_hardening_ldflags
    fi

    if [[ $? -ne 0 ]]; then
        update_build_report "$label" "FALHOU"
        return 1
    fi

    [[ "$is_windows" == "true" ]] && rm -f "$OUTPUT_DIR"/*.pdb 2> "$NULL_DEV" || true

    if [[ "$is_native" == "true" ]]; then
        if ! validate_native_binary "$final_bin"; then
            update_build_report "$label" "CRASH"
            return 1
        fi
    fi

    if ! create_zip "$final_bin" "$label" "$is_windows"; then
        update_build_report "$label" "FALHOU (ZIP)"
        return 1
    fi

    update_build_report "$label" "SUCESSO"
    print_success "Build $label concluída!"
}

building_tools() {
    mkdir -p "$TOOLS_DIR"
    local tool_cflags="-O2"
    [[ "$WINDOWS_HOST" == "true" ]] && tool_cflags="$tool_cflags -D_CRT_SECURE_NO_WARNINGS"

    if [[ -f "$TOOLS_DIR/calc.c" ]]; then
        local calc_bin="$TOOLS_DIR/calc"
        local calc_extra=""
        [[ "$WINDOWS_HOST" == "false" ]] && calc_extra="-lm"
        [[ "$WINDOWS_HOST" == "true" ]] && calc_bin="${calc_bin}.exe"
        if [[ ! -x "$calc_bin" || "$TOOLS_DIR/calc.c" -nt "$calc_bin" || "$CORE_DIR/math_fixed.c" -nt "$calc_bin" ]]; then
            print_info "Compilando ferramenta: calc.c..."
            if ! "$CC_BIN" -I./src/headers "$TOOLS_DIR/calc.c" "$CORE_DIR/math_fixed.c" -o "$calc_bin" $tool_cflags $calc_extra; then
                print_error "Falha ao compilar $TOOLS_DIR/calc.c"
                return 1
            fi
        fi
    fi
}

check_deps
clean_old_builds
building_tools

INCLUDE="-I./src/headers"

ARCH=$(uname -m)
if [[ "$OSTYPE" == "darwin"* && "$ARCH" == "arm64" ]]; then
    TUNE_FLAGS=""
    if [[ "$PORTABLE" == "1" ]]; then
        PERF_FLAGS="-O3 -fno-math-errno -DNDEBUG -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wno-unused-result"
    else
        PERF_FLAGS="-O3 -ffast-math -DNDEBUG -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wno-unused-result"
    fi
elif [[ "$PORTABLE" == "1" ]]; then
    TUNE_FLAGS="-march=x86-64"
    PERF_FLAGS="-O3 -fno-math-errno -DNDEBUG -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wno-unused-result"
else
    TUNE_FLAGS="-march=native"
    PERF_FLAGS="-O3 -ffast-math -DNDEBUG -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wno-unused-result"
fi

BASE_WARN_CFLAGS="-Wall -Wextra -Wconversion -Wsign-conversion -Wformat=2 -Wno-format-nonliteral"
if [[ "${WERROR:-0}" == "1" ]]; then
    BASE_WARN_CFLAGS="$BASE_WARN_CFLAGS -Werror"
fi
HARDENING_CFLAGS="$BASE_WARN_CFLAGS"
if [[ "$CC_BIN" == "clang" ]]; then
    HARDENING_CFLAGS="$HARDENING_CFLAGS -Wno-unused-command-line-argument"
fi
if [[ "$OSTYPE" == "linux-gnu"* || "$OSTYPE" == "linux-android"* ]]; then
    if [[ "$CC_BIN" != "clang" || "$ARCH" != armv* ]]; then
        HARDENING_CFLAGS="$HARDENING_CFLAGS -fstack-clash-protection"
    fi
fi

HARDENING_LDFLAGS=""
if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    HARDENING_LDFLAGS="-Wl,-z,relro,-z,now -Wl,--as-needed"
    if [[ "$ARCH" == "x86_64" || "$ARCH" == "i686" ]]; then
        HARDENING_CFLAGS="$HARDENING_CFLAGS -fcf-protection=full"
    fi
fi

MATH_LIB="-lm"
if [[ "$WINDOWS_HOST" == "true" ]]; then
    MATH_LIB=""
fi

SAN_FLAGS=""
if [[ "$SANITIZE" == "1" ]]; then
    print_info "MODO SANITIZE ATIVADO"
    SAN_FLAGS="-fsanitize=address,undefined -g -O1 -fno-omit-frame-pointer"
    PERF_FLAGS="${PERF_FLAGS//-flto/}"
fi

targets=("x86_64-linux-musl" "x86-linux-musl" "aarch64-linux-musl" "arm-linux-musleabihf" "x86_64-windows-gnu" "x86-windows-gnu" "aarch64-macos" "x86_64-macos")
labels=("linux-x64" "linux-x86" "linux-arm64" "linux-arm32" "windows-x64" "windows-x86" "macos-arm64" "macos-x64")

android_targets=("aarch64-linux-android" "armv7a-linux-androideabi")
android_labels=("android-arm64" "android-arm32")

compile_zig_all() {
    local rc=0
    for i in "${!targets[@]}"; do
        if ! compile_tool "${targets[$i]}" "$BIN_NAME" "${labels[$i]}" "false"; then
            rc=1
        fi
    done
    return $rc
}

compile_android_all() {
    local rc=0
    for i in "${!android_targets[@]}"; do
        if ! compile_android_tool "${android_targets[$i]}" "${android_labels[$i]}"; then
            rc=1
        fi
    done
    return $rc
}

if [[ $# -gt 0 ]]; then
    CLI_FAIL=0
    CLI_ACTION=0
    while [[ $# -gt 0 ]]; do
        case $1 in
            --test)
                CLI_ACTION=1
                mkdir -p "$OUTPUT_DIR/tests"

                TEST_BIN="$OUTPUT_DIR/tests/test_unit"
                TEST_MATH_BIN="$OUTPUT_DIR/tests/test_math"
                FUZZ_SMOKE_BIN="$OUTPUT_DIR/tests/fuzz_smoke"
                TEST_LIBS="$MATH_LIB"
                test_cflags=""
                [[ "$WINDOWS_HOST" == "true" ]] && test_cflags="-D_CRT_SECURE_NO_WARNINGS"

                if [[ "$WINDOWS_HOST" == "true" ]]; then
                    TEST_BIN="${TEST_BIN}.exe"
                    TEST_MATH_BIN="${TEST_MATH_BIN}.exe"
                    FUZZ_SMOKE_BIN="${FUZZ_SMOKE_BIN}.exe"
                    TEST_LIBS="-lbcrypt"
                fi

                "$CC_BIN" $INCLUDE $test_cflags $SAN_FLAGS tests/unit/test_comprehensive.c \
                "$CORE_DIR"/cli.c \
                "$CORE_DIR"/shaders.c \
                "$CORE_DIR"/math_fixed.c \
                "$CORE_DIR"/shader_effects.c \
                "$CORE_DIR"/render_core.c \
                "$CORE_DIR"/reveal.c \
                "$CORE_DIR"/msgs.c \
                -o "$TEST_BIN" \
                -Isrc $TEST_LIBS $PERF_FLAGS || { print_error "Falha ao compilar testes unitários"; exit 1; }

                "$TEST_BIN" || { print_error "Testes unitários falharam"; exit 1; }

                "$CC_BIN" $INCLUDE $test_cflags $SAN_FLAGS tests/unit/test_math.c \
                "$CORE_DIR"/math_fixed.c \
                -o "$TEST_MATH_BIN" \
                -Isrc $TEST_LIBS $PERF_FLAGS || { print_error "Falha ao compilar test_math"; exit 1; }

                "$TEST_MATH_BIN" || { print_error "Testes matemáticos (LUT) falharam"; exit 1; }

                "$CC_BIN" $INCLUDE $test_cflags $SAN_FLAGS -DFUZZ_STANDALONE tests/fuzz/fuzz_parser.c \
                "$CORE_DIR"/cli.c \
                "$CORE_DIR"/shaders.c \
                "$CORE_DIR"/math_fixed.c \
                "$CORE_DIR"/shader_effects.c \
                "$CORE_DIR"/render_core.c \
                "$CORE_DIR"/reveal.c \
                "$CORE_DIR"/msgs.c \
                -o "$FUZZ_SMOKE_BIN" \
                -Isrc $TEST_LIBS $PERF_FLAGS || { print_error "Falha ao compilar fuzz smoke"; exit 1; }

                "$FUZZ_SMOKE_BIN" || { print_error "Fuzz smoke falhou"; exit 1; }

                compile_tool "native" "$BIN_NAME" "native" "true" || { finish_report; exit 1; }
                if [[ -f tests/integration_test.sh ]]; then
                    chmod +x tests/integration_test.sh
                    ./tests/integration_test.sh || { finish_report; exit 1; }
                fi
                finish_report
                exit 0
                ;;
            --release)
                BUILD_RELEASE="1"
                ;;
            --native)
                CLI_ACTION=1
                compile_tool "native" "$BIN_NAME" "native" "true" || CLI_FAIL=1
                ;;
            --wasm)
                CLI_ACTION=1
                compile_wasm || CLI_FAIL=1
                ;;
            --zig-all)
                CLI_ACTION=1
                compile_zig_all || CLI_FAIL=1
                ;;
            --android)
                CLI_ACTION=1
                compile_android_all || CLI_FAIL=1
                ;;
            --all)
                CLI_ACTION=1
                compile_tool "native" "$BIN_NAME" "native" "true" || CLI_FAIL=1
                compile_wasm || CLI_FAIL=1
                compile_zig_all || CLI_FAIL=1
                compile_android_all || CLI_FAIL=1
                ;;
            *)
                print_error "Opção desconhecida: $1"
                exit 1
                ;;
        esac
        shift
    done
    if [[ "$CLI_ACTION" -eq 1 ]]; then
        finish_report
        exit $CLI_FAIL
    fi
fi

show_menu() {
    local largura_interna=50
    local cabecalho="${YELLOW}Termprism Builder${NC}"
    local cabecalho_sem_cor="Termprism Builder"
    local tamanho_cabecalho=${#cabecalho_sem_cor}
    local espacos_cabecalho=$((largura_interna - tamanho_cabecalho - 8))
    if (( espacos_cabecalho < 0 )); then espacos_cabecalho=0; fi

    local linha_cabecalho=$(printf "${CYAN}║${NC} %s%*s${CYAN}║" "$cabecalho" $espacos_cabecalho "")
    local texto_versao_puro="Versão Local: $VERSION"
    local espacos_versao=$((largura_interna - ${#texto_versao_puro} + 1))
    if (( espacos_versao < 0 )); then espacos_versao=0; fi
    local linha_versao=$(printf "${CYAN}║${NC} Versão Local: ${GREEN}%s${NC}%*s${CYAN}║" "$VERSION" $espacos_versao "")

    echo -e "\n${CYAN}╔════════════════════════════════════════════════════╗${NC}"
    echo -e "${CYAN}${linha_cabecalho}${NC}"
    echo -e "${CYAN}╠════════════════════════════════════════════════════╣${NC}"
    echo -e "${CYAN}${linha_versao}${NC}"
    echo -e "${CYAN}╠════════════════════════════════════════════════════╣${NC}"
    echo -e "${CYAN}║${NC} 1. Build Nativa (Local)                            ${CYAN}║${NC}"
    echo -e "${CYAN}║${NC} 2. WebAssembly (Termprism wasm)                    ${CYAN}║${NC}"
    echo -e "${CYAN}║${NC} 3. Linux x64 (Musl) via Zig                        ${CYAN}║${NC}"
    echo -e "${CYAN}║${NC} 4. Linux x86 (Musl) via Zig                        ${CYAN}║${NC}"
    echo -e "${CYAN}║${NC} 5. Linux ARM64 (Musl) via Zig                      ${CYAN}║${NC}"
    echo -e "${CYAN}║${NC} 6. Linux ARM32 (Musl) via Zig                      ${CYAN}║${NC}"
    echo -e "${CYAN}║${NC} 7. Windows x64 via Zig                             ${CYAN}║${NC}"
    echo -e "${CYAN}║${NC} 8. Windows x86 via Zig                             ${CYAN}║${NC}"
    echo -e "${CYAN}║${NC} 9. MacOs arm64 via Zig                             ${CYAN}║${NC}"
    echo -e "${CYAN}║${NC} 10. MacOs x64 via Zig                              ${CYAN}║${NC}"
    echo -e "${CYAN}║${NC} 11. Android / Termux (Bionic) via NDK              ${CYAN}║${NC}"
    echo -e "${CYAN}║${NC} 12. Compilar Todas as Plataformas                  ${CYAN}║${NC}"
    echo -e "${CYAN}╠════════════════════════════════════════════════════╣${NC}"
    echo -e "${CYAN}║${NC} 0. Sair                                            ${CYAN}║${NC}"
    echo -e "${CYAN}╚════════════════════════════════════════════════════╝${NC}"
}

while true; do
    show_menu
    read -p "Opção: " opt
    case $opt in
        1) compile_tool "native" "$BIN_NAME" "native" "true"; finish_report; break ;;
        2) compile_wasm; finish_report; break ;;
        [3-9]|10)
            idx=$((opt-3))
            compile_tool "${targets[$idx]}" "$BIN_NAME" "${labels[$idx]}" "false"
            finish_report
            break
            ;;
        11)
            compile_android_all
            finish_report
            break
            ;;
        12)
            compile_tool "native" "$BIN_NAME" "native" "true"
            compile_wasm
            compile_zig_all
            compile_android_all
            finish_report
            break
            ;;
        0) exit 0 ;;
        *) print_error "Opção inválida!"; sleep 1 ;;
    esac
done

