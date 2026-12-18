#!/usr/bin/env sh
# ============================================================
# Lanzador portable de Cold Case para macOS y GNU/Linux (incl. WSL)
# Orden de busqueda automatica de Godot 4:
#   1. Variable de entorno GODOT_BIN
#   2. Comandos en PATH (godot4, godot)
#   3. Carpetas locales del proyecto (., bin, tools, godot)
#   4. Rutas habituales segun el sistema operativo (macOS / Linux)
#
# Ademas verifica:
#   - Existencia de la libreria nativa (libcoldcase.so / libcoldcase.dylib)
#   - Importacion inicial de recursos y registro de cold_case.gdextension
#     en .godot/extension_list.cfg (evita nodos placeholder en clones limpios)
# ============================================================

set -eu

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
PROJECT_DIR="${SCRIPT_DIR}/godot_project"
OS_NAME="$(uname -s 2>/dev/null || echo Unknown)"
GODOT_EXE=""

if [ "$OS_NAME" = "Darwin" ]; then
    EXPECTED_LIB="${PROJECT_DIR}/bin/libcoldcase.dylib"
else
    EXPECTED_LIB="${PROJECT_DIR}/bin/libcoldcase.so"
fi

# Comprueba si una ruta apunta a un archivo ejecutable valido (excluye .exe/.dll)
es_binario_valido() {
    cand="$1"
    [ -f "$cand" ] && [ -x "$cand" ] || return 1
    case "$cand" in
        *.exe|*.EXE|*.dll|*.DLL) return 1 ;;
    esac
    return 0
}

# Busca ejecutables de Godot dentro de una carpeta y subcarpetas Godot* (1 nivel)
buscar_en_carpeta() {
    dir="$1"
    [ -d "$dir" ] || return 0

    for cand in \
        "$dir"/godot4 \
        "$dir"/godot \
        "$dir"/Godot*4* \
        "$dir"/Godot* \
        "$dir"/Godot*/Godot*4* \
        "$dir"/Godot*/Godot* \
        "$dir"/Godot*.app/Contents/MacOS/Godot
    do
        if [ -z "$GODOT_EXE" ] && es_binario_valido "$cand"; then
            GODOT_EXE="$cand"
            return 0
        fi
    done
}

# 0. Verificar que exista el archivo .gdextension y la libreria nativa compilada
if [ ! -f "${PROJECT_DIR}/cold_case.gdextension" ]; then
    echo "[Cold Case] Error: no se encontro ${PROJECT_DIR}/cold_case.gdextension."
    exit 1
fi

if [ ! -f "${EXPECTED_LIB}" ]; then
    echo "[Cold Case] Falta la libreria nativa GDExtension: ${EXPECTED_LIB}"
    echo ""
    echo "Compila primero la extension (solo hace falta una vez o tras cambiar C++):"
    echo "  ./compilar.sh"
    exit 1
fi

# 1. Revisar variable de entorno GODOT_BIN
if [ -n "${GODOT_BIN:-}" ] && es_binario_valido "${GODOT_BIN}"; then
    GODOT_EXE="${GODOT_BIN}"
fi

# 2. Buscar comandos comunes en PATH
if [ -z "$GODOT_EXE" ]; then
    for cmd in godot4 godot; do
        if command -v "$cmd" >/dev/null 2>&1; then
            cand="$(command -v "$cmd")"
            if es_binario_valido "$cand"; then
                GODOT_EXE="$cand"
                break
            fi
        fi
    done
fi

# 3. Buscar en carpetas locales del proyecto
if [ -z "$GODOT_EXE" ]; then
    for local_dir in "$SCRIPT_DIR" "$SCRIPT_DIR/bin" "$SCRIPT_DIR/tools" "$SCRIPT_DIR/godot"; do
        [ -z "$GODOT_EXE" ] && buscar_en_carpeta "$local_dir"
    done
fi

# 4. Buscar en rutas habituales segun el SO
if [ -z "$GODOT_EXE" ]; then
    if [ "$OS_NAME" = "Darwin" ]; then
        for app_bin in \
            /Applications/Godot*.app/Contents/MacOS/Godot \
            "$HOME"/Applications/Godot*.app/Contents/MacOS/Godot \
            "$HOME"/Downloads/Godot*.app/Contents/MacOS/Godot \
            "$HOME"/Descargas/Godot*.app/Contents/MacOS/Godot
        do
            if [ -z "$GODOT_EXE" ] && es_binario_valido "$app_bin"; then
                GODOT_EXE="$app_bin"
                break
            fi
        done
    else
        for sys_dir in \
            /usr/local/bin \
            /usr/bin \
            "$HOME/.local/bin" \
            "$HOME/Downloads" \
            "$HOME/Descargas"
        do
            [ -z "$GODOT_EXE" ] && buscar_en_carpeta "$sys_dir"
        done
    fi
fi

# 5. Si no se encontro, mostrar instrucciones claras segun el SO
if [ -z "$GODOT_EXE" ]; then
    echo "[Cold Case] No se encontro un ejecutable de Godot 4 en este sistema (${OS_NAME})."
    echo ""
    echo "Puedes resolverlo de cualquiera de estas formas:"
    if [ "$OS_NAME" = "Darwin" ]; then
        echo "  1. Instala Godot 4.7 en /Applications/Godot.app o ~/Applications/Godot.app."
        echo "  2. O copia Godot dentro de la carpeta 'tools/' del proyecto."
        echo "  3. O ejecuta indicando GODOT_BIN:"
        echo "     GODOT_BIN=/Applications/Godot.app/Contents/MacOS/Godot ./jugar.sh"
    else
        echo "  1. Instala Godot 4.7 en /usr/local/bin, ~/.local/bin o en 'tools/' del proyecto."
        echo "  2. Asegurate de que el binario tenga permisos de ejecucion: chmod +x Godot_v4.7*"
        echo "  3. O ejecuta indicando GODOT_BIN:"
        echo "     GODOT_BIN=/ruta/a/Godot_v4.7.2-stable_linux.x86_64 ./jugar.sh"
    fi
    exit 1
fi

# 6. En clones limpios (sin .godot/extension_list.cfg o .godot/imported), ejecutar
#    importacion headless para registrar cold_case.gdextension y generar .ctex
EXT_LIST="${PROJECT_DIR}/.godot/extension_list.cfg"
IMPORTED_DIR="${PROJECT_DIR}/.godot/imported"
if [ ! -f "${EXT_LIST}" ] || [ ! -d "${IMPORTED_DIR}" ] || ! grep -q "cold_case.gdextension" "${EXT_LIST}" 2>/dev/null; then
    echo "[Cold Case] Detectado clon limpio o recursos sin importar."
    echo "[Cold Case] Ejecutando importacion inicial de recursos y GDExtension..."
    if ! "${GODOT_EXE}" --headless --import --path "${PROJECT_DIR}"; then
        echo "[Cold Case] Aviso: la importacion headless devolvio error."
        echo "Si ves nodos faltantes, abre el proyecto una vez en el editor de Godot:"
        echo "  ${GODOT_EXE} --editor --path ${PROJECT_DIR}"
    fi
fi

echo "[Cold Case] Iniciando Godot desde: ${GODOT_EXE}"
exec "${GODOT_EXE}" --path "${PROJECT_DIR}"
