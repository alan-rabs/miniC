@echo off
setlocal enabledelayedexpansion

:: ============================================================
::  install.bat  —  Instalador del Compilador MiniC (Windows)
::  Requiere: Windows 10/11 con WSL 2 y una distro Ubuntu
:: ============================================================

title Compilador MiniC — Instalacion Windows

:: ── Color ANSI (Windows 10 build 1511+) ─────────────────────
::    Obtiene el caracter ESC (ASCII 27) via PowerShell
for /f %%A in ('powershell -NoProfile -Command "$([char]27)"') do set "ESC=%%A"

set "GRN=%ESC%[92m"
set "RED=%ESC%[91m"
set "YEL=%ESC%[93m"
set "CYN=%ESC%[96m"
set "BLD=%ESC%[1m"
set "RST=%ESC%[0m"

:: ── Banner ───────────────────────────────────────────────────
echo.
echo %BLD%╔══════════════════════════════════════════════════════╗%RST%
echo %BLD%║     Compilador MiniC — Instalacion automatica       ║%RST%
echo %BLD%║     Facultad de Ingenieria, UNAM ^| 2026-2           ║%RST%
echo %BLD%╚══════════════════════════════════════════════════════╝%RST%
echo.

:: ============================================================
::  PASO 1 — Detectar la ruta del proyecto
:: ============================================================
echo %CYN%[PASO 1/6]%RST% Detectando ruta del proyecto...

::  %~dp0  =>  directorio donde vive este .bat  (ej. C:\Users\ADMIN\...\)
set "WIN_DIR=%~dp0"
::  Quitar barra final si existe
if "!WIN_DIR:~-1!"=="\" set "WIN_DIR=!WIN_DIR:~0,-1!"

::  Extraer letra de unidad y el resto de la ruta
set "DRIVE=!WIN_DIR:~0,1!"
set "REST=!WIN_DIR:~3!"

::  Convertir letra a minuscula
for /f %%L in ('powershell -NoProfile -Command "([string]'!DRIVE!').ToLower()"') do set "DRV_L=%%L"

::  Reemplazar barras invertidas por barras normales
set "REST_FWD=!REST:\=/!"

::  Ruta equivalente en WSL
set "WSL_DIR=/mnt/!DRV_L!/!REST_FWD!"

echo    Ruta Windows : !WIN_DIR!
echo    Ruta WSL     : !WSL_DIR!
echo.

:: ============================================================
::  PASO 2 — Verificar que WSL esta disponible
:: ============================================================
echo %CYN%[PASO 2/6]%RST% Comprobando WSL...

wsl echo "wsl_ok" >nul 2>&1
if !ERRORLEVEL! neq 0 (
    echo.
    echo %RED%[ERROR]%RST% WSL no esta disponible o no hay ninguna distribucion instalada.
    echo.
    echo %YEL%──────────────────────────────────────────────────────────%RST%
    echo  Para instalar WSL en Windows 10 / 11:
    echo.
    echo    1. Abre %BLD%PowerShell como Administrador%RST% y ejecuta:
    echo.
    echo          %BLD%wsl --install%RST%
    echo.
    echo    2. Reinicia el equipo cuando se solicite.
    echo    3. Al arrancar, Ubuntu se configurara automaticamente.
    echo    4. Crea tu usuario y contrasena de Linux.
    echo    5. Vuelve a ejecutar este script: %BLD%install.bat%RST%
    echo.
    echo  Si ya tienes WSL pero sin distribucion:
    echo.
    echo          %BLD%wsl --install -d Ubuntu%RST%
    echo.
    echo %YEL%──────────────────────────────────────────────────────────%RST%
    echo.
    pause
    exit /b 1
)

echo %GRN%[OK]%RST%       WSL disponible.
echo.

:: ============================================================
::  PASO 3 — Instalar dependencias dentro de WSL
:: ============================================================
echo %CYN%[PASO 3/6]%RST% Instalando dependencias en WSL ^(flex, bison, gcc, make^)...
echo    ^(puede tardar unos minutos la primera vez^)
echo.

wsl bash -c "sudo apt-get update -qq 2>/dev/null; sudo apt-get install -y flex bison gcc make 2>&1 | grep -E '^(Get|Unpacking|Setting up|flex|bison|gcc|make)' | head -30"

echo.

::  Verificar que las cuatro herramientas quedaron instaladas
set "MISSING_TOOLS="
for %%T in (flex bison gcc make) do (
    wsl bash -c "command -v %%T" >nul 2>&1
    if !ERRORLEVEL! equ 0 (
        echo %GRN%[OK]%RST%       %%T instalado.
    ) else (
        echo %RED%[FALTA]%RST%    %%T  NO encontrado.
        set "MISSING_TOOLS=!MISSING_TOOLS! %%T"
    )
)

if not "!MISSING_TOOLS!"=="" (
    echo.
    echo %RED%[ERROR]%RST% No se pudieron instalar:!MISSING_TOOLS!
    echo          Ejecuta manualmente en WSL:
    echo          sudo apt-get install -y flex bison gcc make
    pause
    exit /b 1
)
echo.

:: ============================================================
::  PASO 4 — Compilar el proyecto
:: ============================================================
echo %CYN%[PASO 4/6]%RST% Compilando el proyecto con make...
echo.

wsl bash -c "cd '!WSL_DIR!' && make clean 2>&1 && make 2>&1"
if !ERRORLEVEL! neq 0 (
    echo.
    echo %RED%[ERROR]%RST% La compilacion fallo. Revisa los mensajes de arriba.
    pause
    exit /b 1
)

echo.
echo %GRN%[OK]%RST%       Compilacion exitosa.
echo.

:: ============================================================
::  PASO 5 — Verificar el ejecutable
:: ============================================================
echo %CYN%[PASO 5/6]%RST% Verificando el ejecutable minic...

wsl bash -c "test -x '!WSL_DIR!/minic'" >nul 2>&1
if !ERRORLEVEL! neq 0 (
    echo %RED%[ERROR]%RST% El ejecutable 'minic' no fue creado.
    pause
    exit /b 1
)

echo %GRN%[OK]%RST%       Ejecutable 'minic' listo en:
echo          !WIN_DIR!\minic
echo.

:: ============================================================
::  PASO 6 — Ejecutar la suite de pruebas
:: ============================================================
echo %CYN%[PASO 6/6]%RST% Ejecutando suite de pruebas ^(demo.sh^)...
echo.

wsl bash -c "cd '!WSL_DIR!' && bash demo.sh 2>/dev/null"

:: ============================================================
::  Banner final
:: ============================================================
echo.
echo %GRN%%BLD%╔══════════════════════════════════════════════════════════╗%RST%
echo %GRN%%BLD%║   Compilador MiniC — Instalacion completada  ✓          ║%RST%
echo %GRN%%BLD%╚══════════════════════════════════════════════════════════╝%RST%
echo.
echo  Para usar el compilador abre WSL y ejecuta:
echo.
echo    %BLD%cd !WSL_DIR!%RST%
echo    %BLD%./minic tests/test_aritmetica.mc%RST%       ^(ver AST + IR^)
echo    %BLD%./minic -run tests/test_final.mc%RST%       ^(ejecutar^)
echo    %BLD%bash demo.sh%RST%                           ^(6 tests^)
echo.
pause
exit /b 0
