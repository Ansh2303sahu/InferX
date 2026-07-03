#!/usr/bin/env bash
set -euo pipefail
cmake --preset release
cmake --build --preset release --parallel "${BUILD_JOBS:-2}"
for size in 64 128 256 512; do
  ./build/release/inferx-matmul-benchmark "$size"
done
