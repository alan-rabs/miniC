%{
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
 *  Archivo  : parser.y
 *  Desc.    : Analizador sintáctico (Bison): gramática LALR(1), construcción del AST e IR
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtable.h"
#include "codegen.h"
#include "ast.h"
#include "typecheck.h"

extern int yylineno;
int  yylex(void);
void yyerror(const char *s);

/* Estado estático para for_stmt (soporta un nivel de anidamiento) */
static char *for_l_cond = NULL;
static char *for_l_fin  = NULL;
static char *for_l_step = NULL;
static char *for_l_body = NULL;

/* ── AST build state ─────────────────────────────────────── */
static AstNode *ast_cur_fn = NULL;   /* función en curso */

/* Block stack: sentencias se acumulan en bstack[btop-1] */
#define BSTACK_SZ 64
static AstNode *bstack[BSTACK_SZ];
static int      btop = 0;
#define BPUSH(n) do { if (btop < BSTACK_SZ) bstack[btop++] = (n); } while(0)
#define BPOP()   (btop > 0 ? bstack[--btop] : NULL)

/* Condition stack: nodos AST de condiciones para if/while/for anidados */
#define CSTACK_SZ 16
static AstNode *cstack[CSTACK_SZ];
static int      ctop = 0;
%}

/* ── Unión de valores semánticos ────────────────────────── */
%union {
    int          ival;    /* NUM, tipo, índice de instrucción */
    char        *sval;    /* lexema de ID */
    char        *place;   /* temporal o nombre de variable */
    struct AstNode *node; /* nodo AST */
}

/* ── Tokens con valor ───────────────────────────────────── */
%token <ival> NUM
%token <sval> ID

/* ── Palabras clave ─────────────────────────────────────── */
%token INT BOOL FUNC MAIN
%token IF ELSE WHILE DO FOR
%token READ PRINT RETURN
%token TRUE FALSE

/* ── Operadores multi-carácter ──────────────────────────── */
%token LE GE EQ NEQ AND OR

/* ── Token virtual para resolver dangling-else ──────────── */
%token LOWER_THAN_ELSE

/* ── Precedencia (de menor a mayor) ─────────────────────── */
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE
%left  OR
%left  AND
%right '!'
%nonassoc '<' '>' LE GE EQ NEQ
%left  '+' '-'
%left  '*' '/'
%right UMINUS

/* ── Tipos de reglas ────────────────────────────────────── */
%type <ival>  tipo if_cond
%type <place> expr expr_and expr_not expr_rel expr_arit termino factor llamada_func
%type <node>  bloque sentencias sentencia
%type <node>  decl_var io_stmt return_stmt asignacion
%type <node>  if_stmt while_stmt dowhile_stmt for_stmt for_init

%start programa

%%

/* ══════════════════════════════════════════════════════════
   PROGRAMA
   ══════════════════════════════════════════════════════════ */

programa
    : decl_globals funciones func_main
        {
            fprintf(stderr, "[parser] Programa MiniC parseado correctamente.\n");
            sym_print();
        }
    ;

decl_globals
    : /* vacío */
    | decl_globals decl_global
    ;

decl_global
    : tipo ID ';'
        {
            sym_insert($2, (VarType)$1, 0);
            fprintf(stderr, "[parser] Global '%s' (%s) en scope %d.\n",
                   $2, $1 == TYPE_INT ? "int" : "bool",
                   sym_current_scope());
            /* AST: agregar declaración global al nodo PROGRAM */
            if (ast_root) {
                AstNode *gn = ast_new_ss(AST_DECL_VAR, $2,
                                         $1 == TYPE_INT ? "int" : "bool");
                ast_add_child(ast_root, gn);
            }
            free($2);
        }
    ;

funciones
    : /* vacío */
    | funciones funcion
    ;

/* ══════════════════════════════════════════════════════════
   FUNCIONES  —  emit label al entrar, return al salir
   ══════════════════════════════════════════════════════════ */

funcion
    : FUNC ID '(' ')'
        {
            sym_insert($2, TYPE_FUNC, 1);
            fprintf(stderr, "[parser] Funcion '%s' (scope %d).\n",
                   $2, sym_current_scope());
            emit("label", "", "", $2);
            /* AST: crear nodo FUNC_DECL y adjuntarlo al PROGRAM */
            ast_cur_fn = ast_new_s(AST_FUNC_DECL, $2);
            ast_add_child(ast_root, ast_cur_fn);
            free($2);
        }
      bloque
        {
            emit("return", "", "", "");
            /* AST: el bloque es el cuerpo de la función */
            ast_add_child(ast_cur_fn, $6);
            fprintf(stderr, "[parser] Fin de funcion.\n");
        }
    ;

