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
 *  Archivo  : lexer.l
 *  Desc.    : Analizador léxico (Flex): tokenización del código fuente MiniC
 * ============================================================
 */

#include "parser.tab.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int lex_token_count = 0;
#define TOK(t) do { lex_token_count++; return (t); } while (0)
%}

%option noyywrap
%option yylineno

%%

    /* --- PALABRAS CLAVE ------------------------------------------ */

"int"       { TOK(INT);    }
"bool"      { TOK(BOOL);   }
"func"      { TOK(FUNC);   }
"main"      { TOK(MAIN);   }
"if"        { TOK(IF);     }
"else"      { TOK(ELSE);   }
"while"     { TOK(WHILE);  }
"do"        { TOK(DO);     }
"for"       { TOK(FOR);    }
"read"      { TOK(READ);   }
"print"     { TOK(PRINT);  }
"return"    { TOK(RETURN); }
"true"      { TOK(TRUE);   }
"false"     { TOK(FALSE);  }

    /* --- IDENTIFICADORES Y LITERALES ----------------------------- */

[a-zA-Z_][a-zA-Z0-9_]*  { yylval.sval = strdup(yytext); TOK(ID);  }
[0-9]+                   { yylval.ival = atoi(yytext);   TOK(NUM); }

    /* --- OPERADORES COMPUESTOS ------------------------------------ */

"<="  { TOK(LE);  }
">="  { TOK(GE);  }
"=="  { TOK(EQ);  }
"!="  { TOK(NEQ); }
"&&"  { TOK(AND); }
"||"  { TOK(OR);  }

    /* --- OPERADORES Y PUNTUACION ---------------------------------- */

"+"  { TOK('+'); }
"-"  { TOK('-'); }
"*"  { TOK('*'); }
"/"  { TOK('/'); }
"<"  { TOK('<'); }
">"  { TOK('>'); }
"!"  { TOK('!'); }
"="  { TOK('='); }
";"  { TOK(';'); }
"{"  { TOK('{'); }
"}"  { TOK('}'); }
"("  { TOK('('); }
")"  { TOK(')'); }

    /* --- IGNORADOS ------------------------------------------------ */

"//"[^\n]*  { /* comentario de linea: ignorar */ }
[ \t\r\n]+  { /* espacios en blanco: ignorar  */ }

    /* --- ERROR LEXICO --------------------------------------------- */

.  {
    fprintf(stderr,
            "Error lexico en linea %d: caracter inesperado '%s'\n",
            yylineno, yytext);
}

%%
