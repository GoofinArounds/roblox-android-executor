#!/usr/bin/env bash
# Convenience wrapper: configure + build the Phase 0 scaffold.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT}/build"

CONFIGURE_ARGS=()
BUILD_ARGS=()
ONLY_CONFIGURE=0
ONLY_BUILD=0

while [ "$#" -gt 0 ]; do
  case "$1" in
    --configure-only)
      ONLY_CONFIGURE=1
      ;;
    --build-only)
      ONLY_BUILD=1
      ;;
    *)
      if [ "$ONLY_BUILD" -eq 1 ]; then
        BUILD_ARGS+=("$1")
      else
        CONFIGURE_ARGS+=("$1")
      fi
      ;;
  esac
  shift
done

if [ "$ONLY_CONFIGURE" -eq 1 ]; then
  cmake -S "$ROOT" -B "$BUILD_DIR" "${CONFIGURE_ARGS[@]}"
elif [ "$ONLY_BUILD" -eq 1 ]; then
  cmake --build "$BUILD_DIR" "${BUILD_ARGS[@]}"
else
  cmake -S "$ROOT" -B "$BUILD_DIR" "${CONFIGURE_ARGS[@]}"
  cmake --build "$BUILD_DIR" "${BUILD_ARGS[@]}"
fi
