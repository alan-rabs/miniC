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
 *  Archivo  : vm.c
 *  Desc.    : Máquina virtual de pila: ejecución del bytecode MiniC generado
 * ============================================================
 */
#include "vm.h"
#include "vmgen.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ── Stack ────────────────────────────────────────────────────── */

#define STACK_SZ 1024

static int stack[STACK_SZ];
static int sp = 0;   /* points to next free slot */

static void push(int v) {
    if (sp >= STACK_SZ) { fprintf(stderr, "VM: stack overflow\n"); exit(1); }
    stack[sp++] = v;
}

static int pop(void) {
    if (sp <= 0) { fprintf(stderr, "VM: stack underflow\n"); exit(1); }
    return stack[--sp];
}

/* ── Variable table ───────────────────────────────────────────── */

#define VAR_MAX 512

static struct { char name[VM_NAME_SZ]; int val; } vars[VAR_MAX];
static int var_count = 0;

static int *var_slot(const char *name) {
    for (int i = 0; i < var_count; i++)
        if (strcmp(vars[i].name, name) == 0) return &vars[i].val;
    if (var_count >= VAR_MAX) { fprintf(stderr, "VM: demasiadas variables\n"); exit(1); }
    strncpy(vars[var_count].name, name, VM_NAME_SZ - 1);
    vars[var_count].val = 0;
    return &vars[var_count++].val;
}

/* ── Label index ──────────────────────────────────────────────── */

#define LABEL_MAX 512

static struct { char name[VM_NAME_SZ]; int pc; } labels[LABEL_MAX];
static int label_count = 0;

static void index_labels(void) {
    label_count = 0;
    for (int i = 0; i < vm_count; i++) {
        if (vm_code[i].op == VM_LABEL) {
            if (label_count >= LABEL_MAX) {
                fprintf(stderr, "VM: demasiadas etiquetas\n"); exit(1);
            }
            strncpy(labels[label_count].name, vm_code[i].arg, VM_NAME_SZ - 1);
            labels[label_count].pc = i;
            label_count++;
        }
    }
}

static int find_label(const char *name) {
    for (int i = 0; i < label_count; i++)
        if (strcmp(labels[i].name, name) == 0) return labels[i].pc;
    fprintf(stderr, "VM: etiqueta no encontrada: %s\n", name);
    exit(1);
}

/* ── Call stack ───────────────────────────────────────────────── */

#define CALL_STACK_SZ 64

static int call_stack[CALL_STACK_SZ];
static int call_sp = 0;

/* ── Execution ────────────────────────────────────────────────── */

void vm_run(void) {
    index_labels();

    /* Find and jump to 'main' label */
    int pc = find_label("main");

    while (pc < vm_count) {
        VmInstr *v = &vm_code[pc];

        switch (v->op) {
        case VM_NOP:
        case VM_LABEL:
            pc++; break;

        case VM_PUSH:
            push(v->ival);
            pc++; break;

        case VM_LOAD:
            push(*var_slot(v->arg));
            pc++; break;

        case VM_STORE:
            *var_slot(v->arg) = pop();
            pc++; break;

        case VM_ADD: { int b = pop(), a = pop(); push(a + b); pc++; break; }
        case VM_SUB: { int b = pop(), a = pop(); push(a - b); pc++; break; }
        case VM_MUL: { int b = pop(), a = pop(); push(a * b); pc++; break; }
        case VM_DIV: {
            int b = pop(), a = pop();
            if (!b) { fprintf(stderr, "VM: division por cero\n"); exit(1); }
            push(a / b); pc++; break;
        }
        case VM_LT:  { int b = pop(), a = pop(); push(a <  b); pc++; break; }
        case VM_GT:  { int b = pop(), a = pop(); push(a >  b); pc++; break; }
        case VM_LE:  { int b = pop(), a = pop(); push(a <= b); pc++; break; }
        case VM_GE:  { int b = pop(), a = pop(); push(a >= b); pc++; break; }
        case VM_EQ:  { int b = pop(), a = pop(); push(a == b); pc++; break; }
        case VM_NE:  { int b = pop(), a = pop(); push(a != b); pc++; break; }
        case VM_AND: { int b = pop(), a = pop(); push(a && b); pc++; break; }
        case VM_OR:  { int b = pop(), a = pop(); push(a || b); pc++; break; }
        case VM_NEG: { push(-pop()); pc++; break; }
        case VM_NOT: { push(!pop()); pc++; break; }

        case VM_JMP:
            pc = find_label(v->arg); pc++; break;

        case VM_JZ:
            if (!pop()) pc = find_label(v->arg) + 1;
            else        pc++;
            break;

        case VM_JNZ:
            if (pop())  pc = find_label(v->arg) + 1;
            else        pc++;
            break;

        case VM_CALL:
            if (call_sp >= CALL_STACK_SZ) {
                fprintf(stderr, "VM: call stack overflow\n"); exit(1);
            }
            call_stack[call_sp++] = pc + 1;
            pc = find_label(v->arg); pc++; break;

        case VM_RET: {
            int retval = pop();
            if (call_sp == 0) {
                /* return from main — exit */
                return;
            }
            pc = call_stack[--call_sp];
            push(retval);
            break;
        }

        case VM_PRINT:
            printf("%d\n", pop());
            pc++; break;

        case VM_READ: {
            int val;
            if (scanf("%d", &val) != 1) val = 0;
            *var_slot(v->arg) = val;
            pc++; break;
        }

        default:
            fprintf(stderr, "VM: opcode desconocido %d en pc=%d\n", v->op, pc);
            exit(1);
        }
    }
}