func_main
    : FUNC MAIN '(' ')'
        {
            sym_insert("main", TYPE_FUNC, 1);
            fprintf(stderr, "[parser] Funcion 'main' (scope %d).\n",
                   sym_current_scope());
            emit("label", "", "", "main");
            /* AST */
            ast_cur_fn = ast_new_s(AST_FUNC_DECL, "main");
            ast_add_child(ast_root, ast_cur_fn);
        }
      bloque
        {
            emit("return", "", "", "");
            ast_add_child(ast_cur_fn, $6);
            fprintf(stderr, "[parser] Fin de 'main'.\n");
        }
    ;

/* ══════════════════════════════════════════════════════════
   BLOQUES Y SENTENCIAS
   ══════════════════════════════════════════════════════════ */

bloque
    : '{'
        {
            sym_enter_scope();
            BPUSH(ast_new(AST_BLOCK));
        }
      sentencias '}'
        {
            sym_exit_scope();
            $$ = BPOP();
        }
    ;

sentencias
    : /* vacío */
        { $$ = NULL; }
    | sentencias sentencia
        {
            if ($2 && btop > 0)
                ast_add_child(bstack[btop - 1], $2);
            $$ = NULL;
        }
    ;

sentencia
    : decl_var           { $$ = $1; }
    | asignacion ';'     { $$ = $1; }
    | if_stmt            { $$ = $1; }
    | while_stmt         { $$ = $1; }
    | dowhile_stmt       { $$ = $1; }
    | for_stmt           { $$ = $1; }
    | llamada_func ';'   { $$ = ast_node_for($1); }
    | io_stmt            { $$ = $1; }
    | return_stmt        { $$ = $1; }
    | bloque             { $$ = $1; }
    | error ';'
        { yyerrok; printf("[parser] Recuperado de error sintactico.\n"); $$ = NULL; }
    ;

/* ══════════════════════════════════════════════════════════
   DECLARACIONES Y TIPOS
   ══════════════════════════════════════════════════════════ */

decl_var
    : tipo ID ';'
        {
            sym_insert($2, (VarType)$1, 0);
            fprintf(stderr, "[parser] Var '%s' (%s) scope=%d.\n",
                   $2, $1 == TYPE_INT ? "int" : "bool",
                   sym_current_scope());
            $$ = ast_new_ss(AST_DECL_VAR, $2, $1 == TYPE_INT ? "int" : "bool");
            free($2);
        }
    | tipo ID '=' expr ';'
        {
            sym_insert($2, (VarType)$1, 0);
            fprintf(stderr, "[parser] Var '%s' (%s) con inicializador.\n",
                   $2, $1 == TYPE_INT ? "int" : "bool");
            tc_check_assign($2, $4, yylineno);
            emit("=", $4, "", $2);
            $$ = ast_new_ss(AST_DECL_VAR, $2, $1 == TYPE_INT ? "int" : "bool");
            ast_add_child($$, ast_node_for($4));
            free($2);
        }
    ;

tipo
    : INT   { $$ = TYPE_INT;  }
    | BOOL  { $$ = TYPE_BOOL; }
    ;

/* ══════════════════════════════════════════════════════════
   ASIGNACIÓN
   ══════════════════════════════════════════════════════════ */

asignacion
    : ID '=' expr
        {
            if (!sym_lookup($1))
                fprintf(stderr,
                    "Error semantico en linea %d: '%s' no declarada\n",
                    yylineno, $1);
            tc_check_assign($1, $3, yylineno);
            emit("=", $3, "", $1);
            $$ = ast_new_s(AST_ASSIGN, $1);
            ast_add_child($$, ast_node_for($3));
            free($1);
        }
    ;

/* ══════════════════════════════════════════════════════════
   ESTRUCTURAS DE CONTROL
   ══════════════════════════════════════════════════════════ */

/*
 * if_cond  —  nonterminal auxiliar que factoriza el prefijo común de
 * ambas variantes de IF.  Guarda la condición en el cstack para el AST.
 */
if_cond
    : IF '(' expr ')'
        {
            tc_check_condition($3, yylineno);
            if (ctop < CSTACK_SZ) cstack[ctop++] = ast_node_for($3);
            $$ = next_instr();
            emit("iffalse_goto", $3, "", "");
        }
    ;

