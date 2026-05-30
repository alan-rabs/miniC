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
 *  Archivo  : ast.c
 *  Desc.    : Construcción e impresión con conectores del árbol sintáctico abstracto
 * ============================================================
 */
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

AstNode *ast_root = NULL;

/* ── Node creation ─────────────────────────────────────────── */

AstNode *ast_new(AstKind kind) {
    AstNode *n = calloc(1, sizeof(AstNode));
    if (!n) { fprintf(stderr, "ast: out of memory\n"); exit(1); }
    n->kind = kind;
    return n;
}

AstNode *ast_new_s(AstKind kind, const char *sval) {
    AstNode *n = ast_new(kind);
    if (sval) strncpy(n->sval, sval, sizeof(n->sval) - 1);
    return n;
}

AstNode *ast_new_ss(AstKind kind, const char *sval, const char *extra) {
    AstNode *n = ast_new_s(kind, sval);
    if (extra) strncpy(n->extra, extra, sizeof(n->extra) - 1);
    return n;
}

void ast_add_child(AstNode *parent, AstNode *child) {
    if (!parent || !child) return;
    if (parent->nchildren >= AST_MAX_CHILDREN) {
        fprintf(stderr, "ast: too many children\n");
        return;
    }
    parent->children[parent->nchildren++] = child;
}

AstNode *ast_binop(const char *op, AstNode *left, AstNode *right) {
    AstNode *n = ast_new_s(AST_BINOP, op);
    ast_add_child(n, left);
    ast_add_child(n, right);
    return n;
}

AstNode *ast_unop(const char *op, AstNode *operand) {
    AstNode *n = ast_new_s(AST_UNOP, op);
    ast_add_child(n, operand);
    return n;
}

/* ── Place → AST map ───────────────────────────────────────── */

#define PMAP_SZ 1024

static struct { char place[64]; AstNode *node; } pmap[PMAP_SZ];
static int pmap_count = 0;

void ast_init(void) {
    pmap_count = 0;
    ast_root   = ast_new(AST_PROGRAM);
}

void ast_bind(const char *place, AstNode *node) {
    if (!place || !*place) return;
    for (int i = 0; i < pmap_count; i++) {
        if (strcmp(pmap[i].place, place) == 0) {
            pmap[i].node = node;
            return;
        }
    }
    if (pmap_count < PMAP_SZ) {
        strncpy(pmap[pmap_count].place, place, 63);
        pmap[pmap_count].node = node;
        pmap_count++;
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

AstNode *ast_node_for(const char *place) {
    if (!place || !*place) return ast_new_s(AST_ID, "?");
    /* Check map first */
    for (int i = 0; i < pmap_count; i++) {
        if (strcmp(pmap[i].place, place) == 0)
            return pmap[i].node;
    }
    /* Heuristics: number literal or variable */
    if (is_number(place)) return ast_new_s(AST_NUM, place);
    return ast_new_s(AST_ID, place);
}

/* ── Pretty-print ──────────────────────────────────────────── */

static const char *ast_label(const AstNode *n) {
    static char buf[128];
    switch (n->kind) {
    case AST_PROGRAM:    return "PROGRAM";
    case AST_FUNC_DECL:  snprintf(buf,sizeof(buf),"FUNC %s", n->sval); return buf;
    case AST_BLOCK:      return "BLOCK";
    case AST_IF_STMT:    return "IF";
    case AST_WHILE_STMT: return "WHILE";
    case AST_DOWHILE_STMT: return "DO-WHILE";
    case AST_FOR_STMT:   return "FOR";
    case AST_ASSIGN:     snprintf(buf,sizeof(buf),"ASSIGN %s", n->sval); return buf;
    case AST_DECL_VAR:   snprintf(buf,sizeof(buf),"DECL_VAR %s %s", n->extra, n->sval); return buf;
    case AST_RETURN_STMT: return "RETURN";
    case AST_PRINT_STMT: return "PRINT";
    case AST_READ_STMT:  snprintf(buf,sizeof(buf),"READ %s", n->sval); return buf;
    case AST_CALL_EXPR:  snprintf(buf,sizeof(buf),"CALL %s", n->sval); return buf;
    case AST_CALL_STMT:  snprintf(buf,sizeof(buf),"CALL %s", n->sval); return buf;
    case AST_BINOP:      snprintf(buf,sizeof(buf),"BINOP %s", n->sval); return buf;
    case AST_UNOP:       snprintf(buf,sizeof(buf),"UNOP %s", n->sval); return buf;
    case AST_ID:         snprintf(buf,sizeof(buf),"ID %s", n->sval); return buf;
    case AST_NUM:        snprintf(buf,sizeof(buf),"NUM %s", n->sval); return buf;
    case AST_BOOL_LIT:   snprintf(buf,sizeof(buf),"BOOL %s", n->sval); return buf;
    default:             return "?";
    }
}

static void print_node(const AstNode *n, const char *prefix, int is_last) {
    if (!n) return;
    char new_prefix[512];
    printf("%s%s%s\n", prefix, is_last ? "└── " : "├── ", ast_label(n));
    snprintf(new_prefix, sizeof(new_prefix), "%s%s", prefix,
             is_last ? "    " : "│   ");
    for (int i = 0; i < n->nchildren; i++)
        print_node(n->children[i], new_prefix, i == n->nchildren - 1);
}

void ast_print(const AstNode *root) {
    if (!root) { printf("(AST vacio)\n"); return; }
    printf("%s\n", ast_label(root));
    for (int i = 0; i < root->nchildren; i++)
        print_node(root->children[i], "", i == root->nchildren - 1);
}
