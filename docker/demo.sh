#!/usr/bin/env bash
# Demonstration script for the Docker assignment (run on a host with Docker).
set -euo pipefail

IMAGE="${IMAGE:-fs-emulator:latest}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

echo "==> Building image: ${IMAGE}"
docker build -t "${IMAGE}" "${ROOT}"

echo ""
echo "==> Running Catch2 tests inside container"
docker run --rm "${IMAGE}" --test

echo ""
echo "==> Running CLI scenario (non-interactive)"
docker run --rm "${IMAGE}" \
  "create demo.fs 4" \
  "mkdir docs" \
  "touch docs/readme.txt" \
  "ls" \
  "pwd" \
  "info"

echo ""
echo "==> Interactive CLI (optional)"
echo "    docker run --rm -it ${IMAGE}"
echo ""
echo "==> GUI with X11 (optional, Linux host)"
echo "    xhost +local:docker"
echo "    docker run --rm -e DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix ${IMAGE} --gui"
echo ""
echo "All demonstration steps completed successfully."
