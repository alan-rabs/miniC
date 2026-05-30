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
 *  Archivo  : ast.h
 *  Desc.    : Interfaz del árbol sintáctico abstracto (AST)
 * ============================================================
 */
#ifndef AST_H
#define AST_H

#define AST_MAX_CHILDREN 32

typedef enum {
    AST_PROGRAM, AST_FUNC_DECL, AST_BLOCK,
    AST_IF_STMT, AST_WHILE_STMT, AST_DOWHILE_STMT, AST_FOR_STMT,
    AST_ASSIGN, AST_DECL_VAR, AST_RETURN_STMT,
    AST_PRINT_STMT, AST_READ_STMT,
    AST_CALL_EXPR, AST_CALL_STMT,
    AST_BINOP, AST_UNOP,
    AST_ID, AST_NUM, AST_BOOL_LIT
} AstKind;

typedef struct AstNode {
    AstKind      kind;
    char         sval[64];     /* name / value / operator */
    char         extra[64];    /* type name (for DECL_VAR), etc. */
    struct AstNode *children[AST_MAX_CHILDREN];
    int           nchildren;
} AstNode;

extern AstNode *ast_root;

/* Node creation */
AstNode *ast_new(AstKind kind);
AstNode *ast_new_s(AstKind kind, const char *sval);
AstNode *ast_new_ss(AstKind kind, const char *sval, const char *extra);
void     ast_add_child(AstNode *parent, AstNode *child);

/* Convenience constructors for expression nodes */
AstNode *ast_binop(const char *op, AstNode *left, AstNode *right);
AstNode *ast_unop(const char *op, AstNode *operand);

/* Place → AST map (populated during parsing) */
void     ast_init(void);                      /* reset map         */
void     ast_bind(const char *place, AstNode *node);
AstNode *ast_node_for(const char *place);     /* lookup or create leaf */

/* Pretty-print with tree connectors */
void     ast_print(const AstNode *root);

#endif /* AST_H */
