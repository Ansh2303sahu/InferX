#!/usr/bin/env bash
set -euo pipefail
cmake --preset asan
cmake --build --preset asan --parallel "${BUILD_JOBS:-2}"
ctest --preset asan

if command -v trivy >/dev/null 2>&1; then
  trivy fs --scanners vuln,secret,misconfig --severity HIGH,CRITICAL .
else
  echo "trivy not installed; repository scan skipped" >&2
fi
