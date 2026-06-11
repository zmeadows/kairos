# Kairos

Kairos is a C++23 bitboard chess engine skeleton.

## Layout

```text
src/
  engine/   Static engine library
  cli/      Thin CLI executable
  bench/    Standalone benchmark harness
  tests/    Isolated doctest-based tests
```

## Requirements

- CMake 3.25 or newer
- Ninja
- A C++23-capable compiler

The project is intended to be used with a recent Clang on Linux, but the CMake setup is kept reasonably portable.

## Debug build

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Debug builds use strict warnings and warnings-as-errors.

## Release build

```sh
cmake --preset release
cmake --build --preset release
./build/release/src/cli/kairos_cli
./build/release/src/bench/kairos_bench
```

Release builds disable tests, define `NDEBUG`, use `-O3` for Clang/GCC-style compilers, enable native CPU tuning by default, and enable LTO when supported.

For Clang release builds, the default is explicit ThinLTO via `-flto=thin`. When `lld` is available, release links use `-fuse-ld=lld`.

## Performance-related CMake options

| Option | Default | Notes |
|---|---:|---|
| `KAIROS_ENABLE_LTO` | `ON` | Enables release LTO. |
| `KAIROS_ENABLE_THIN_LTO` | `ON` | Uses explicit Clang ThinLTO flags in release. Other compilers use CMake IPO when supported. |
| `KAIROS_ENABLE_NATIVE_ARCH` | `ON` | Adds `-march=native` in release for Clang/GCC-style compilers. |
| `KAIROS_USE_LLD` | `ON` | Adds `-fuse-ld=lld` in release when `lld` is found. |
| `KAIROS_DISABLE_EXCEPTIONS` | `OFF` | Adds `-fno-exceptions` or MSVC equivalent when enabled. |
| `KAIROS_DISABLE_RTTI` | `OFF` | Adds `-fno-rtti` or MSVC equivalent when enabled. |

Example:

```sh
cmake --preset release -DKAIROS_DISABLE_RTTI=ON -DKAIROS_DISABLE_EXCEPTIONS=ON
cmake --build --preset release
```

## Version metadata

The project version is single-sourced from the root `project(... VERSION ...)` declaration in `CMakeLists.txt`.

CMake generates `kairos_version.h` into the build directory with:

```cpp
KAIROS_VERSION_MAJOR
KAIROS_VERSION_MINOR
KAIROS_VERSION_PATCH
KAIROS_VERSION_STRING
```

The engine exposes those through `prelude.h`.

## Compiler helper macros

`src/engine/compiler.h` defines small portability macros for hot-path annotations:

```cpp
KAIROS_FORCE_INLINE
KAIROS_NOINLINE
```

Use them sparingly and only after benchmarking; excessive force-inlining can increase code size and hurt instruction-cache behavior.

## Sanitizer builds

```sh
cmake --preset debug-asan
cmake --build --preset debug-asan
ctest --preset debug-asan
```

```sh
cmake --preset debug-ubsan
cmake --build --preset debug-ubsan
ctest --preset debug-ubsan
```

## clang-tidy

clang-tidy integration is available but disabled by default:

```sh
cmake --preset debug -DKAIROS_ENABLE_CLANG_TIDY=ON
cmake --build --preset debug
```

## compile_commands.json

CMake creates or updates a root-level `compile_commands.json` symlink during the build when supported. A helper script is also provided:

```sh
./scripts/link-compile-commands.sh
```
