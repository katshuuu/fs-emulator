#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="build"
RUN_TESTS=1
RUN_GUI=1
RUN_CLI=1

while [[ $# -gt 0 ]]; do
  case "$1" in
    --build-dir)
      BUILD_DIR="${2:-build}"
      shift 2
      ;;
    --skip-tests)
      RUN_TESTS=0
      shift
      ;;
    --no-gui)
      RUN_GUI=0
      shift
      ;;
    --no-cli)
      RUN_CLI=0
      shift
      ;;
    -h|--help)
      echo "Usage: ./run_fsemu.sh [options]"
      echo ""
      echo "Options:"
      echo "  --build-dir <dir>  Build directory (default: build)"
      echo "  --skip-tests       Skip test binaries"
      echo "  --no-gui           Do not launch GUI app"
      echo "  --no-cli           Do not launch CLI app"
      echo "  -h, --help         Show this help"
      exit 0
      ;;
    *)
      echo "Unknown option: $1"
      echo "Run ./run_fsemu.sh --help"
      exit 1
      ;;
  esac
done

echo "==> Configuring CMake..."
cmake -S . -B "$BUILD_DIR" -DBUILD_TESTING=ON

echo "==> Building targets..."
cmake --build "$BUILD_DIR"

if [[ "$RUN_TESTS" -eq 1 ]]; then
  echo "==> Running tests..."
  "$BUILD_DIR/test_allocators"
  "$BUILD_DIR/test_superblock"
  "$BUILD_DIR/test_root_directory"
  "$BUILD_DIR/test_virtual_system"
fi

if [[ "$RUN_GUI" -eq 1 ]]; then
  if [[ -d "$BUILD_DIR/fsemu_gui.app" ]]; then
    echo "==> Launching GUI..."
    open "$BUILD_DIR/fsemu_gui.app"
  else
    echo "GUI app bundle not found: $BUILD_DIR/fsemu_gui.app"
    exit 1
  fi
fi

if [[ "$RUN_CLI" -eq 1 ]]; then
  echo "==> Launching CLI..."
  echo "Type 'help' for commands, 'exit' to quit."
  "$BUILD_DIR/fsemu"
fi

echo "==> Done."
