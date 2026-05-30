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
 *  Archivo  : main.c
 *  Desc.    : Punto de entrada: orquesta las fases del compilador MiniC
 * ============================================================
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtable.h"
#include "codegen.h"
#include "optimizer.h"
#include "vmgen.h"
#include "vm.h"
#include "ast.h"
#include "typecheck.h"

extern int  yyparse(void);
extern FILE *yyin;
extern int  yylineno;
extern int  lex_token_count;   /* definido en lexer.l */

int main(int argc, char *argv[]) {
    int flag_run = 0;
    int flag_opt = 0;
    const char *filename = NULL;

    for (int i = 1; i < argc; i++) {
        if      (strcmp(argv[i], "-run") == 0) flag_run = 1;
        else if (strcmp(argv[i], "-opt") == 0) flag_opt = 1;
        else filename = argv[i];
    }

    if (filename) {
        yyin = fopen(filename, "r");
        if (!yyin) { perror(filename); return 1; }
    }

    sym_init();
    ast_init();      /* crea ast_root = PROGRAM */
    tc_init();
    codegen_init();
    yyparse();

    if (flag_run) {
        /* Execution mode: optionally optimize, translate, and run */
        if (flag_opt) optimize();
        vmgen_init();
        vmgen_translate();
        vm_run();
    } else {
        /* Display mode: AST + IR before/after + compiler statistics */
        printf("\n=== ARBOL SINTACTICO (AST) ===\n");
        ast_print(ast_root);
        printf("==============================\n\n");

        print_code_before();
        int elim = optimize();
        print_code_after(elim);

        /* Translate to VM to get instruction count for stats */
        vmgen_init();
        vmgen_translate();

        int original = code_count;
        printf("\n=== ESTADISTICAS DEL COMPILADOR ===\n");
        printf("Tokens reconocidos   : %d\n", lex_token_count);
        printf("Lineas procesadas    : %d\n", yylineno);
        printf("Simbolos en tabla    : %d\n", sym_count());
        printf("Instrucciones IR     : %d\n", original);
        printf("Instrucciones VM     : %d\n", vm_count);
        if (elim > 0 && original > 0)
            printf("Instrucciones optim. : %d eliminadas (%.1f%%)\n",
                   elim, 100.0 * elim / original);
        else
            printf("Instrucciones optim. : 0 eliminadas\n");
        printf("Errores de tipo      : %d\n", tc_errors);
        printf("Advertencias         : %d\n", tc_warnings);
        printf("====================================\n\n");
    }

    if (filename) fclose(yyin);
    return 0;
}
