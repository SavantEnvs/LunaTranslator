#!/usr/bin/env bash
# mayhem/build.sh — builds upstream's NativeUtils (src/NativeImpl/NativeUtils via mayhem/native/CMakeLists.txt)
# twice: sanitized + SanCov with the fuzz harnesses (mayhem/build-fuzz), and with normal flags for the
# selftest (mayhem/build-test). Offline: every FetchContent dependency is read from /opt/toolchains/deps.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export CC CXX
cd "$SRC"

D=/opt/toolchains/deps
DEPS=(
  -DFETCHCONTENT_FULLY_DISCONNECTED=ON
  -DFETCHCONTENT_SOURCE_DIR_MD4C=$D/md4c-0.5.3/src
  -DFETCHCONTENT_SOURCE_DIR_TINY-AES=$D/tiny-aes-c-2385675/src
  -DFETCHCONTENT_SOURCE_DIR_RAPIDFUZZ=$D/rapidfuzz-cpp-4568f5f/src
  -DFETCHCONTENT_SOURCE_DIR_MECAB=$D/mecab-f228e1c/src
)

# SanCov for the library code too (not only the harness); skipped with the no-sanitizer off-switch,
# where the sanitizer runtime that provides the coverage callbacks to -standalone is absent.
COV=""
[ -z "$SANITIZER_FLAGS" ] || COV="-fsanitize=fuzzer-no-link"

# 1) fuzz build: project + deps it compiles + harnesses, instrumented, DWARF 3
cmake -S mayhem/native -B mayhem/build-fuzz -DCMAKE_BUILD_TYPE=Debug "${DEPS[@]}" -DLUNA_FUZZ=ON \
  -DCMAKE_C_FLAGS="$SANITIZER_FLAGS $COV $DEBUG_FLAGS" \
  -DCMAKE_CXX_FLAGS="$SANITIZER_FLAGS $COV $DEBUG_FLAGS" \
  -DCMAKE_C_FLAGS_DEBUG="-O1" -DCMAKE_CXX_FLAGS_DEBUG="-O1" \
  -DLUNA_ENGINE="$LIB_FUZZING_ENGINE" -DLUNA_STANDALONE_MAIN="$STANDALONE_FUZZ_MAIN" \
  -DLUNA_LSAN_OFF="$SRC/mayhem/lsan_off.cc"   # LSan off at build time in every fuzz + -standalone binary
cmake --build mayhem/build-fuzz -j"$MAYHEM_JOBS"

# 2) selftest build with the project's normal flags (the functional oracle run by test.sh)
cmake -S mayhem/native -B mayhem/build-test -DCMAKE_BUILD_TYPE=Release "${DEPS[@]}" -DLUNA_FUZZ=OFF \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build mayhem/build-test -j"$MAYHEM_JOBS" --target luna_selftest

ls -l mayhem/build-fuzz/{glens_parse_response,markdown2html,mecab_parse,rpc_dispatch}{,-standalone} mayhem/build-test/luna_selftest
