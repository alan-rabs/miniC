/*
 * ============================================================
 *  PROYECTO FINAL — Compilador MiniC
 *  Materia  : Compiladores | Semestre 2026-2
 *  Facultad : Ingeniería, UNAM
 *  Profesor : M. en C. Manuel Enrique Castañeda Castañeda
 * ------------------------------------------------------------
 *  Integrantes:
 *    - Aguilar Bustillos Alan
 *    - De Los Santos Vera Karlos
 *    - Gomez Varela Daniel Imanol
 * ------------------------------------------------------------
 *  Archivo  : symtable.c
 *  Desc.    : Implementación de la tabla de símbolos: inserción, búsqueda y scopes
 * ============================================================
 */
#include "symtable.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static Symbol table[MAX_SYMBOLS];
static int    count         = 0;
static int    current_scope = 0;
static int    next_addr     = 0;   /* contador de direcciones temporales */
int           sym_error_count = 0;

/* ── Inicialización ─────────────────────────────────────── */

void sym_init(void) {
    count         = 0;
    current_scope = 0;
    next_addr     = 0;
    sym_error_count = 0;
}

/* ── Inserción ──────────────────────────────────────────── */

int sym_insert(const char *name, VarType type, int is_func) {
    /* Revisar duplicado en símbolos ACTIVOS del scope actual */
    for (int i = 0; i < count; i++) {
        if (table[i].active &&
            table[i].scope_level == current_scope &&
            strcmp(table[i].name, name) == 0) {
            fprintf(stderr,
                "Error semantico: '%s' ya fue declarado en este ambito (nivel %d)\n",
                name, current_scope);
            sym_error_count++;
            return -1;
        }
    }
    if (count >= MAX_SYMBOLS) {
        fprintf(stderr, "Error interno: tabla de simbolos llena\n");
        exit(1);
    }
    strncpy(table[count].name, name, MAX_NAME - 1);
    table[count].name[MAX_NAME - 1] = '\0';
    table[count].type        = type;
    table[count].scope_level = current_scope;
    table[count].temp_addr   = is_func ? -1 : next_addr++;
    table[count].is_func     = is_func;
    table[count].active      = 1;
    return count++;
}

/* ── Búsqueda ───────────────────────────────────────────── */

/* Devuelve el símbolo activo más local (último insertado) con ese nombre */
Symbol *sym_lookup(const char *name) {
    for (int i = count - 1; i >= 0; i--) {
        if (table[i].active && strcmp(table[i].name, name) == 0)
            return &table[i];
    }
    return NULL;
}

/* ── Manejo de scopes ───────────────────────────────────── */

void sym_enter_scope(void) {
    current_scope++;
}

/* Marca como inactivos todos los símbolos del scope que se cierra */
void sym_exit_scope(void) {
    for (int i = 0; i < count; i++) {
        if (table[i].scope_level == current_scope)
            table[i].active = 0;
    }
    if (current_scope > 0)
        current_scope--;
}

int sym_current_scope(void) {
    return current_scope;
}

/* ── Impresión ──────────────────────────────────────────── */

static const char *type_name(VarType t) {
    switch (t) {
        case TYPE_INT:  return "int";
        case TYPE_BOOL: return "bool";
        case TYPE_FUNC: return "func";
        default:        return "?";
    }
}

int sym_count(void) { return count; }

void sym_print(void) {
    FILE *f = stderr;
    fprintf(f, "\n+----------------------+--------+--------+------+--------+\n");
    fprintf(f, "| %-20s | %-6s | %-6s | %-4s | %-6s |\n",
           "Nombre", "Tipo", "Nivel", "Addr", "Func?");
    fprintf(f, "+----------------------+--------+--------+------+--------+\n");
    for (int i = 0; i < count; i++) {
        fprintf(f, "| %-20s | %-6s | %-6d | %-4d | %-6s |\n",
               table[i].name,
               type_name(table[i].type),
               table[i].scope_level,
               table[i].temp_addr,
               table[i].is_func ? "si" : "no");
    }
    fprintf(f, "+----------------------+--------+--------+------+--------+\n");
    fprintf(f, "Total de simbolos: %d\n", count);
    if (sym_error_count > 0)
        fprintf(f, "Errores semanticos detectados: %d\n", sym_error_count);
    fprintf(f, "\n");
}
