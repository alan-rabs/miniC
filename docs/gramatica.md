# Gramática formal de MiniC (BNF)

## Programa

```bnf
programa    → decl_global* funcion* func_main

func_main   → 'func' 'main' '(' ')' bloque

decl_global → tipo ID ';'

funcion     → 'func' ID '(' ')' bloque
```

## Bloques y sentencias

```bnf
bloque      → '{' sentencia* '}'

sentencia   → decl_var
            | asignacion ';'
            | if_stmt
            | while_stmt
            | dowhile_stmt
            | for_stmt
            | llamada_func ';'
            | io_stmt
            | return_stmt
            | bloque
```

## Declaraciones y asignaciones

```bnf
decl_var    → tipo ID ';'
            | tipo ID '=' expr ';'

tipo        → 'int'
            | 'bool'

asignacion  → ID '=' expr
```

## Estructuras de control

```bnf
if_stmt     → 'if' '(' expr ')' bloque
            | 'if' '(' expr ')' bloque 'else' bloque

while_stmt  → 'while' '(' expr ')' bloque

dowhile_stmt → 'do' bloque 'while' '(' expr ')' ';'

for_stmt    → 'for' '(' for_init ';' expr ';' for_update ')' bloque

for_init    → asignacion
            | tipo ID '=' expr

for_update  → asignacion
```

## Funciones y E/S

```bnf
llamada_func → ID '(' ')'

return_stmt  → 'return' expr ';'
             | 'return' ';'

io_stmt      → 'read'  '(' ID   ')' ';'
             | 'print' '(' expr ')' ';'
```

## Expresiones (jerarquía de precedencia, mayor a menor)

```bnf
expr        → expr '||' expr_and
            | expr_and

expr_and    → expr_and '&&' expr_not
            | expr_not

expr_not    → '!' expr_not
            | expr_rel

expr_rel    → expr_arit ('<'  | '>'  | '<=' | '>=' | '==' | '!=') expr_arit
            | expr_arit

expr_arit   → expr_arit ('+' | '-') termino
            | termino

termino     → termino ('*' | '/') factor
            | factor

factor      → '(' expr ')'
            | '-' factor
            | llamada_func
            | ID
            | NUM
            | 'true'
            | 'false'
```

---

## Tabla de precedencia de operadores

| Nivel | Operador(es)              | Asociatividad | Descripción              |
|-------|---------------------------|---------------|--------------------------|
| 1 (menor) | `\|\|`              | izquierda     | OR lógico                |
| 2     | `&&`                      | izquierda     | AND lógico               |
| 3     | `!`                       | derecha       | NOT lógico (unario)      |
| 4     | `<` `>` `<=` `>=` `==` `!=` | izquierda  | Relacionales             |
| 5     | `+` `-`                   | izquierda     | Aditivos                 |
| 6     | `*` `/`                   | izquierda     | Multiplicativos          |
| 7 (mayor) | `-` unario          | derecha       | Negación aritmética      |
| 8     | `( expr )`                | —             | Agrupación               |

---

## Tokens del lenguaje

### Palabras clave
`int` `bool` `func` `main` `if` `else` `while` `do` `for` `read` `print` `return` `true` `false`

### Identificadores
Patrón: `[a-zA-Z_][a-zA-Z0-9_]*`

### Literales enteros
Patrón: `[0-9]+`

### Operadores
| Categoría      | Símbolos                    |
|----------------|-----------------------------|
| Aritmético     | `+` `-` `*` `/`             |
| Relacional     | `<` `>` `<=` `>=` `==` `!=` |
| Lógico         | `&&` `\|\|` `!`             |
| Asignación     | `=`                         |

### Delimitadores
`;` `{` `}` `(` `)`

### Comentarios
`// texto hasta fin de línea` (ignorados por el compilador)
