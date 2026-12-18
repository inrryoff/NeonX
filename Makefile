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

ifeq ($(OS),Windows_NT)
    _FIX_TIME := $(shell powershell -NoProfile -Command "Get-ChildItem -Path src -Recurse -File | Where-Object { $$_.LastWriteTime -gt (Get-Date) } | ForEach-Object { $$_.LastWriteTime = Get-Date }" 2>NUL)
else
    _FIX_TIME := $(shell touch .time_ref && find src -type f -newer .time_ref -exec touch {} + && rm -f .time_ref)
endif

PROJECT_NAME := termprism
BIN_NAME     := tprism
RELEASE      ?= 0
BETA         ?= 0
BUMP         ?= patch
VER_MODE     := $(if $(filter 1,$(RELEASE))$(filter release,$(MAKECMDGOALS)),release,$(if $(filter 1,$(BETA)),beta,auto))
SYNC_FLAG    := $(if $(strip $(MAKECMDGOALS)),$(if $(filter-out clean uninstall,$(MAKECMDGOALS)),,--no-sync),)
ifeq ($(origin VERSION),undefined)
  VERSION    := $(shell sh scripts/resolve_version.sh --mode=$(VER_MODE) --bump=$(BUMP) $(SYNC_FLAG) 2>/dev/null || echo 3.0.0-beta)
endif
export VERSION

SRC_DIR      := src
CORE_DIR     := $(SRC_DIR)/core
TOOLS_DIR    := tools
BUILD_ROOT   := build
BUILD_DIR    := $(if $(filter 1,$(SANITIZE)),$(BUILD_ROOT)/sanitize,$(BUILD_ROOT))
FUZZ_DIR     := $(BUILD_ROOT)/fuzz
ZIP_DIR      := bzip
INC_DIR      := $(SRC_DIR)/headers

CORE_LIB_SRCS := $(CORE_DIR)/math_fixed.c $(CORE_DIR)/shader_effects.c $(CORE_DIR)/render_core.c $(CORE_DIR)/reveal.c
CLI_SRCS      := $(SRC_DIR)/main.c $(CORE_DIR)/cli.c $(CORE_DIR)/msgs.c $(CORE_DIR)/render.c $(CORE_DIR)/input_loader.c $(CORE_DIR)/render_pool.c $(CORE_DIR)/render_stream.c $(CORE_DIR)/shaders.c $(CORE_DIR)/terminal.c
WASM_SRCS     := $(CORE_LIB_SRCS) $(CORE_DIR)/shaders.c $(SRC_DIR)/main_wasm.c

PREFIX       ?= /usr/local
BINDIR       := $(DESTDIR)$(PREFIX)/bin

# Detect OS and compiler (prefer clang if installed, fallback to gcc)
UNAME_S := $(shell uname -s 2>/dev/null || echo Unknown)
UNAME_M := $(shell uname -m 2>/dev/null || echo Unknown)

ifeq ($(origin CC),default)
  CC := $(shell command -v clang >/dev/null 2>&1 && echo clang || echo gcc)
endif
AR ?= ar

INCLUDES := -I./$(INC_DIR)

ifeq ($(PORTABLE),1)
  ifeq ($(UNAME_S)-$(UNAME_M),Darwin-arm64)
    TUNE_FLAGS :=
  else
    TUNE_FLAGS := -march=x86-64
  endif
  PERF_FLAGS := -O3 -fno-math-errno -DNDEBUG -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wno-unused-result
else
  ifeq ($(UNAME_S)-$(UNAME_M),Darwin-arm64)
    TUNE_FLAGS :=
  else
    TUNE_FLAGS := -march=native
  endif
  PERF_FLAGS := -O3 -ffast-math -DNDEBUG -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wno-unused-result
endif

BASE_WARN_CFLAGS := -Wall -Wextra -Wconversion -Wsign-conversion -Wformat=2 -Wno-format-nonliteral
ifeq ($(WERROR),1)
  BASE_WARN_CFLAGS += -Werror
