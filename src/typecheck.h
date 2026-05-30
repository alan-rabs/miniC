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
 *  Archivo  : typecheck.h
 *  Desc.    : Interfaz del verificador de tipos: errores y advertencias
 * ============================================================
 */
#ifndef TYPECHECK_H
#define TYPECHECK_H

#include "symtable.h"

extern int tc_errors;
extern int tc_warnings;

/* Bind a type to an IR place (temp or variable) */
void    tc_bind(const char *place, VarType type);

/* Look up type of a place: checks tc_map first, then symtable, then heuristics */
VarType tc_typeof(const char *place);

/* Type checks — each logs and increments counters */
void tc_check_assign(const char *varname, const char *rhs_place, int lineno);
void tc_check_arith(const char *op, const char *a, const char *b, int lineno);
void tc_check_logical(const char *op, const char *a, const char *b, int lineno);
void tc_check_not(const char *a, int lineno);
void tc_check_condition(const char *place, int lineno);

/* Reset counters and map */
void tc_init(void);

#endif /* TYPECHECK_H */
