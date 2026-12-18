@echo off
setlocal

REM ============================================================
REM Script portable de compilacion de Cold Case para Windows
REM Compila coldcase_gdext hacia godot_project\bin\libcoldcase.dll
REM usando rutas relativas y dependencias locales en third_party\.
REM ============================================================

set "ROOT_DIR=%~dp0"
set "BUILD_DIR=%ROOT_DIR%build"

cmake -S "%ROOT_DIR%." -B "%BUILD_DIR%" -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
    echo [Cold Case] Error durante la configuracion de CMake.
    exit /b 1
)

cmake --build "%BUILD_DIR%" --target coldcase_gdext --parallel 4
if errorlevel 1 (
    echo [Cold Case] Error durante la compilacion de coldcase_gdext.
    exit /b 1
)

echo [Cold Case] Compilacion completada en godot_project\bin\libcoldcase.dll
endlocal
