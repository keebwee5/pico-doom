#!/usr/bin/env bash
set -u
printf 'Pico DOOM / host diagnosis (read-only)\n'
printf 'OS: '; uname -srm || true
for cmd in git cmake ninja arm-none-eabi-gcc gcc python3 picotool; do
  if command -v "$cmd" >/dev/null 2>&1; then
    printf '[OK] %s -> %s\n' "$cmd" "$(command -v "$cmd")"
  else
    printf '[MISSING] %s\n' "$cmd"
  fi
done
if [[ -n "${PICO_SDK_PATH:-}" ]]; then
  printf 'PICO_SDK_PATH=%s\n' "$PICO_SDK_PATH"
  [[ -d "$PICO_SDK_PATH" ]] && echo '[OK] Pico SDK directory exists' || echo '[WARN] SDK path does not exist'
else
  echo '[WARN] PICO_SDK_PATH not set'
fi
if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  git status -sb
  echo 'Submodules:'
  git submodule status 2>/dev/null || true
fi
printf 'No packages installed, no files changed.\n'
