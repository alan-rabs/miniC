# Compilador MiniC
> Proyecto Final — Compiladores | Facultad de Ingeniería, UNAM | 2026-2

**Profesor:** M. en C. Manuel Enrique Castañeda Castañeda

**Equipo:**
- Aguilar Bustillos Alan
- De Los Santos Vera Karlos
- Gomez Varela Daniel Imanol

---

## Requisitos del sistema

| Herramienta | Versión mínima | Para qué se usa |
|-------------|---------------|-----------------|
| `gcc`       | 9.0           | Compilar el código fuente del compilador |
| `flex`      | 2.6           | Generar el analizador léxico desde `lexer.l` |
| `bison`     | 3.0           | Generar el analizador sintáctico desde `parser.y` |
| `make`      | 4.0           | Automatizar la compilación del proyecto |

---

## Instalación en un paso

### Linux / macOS

El script `install.sh` detecta tu sistema operativo, instala las dependencias si faltan, compila el proyecto y verifica que los 6 tests pasen:

```bash
# Linux (Ubuntu/Debian/Arch) o macOS
bash install.sh
```

El script soporta:
- **Ubuntu / Debian / WSL**: usa `apt-get`
- **Arch Linux / Manjaro**: usa `pacman`
- **Fedora**: usa `dnf`
- **macOS**: usa `brew` (requiere [Homebrew](https://brew.sh))

### Windows 10 / 11 (con WSL)

El script `install.bat` detecta automáticamente la ruta del proyecto, verifica que WSL esté disponible, instala las dependencias dentro de WSL, compila el proyecto y ejecuta los tests:

```batch
:: Desde el Explorador de archivos: doble clic en install.bat
:: Desde cmd o PowerShell:
install.bat
```

**Requisito:** WSL 2 con una distribución Ubuntu instalada. Si aún no tienes WSL:

```powershell
# Abre PowerShell como Administrador y ejecuta:
wsl --install
# Reinicia el equipo y vuelve a ejecutar install.bat
```

Lo que hace `install.bat` paso a paso:
1. Detecta la ruta del proyecto y la convierte al formato WSL (`/mnt/c/...`)
2. Verifica que WSL esté disponible — muestra instrucciones detalladas si no lo está
3. Instala `flex`, `bison`, `gcc` y `make` dentro de WSL vía `apt-get`
4. Compila el proyecto con `make` dentro de WSL
5. Verifica que el ejecutable `minic` fue creado
6. Ejecuta la suite de pruebas `demo.sh` (6/6 tests)

---

## Compilación manual (alternativa)

Si prefieres no usar `install.sh`:

```bash
# 1. Instalar dependencias (Ubuntu/Debian/WSL)
sudo apt-get install -y gcc flex bison make

# 2. Entrar al directorio del proyecto
cd compilador-minic

# 3. Compilar
make

# 4. Verificar
./minic --version 2>/dev/null || echo "Compilador listo"
```

---

## Uso del compilador

| Comando | Descripción |
|---------|-------------|
| `./minic prog.mc` | Muestra el AST, IR antes/después de optimizar y estadísticas |
| `./minic -run prog.mc` | Ejecuta el programa en la máquina virtual |
| `./minic -opt -run prog.mc` | Optimiza el IR y luego ejecuta |
| `echo "5" \| ./minic -run prog.mc` | Ejecuta con entrada por stdin |
| `make demo` | Corre la suite completa de 6 tests |
| `make clean` | Elimina el ejecutable y archivos generados |
| `make format` | Formatea `src/*.c` y `src/*.h` con clang-format |

---

## Ejecutar las pruebas

```bash
bash demo.sh
```

Output esperado (6/6 tests):

```
==================================================
         MiniC Compiler — Demo de pruebas
==================================================
[1/6] test_aritmetica    → esperado: 15             → obtenido: 15             ✓
[2/6] test_booleanos     → esperado: 1 2            → obtenido: 1 2            ✓
[3/6] test_control       → esperado: 1 0 1 2 0      → obtenido: 1 0 1 2 0      ✓
[4/6] test_funciones     → esperado: 110            → obtenido: 110            ✓
[5/6] test_final         → esperado: 1              → obtenido: 1              ✓
[6/6] test_recursivo     → esperado: 120            → obtenido: 120            ✓
==================================================
=== Resultado: 6/6 tests pasados ===
==================================================
```

---

## Estructura del proyecto

```
compilador-minic/
├── Makefile                  — Reglas de compilación y targets auxiliares
├── demo.sh                   — Suite de pruebas automática (6 tests)
├── install.sh                — Instalación automática con detección de OS
├── docs/
│   └── README.md             — Este archivo
├── src/
│   ├── lexer.l               — Analizador léxico (Flex)
│   ├── parser.y              — Analizador sintáctico (Bison) + generación de IR y AST
│   ├── symtable.h / .c       — Tabla de símbolos con scopes anidados
│   ├── codegen.h  / .c       — Generador de código intermedio de tres direcciones
│   ├── ast.h      / .c       — Árbol sintáctico abstracto (AST)
│   ├── typecheck.h / .c      — Verificación de tipos y advertencias
│   ├── optimizer.h / .c      — Optimizador de código intermedio (3 pasadas)
│   ├── vmgen.h    / .c       — Traductor IR → bytecode de la VM
│   ├── vm.h       / .c       — Máquina virtual de pila
│   └── main.c                — Punto de entrada: orquesta todas las fases
└── tests/
    ├── test_aritmetica.mc    — Operaciones aritméticas básicas
    ├── test_booleanos.mc     — Expresiones booleanas y operadores lógicos
    ├── test_control.mc       — while, if-else, for, do-while anidados
    ├── test_funciones.mc     — Declaración y llamada de funciones
    ├── test_final.mc         — Integración: función con for y if
    └── test_recursivo.mc     — Recursividad: factorial con variable global
```

---

## Arquitectura del compilador

```
Código fuente (.mc)
        │
        ▼
┌───────────────────────────────────────────┐
│  FASE 1 — Análisis Léxico   (lexer.l)     │
│  Flex — tokens: keywords, IDs, NUMs, ops  │
└──────────────────┬────────────────────────┘
                   │  flujo de tokens
                   ▼
┌───────────────────────────────────────────┐
│  FASE 2 — Análisis Sintáctico (parser.y)  │
│  Bison LALR(1) — gramática, acciones sem. │
└──────┬────────────────────┬───────────────┘
       │ inserta símbolos   │ construye nodos
       ▼                    ▼
┌─────────────┐   ┌─────────────────────────┐
│  symtable   │   │  FASE 3 — AST           │
│  typecheck  │   │  (ast.c)                │
└─────────────┘   └────────────┬────────────┘
                               │ emite instrucciones
                               ▼
                  ┌─────────────────────────┐
                  │  FASE 4 — IR 3-Dir.     │
                  │  (codegen.c)            │
                  │  t0 = x + y * 2         │
                  └────────────┬────────────┘
                               │
                               ▼
                  ┌─────────────────────────┐
                  │  FASE 5 — Optimizador   │
                  │  (optimizer.c)          │
                  │  · Plegado constantes   │
                  │  · Código muerto        │
                  │  · Gotos redundantes    │
                  └────────────┬────────────┘
                               │
                               ▼
                  ┌─────────────────────────┐
                  │  FASE 6 — Generación VM │
                  │  (vmgen.c)              │
                  │  IR → instrucciones     │
                  │       de pila           │
                  └────────────┬────────────┘
                               │
                               ▼
                  ┌─────────────────────────┐
                  │  FASE 7 — Máquina Virt. │
                  │  (vm.c)                 │
                  │  Stack-based, 1024 ints │
                  └────────────┬────────────┘
                               │
                               ▼
                          Output / stdout
```

---

## Descripción de módulos

| Archivo | Responsabilidad |
|---------|-----------------|
| `lexer.l` | Tokenización del código fuente MiniC con Flex. Reconoce 14 palabras clave, identificadores, literales enteros, operadores compuestos (`<=`, `==`, `&&`, etc.) y comentarios de línea `//`. Mantiene `lex_token_count` y `yylineno`. |
| `parser.y` | Gramática LALR(1) en Bison. Implementa: backpatching para saltos de control de flujo, cortocircuito booleano para `&&`/`\|\|`, resolución del dangling-else, construcción del AST durante el parseo y llamadas al typecheck. |
| `symtable.c` | Tabla de símbolos con scopes anidados (nivel 0 = global, 1+ = local). Detecta declaraciones duplicadas, variables no declaradas y proporciona punteros estables a nombres para uso en el IR. |
| `codegen.c` | Emite instrucciones IR de tres direcciones `(op, arg1, arg2, result)`. Pools estáticos de temporales `t0..tN`, etiquetas `L0..LN` y literales. Implementa backpatching con `PatchList`. |
| `ast.c` | Construye el AST durante el parseo usando un block-stack para sentencias y un condition-stack para ifs/whiles anidados. Imprime el árbol con conectores `├──` y `└──`. |
| `typecheck.c` | Verifica tipos en asignaciones, operaciones aritméticas, lógicas y condiciones. Distingue errores (incompatibilidad de tipo) de advertencias (uso de int donde se espera bool). |
| `optimizer.c` | Tres pasadas sobre el IR: (1) propagación y plegado de constantes, (2) eliminación de código muerto en temporales, (3) eliminación de `goto L; L:` redundantes. |
| `vmgen.c` | Traduce instrucciones IR a bytecode de pila: cada instrucción de 3 dir. se convierte en una secuencia de `PUSH`/`LOAD`/`OP`/`STORE`. |
| `vm.c` | Máquina virtual de pila con stack de 1024 enteros, tabla plana de variables, call stack de 64 niveles y ejecución que comienza en la etiqueta `main`. |
| `main.c` | Punto de entrada. Procesa flags `-run` y `-opt`, orquesta todas las fases, imprime el AST y las estadísticas del compilador. |

---

## Ejemplos de programas MiniC

### Ejemplo 1 — Aritmética básica

```c
// Output: 15
func main() {
    int x;
    int y;
    int z;
    x = 10;
    y = 3;
    z = x + y * 2 - 1;   /* z = 10 + 6 - 1 = 15 */
    print(z);
}
```

```bash
./minic -run tests/test_aritmetica.mc
# → 15
```

### Ejemplo 2 — Control de flujo con booleanos

```c
// Output: 1  2
func main() {
    bool a;
    bool b;
    bool c;
    a = true;
    b = false;
    c = a && !b;
    if (c || a) {
        print(1);
    } else {
        print(0);
    }
    if (!(a == b)) {
        print(2);
    }
}
```

```bash
./minic -run tests/test_booleanos.mc
# → 1
# → 2
```

### Ejemplo 3 — Recursividad: factorial (input: 5)

```c
// Output: 120
int n;

func factorial() {
    int resultado;
    if (n == 0) {
        resultado = 1;
    } else {
        int prev;
        n = n - 1;
        prev = factorial();
        n = n + 1;
        resultado = n * prev;
    }
    return resultado;
}

func main() {
    read(n);
    int r;
    r = factorial();
    print(r);
}
```

```bash
echo "5" | ./minic -run tests/test_recursivo.mc
# → 120
```

---

## Limitaciones conocidas

- **Funciones sin parámetros**: las funciones no aceptan argumentos; se comunican mediante variables globales (como en el ejemplo de factorial).
- **Sin tipos compuestos**: no hay arreglos, structs ni cadenas de caracteres.
- **VM de tabla plana**: las variables son globales a toda la ejecución; la recursividad funciona gracias al patrón save/restore explícito sobre variables globales.
- **`for` anidados**: las variables estáticas `for_l_*` del parser no soportan bucles `for` dentro de otros `for`.
- **Enteros de plataforma**: todos los valores son `int` de C (32 bits en sistemas modernos).
- **Sin módulos**: todo el programa debe estar en un único archivo `.mc`.
