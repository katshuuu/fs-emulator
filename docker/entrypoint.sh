#!/usr/bin/env bash
set -euo pipefail

print_usage() {
  cat <<'EOF'
FS-Emulator container entrypoint

Usage:
  docker run --rm fs-emulator:latest --test
  docker run --rm -it fs-emulator:latest
  docker run --rm fs-emulator:latest "create demo.fs 4" "mkdir docs" "ls"
  docker run --rm -e DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix fs-emulator:latest --gui

Options:
  --test, --ctest   Run Catch2 unit tests (fs_unit_tests)
  --gui             Run FLTK GUI (requires X11, e.g. DISPLAY on Linux/macOS host)
  --help, -h        Show this help
EOF
}

case "${1:-}" in
  --help|-h)
    print_usage
    exit 0
    ;;
  --test|--ctest)
    shift
    exec /usr/local/bin/fs_unit_tests "$@"
    ;;
  --gui)
    shift
    if [[ ! -x /usr/local/bin/fsemu_gui ]]; then
      echo "GUI binary is not available in this image." >&2
      exit 1
    fi
    if [[ -z "${DISPLAY:-}" ]]; then
      echo "DISPLAY is not set. For GUI, pass -e DISPLAY and mount X11 socket." >&2
      echo "Example: docker run --rm -e DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix fs-emulator:latest --gui" >&2
      exit 1
    fi
    exec /usr/local/bin/fsemu_gui "$@"
    ;;
esac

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
