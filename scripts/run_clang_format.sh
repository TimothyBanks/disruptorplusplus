#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if ! command -v clang-format >/dev/null 2>&1; then
  echo "clang-format was not found in PATH" >&2
  exit 1
fi

mapfile -t FILES < <(
  find "$ROOT_DIR/include" "$ROOT_DIR/src" \
    -type f \
    \( -name '*.hpp' -o -name '*.cpp' \) \
    | sort
)

if [[ ${#FILES[@]} -eq 0 ]]; then
  echo "No C++ source files found under include/ or src/"
  exit 0
fi

clang-format --style=Chromium -i "${FILES[@]}"

echo "Formatted ${#FILES[@]} files with clang-format --style=Chromium"
