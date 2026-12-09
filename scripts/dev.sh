#!/usr/bin/env bash
# Run a command (default: interactive shell) inside the Linux dev container.
#   scripts/dev.sh                                   # shell
#   scripts/dev.sh cmake --preset debug
#   scripts/dev.sh bash -c 'cmake --preset debug && cmake --build --preset debug && ctest --preset debug'
set -euo pipefail

IMAGE=fh-dev:latest
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

if [[ "${REBUILD:-0}" == 1 ]] || ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
    docker build -t "$IMAGE" "$ROOT/docker"
fi

TTY_FLAGS=()
[[ -t 0 && -t 1 ]] && TTY_FLAGS=(-it)

# Pass API keys etc. from .env (gitignored) into the container, if present.
ENV_FLAGS=()
[[ -f "$ROOT/.env" ]] && ENV_FLAGS=(--env-file "$ROOT/.env")

# The container's build/ is a named volume so it never collides with the
# macOS build/ directory (different compilers, different CMake caches).
exec docker run --rm "${TTY_FLAGS[@]}" "${ENV_FLAGS[@]}" \
    -v "$ROOT":/work \
    -v fh-build:/work/build \
    -w /work \
    --cap-add=SYS_PTRACE --security-opt seccomp=unconfined \
    "$IMAGE" "${@:-bash}"
