#!/usr/bin/env bash
# ============================================================
#  install.sh — Instalación automática del Compilador MiniC
#  Detecta el SO, instala dependencias, compila y verifica.
# ============================================================

set -euo pipefail

# ── Colores ──────────────────────────────────────────────────
if [ -t 1 ]; then
    GREEN='\033[0;32m'
    RED='\033[0;31m'
    YELLOW='\033[1;33m'
    CYAN='\033[0;36m'
    BOLD='\033[1m'
    RESET='\033[0m'
else
    GREEN=''; RED=''; YELLOW=''; CYAN=''; BOLD=''; RESET=''
fi

ok()   { printf "${GREEN}[OK]${RESET}    %s\n" "$*"; }
warn() { printf "${YELLOW}[WARN]${RESET}  %s\n" "$*"; }
err()  { printf "${RED}[ERROR]${RESET} %s\n" "$*" >&2; exit 1; }
step() { printf "\n${CYAN}${BOLD}==> %s${RESET}\n" "$*"; }

# ── Banner ────────────────────────────────────────────────────
printf "\n${BOLD}"
printf "╔══════════════════════════════════════════════════╗\n"
printf "║    Compilador MiniC — Instalación automática     ║\n"
printf "║    Facultad de Ingeniería, UNAM | 2026-2         ║\n"
printf "╚══════════════════════════════════════════════════╝\n"
printf "${RESET}\n"

# ── PASO 1: Detectar sistema operativo ───────────────────────
step "PASO 1: Detectando sistema operativo"

OS=""
DISTRO=""

if [[ "$(uname)" == "Darwin" ]]; then
    OS="macos"
    ok "macOS detectado ($(sw_vers -productVersion))"
elif [[ "$(uname)" == "Linux" ]]; then
    OS="linux"
    if [[ -f /etc/os-release ]]; then
        # shellcheck source=/dev/null
        source /etc/os-release
        DISTRO="${ID:-unknown}"
        ok "Linux detectado: ${NAME:-Linux} (${VERSION_ID:-?})"
    else
        DISTRO="unknown"
        warn "Distribución Linux desconocida"
    fi
else
    err "Sistema operativo no soportado: $(uname)"
fi

# ── PASO 2: Verificar e instalar dependencias ─────────────────
step "PASO 2: Verificando dependencias (flex, bison, gcc, make)"

MISSING=()
for tool in flex bison gcc make; do
    if command -v "$tool" &>/dev/null; then
        ok "$tool $(${tool} --version 2>&1 | head -1 | awk '{print $NF}')"
    else
        warn "$tool no encontrado"
        MISSING+=("$tool")
    fi
done

if [[ ${#MISSING[@]} -gt 0 ]]; then
    step "PASO 2b: Instalando herramientas faltantes: ${MISSING[*]}"

    if [[ "$OS" == "macos" ]]; then
        if ! command -v brew &>/dev/null; then
            err "Homebrew no está instalado. Visita https://brew.sh para instalarlo."
        fi
        brew install "${MISSING[@]}"

    elif [[ "$OS" == "linux" ]]; then
        case "$DISTRO" in
            ubuntu|debian|linuxmint|pop)
                sudo apt-get update -qq
                sudo apt-get install -y "${MISSING[@]}"
                ;;
            arch|manjaro|endeavouros)
                sudo pacman -Sy --noconfirm "${MISSING[@]}"
                ;;
            fedora)
                sudo dnf install -y "${MISSING[@]}"
                ;;
            centos|rhel|rocky|almalinux)
                sudo yum install -y "${MISSING[@]}"
                ;;
            *)
                err "Distribución '$DISTRO' no soportada. Instala manualmente: ${MISSING[*]}"
                ;;
        esac
    fi

    # Verificar instalación exitosa
    for tool in "${MISSING[@]}"; do
        if command -v "$tool" &>/dev/null; then
            ok "$tool instalado correctamente"
        else
            err "No se pudo instalar $tool"
        fi
    done
else
    ok "Todas las dependencias están instaladas"
fi

# ── PASO 3: Compilar el proyecto ──────────────────────────────
step "PASO 3: Compilando el proyecto con make"

cd "$(dirname "$0")"

make clean 2>/dev/null || true
if make 2>&1; then
    ok "Compilación exitosa"
else
    err "La compilación falló. Revisa los errores de arriba."
fi

# ── PASO 4: Verificar el ejecutable ───────────────────────────
step "PASO 4: Verificando el ejecutable 'minic'"

if [[ -x "./minic" ]]; then
    ok "Ejecutable './minic' creado correctamente"
else
    err "El ejecutable './minic' no fue creado"
fi

# ── PASO 5: Ejecutar la suite de pruebas ─────────────────────
step "PASO 5: Ejecutando suite de pruebas (demo.sh)"

if bash demo.sh; then
    ok "Suite de pruebas completada"
else
    warn "Algunos tests fallaron — revisa la salida de demo.sh"
fi

# ── Banner final ──────────────────────────────────────────────
printf "\n${GREEN}${BOLD}"
printf "╔══════════════════════════════════════════════════════╗\n"
printf "║     Compilador MiniC — Instalación lista ✓          ║\n"
printf "║                                                      ║\n"
printf "║  Ejecuta:  ./minic tests/test_aritmetica.mc          ║\n"
printf "║            ./minic -run tests/test_final.mc          ║\n"
printf "║            bash demo.sh                              ║\n"
printf "╚══════════════════════════════════════════════════════╝\n"
printf "${RESET}\n"
