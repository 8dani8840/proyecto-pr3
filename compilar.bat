@echo off
setlocal

REM ============================================================
REM Script portable de compilacion de Cold Case para Windows
REM Compila coldcase_gdext hacia godot_project\bin\libcoldcase.dll
REM usando rutas relativas y dependencias locales en third_party\.
REM ============================================================

set "ROOT_DIR=%~dp0"
set "BUILD_DIR=%ROOT_DIR%build"
set "EXPECTED_LIB=%ROOT_DIR%godot_project\bin\libcoldcase.dll"

if not exist "%ROOT_DIR%third_party\DeSiGNAR\CMakeLists.txt" (
    echo [Cold Case] Error: falta el submodulo third_party\DeSiGNAR.
    echo Ejecuta primero: git submodule update --init --recursive
    exit /b 1
)
if not exist "%ROOT_DIR%third_party\godot-cpp\CMakeLists.txt" (
    echo [Cold Case] Error: falta el submodulo third_party\godot-cpp.
    echo Ejecuta primero: git submodule update --init --recursive
    exit /b 1
)

cmake -S "%ROOT_DIR%." -B "%BUILD_DIR%" -DCMAKE_BUILD_TYPE=Release -DBUILD_GODOT=ON -DBUILD_TESTS=ON
if errorlevel 1 (
    echo [Cold Case] Error durante la configuracion de CMake.
    exit /b 1
)

cmake --build "%BUILD_DIR%" --config Release --target coldcase_gdext --parallel 4
if errorlevel 1 (
    echo [Cold Case] Error durante la compilacion de coldcase_gdext.
    exit /b 1
)

if not exist "%EXPECTED_LIB%" (
    echo [Cold Case] Error: la compilacion termino pero no se encontro "%EXPECTED_LIB%".
    exit /b 1
)

echo [Cold Case] Compilacion completada en godot_project\bin\libcoldcase.dll
echo [Cold Case] Ya puedes ejecutar Jugar.bat para iniciar el juego.
endlocal
