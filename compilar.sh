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
OS_NAME="$(uname -s 2>/dev/null || echo Unknown)"

if [ "$OS_NAME" = "Darwin" ]; then
    EXPECTED_LIB="${SCRIPT_DIR}/godot_project/bin/libcoldcase.dylib"
else
    EXPECTED_LIB="${SCRIPT_DIR}/godot_project/bin/libcoldcase.so"
fi

# Verificar que los submodulos DeSiGNAR y godot-cpp esten descargados
if [ ! -f "${SCRIPT_DIR}/third_party/DeSiGNAR/CMakeLists.txt" ] || \
   [ ! -f "${SCRIPT_DIR}/third_party/godot-cpp/CMakeLists.txt" ]; then
    echo "[Cold Case] Error: faltan los submodulos en third_party/ (DeSiGNAR o godot-cpp)."
    echo "Ejecuta primero:"
    echo "  git submodule update --init --recursive"
    exit 1
fi

if command -v nproc >/dev/null 2>&1; then
    JOBS="$(nproc)"
elif command -v sysctl >/dev/null 2>&1; then
    JOBS="$(sysctl -n hw.ncpu)"
else
    JOBS="4"
fi

cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release -DBUILD_GODOT=ON -DBUILD_TESTS=ON
cmake --build "${BUILD_DIR}" --target coldcase_gdext --parallel "${JOBS}"

if [ ! -f "${EXPECTED_LIB}" ]; then
    echo "[Cold Case] Error: la compilacion termino pero no se encontro ${EXPECTED_LIB}."
    exit 1
fi

echo "[Cold Case] Compilacion completada correctamente:"
ls -lh "${EXPECTED_LIB}"
echo "[Cold Case] Ya puedes ejecutar ./jugar.sh para iniciar el juego."
