# NeonX Architecture

This document describes the internal structure and design principles of the **NeonX** rendering engine.

## Core Design Principles

1. **Fixed-Point Arithmetic (16.16)**: To ensure consistent performance and visual results across different platforms (including those without an FPU, like some embedded systems or specific WASM environments), NeonX uses fixed-point math for all shader calculations.
2. **Driver-Based Rendering**: The rendering logic is decoupled from the output method. A `RenderDriver` structure defines how to set colors and print characters, allowing the same core to render to a terminal or a WASM buffer.
3. **TTY Intelligence**:
   * **Input Protection**: Prevents the program from hanging when run interactively without piped data. It detects `STDIN` as a TTY and prompts for usage.
   * **Output Sanitization**: Detects if `STDOUT` is redirected to a file or pipe. In such cases, it automatically disables ANSI escape sequences (colors and terminal control codes), producing clean text output (e.g., for `neonx --help > help.txt`).
4. **Performance Optimization**:
   * **Chunked Input Loader**: `load_input_data` reads stdin in 128 KiB blocks, preallocates the wide-character pool via `fstat` for regular files, and decodes ASCII/UTF-8 in a single pass while sanitizing ANSI `ESC` sequences.
   * **Length Caching**: String lengths are cached in the `Content` structure to avoid redundant `wcslen` calls during animation.
   * **LUT (Look-Up Tables)**: Fast trigonometric functions use precomputed 4096-entry Q16.16 tables populated via 7th-order integer Taylor series (zero FPU).
   * **Persistent Multithreaded Pool (`RenderPool`)**: Frames with `>= 16` lines are sliced across up to 8 worker threads (`pthreads` / Win32 threads) using per-slice dynamic buffers and atomic `writev` output.
   * **Color Cache**: `last_r/g/b` tracking skips redundant ANSI color escape sequences across consecutive identical pixels.

## Project Structure

```text
.
├── core/                 # Core engine implementations (.c files)
│   ├── cli.c             # CLI argument parsing, validation & defaults
│   ├── math_fixed.c      # 16.16 Fixed-point math, LUTs & unified input parsers
│   ├── msgs.c            # I18n / Localized messages (pt & en)
│   ├── render.c          # Chunked 128 KiB reader, RenderPool multithreading & output loops
│   ├── render_core.c     # Core pixel-level color & line rendering
│   ├── shader_effects.c  # Low-level shader math (Sunset, Matrix, Tunnel, etc.)
│   ├── shaders.c         # Shader preset management (31 presets)
│   └── terminal.c        # Terminal color detection, FPS timing & signal handling
├── headers/              # Interface definitions and API headers (.h files)
│   ├── cli.h             # CLI option initialization & argument parser API
│   ├── math_fixed.h
│   ├── msgs.h
│   ├── neonx.h           # Unified Public API Header
│   ├── render.h
│   ├── render_core.h
│   ├── render_driver.h   # Abstract Driver Interface
│   ├── shader_effects.h
│   ├── shaders.h
│   ├── style.h           # UI styling and ANSI logo macros
│   └── terminal.h
├── main.c                # CLI Entry point & lifecycle orchestration
└── main_wasm.c           # Emscripten-compatible bridge interface for WASM
```

## Data Flow
1. **Input**: `load_input_data` reads stdin in 128 KiB blocks, decodes ASCII/UTF-8 in a single pass with `ESC` sanitization, and populates `Content` (`lines` + `line_lens` cache).
2. **Logic**: `run_buffered_mode` updates the animation `phase` each frame and dispatches line slices across `RenderPool` workers (when line count >= 16) or runs single-threaded for small inputs.
3. **Core**: `neonx_render_line` iterates each pixel and delegates color selection via `RenderDriver`.
4. **Shaders**: For each character (pixel), `neonx_get_color` delegates to `shader_effects.c` and computes RGB values clamped to `[0, 255]`.
5. **Output**: The `RenderDriver` emits compact ANSI sequences (with `last_r/g/b` deduplication) into per-slice buffers and flushes the full frame atomically via `writev`.

## Portability
* **WASM**: `main_wasm.c` provides an Emscripten-compatible interface, exposing the core functions to JavaScript.
* **Windows/Linux**: Platform-specific terminal handling (signals, VT sequences) is abstracted or handled via `#ifdef`.