endif
HARDENING_CFLAGS := $(BASE_WARN_CFLAGS)
ifeq ($(notdir $(CC)),clang)
  HARDENING_CFLAGS += -Wno-unused-command-line-argument
endif

HARDENING_LDFLAGS :=
THREAD_FLAGS      := -pthread
MATH_LIB          := -lm
BIN_EXT           :=

ifneq (,$(findstring MINGW,$(UNAME_S))$(findstring MSYS,$(UNAME_S))$(findstring CYGWIN,$(UNAME_S)))
  WINDOWS_HOST := 1
else
  WINDOWS_HOST := 0
endif

ifeq ($(WINDOWS_HOST),1)
  BIN_EXT          := .exe
  THREAD_FLAGS     :=
  MATH_LIB         := -lbcrypt
  HARDENING_CFLAGS += -D_CRT_SECURE_NO_WARNINGS
  PERF_FLAGS       := $(filter-out -flto,$(PERF_FLAGS)) -D_CRT_SECURE_NO_WARNINGS
else ifeq ($(UNAME_S),Linux)
  ifneq ($(notdir $(CC)),clang)
    HARDENING_CFLAGS += -fstack-clash-protection
  else ifeq ($(filter armv%,$(UNAME_M)),)
    HARDENING_CFLAGS += -fstack-clash-protection
  endif
  ifneq (,$(findstring android,$(shell $(CC) -dumpmachine 2>/dev/null)))
    # Android / Termux bionic
  else
    HARDENING_LDFLAGS += -Wl,-z,relro,-z,now -Wl,--as-needed
    ifneq (,$(filter x86_64 i686,$(UNAME_M)))
      HARDENING_CFLAGS += -fcf-protection=full
    endif
  endif
endif

SAN_FLAGS :=
TEST_ENV  := BIN_DIR="$(BUILD_DIR)"
ifeq ($(SANITIZE),1)
  SAN_FLAGS  := -fsanitize=address,undefined -g -O1 -fno-omit-frame-pointer
  PERF_FLAGS := -O1 -fno-omit-frame-pointer -fstack-protector-strong -Wno-unused-result $(if $(filter 1,$(WINDOWS_HOST)),-D_CRT_SECURE_NO_WARNINGS,)
  TEST_ENV   := BIN_DIR="$(BUILD_DIR)" UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
endif

