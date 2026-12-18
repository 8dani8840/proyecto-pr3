#!/usr/bin/env sh
# ============================================================
# Script portable de compilacion de Cold Case para macOS y GNU/Linux
# Compila coldcase_gdext hacia:
#   - godot_project/bin/libcoldcase.dylib (macOS)
#   - godot_project/bin/libcoldcase.so    (GNU/Linux)
# usando rutas relativas y dependencias locales en third_party/.
# ============================================================

set -eu

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

if command -v nproc >/dev/null 2>&1; then
    JOBS="$(nproc)"
elif command -v sysctl >/dev/null 2>&1; then
    JOBS="$(sysctl -n hw.ncpu)"
else
    JOBS="4"
fi

cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD_DIR}" --target coldcase_gdext --parallel "${JOBS}"

echo "[Cold Case] Compilacion completada en ${SCRIPT_DIR}/godot_project/bin/"
