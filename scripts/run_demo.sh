#!/usr/bin/env bash
set -euo pipefail
export INFERX_TENANT_ID="${INFERX_TENANT_ID:-demo-tenant}"
export INFERX_API_KEY="${INFERX_API_KEY:-0123456789abcdef0123456789abcdef}"
port="${INFERX_PORT:-8080}"
exec ./build/debug/inferx-server models/demo.ifx "$port"
