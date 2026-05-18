#!/usr/bin/env bash
set -euo pipefail

if [[ "${1:-}" == "--test" ]]; then
  shift
  exec /usr/local/bin/fs_unit_tests "$@"
fi

if [[ "$#" -gt 0 ]]; then
  {
    for cmd in "$@"; do
      printf '%s\n' "$cmd"
    done
    printf 'exit\n'
  } | /usr/local/bin/fsemu
  exit 0
fi

exec /usr/local/bin/fsemu
