# ============================================================
#  PROYECTO FINAL — Compilador MiniC
#  Materia  : Compiladores | Semestre 2026-2
#  Facultad : Ingeniería, UNAM
#  Profesor : M. en C. Manuel Enrique Castañeda Castañeda
# ------------------------------------------------------------
#  Integrantes:
#    - Aguilar Bustillos Alan
#    - De Los Santos Vera Karlos
#    - Gomez Varela Daniel Imanol
# ============================================================

# ── Herramientas ─────────────────────────────────────────────────────────────
CC    = gcc
FLEX  = flex
BISON = bison

# ── Flags de compilación ─────────────────────────────────────────────────────
# -Wno-unused-function suprime advertencias en código generado por Flex
# -I src: necesario para encontrar headers desde parser.tab.c (generado en raíz)
CFLAGS = -g -Wall -Wno-unused-function -I src

# ── Nombres de archivos ───────────────────────────────────────────────────────
TARGET  = minic
SRC_DIR = src

# Fuentes escritas a mano (ordenados por dependencia)
USER_SRCS = $(SRC_DIR)/main.c \
            $(SRC_DIR)/symtable.c \
            $(SRC_DIR)/codegen.c \
            $(SRC_DIR)/optimizer.c \
            $(SRC_DIR)/ast.c \
            $(SRC_DIR)/typecheck.c \
            $(SRC_DIR)/vmgen.c \
            $(SRC_DIR)/vm.c

# Fuentes generados por Flex y Bison
GEN_SRCS  = parser.tab.c lex.yy.c

# ── Targets principales ───────────────────────────────────────────────────────

.PHONY: all clean test run demo format

# Target por defecto: compilar el ejecutable
all: $(TARGET)

# Enlazar todo: generados + escritos a mano
$(TARGET): parser.tab.h $(GEN_SRCS) $(USER_SRCS)
	$(CC) $(CFLAGS) -o $@ $(GEN_SRCS) $(USER_SRCS)

# Bison: genera parser.tab.c + parser.tab.h desde parser.y
parser.tab.c parser.tab.h: $(SRC_DIR)/parser.y
	$(BISON) -d -o parser.tab.c $(SRC_DIR)/parser.y

# Flex: genera lex.yy.c desde lexer.l (requiere parser.tab.h para tokens)
lex.yy.c: $(SRC_DIR)/lexer.l parser.tab.h
	$(FLEX) -o lex.yy.c $(SRC_DIR)/lexer.l

# ── Limpieza ──────────────────────────────────────────────────────────────────

# Eliminar ejecutable, archivos generados y objetos
clean:
	rm -f $(TARGET) parser.tab.c parser.tab.h lex.yy.c *.o

# ── Pruebas ───────────────────────────────────────────────────────────────────

# Ejecutar todos los tests en modo display (muestra AST + IR)
test: $(TARGET)
	@echo "=== test_aritmetica.mc ===" ; ./$(TARGET) tests/test_aritmetica.mc 2>/dev/null || true
	@echo "=== test_control.mc ===" ;    ./$(TARGET) tests/test_control.mc    2>/dev/null || true
	@echo "=== test_booleanos.mc ===" ;  ./$(TARGET) tests/test_booleanos.mc  2>/dev/null || true
	@echo "=== test_funciones.mc ===" ;  ./$(TARGET) tests/test_funciones.mc  2>/dev/null || true
	@echo "=== test_final.mc ===" ;      ./$(TARGET) tests/test_final.mc      2>/dev/null || true

# Suite de pruebas automática (compara output real vs esperado)
demo: $(TARGET)
	@bash demo.sh

# Ejecutar todos los tests en modo VM (salida a stdout)
run: $(TARGET)
	@echo "=== [run] test_aritmetica.mc ===" ; ./$(TARGET) -run tests/test_aritmetica.mc || true
	@echo "=== [run] test_control.mc ===" ;    ./$(TARGET) -run tests/test_control.mc    || true
	@echo "=== [run] test_booleanos.mc ===" ;  ./$(TARGET) -run tests/test_booleanos.mc  || true
	@echo "=== [run] test_funciones.mc ===" ;  printf "10\n" | ./$(TARGET) -run tests/test_funciones.mc || true
	@echo "=== [run] test_final.mc ===" ;      ./$(TARGET) -run tests/test_final.mc      || true

# ── Formato ───────────────────────────────────────────────────────────────────

# Formatear archivos .c y .h con clang-format (estilo Google, 4 espacios)
format:
	@clang-format --style="{BasedOnStyle: Google, IndentWidth: 4, ColumnLimit: 100}" \
	    -i $(SRC_DIR)/*.c $(SRC_DIR)/*.h
	@echo "Formato aplicado a src/*.c src/*.h"
