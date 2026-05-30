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
 *  Archivo  : vmgen.h
 *  Desc.    : Interfaz del traductor de IR a bytecode de la máquina virtual
 * ============================================================
 */
#ifndef VMGEN_H
#define VMGEN_H

/* VM instruction opcodes */
typedef enum {
    VM_PUSH,   /* PUSH K        — push integer literal */
    VM_LOAD,   /* LOAD x        — push value of variable x */
    VM_STORE,  /* STORE x       — pop and store into variable x */
    VM_ADD, VM_SUB, VM_MUL, VM_DIV,
    VM_LT, VM_GT, VM_LE, VM_GE, VM_EQ, VM_NE,
    VM_AND, VM_OR,
    VM_NEG,    /* unary minus */
    VM_NOT,    /* logical not */
    VM_JMP,    /* JMP label     — unconditional jump */
    VM_JZ,     /* JZ  label     — jump if top == 0 */
    VM_JNZ,    /* JNZ label     — jump if top != 0 */
    VM_LABEL,  /* LABEL name    — target marker */
    VM_CALL,   /* CALL func     — call function */
    VM_RET,    /* RET           — return (top of stack is return value) */
    VM_PRINT,  /* PRINT         — print top of stack */
    VM_READ,   /* READ x        — read int and store in x */
    VM_NOP     /* NOP           — eliminated instruction */
} VmOp;

#define VM_MAX_INSTRS 4096
#define VM_NAME_SZ     64

typedef struct {
    VmOp  op;
    char  arg[VM_NAME_SZ];   /* variable name, label, or literal string */
    int   ival;              /* numeric value for VM_PUSH */
} VmInstr;

extern VmInstr vm_code[VM_MAX_INSTRS];
extern int     vm_count;

void vmgen_init(void);
void vmgen_translate(void);   /* translates IR code[] → vm_code[] */
void vmgen_print(void);       /* dump VM listing to stdout */

#endif /* VMGEN_H */
