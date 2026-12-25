#!/bin/sh
set -eu
export CARGO_PROFILE_RELEASE_DEBUG=0
export CARGO_HOME="$work/cargo-home" CARGO_TARGET_DIR="$work/target"
export CARGO_NET_OFFLINE=true CARGO_INCREMENTAL=0 CARGO_PROFILE_RELEASE_LTO=false
export CARGO_PROFILE_RELEASE_CODEGEN_UNITS=16 CARGO_PROFILE_RELEASE_OPT_LEVEL=2
export CC=clang19 CXX=clang++19 OPENSSL_NO_VENDOR=1
export CLANG_BASE_PATH="$LOCALBASE/llvm19" LIBCLANG_PATH="$LOCALBASE/llvm19/lib"
export PATH="$work/.bin:$CLANG_BASE_PATH/bin:$PATH"
export LIBRARY_PATH="$CLANG_BASE_PATH/libcxx/lib:$LOCALBASE/lib"
export LD_LIBRARY_PATH="$CLANG_BASE_PATH/libcxx/lib:${LD_LIBRARY_PATH:-}"
export V8_FROM_SOURCE=1 RUSTY_V8_FORCE_RELEASE=1 CXXSTDLIB=c++
export GN="$work/gn-local" NINJA="$LOCALBASE/bin/ninja"
export GN_ARGS='is_debug=false use_custom_libcxx=true symbol_level=0 treat_warnings_as_errors=false'
export CPLUS_INCLUDE_PATH="$V8_SOURCE/third_party/libunwind/src/include:$CLANG_BASE_PATH/lib/clang/19/include"
target=x86_64-unknown-dragonfly
out="$CARGO_TARGET_DIR/$target/release"
mkdir -p "$out/build" "$V8_SOURCE/out"
test -L "$out/build/gn_out" || ln -s ../gn_out "$out/build/gn_out"
test -L "$out/gn_out" || ln -s "$V8_SOURCE/out" "$out/gn_out"
"$CARGO" build --offline --locked --release --target "$target" \
    -p codex-cli --bin codex -p codex-code-mode-host --bin codex-code-mode-host \
    -p codex-responses-api-proxy --bin codex-responses-api-proxy
