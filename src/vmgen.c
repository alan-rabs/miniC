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
 *  Archivo  : vmgen.c
 *  Desc.    : Traducción de instrucciones IR a instrucciones de pila de la VM
 * ============================================================
 */
#include "vmgen.h"
#include "codegen.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

VmInstr vm_code[VM_MAX_INSTRS];
int     vm_count = 0;

void vmgen_init(void) {
    vm_count = 0;
}

static int is_number(const char *s) {
    if (!s || !*s) return 0;
    const char *p = s;
    if (*p == '-') p++;
    if (!*p) return 0;
    for (; *p; p++)
        if (!isdigit((unsigned char)*p)) return 0;
    return 1;
}

static void emit_vm(VmOp op, const char *arg, int ival) {
    if (vm_count >= VM_MAX_INSTRS) {
        fprintf(stderr, "Error interno vmgen: demasiadas instrucciones VM\n");
        exit(1);
    }
    VmInstr *v = &vm_code[vm_count++];
    v->op   = op;
    v->ival = ival;
    if (arg)
        strncpy(v->arg, arg, VM_NAME_SZ - 1);
    else
        v->arg[0] = '\0';
    v->arg[VM_NAME_SZ - 1] = '\0';
}

/* Push a value (variable or literal) onto the VM stack */
static void load_val(const char *s) {
    if (is_number(s))
        emit_vm(VM_PUSH, NULL, (int)strtol(s, NULL, 10));
    else
        emit_vm(VM_LOAD, s, 0);
}

void vmgen_translate(void) {
    for (int i = 0; i < code_count; i++) {
        Instr *in = &code[i];
        const char *op  = in->op;
        const char *a1  = in->arg1;
        const char *a2  = in->arg2;
        const char *res = in->result;

        if (strcmp(op, "nop") == 0) continue;

        if (strcmp(op, "label") == 0) {
            emit_vm(VM_LABEL, res, 0);

        } else if (strcmp(op, "=") == 0) {
            /* result = arg1 */
            load_val(a1);
            emit_vm(VM_STORE, res, 0);

        } else if (strcmp(op, "neg") == 0) {
            load_val(a1);
            emit_vm(VM_NEG, NULL, 0);
            emit_vm(VM_STORE, res, 0);

        } else if (strcmp(op, "!") == 0) {
            load_val(a1);
            emit_vm(VM_NOT, NULL, 0);
            emit_vm(VM_STORE, res, 0);

        } else if (strcmp(op, "+")  == 0 || strcmp(op, "-")  == 0 ||
                   strcmp(op, "*")  == 0 || strcmp(op, "/")  == 0 ||
                   strcmp(op, "<")  == 0 || strcmp(op, ">")  == 0 ||
                   strcmp(op, "<=") == 0 || strcmp(op, ">=") == 0 ||
                   strcmp(op, "==") == 0 || strcmp(op, "!=") == 0 ||
                   strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
            load_val(a1);
            load_val(a2);
            VmOp vop;
            if      (!strcmp(op, "+"))  vop = VM_ADD;
            else if (!strcmp(op, "-"))  vop = VM_SUB;
            else if (!strcmp(op, "*"))  vop = VM_MUL;
            else if (!strcmp(op, "/"))  vop = VM_DIV;
            else if (!strcmp(op, "<"))  vop = VM_LT;
            else if (!strcmp(op, ">"))  vop = VM_GT;
            else if (!strcmp(op, "<=")) vop = VM_LE;
            else if (!strcmp(op, ">=")) vop = VM_GE;
            else if (!strcmp(op, "==")) vop = VM_EQ;
            else if (!strcmp(op, "!=")) vop = VM_NE;
            else if (!strcmp(op, "&&")) vop = VM_AND;
            else                        vop = VM_OR;
            emit_vm(vop, NULL, 0);
            emit_vm(VM_STORE, res, 0);

        } else if (strcmp(op, "iffalse_goto") == 0) {
            load_val(a1);
            emit_vm(VM_JZ, res, 0);

        } else if (strcmp(op, "if_goto") == 0) {
            load_val(a1);
            emit_vm(VM_JNZ, res, 0);

        } else if (strcmp(op, "goto") == 0) {
            emit_vm(VM_JMP, res, 0);

        } else if (strcmp(op, "call") == 0) {
            emit_vm(VM_CALL, a1, 0);
            if (res[0])
                emit_vm(VM_STORE, res, 0);
            else
                emit_vm(VM_NOP, NULL, 0); /* discard return value */

        } else if (strcmp(op, "return") == 0) {
            if (a1[0])
                load_val(a1);
            else
                emit_vm(VM_PUSH, NULL, 0);
            emit_vm(VM_RET, NULL, 0);

        } else if (strcmp(op, "print") == 0) {
            load_val(a1);
            emit_vm(VM_PRINT, NULL, 0);

        } else if (strcmp(op, "read") == 0) {
            emit_vm(VM_READ, res, 0);
        }
        /* unknown ops are silently ignored */
    }
}

static const char *opname(VmOp op) {
    switch (op) {
        case VM_PUSH:  return "PUSH";
        case VM_LOAD:  return "LOAD";
        case VM_STORE: return "STORE";
        case VM_ADD:   return "ADD";
        case VM_SUB:   return "SUB";
        case VM_MUL:   return "MUL";
        case VM_DIV:   return "DIV";
        case VM_LT:    return "LT";
        case VM_GT:    return "GT";
        case VM_LE:    return "LE";
        case VM_GE:    return "GE";
        case VM_EQ:    return "EQ";
        case VM_NE:    return "NE";
        case VM_AND:   return "AND";
        case VM_OR:    return "OR";
        case VM_NEG:   return "NEG";
        case VM_NOT:   return "NOT";
        case VM_JMP:   return "JMP";
        case VM_JZ:    return "JZ";
        case VM_JNZ:   return "JNZ";
        case VM_LABEL: return "LABEL";
        case VM_CALL:  return "CALL";
        case VM_RET:   return "RET";
        case VM_PRINT: return "PRINT";
        case VM_READ:  return "READ";
        case VM_NOP:   return "NOP";
        default:       return "?";
    }
}

void vmgen_print(void) {
    printf("\n=== CODIGO VM (%d instrucciones) ===\n", vm_count);
    for (int i = 0; i < vm_count; i++) {
        VmInstr *v = &vm_code[i];
        if (v->op == VM_LABEL)
            printf("%3d: %s:\n", i, v->arg);
        else if (v->op == VM_PUSH)
            printf("%3d:   %-6s %d\n", i, opname(v->op), v->ival);
        else if (v->arg[0])
            printf("%3d:   %-6s %s\n", i, opname(v->op), v->arg);
        else
            printf("%3d:   %s\n", i, opname(v->op));
    }
    printf("====================================\n");
}
