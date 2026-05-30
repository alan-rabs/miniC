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
 *  Archivo  : typecheck.c
 *  Desc.    : Verificación de tipos en asignaciones, operaciones y condiciones
 * ============================================================
 */
#include "typecheck.h"
#include "symtable.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

int tc_errors   = 0;
int tc_warnings = 0;

/* ── Type map for temporaries ──────────────────────────────── */

#define TC_MAP_SZ 1024

static struct { char place[64]; VarType type; } tmap[TC_MAP_SZ];
static int tmap_count = 0;

void tc_init(void) {
    tmap_count = 0;
    tc_errors  = 0;
    tc_warnings = 0;
}

void tc_bind(const char *place, VarType type) {
    if (!place || !*place) return;
    for (int i = 0; i < tmap_count; i++) {
        if (strcmp(tmap[i].place, place) == 0) {
            tmap[i].type = type;
            return;
        }
    }
    if (tmap_count < TC_MAP_SZ) {
        strncpy(tmap[tmap_count].place, place, 63);
        tmap[tmap_count].type = type;
        tmap_count++;
    }
}

static int is_number(const char *s) {
    if (!s || !*s) return 0;
    const char *p = s;
    if (*p == '-') p++;
    if (!*p) return 0;
    for (; *p; p++) if (!isdigit((unsigned char)*p)) return 0;
    return 1;
}

VarType tc_typeof(const char *place) {
    if (!place || !*place) return TYPE_UNKNOWN;
    /* Check type map (temporaries and tracked variables) */
    for (int i = 0; i < tmap_count; i++)
        if (strcmp(tmap[i].place, place) == 0) return tmap[i].type;
    /* Check symtable (named variables) */
    Symbol *s = sym_lookup(place);
    if (s) return s->type;
    /* Numeric literals are INT */
    if (is_number(place)) return TYPE_INT;
    return TYPE_UNKNOWN;
}

/* ── Type checks ───────────────────────────────────────────── */

void tc_check_assign(const char *varname, const char *rhs_place, int lineno) {
    Symbol *s = sym_lookup(varname);
    if (!s) return;
    VarType lhs = s->type;
    VarType rhs = tc_typeof(rhs_place);
    if (lhs == TYPE_UNKNOWN || rhs == TYPE_UNKNOWN) return;
    if (lhs != rhs) {
        fprintf(stderr,
            "Error de tipos en linea %d: asignacion de %s a variable '%s' de tipo %s\n",
            lineno,
            rhs == TYPE_INT ? "int" : "bool",
            varname,
            lhs == TYPE_INT ? "int" : "bool");
        tc_errors++;
    }
}

void tc_check_arith(const char *op, const char *a, const char *b, int lineno) {
    VarType ta = tc_typeof(a);
    VarType tb = tc_typeof(b);
    if (ta == TYPE_BOOL) {
        fprintf(stderr,
            "Advertencia de tipos en linea %d: operando izquierdo de '%s' es booleano\n",
            lineno, op);
        tc_warnings++;
    }
    if (tb == TYPE_BOOL) {
        fprintf(stderr,
            "Advertencia de tipos en linea %d: operando derecho de '%s' es booleano\n",
            lineno, op);
        tc_warnings++;
    }
}

void tc_check_logical(const char *op, const char *a, const char *b, int lineno) {
    VarType ta = tc_typeof(a);
    VarType tb = tc_typeof(b);
    /* Warn only when the type is definitively INT (not relational result) */
    if (ta == TYPE_INT) {
        fprintf(stderr,
            "Advertencia de tipos en linea %d: operando izquierdo de '%s' es entero (se esperaba bool)\n",
            lineno, op);
        tc_warnings++;
    }
    if (b && tb == TYPE_INT) {
        fprintf(stderr,
            "Advertencia de tipos en linea %d: operando derecho de '%s' es entero (se esperaba bool)\n",
            lineno, op);
        tc_warnings++;
    }
}

void tc_check_not(const char *a, int lineno) {
    VarType ta = tc_typeof(a);
    if (ta == TYPE_INT) {
        fprintf(stderr,
            "Advertencia de tipos en linea %d: operando de '!' es entero (se esperaba bool)\n",
            lineno);
        tc_warnings++;
    }
}

void tc_check_condition(const char *place, int lineno) {
    VarType t = tc_typeof(place);
    if (t == TYPE_INT) {
        fprintf(stderr,
            "Advertencia de tipos en linea %d: condicion es de tipo entero (se esperaba bool o relacional)\n",
            lineno);
        tc_warnings++;
    }
}