if_stmt
    : if_cond bloque  %prec LOWER_THAN_ELSE
        {
            char *l_fin = gen_label();
            strncpy(code[$1].result, l_fin, NAME_SZ - 1);
            emit("label", "", "", l_fin);
            /* AST */
            AstNode *cond = ctop > 0 ? cstack[--ctop] : NULL;
            $$ = ast_new(AST_IF_STMT);
            if (cond) ast_add_child($$, cond);
            ast_add_child($$, $2);
        }

    | if_cond bloque ELSE
        {
            char *l_else = gen_label();
            $<ival>$ = next_instr();
            emit("goto", "", "", "");
            emit("label", "", "", l_else);
            strncpy(code[$1].result, l_else, NAME_SZ - 1);
        }
      bloque
        {
            char *l_fin = gen_label();
            strncpy(code[$<ival>4].result, l_fin, NAME_SZ - 1);
            emit("label", "", "", l_fin);
            /* AST */
            AstNode *cond = ctop > 0 ? cstack[--ctop] : NULL;
            $$ = ast_new(AST_IF_STMT);
            if (cond) ast_add_child($$, cond);
            ast_add_child($$, $2);   /* bloque then */
            ast_add_child($$, $5);   /* bloque else */
        }
    ;

/*
 * WHILE
 *   $3=mid1(l_ini)  $4=expr  $6=mid2(iffalse_idx)  $7=bloque
 */
while_stmt
    : WHILE '('
        {
            char *l_ini = gen_label();
            emit("label", "", "", l_ini);
            $<place>$ = l_ini;
        }
      expr ')'
        {
            tc_check_condition($4, yylineno);
            if (ctop < CSTACK_SZ) cstack[ctop++] = ast_node_for($4);
            $<ival>$ = next_instr();
            emit("iffalse_goto", $4, "", "");
        }
      bloque
        {
            char *l_fin = gen_label();
            emit("goto", "", "", $<place>3);
            strncpy(code[$<ival>6].result, l_fin, NAME_SZ - 1);
            emit("label", "", "", l_fin);
            /* AST */
            AstNode *cond = ctop > 0 ? cstack[--ctop] : NULL;
            $$ = ast_new(AST_WHILE_STMT);
            if (cond) ast_add_child($$, cond);
            ast_add_child($$, $7);
        }
    ;

/*
 * DO-WHILE
 *   $2=mid(l_ini)  $3=bloque  $6=expr
 */
dowhile_stmt
    : DO
        {
            char *l_ini = gen_label();
            emit("label", "", "", l_ini);
            $<place>$ = l_ini;
        }
      bloque WHILE '(' expr ')' ';'
        {
            tc_check_condition($6, yylineno);
            emit("if_goto", $6, "", $<place>2);
            /* AST */
            $$ = ast_new(AST_DOWHILE_STMT);
            ast_add_child($$, $3);              /* cuerpo */
            ast_add_child($$, ast_node_for($6)); /* condición */
        }
    ;

/*
 * FOR
 *   $3=mid_scope  $4=for_init  $6=mid_cond(l_cond)
 *   $7=expr(cond) $9=mid_step  $10=asignacion(step)
 *   $12=mid_body  $13=bloque
 */
for_stmt
    : FOR '('
        { sym_enter_scope(); }
      for_init ';'
        {
            for_l_cond = gen_label();
            emit("label", "", "", for_l_cond);
        }
      expr ';'
        {
            for_l_fin  = gen_label();
            for_l_step = gen_label();
            for_l_body = gen_label();
            tc_check_condition($7, yylineno);
            if (ctop < CSTACK_SZ) cstack[ctop++] = ast_node_for($7);
            emit("iffalse_goto", $7, "", for_l_fin);
            emit("goto", "", "", for_l_body);
            emit("label", "", "", for_l_step);
        }
      asignacion ')'
        {
            emit("goto", "", "", for_l_cond);
            emit("label", "", "", for_l_body);
        }
      bloque
        {
            sym_exit_scope();
            emit("goto", "", "", for_l_step);
            emit("label", "", "", for_l_fin);
            /* AST */
            AstNode *cond = ctop > 0 ? cstack[--ctop] : NULL;
            $$ = ast_new(AST_FOR_STMT);
            if ($4)   ast_add_child($$, $4);    /* init */
            if (cond) ast_add_child($$, cond);  /* condición */
            if ($10)  ast_add_child($$, $10);   /* step */
            ast_add_child($$, $13);             /* cuerpo */
        }
    ;

