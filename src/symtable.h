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
 *  Archivo  : symtable.h
 *  Desc.    : Interfaz de la tabla de símbolos con soporte de scopes anidados
 * ============================================================
 */
#ifndef SYMTABLE_H
#define SYMTABLE_H

#define MAX_SYMBOLS 512
#define MAX_NAME     64

/* ── Tipos y scopes ─────────────────────────────────────── */

typedef enum {
    TYPE_INT     = 0,
    TYPE_BOOL    = 1,
    TYPE_FUNC    = 2,
    TYPE_UNKNOWN = -1
} VarType;

typedef struct {
    char    name[MAX_NAME];
    VarType type;
    int     scope_level;   /* 0 = global, 1+ = local         */
    int     temp_addr;     /* dirección temporal (para codegen) */
    int     is_func;       /* 1 si es nombre de función       */
    int     active;        /* 0 cuando sale del scope          */
} Symbol;

/* ── API pública ────────────────────────────────────────── */

void    sym_init(void);
int     sym_insert(const char *name, VarType type, int is_func);
Symbol *sym_lookup(const char *name);
void    sym_enter_scope(void);
void    sym_exit_scope(void);
int     sym_current_scope(void);
void    sym_print(void);
int     sym_count(void);

extern int sym_error_count;

#endif /* SYMTABLE_H */