CORE_OBJS       := $(BUILD_DIR)/math_fixed_native.o $(BUILD_DIR)/shader_effects_native.o $(BUILD_DIR)/render_core_native.o $(BUILD_DIR)/reveal_native.o
CORE_LIB        := $(BUILD_DIR)/libtermprism_core_native.a
NATIVE_BIN      := $(BUILD_DIR)/$(BIN_NAME)$(BIN_EXT)
CALC_BIN        := $(TOOLS_DIR)/calc$(BIN_EXT)
HDRS            := $(wildcard $(INC_DIR)/*.h)
VERSION_STAMP   := $(BUILD_DIR)/.version
BUILD_CFG       := $(CC)|$(SANITIZE)|$(PORTABLE)|$(WERROR)|$(TUNE_FLAGS)
BUILD_CFG_STAMP := $(BUILD_DIR)/.build_cfg

.PHONY: all native release calc wasm test sanitize fuzz install uninstall clean help FORCE \
        zig-linux-x64 zig-linux-x86 zig-linux-arm64 zig-linux-arm32 \
        zig-windows-x64 zig-windows-x86 zig-macos-arm64 zig-macos-x64 \
        zig-all android-arm64 android-arm32 android-all all-platforms

all: native calc

release:
	@$(MAKE) RELEASE=1 VERSION="$(VERSION)" all

FORCE:

$(VERSION_STAMP): FORCE | $(BUILD_DIR)
	@old=""; if [ -f "$@" ]; then old=$$(cat "$@"); fi; \
	if [ "$$old" != "$(VERSION)" ]; then printf '%s' "$(VERSION)" > "$@"; fi

$(BUILD_CFG_STAMP): FORCE | $(BUILD_DIR)
	@old=""; if [ -f "$@" ]; then old=$$(cat "$@"); fi; \
	if [ "$$old" != "$(BUILD_CFG)" ]; then printf '%s' "$(BUILD_CFG)" > "$@"; fi

native: $(NATIVE_BIN)
	@echo "✓ Build nativa concluída: $(NATIVE_BIN) ($(VERSION))"

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%_native.o: $(CORE_DIR)/%.c $(HDRS) $(BUILD_CFG_STAMP) | $(BUILD_DIR)
	$(CC) -c $< -o $@ $(TUNE_FLAGS) $(PERF_FLAGS) $(SAN_FLAGS) $(HARDENING_CFLAGS) $(INCLUDES)

$(CORE_LIB): $(CORE_OBJS)
	@rm -f $@
	$(AR) rcs $@ $^

$(NATIVE_BIN): $(CLI_SRCS) $(CORE_LIB) $(HDRS) $(VERSION_STAMP) $(BUILD_CFG_STAMP) | $(BUILD_DIR)
	$(CC) $(INCLUDES) $(CLI_SRCS) -o $@ $(CORE_LIB) \
		$(TUNE_FLAGS) $(PERF_FLAGS) $(SAN_FLAGS) $(THREAD_FLAGS) \
		-DVERSION="\"$(VERSION)\"" \
		$(MATH_LIB) $(HARDENING_CFLAGS) $(HARDENING_LDFLAGS)
	@chmod +x $@

calc: $(CALC_BIN)

$(CALC_BIN): $(TOOLS_DIR)/calc.c $(CORE_DIR)/math_fixed.c $(HDRS)
	$(CC) $(INCLUDES) $(TOOLS_DIR)/calc.c $(CORE_DIR)/math_fixed.c -o $@ -O2 $(if $(filter 1,$(WINDOWS_HOST)),-D_CRT_SECURE_NO_WARNINGS,-lm)

wasm: | $(BUILD_DIR)
	@mkdir -p Termprism_site/wasm
	emcc -O2 -s WASM=1 \
	  -s EXPORTED_FUNCTIONS='["_termprism_wasm_init","_termprism_wasm_free_cache","_termprism_wasm_get_color","_termprism_wasm_set_frequency","_termprism_wasm_set_gradient_angle","_termprism_wasm_set_opacity","_termprism_wasm_set_quantization","_termprism_wasm_set_quantization_level","_termprism_wasm_set_custom_gradient","_termprism_wasm_reset_palette","_termprism_wasm_set_palette_offsets","_termprism_wasm_set_preset","_termprism_apply_colors","_termprism_wasm_render_html","_termprism_wasm_render_canvas","_termprism_wasm_set_vertical_opacity","_termprism_wasm_set_matte_mode","_termprism_wasm_set_matte_intensity","_malloc","_free"]' \
	  -s EXPORTED_RUNTIME_METHODS='["ccall","cwrap","UTF8ToString"]' \
	  -s ALLOW_MEMORY_GROWTH=1 \
	  -s NO_EXIT_RUNTIME=1 \
	  $(INCLUDES) $(WASM_SRCS) -o $(BUILD_DIR)/$(PROJECT_NAME).js
	@cp -f $(BUILD_DIR)/$(PROJECT_NAME).js $(BUILD_DIR)/$(PROJECT_NAME).wasm Termprism_site/wasm/
	@echo "✓ Build WASM concluída: $(BUILD_DIR)/$(PROJECT_NAME).js e Termprism_site/wasm/ ($(VERSION))"

test: native calc
	@mkdir -p $(BUILD_DIR)/tests
	$(CC) $(INCLUDES) $(SAN_FLAGS) tests/unit/test_comprehensive.c \
		$(CORE_DIR)/cli.c $(CORE_DIR)/shaders.c $(CORE_LIB_SRCS) $(CORE_DIR)/msgs.c \
		-o $(BUILD_DIR)/tests/test_unit$(BIN_EXT) \
		-I$(SRC_DIR) $(MATH_LIB) $(PERF_FLAGS)
	@$(TEST_ENV) $(BUILD_DIR)/tests/test_unit$(BIN_EXT)
	$(CC) $(INCLUDES) $(SAN_FLAGS) tests/unit/test_math.c \
		$(CORE_DIR)/math_fixed.c \
		-o $(BUILD_DIR)/tests/test_math$(BIN_EXT) \
		-I$(SRC_DIR) $(MATH_LIB) $(PERF_FLAGS)
	@$(TEST_ENV) $(BUILD_DIR)/tests/test_math$(BIN_EXT)
	$(CC) $(INCLUDES) $(SAN_FLAGS) -DFUZZ_STANDALONE tests/fuzz/fuzz_parser.c \
		$(CORE_DIR)/cli.c $(CORE_DIR)/shaders.c $(CORE_LIB_SRCS) $(CORE_DIR)/msgs.c \
		-o $(BUILD_DIR)/tests/fuzz_smoke$(BIN_EXT) \
		-I$(SRC_DIR) $(MATH_LIB) $(PERF_FLAGS)
	@$(TEST_ENV) $(BUILD_DIR)/tests/fuzz_smoke$(BIN_EXT)
	@chmod +x tests/integration_test.sh
	@$(TEST_ENV) ./tests/integration_test.sh

sanitize:
	$(MAKE) SANITIZE=1 VERSION="$(VERSION)" test

fuzz:
	@mkdir -p $(FUZZ_DIR)
	clang -fsanitize=fuzzer,address,undefined -g -O1 -fno-omit-frame-pointer \
		$(INCLUDES) -I$(SRC_DIR) $(BASE_WARN_CFLAGS) \
		tests/fuzz/fuzz_parser.c $(CORE_DIR)/cli.c $(CORE_DIR)/shaders.c $(CORE_LIB_SRCS) $(CORE_DIR)/msgs.c \
		-o $(FUZZ_DIR)/fuzz_parser$(BIN_EXT) $(MATH_LIB)
	@UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 $(FUZZ_DIR)/fuzz_parser$(BIN_EXT) -max_total_time=10 -runs=100000 -print_final_stats=1

# Optional Zig cross-compilation targets (matches build.sh)
define ZIG_BUILD_TEMPLATE
zig-$(1): | $(BUILD_DIR)
	zig cc -c $(CORE_DIR)/math_fixed.c -o $(BUILD_DIR)/math_fixed_$(1).o -target $(2) $(PERF_FLAGS) $(4) $(INCLUDES)
	zig cc -c $(CORE_DIR)/shader_effects.c -o $(BUILD_DIR)/shader_effects_$(1).o -target $(2) $(PERF_FLAGS) $(4) $(INCLUDES)
	zig cc -c $(CORE_DIR)/render_core.c -o $(BUILD_DIR)/render_core_$(1).o -target $(2) $(PERF_FLAGS) $(4) $(INCLUDES)
	zig cc -c $(CORE_DIR)/reveal.c -o $(BUILD_DIR)/reveal_$(1).o -target $(2) $(PERF_FLAGS) $(4) $(INCLUDES)
	zig ar rcs $(BUILD_DIR)/libtermprism_core_$(1).a $(BUILD_DIR)/math_fixed_$(1).o $(BUILD_DIR)/shader_effects_$(1).o $(BUILD_DIR)/render_core_$(1).o $(BUILD_DIR)/reveal_$(1).o
	zig cc $(INCLUDES) $(CLI_SRCS) -o $(BUILD_DIR)/$(BIN_NAME)_$(1)$(3) -target $(2) \
		$(BUILD_DIR)/libtermprism_core_$(1).a $(PERF_FLAGS) $(5) \
		-DVERSION="\"$(VERSION)\"" $(6) $(4)
	@echo "✓ Cross-build $(1) concluída!"
endef

$(eval $(call ZIG_BUILD_TEMPLATE,linux-x64,x86_64-linux-musl,,$(BASE_WARN_CFLAGS) -fstack-clash-protection -fcf-protection=full,-pthread,-lm))
$(eval $(call ZIG_BUILD_TEMPLATE,linux-x86,x86-linux-musl,,$(BASE_WARN_CFLAGS) -fstack-clash-protection -fcf-protection=full,-pthread,-lm))
$(eval $(call ZIG_BUILD_TEMPLATE,linux-arm64,aarch64-linux-musl,,$(BASE_WARN_CFLAGS) -fstack-clash-protection -Wno-deprecated-non-prototype,-pthread,-lm))
$(eval $(call ZIG_BUILD_TEMPLATE,linux-arm32,arm-linux-musleabihf,,$(BASE_WARN_CFLAGS) -Wno-deprecated-non-prototype,-pthread,-lm))
$(eval $(call ZIG_BUILD_TEMPLATE,windows-x64,x86_64-windows-gnu,.exe,$(BASE_WARN_CFLAGS) -D_CRT_SECURE_NO_WARNINGS,,-lbcrypt))
$(eval $(call ZIG_BUILD_TEMPLATE,windows-x86,x86-windows-gnu,.exe,$(BASE_WARN_CFLAGS) -D_CRT_SECURE_NO_WARNINGS,,-lbcrypt))
$(eval $(call ZIG_BUILD_TEMPLATE,macos-arm64,aarch64-macos,,$(BASE_WARN_CFLAGS),-pthread,-lm))
$(eval $(call ZIG_BUILD_TEMPLATE,macos-x64,x86_64-macos,,$(BASE_WARN_CFLAGS),-pthread,-lm))

zig-all: zig-linux-x64 zig-linux-x86 zig-linux-arm64 zig-linux-arm32 \
         zig-windows-x64 zig-windows-x86 zig-macos-arm64 zig-macos-x64

# Android NDK (Bionic libc — avoids Linux musl time64/seccomp SIGSYS on Termux ARM32/ARM64)
ANDROID_API ?= 24
ANDROID_NDK ?= $(firstword $(strip $(ANDROID_NDK_HOME) $(ANDROID_NDK_LATEST_HOME) $(ANDROID_NDK_ROOT) $(lastword $(sort $(wildcard /usr/local/lib/android/sdk/ndk/*)))))
ANDROID_HOST_TAG := $(if $(filter Darwin,$(UNAME_S)),darwin-x86_64,$(if $(filter 1,$(WINDOWS_HOST)),windows-x86_64,linux-x86_64))
ANDROID_BIN := $(if $(ANDROID_NDK),$(ANDROID_NDK)/toolchains/llvm/prebuilt/$(ANDROID_HOST_TAG)/bin,)
ANDROID_CFLAGS := -O3 -fno-math-errno -DNDEBUG -fPIE -fstack-protector-strong -D_FORTIFY_SOURCE=2 -Wno-unused-result $(BASE_WARN_CFLAGS) -Wno-unused-command-line-argument
ANDROID_LDFLAGS := -fPIE -pie -Wl,-z,relro,-z,now -Wl,--as-needed -lm

define ANDROID_BUILD_TEMPLATE
$(1): | $(BUILD_DIR)
	@if [ -z "$(ANDROID_BIN)" ] || [ ! -x "$(ANDROID_BIN)/$(2)$(ANDROID_API)-clang" ]; then \
		echo "Erro: Android NDK não encontrado (defina ANDROID_NDK_HOME)." >&2; exit 1; \
	fi
	"$(ANDROID_BIN)/$(2)$(ANDROID_API)-clang" -c $(CORE_DIR)/math_fixed.c -o $(BUILD_DIR)/math_fixed_$(1).o $(ANDROID_CFLAGS) $(INCLUDES)
	"$(ANDROID_BIN)/$(2)$(ANDROID_API)-clang" -c $(CORE_DIR)/shader_effects.c -o $(BUILD_DIR)/shader_effects_$(1).o $(ANDROID_CFLAGS) $(INCLUDES)
	"$(ANDROID_BIN)/$(2)$(ANDROID_API)-clang" -c $(CORE_DIR)/render_core.c -o $(BUILD_DIR)/render_core_$(1).o $(ANDROID_CFLAGS) $(INCLUDES)
	"$(ANDROID_BIN)/$(2)$(ANDROID_API)-clang" -c $(CORE_DIR)/reveal.c -o $(BUILD_DIR)/reveal_$(1).o $(ANDROID_CFLAGS) $(INCLUDES)
	@rm -f $(BUILD_DIR)/libtermprism_core_$(1).a
	"$(ANDROID_BIN)/llvm-ar" rcs $(BUILD_DIR)/libtermprism_core_$(1).a $(BUILD_DIR)/math_fixed_$(1).o $(BUILD_DIR)/shader_effects_$(1).o $(BUILD_DIR)/render_core_$(1).o $(BUILD_DIR)/reveal_$(1).o
	"$(ANDROID_BIN)/$(2)$(ANDROID_API)-clang" $(INCLUDES) $(CLI_SRCS) -o $(BUILD_DIR)/$(BIN_NAME)_$(1) \
		$(BUILD_DIR)/libtermprism_core_$(1).a $(ANDROID_CFLAGS) \
		-DVERSION="\"$(VERSION)\"" $(ANDROID_LDFLAGS)
	@chmod +x $(BUILD_DIR)/$(BIN_NAME)_$(1)
	@echo "✓ Cross-build $(1) concluída!"
endef

$(eval $(call ANDROID_BUILD_TEMPLATE,android-arm64,aarch64-linux-android))
$(eval $(call ANDROID_BUILD_TEMPLATE,android-arm32,armv7a-linux-androideabi))

android-all: android-arm64 android-arm32

all-platforms: native wasm zig-all android-all

install: native
	@mkdir -p $(BINDIR)
	@cp -f $(NATIVE_BIN) $(BINDIR)/$(BIN_NAME)$(BIN_EXT)
	@chmod +x $(BINDIR)/$(BIN_NAME)$(BIN_EXT)
	@echo "✓ Instalado em $(BINDIR)/$(BIN_NAME)$(BIN_EXT) ($(VERSION))"

uninstall:
	@rm -f $(BINDIR)/$(BIN_NAME)$(BIN_EXT)
	@echo "✓ Removido de $(BINDIR)/$(BIN_NAME)$(BIN_EXT)"

clean:
	@rm -rf $(BUILD_ROOT) $(ZIP_DIR) $(TOOLS_DIR)/calc $(TOOLS_DIR)/calc.exe

help:
	@echo "Termprism Makefile ($(VERSION)):"
	@echo "  make                 Compila binário nativo (versão automática pela tag do commit) + tools/calc"
	@echo "  make release         Compila binário oficial STABLE + tools/calc"
	@echo "  make native          Compila apenas build/tprism"
	@echo "  make test            Executa testes unitários (LUT + core + CLI), fuzz smoke e integração"
	@echo "  make sanitize        Executa suíte de testes com ASan + UBSan"
	@echo "  make fuzz            Executa fuzzing contínuo com libFuzzer (requer clang)"
	@echo "  make wasm            Compila WebAssembly via emcc"
	@echo "  make zig-all         Cross-compila todas as plataformas via zig cc"
	@echo "  make android-all     Cross-compila binários Android/Termux via NDK"
	@echo "  make install         Instala em PREFIX=$(PREFIX)"
	@echo "  make uninstall       Remove binário instalado"
	@echo "  make clean           Limpa artefatos de build"

