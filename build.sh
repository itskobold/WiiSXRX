#!/usr/bin/env bash
set -euo pipefail

IMAGE_NAME="${WIISXRX_IMAGE:-wiisxrx-toolchain:latest}"
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

usage() {
    cat <<'EOF'
Usage: ./build.sh [command | make-args...]

Commands:
  Wii              Build WiiSXRX for Wii (default) -> Gamecube/WiiSXRX.dol
  GC               Build CubeSXRX for GameCube     -> Gamecube/CubeSXRX.dol
  clean            Clean Wii and GameCube build outputs
  shell            Open an interactive shell inside the toolchain container
  --rebuild-image  Rebuild the Docker toolchain image before running
  -h, --help       Show this help message

Examples:
  ./build.sh                  # Build Wii (Soft GPU)
  ./build.sh Wii              # Build Wii (Soft GPU)
  ./build.sh GC               # Build GameCube (Soft GPU)
  ./build.sh clean            # Clean build artifacts
  ./build.sh shell            # Interactive devkitPPC shell in /src
  ./build.sh --rebuild-image Wii
EOF
}

if ! command -v docker >/dev/null 2>&1; then
    echo "Error: docker is not installed or not in PATH." >&2
    exit 1
fi

if ! docker info >/dev/null 2>&1; then
    echo "Error: Docker daemon is not running. Start Docker Desktop and try again." >&2
    exit 1
fi

REBUILD_IMAGE=0
if [[ "${1:-}" == "--rebuild-image" ]]; then
    REBUILD_IMAGE=1
    shift
fi

case "${1:-}" in
    -h|--help)
        usage
        exit 0
        ;;
esac

if [[ "$REBUILD_IMAGE" -eq 1 ]] || ! docker image inspect "$IMAGE_NAME" >/dev/null 2>&1; then
    echo "Building toolchain Docker image (${IMAGE_NAME})..."
    docker build -t "$IMAGE_NAME" "$REPO_ROOT"
fi

if [[ "${1:-}" == "shell" ]]; then
    exec docker run --rm -it \
        -v "${REPO_ROOT}:/src" \
        -w /src \
        "$IMAGE_NAME" \
        /bin/bash
fi

if [[ $# -eq 0 ]]; then
    MAKE_ARGS=(Wii)
else
    MAKE_ARGS=("$@")
fi

exec docker run --rm \
    -v "${REPO_ROOT}:/src" \
    -w /src \
    "$IMAGE_NAME" \
    make "${MAKE_ARGS[@]}"
