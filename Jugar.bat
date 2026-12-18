@echo off
setlocal EnableExtensions EnableDelayedExpansion

REM ============================================================
REM Lanzador portable de Cold Case para Windows
REM Orden de busqueda automatica de Godot 4:
REM   1. Variable de entorno GODOT_BIN
REM   2. Comandos en PATH (godot4, godot, Godot_v4.7*.exe)
REM   3. Carpetas del proyecto (., bin, tools, godot)
REM   4. Rutas habituales de Windows (Descargas, Escritorio,
REM      Documentos, Program Files, C:\Godot)
REM ============================================================

set "ROOT_DIR=%~dp0"
set "PROJECT_DIR=%ROOT_DIR%godot_project"
set "GODOT_EXE="

REM 1. Revisar variable de entorno GODOT_BIN
if defined GODOT_BIN (
    if exist "%GODOT_BIN%" (
        if not exist "%GODOT_BIN%\*" set "GODOT_EXE=%GODOT_BIN%"
    )
)

REM 2. Buscar comandos comunes en PATH
if not defined GODOT_EXE (
    for %%C in (godot4 godot godot.exe) do (
        if not defined GODOT_EXE (
            for /f "delims=" %%I in ('where %%C 2^>nul') do (
                if not defined GODOT_EXE (
                    if exist "%%I" set "GODOT_EXE=%%I"
                )
            )
        )
    )
)
if not defined GODOT_EXE (
    for /f "delims=" %%I in ('where Godot_v4.7*.exe 2^>nul') do (
        if not defined GODOT_EXE (
            if exist "%%I" set "GODOT_EXE=%%I"
        )
    )
)

REM 3. Buscar en carpetas locales del proyecto
if not defined GODOT_EXE call :buscar_en_carpeta "%ROOT_DIR%"
if not defined GODOT_EXE call :buscar_en_carpeta "%ROOT_DIR%bin"
if not defined GODOT_EXE call :buscar_en_carpeta "%ROOT_DIR%tools"
if not defined GODOT_EXE call :buscar_en_carpeta "%ROOT_DIR%godot"

REM 4. Buscar en carpetas habituales del usuario y del sistema
if not defined GODOT_EXE call :buscar_en_carpeta "%USERPROFILE%\Downloads"
if not defined GODOT_EXE call :buscar_en_carpeta "%USERPROFILE%\Descargas"
if not defined GODOT_EXE call :buscar_en_carpeta "%USERPROFILE%\Desktop"
if not defined GODOT_EXE call :buscar_en_carpeta "%USERPROFILE%\Escritorio"
if not defined GODOT_EXE call :buscar_en_carpeta "%USERPROFILE%\Documents"
if not defined GODOT_EXE call :buscar_en_carpeta "%USERPROFILE%\Documentos"
if not defined GODOT_EXE call :buscar_en_carpeta "%ProgramFiles%"
if not defined GODOT_EXE call :buscar_en_carpeta "C:\Godot"

REM Si no se encontro ningun binario valido, mostrar instrucciones claras
if not defined GODOT_EXE (
    echo [Cold Case] No se encontro un ejecutable de Godot 4 en este equipo Windows.
    echo.
    echo Puedes resolverlo de cualquiera de estas formas:
    echo   1. Copia el ejecutable de Godot 4.7 dentro de la carpeta "tools\" o "godot\" del proyecto.
    echo   2. Agrega Godot al PATH de Windows.
    echo   3. Define la variable de entorno GODOT_BIN antes de ejecutar Jugar.bat:
    echo      - En CMD        : set GODOT_BIN=C:\ruta\a\Godot_v4.7-stable_win64.exe
    echo      - En PowerShell : $env:GODOT_BIN="C:\ruta\a\Godot_v4.7-stable_win64.exe"
    echo.
    exit /b 1
)

if not exist "%PROJECT_DIR%\bin\libcoldcase.dll" (
    echo [Cold Case] Falta la libreria nativa GDExtension: "%PROJECT_DIR%\bin\libcoldcase.dll"
    echo Compila primero ejecutando: compilar.bat
    exit /b 1
)

set "NECESITA_IMPORT=0"
if not exist "%PROJECT_DIR%\.godot\extension_list.cfg" set "NECESITA_IMPORT=1"
if not exist "%PROJECT_DIR%\.godot\imported" set "NECESITA_IMPORT=1"
if "%NECESITA_IMPORT%"=="1" (
    echo [Cold Case] Detectado clon limpio: importando recursos y registrando GDExtension...
    "%GODOT_EXE%" --headless --import --path "%PROJECT_DIR%"
)

echo [Cold Case] Iniciando Godot desde: "%GODOT_EXE%"
start "" "%GODOT_EXE%" --path "%PROJECT_DIR%"
exit /b 0

REM ============================================================
REM Subrutina: busca Godot*4*.exe, Godot*.exe o godot.exe en una
REM carpeta y en sus subcarpetas Godot* (1 nivel), evitando *_console.exe
REM ============================================================
:buscar_en_carpeta
set "BASE_DIR=%~1"
if not exist "%BASE_DIR%" goto :eof

REM Buscar directamente en la carpeta (priorizando version 4)
for %%F in ("%BASE_DIR%\Godot*4*.exe" "%BASE_DIR%\Godot*.exe" "%BASE_DIR%\godot4.exe" "%BASE_DIR%\godot.exe") do (
    if not defined GODOT_EXE (
        if exist "%%~fF" (
            if not exist "%%~fF\*" (
                echo %%~nxF | findstr /i "_console.exe" >nul
                if errorlevel 1 set "GODOT_EXE=%%~fF"
            )
        )
    )
)

REM Buscar dentro de subcarpetas con nombre Godot* (por ejemplo zip descomprimido en Descargas)
if not defined GODOT_EXE (
    for /d %%D in ("%BASE_DIR%\Godot*") do (
        if not defined GODOT_EXE (
            for %%F in ("%%~fD\Godot*4*.exe" "%%~fD\Godot*.exe" "%%~fD\godot4.exe" "%%~fD\godot.exe") do (
                if not defined GODOT_EXE (
                    if exist "%%~fF" (
                        if not exist "%%~fF\*" (
                            echo %%~nxF | findstr /i "_console.exe" >nul
                            if errorlevel 1 set "GODOT_EXE=%%~fF"
                        )
                    )
                )
            )
        )
    )
)
goto :eof