for_init
    : asignacion
        { $$ = $1; }
    | tipo ID '=' expr
        {
            sym_insert($2, (VarType)$1, 0);
            fprintf(stderr, "[parser] for-init: var '%s' (%s).\n",
                   $2, $1 == TYPE_INT ? "int" : "bool");
            emit("=", $4, "", $2);
            $$ = ast_new_ss(AST_DECL_VAR, $2, $1 == TYPE_INT ? "int" : "bool");
            ast_add_child($$, ast_node_for($4));
            free($2);
        }
    ;

/* ══════════════════════════════════════════════════════════
   LLAMADA A FUNCIÓN, RETORNO Y E/S
   ══════════════════════════════════════════════════════════ */

llamada_func
    : ID '(' ')'
        {
            if (!sym_lookup($1))
                fprintf(stderr,
                    "Error semantico en linea %d: funcion '%s' no declarada\n",
                    yylineno, $1);
            char *t = gen_temp();
            emit("call", $1, "", t);
            ast_bind(t, ast_new_s(AST_CALL_EXPR, $1));
            tc_bind(t, TYPE_UNKNOWN);
            free($1);
            $$ = t;
        }
    ;

return_stmt
    : RETURN expr ';'
        {
            emit("return", $2, "", "");
            $$ = ast_new(AST_RETURN_STMT);
            ast_add_child($$, ast_node_for($2));
        }
    | RETURN ';'
        {
            emit("return", "", "", "");
            $$ = ast_new(AST_RETURN_STMT);
        }
    ;

io_stmt
    : READ '(' ID ')' ';'
        {
            Symbol *s = sym_lookup($3);
            if (!s)
                fprintf(stderr,
                    "Error semantico en linea %d: '%s' no declarada\n",
                    yylineno, $3);
            emit("read", "", "", s ? s->name : $3);
            $$ = ast_new_s(AST_READ_STMT, $3);
            free($3);
        }
    | PRINT '(' expr ')' ';'
        {
            emit("print", $3, "", "");
            $$ = ast_new(AST_PRINT_STMT);
            ast_add_child($$, ast_node_for($3));
        }
    ;

/* ══════════════════════════════════════════════════════════
   EXPRESIONES
   ══════════════════════════════════════════════════════════ */

/* OR con cortocircuito */
expr
    : expr OR
        { $<ival>$ = next_instr(); emit("if_goto", $1, "", ""); }
      expr_and
        {
            char *t      = gen_temp();
            char *l_true = gen_label();
            char *l_end  = gen_label();

            int idx_right    = next_instr();
            emit("if_goto", $4, "", "");

            emit("=", "0", "", t);
            int idx_goto_end = next_instr();
            emit("goto", "", "", "");

            emit("label", "", "", l_true);
            emit("=", "1", "", t);
            emit("label", "", "", l_end);

            strncpy(code[$<ival>3].result, l_true, NAME_SZ - 1);
            strncpy(code[idx_right].result, l_true, NAME_SZ - 1);
            strncpy(code[idx_goto_end].result, l_end, NAME_SZ - 1);

            tc_check_logical("||", $1, $4, yylineno);
            tc_bind(t, TYPE_BOOL);
            ast_bind(t, ast_binop("||", ast_node_for($1), ast_node_for($4)));
            $$ = t;
        }
    | expr_and { $$ = $1; }
    ;

/* AND con cortocircuito */
expr_and
    : expr_and AND
        { $<ival>$ = next_instr(); emit("iffalse_goto", $1, "", ""); }
      expr_not
        {
            char *t       = gen_temp();
            char *l_false = gen_label();
            char *l_end   = gen_label();

            int idx_right    = next_instr();
            emit("iffalse_goto", $4, "", "");

            emit("=", "1", "", t);
            int idx_goto_end = next_instr();
            emit("goto", "", "", "");

            emit("label", "", "", l_false);
            emit("=", "0", "", t);
            emit("label", "", "", l_end);

            strncpy(code[$<ival>3].result, l_false, NAME_SZ - 1);
            strncpy(code[idx_right].result, l_false, NAME_SZ - 1);
            strncpy(code[idx_goto_end].result, l_end, NAME_SZ - 1);

            tc_check_logical("&&", $1, $4, yylineno);
            tc_bind(t, TYPE_BOOL);
            ast_bind(t, ast_binop("&&", ast_node_for($1), ast_node_for($4)));
            $$ = t;
        }
    | expr_not { $$ = $1; }
    ;

expr_not
    : '!' expr_not
        {
            char *t = gen_temp();
            emit("!", $2, "", t);
            tc_check_not($2, yylineno);
            tc_bind(t, TYPE_BOOL);
            ast_bind(t, ast_unop("!", ast_node_for($2)));
            $$ = t;
        }
    | expr_rel { $$ = $1; }
    ;

