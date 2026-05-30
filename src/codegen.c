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
 *  Archivo  : codegen.c
 *  Desc.    : Generador de instrucciones IR: temporales, etiquetas y backpatching
 * ============================================================
 */
#include "codegen.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ── Almacenamiento global ──────────────────────────────────────── */

Instr code[MAX_INSTRS];
int   code_count = 0;

/* Pools estáticos: los punteros devueltos son estables toda la ejecución */
static char temp_pool [MAX_TEMPS ][8];
static int  temp_count  = 0;

static char label_pool[MAX_LABELS][8];
static int  label_count = 0;

static char lit_pool[512][16];
static int  lit_count = 0;

extern int yylineno;   /* línea actual del lexer */

/* ── Inicialización ─────────────────────────────────────────────── */

void codegen_init(void) {
    code_count  = 0;
    temp_count  = 0;
    label_count = 0;
    lit_count   = 0;
}

/* ── Generadores de nombres únicos ─────────────────────────────── */

char *gen_temp(void) {
    if (temp_count >= MAX_TEMPS) {
        fprintf(stderr, "Error interno: demasiados temporales\n");
        exit(1);
    }
    snprintf(temp_pool[temp_count], 8, "t%d", temp_count);
    return temp_pool[temp_count++];
}

char *lit_str(int n) {
    if (lit_count >= 512) {
        fprintf(stderr, "Error interno: demasiados literales\n");
        exit(1);
    }
    snprintf(lit_pool[lit_count], 16, "%d", n);
    return lit_pool[lit_count++];
}

char *gen_label(void) {
    if (label_count >= MAX_LABELS) {
        fprintf(stderr, "Error interno: demasiadas etiquetas\n");
        exit(1);
    }
    snprintf(label_pool[label_count], 8, "L%d", label_count);
    return label_pool[label_count++];
}

/* ── Emisión de instrucciones ───────────────────────────────────── */

void emit(const char *op,
          const char *arg1,
          const char *arg2,
          const char *result)
{
    if (code_count >= MAX_INSTRS) {
        fprintf(stderr, "Error interno: demasiadas instrucciones\n");
        exit(1);
    }
    Instr *i = &code[code_count++];
    strncpy(i->op,     op     ? op     : "", 15); i->op[15]        = '\0';
    strncpy(i->arg1,   arg1   ? arg1   : "", 63); i->arg1[63]      = '\0';
    strncpy(i->arg2,   arg2   ? arg2   : "", 63); i->arg2[63]      = '\0';
    strncpy(i->result, result ? result : "", 63); i->result[63]    = '\0';
    i->lineno = yylineno;
}

int next_instr(void) {
    return code_count;
}

/* ── Backpatching ───────────────────────────────────────────────── */

/* Crea una lista con un único índice */
PatchList make_list(int idx) {
    PatchList p;
    p.count = 0;
    p.indices[p.count++] = idx;
    return p;
}

/* Fusiona dos listas (sin modificar los originales) */
PatchList merge(PatchList a, PatchList b) {
    PatchList r = a;
    for (int i = 0; i < b.count && r.count < MAX_PATCH; i++)
        r.indices[r.count++] = b.indices[i];
    return r;
}

/* Rellena el campo result de las instrucciones goto pendientes */
void backpatch(PatchList *list, const char *label) {
    for (int i = 0; i < list->count; i++) {
        int idx = list->indices[i];
        if (idx >= 0 && idx < code_count)
            strncpy(code[idx].result, label, 63);
    }
    list->count = 0;
}

/* ── Impresión del código intermedio ────────────────────────────── */

static void print_instr(int n, const Instr *i) {
    const char *op = i->op;

    /* Instrucción especial: etiqueta */
    if (strcmp(op, "label") == 0) {
        printf("%3d: %s:\n", n, i->result);
        return;
    }

    printf("%3d: ", n);

    if (strcmp(op, "=") == 0) {
        /* result = arg1  */
        printf("%s = %s", i->result, i->arg1);

    } else if (strcmp(op, "neg") == 0) {
        /* result = -arg1 */
        printf("%s = -%s", i->result, i->arg1);

    } else if (strcmp(op, "!") == 0) {
        /* result = !arg1 */
        printf("%s = !%s", i->result, i->arg1);

    } else if (strcmp(op, "+")  == 0 || strcmp(op, "-")  == 0 ||
               strcmp(op, "*")  == 0 || strcmp(op, "/")  == 0 ||
               strcmp(op, "<")  == 0 || strcmp(op, ">")  == 0 ||
               strcmp(op, "<=") == 0 || strcmp(op, ">=") == 0 ||
               strcmp(op, "==") == 0 || strcmp(op, "!=") == 0 ||
               strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
        /* result = arg1 op arg2 */
        printf("%s = %s %s %s", i->result, i->arg1, op, i->arg2);

    } else if (strcmp(op, "goto") == 0) {
        printf("goto %s", i->result);

    } else if (strcmp(op, "iffalse_goto") == 0) {
        printf("iffalse %s goto %s", i->arg1, i->result);

    } else if (strcmp(op, "if_goto") == 0) {
        printf("if %s goto %s", i->arg1, i->result);

    } else if (strcmp(op, "call") == 0) {
        if (i->result[0])
            printf("%s = call %s", i->result, i->arg1);
        else
            printf("call %s", i->arg1);

    } else if (strcmp(op, "return") == 0) {
        if (i->arg1[0])
            printf("return %s", i->arg1);
        else
            printf("return");

    } else if (strcmp(op, "read") == 0) {
        printf("read %s", i->result);

    } else if (strcmp(op, "print") == 0) {
        printf("print %s", i->arg1);

    } else {
        /* Fallback genérico */
        printf("%s %s %s -> %s", op, i->arg1, i->arg2, i->result);
    }

    printf("\n");
}

void print_code(void) {
    printf("\n=== CODIGO INTERMEDIO (%d instrucciones) ===\n", code_count);
    for (int n = 0; n < code_count; n++)
        print_instr(n, &code[n]);
    printf("============================================\n\n");
}

void print_code_before(void) {
    printf("\n=== CODIGO INTERMEDIO - antes de optimizar (%d instrucciones) ===\n",
           code_count);
    for (int n = 0; n < code_count; n++)
        print_instr(n, &code[n]);
    printf("=================================================================\n");
}

void print_code_after(int eliminated) {
    int opt_count = code_count - eliminated;
    printf("\n=== CODIGO OPTIMIZADO (%d instrucciones) ===\n", opt_count);
    int idx = 0;
    for (int n = 0; n < code_count; n++) {
        if (strcmp(code[n].op, "nop") == 0) continue;
        print_instr(idx++, &code[n]);
    }
    printf("============================================\n");

    printf("\n=== ESTADISTICAS ===\n");
    printf("Instrucciones originales : %d\n", code_count);
    printf("Instrucciones eliminadas : %d\n", eliminated);
    if (code_count > 0)
        printf("Reduccion                : %.1f%%\n",
               100.0 * eliminated / code_count);
    printf("====================\n\n");
}
