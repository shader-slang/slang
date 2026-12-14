#!/bin/bash
# Compiler wrapper for the wasm build. The build sets EM_COMPILER_WRAPPER to this
# script, and emcc then starts every clang command with it.
#
# emcc writes "-Xclang -iwithsysroot/<dir>" arguments for its own headers.
# sccache does not cache a command that has an unknown -Xclang argument, so every
# wasm compile would be a miss. Clang accepts the same option without -Xclang.
# This script removes the -Xclang prefix from these arguments and runs sccache.
# Any other -Xclang argument stays as it is.

args=()
pending_xclang=false
for arg in "$@"; do
  if [[ "$pending_xclang" == true ]]; then
    pending_xclang=false
    if [[ "$arg" == -iwithsysroot* ]]; then
      args+=("$arg")
    else
      args+=(-Xclang "$arg")
    fi
  elif [[ "$arg" == -Xclang ]]; then
    pending_xclang=true
  else
    args+=("$arg")
  fi
done
if [[ "$pending_xclang" == true ]]; then
  args+=(-Xclang)
fi

# setup-sccache exports sccache_path.
exec "${sccache_path:-sccache}" "${args[@]}"