expr_rel
    : expr_arit '<'  expr_arit
        { char *t=gen_temp(); emit("<",  $1,$3,t); tc_bind(t,TYPE_BOOL); ast_bind(t,ast_binop("<",  ast_node_for($1),ast_node_for($3))); $$=t; }
    | expr_arit '>'  expr_arit
        { char *t=gen_temp(); emit(">",  $1,$3,t); tc_bind(t,TYPE_BOOL); ast_bind(t,ast_binop(">",  ast_node_for($1),ast_node_for($3))); $$=t; }
    | expr_arit LE   expr_arit
        { char *t=gen_temp(); emit("<=", $1,$3,t); tc_bind(t,TYPE_BOOL); ast_bind(t,ast_binop("<=", ast_node_for($1),ast_node_for($3))); $$=t; }
    | expr_arit GE   expr_arit
        { char *t=gen_temp(); emit(">=", $1,$3,t); tc_bind(t,TYPE_BOOL); ast_bind(t,ast_binop(">=", ast_node_for($1),ast_node_for($3))); $$=t; }
    | expr_arit EQ   expr_arit
        { char *t=gen_temp(); emit("==", $1,$3,t); tc_bind(t,TYPE_BOOL); ast_bind(t,ast_binop("==", ast_node_for($1),ast_node_for($3))); $$=t; }
    | expr_arit NEQ  expr_arit
        { char *t=gen_temp(); emit("!=", $1,$3,t); tc_bind(t,TYPE_BOOL); ast_bind(t,ast_binop("!=", ast_node_for($1),ast_node_for($3))); $$=t; }
    | expr_arit
        { $$ = $1; }
    ;

expr_arit
    : expr_arit '+' termino
        {
            char *t = gen_temp();
            emit("+", $1, $3, t);
            tc_check_arith("+", $1, $3, yylineno);
            tc_bind(t, TYPE_INT);
            ast_bind(t, ast_binop("+", ast_node_for($1), ast_node_for($3)));
            $$ = t;
        }
    | expr_arit '-' termino
        {
            char *t = gen_temp();
            emit("-", $1, $3, t);
            tc_check_arith("-", $1, $3, yylineno);
            tc_bind(t, TYPE_INT);
            ast_bind(t, ast_binop("-", ast_node_for($1), ast_node_for($3)));
            $$ = t;
        }
    | termino
        { $$ = $1; }
    ;

termino
    : termino '*' factor
        {
            char *t = gen_temp();
            emit("*", $1, $3, t);
            tc_check_arith("*", $1, $3, yylineno);
            tc_bind(t, TYPE_INT);
            ast_bind(t, ast_binop("*", ast_node_for($1), ast_node_for($3)));
            $$ = t;
        }
    | termino '/' factor
        {
            char *t = gen_temp();
            emit("/", $1, $3, t);
            tc_check_arith("/", $1, $3, yylineno);
            tc_bind(t, TYPE_INT);
            ast_bind(t, ast_binop("/", ast_node_for($1), ast_node_for($3)));
            $$ = t;
        }
    | factor
        { $$ = $1; }
    ;

factor
    : '(' expr ')'
        { $$ = $2; }
    | '-' factor  %prec UMINUS
        {
            char *t = gen_temp();
            emit("neg", $2, "", t);
            tc_bind(t, TYPE_INT);
            ast_bind(t, ast_unop("neg", ast_node_for($2)));
            $$ = t;
        }
    | llamada_func
        { $$ = $1; }
    | ID
        {
            Symbol *s = sym_lookup($1);
            if (!s)
                fprintf(stderr,
                    "Error semantico en linea %d: '%s' no declarada\n",
                    yylineno, $1);
            $$ = s ? s->name : "?";
            free($1);
        }
    | NUM
        {
            $$ = lit_str($1);
            tc_bind($$, TYPE_INT);
        }
    | TRUE
        {
            char *t = gen_temp();
            emit("=", "1", "", t);
            tc_bind(t, TYPE_BOOL);
            ast_bind(t, ast_new_s(AST_BOOL_LIT, "true"));
            $$ = t;
        }
    | FALSE
        {
            char *t = gen_temp();
            emit("=", "0", "", t);
            tc_bind(t, TYPE_BOOL);
            ast_bind(t, ast_new_s(AST_BOOL_LIT, "false"));
            $$ = t;
        }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Error sintactico en linea %d: %s\n", yylineno, s);
}
