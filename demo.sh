#!/bin/bash
# demo.sh — Suite de pruebas automática del compilador MiniC
set -euo pipefail

COMPILER="./minic"
TESTS_DIR="tests"
PASS=0
FAIL=0
TOTAL=6

# Colores (desactivar si no hay terminal)
if [ -t 1 ]; then
    GREEN='\033[0;32m'; RED='\033[0;31m'; RESET='\033[0m'
else
    GREEN=''; RED=''; RESET=''
fi

# run_test <idx> <nombre> <esperado_multilinea> [input]
run_test() {
    local idx=$1
    local name=$2
    local expected=$3
    local input=${4:-}

    if [ -n "$input" ]; then
        actual=$(printf "%s\n" "$input" | "$COMPILER" -run "$TESTS_DIR/$name.mc" 2>/dev/null) || true
    else
        actual=$("$COMPILER" -run "$TESTS_DIR/$name.mc" 2>/dev/null) || true
    fi

    # Versión de una línea para mostrar en tabla
    exp_display=$(printf "%s" "$expected" | tr '\n' ' ')
    act_display=$(printf "%s" "$actual"   | tr '\n' ' ')

    if [ "$actual" = "$expected" ]; then
        printf "${GREEN}[%d/%d]${RESET} %-18s → esperado: %-14s → obtenido: %-14s ${GREEN}✓${RESET}\n" \
            "$idx" "$TOTAL" "$name" "$exp_display" "$act_display"
        PASS=$((PASS + 1))
    else
        printf "${RED}[%d/%d]${RESET} %-18s → esperado: %-14s → obtenido: %-14s ${RED}✗${RESET}\n" \
            "$idx" "$TOTAL" "$name" "$exp_display" "$act_display"
        FAIL=$((FAIL + 1))
    fi
}

echo "=================================================="
echo "         MiniC Compiler — Demo de pruebas"
echo "=================================================="

# Verificar que el compilador existe
if [ ! -x "$COMPILER" ]; then
    echo "Error: '$COMPILER' no encontrado. Ejecuta 'make' primero."
    exit 1
fi

run_test 1 "test_aritmetica"  "15"
run_test 2 "test_booleanos"   "$(printf '1\n2')"
run_test 3 "test_control"     "$(printf '1\n0\n1\n2\n0')"
run_test 4 "test_funciones"   "110"    "10"
run_test 5 "test_final"       "1"
run_test 6 "test_recursivo"   "120"    "5"

echo "=================================================="
if [ $FAIL -eq 0 ]; then
    printf "${GREEN}=== Resultado: $PASS/$TOTAL tests pasados ===${RESET}\n"
else
    printf "${RED}=== Resultado: $PASS/$TOTAL tests pasados ($FAIL fallaron) ===${RESET}\n"
fi
echo "=================================================="
