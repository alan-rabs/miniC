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
 *  Archivo  : codegen.h
 *  Desc.    : Interfaz del generador de código intermedio de tres direcciones
 * ============================================================
 */
#ifndef CODEGEN_H
#define CODEGEN_H

#define MAX_INSTRS  2048   /* instrucciones máximas por programa      */
#define MAX_TEMPS    512   /* temporales t0..t511                     */
#define MAX_LABELS   512   /* etiquetas L0..L511                      */
#define NAME_SZ       64   /* tamaño máximo de un nombre/literal      */

/* ── Instrucción de tres direcciones ────────────────────────────────
   Representación canónica:  result = arg1  op  arg2
   Para instrucciones con menos operandos los campos no usados = ""  */
typedef struct {
    char op    [16];   /* =  +  -  *  /  neg  !  <  >  <=  >=  ==  != */
                       /* &&  ||  goto  if_goto  iffalse_goto           */
                       /* label  call  return  read  print              */
    char arg1  [NAME_SZ];
    char arg2  [NAME_SZ];
    char result[NAME_SZ];
    int  lineno;
} Instr;

/* ── Lista de índices para backpatching ─────────────────────────── */
#define MAX_PATCH 256
typedef struct {
    int indices[MAX_PATCH];
    int count;
} PatchList;

/* ── API pública ────────────────────────────────────────────────── */

void      codegen_init(void);

char     *gen_temp(void);           /* → "t0", "t1", ...  */
char     *gen_label(void);          /* → "L0", "L1", ...  */

void      emit(const char *op,
               const char *arg1,
               const char *arg2,
               const char *result);

int       next_instr(void);         /* índice de la próxima instr.    */

void      print_code(void);         /* vuelca código al stdout        */
void      print_code_before(void);  /* sección "antes de optimizar"   */
void      print_code_after(int eliminated); /* sección optimizada + estadísticas */

/* Backpatching */
PatchList make_list(int idx);                   /* lista con un elem. */
PatchList merge(PatchList a, PatchList b);      /* unión de dos listas*/
void      backpatch(PatchList *list,
                    const char *label);         /* rellena los gotos  */

/* Literal entero → puntero estable (pool interno) */
char     *lit_str(int n);

/* Acceso directo a la tabla (para que parser.y pueda leer instrucciones) */
extern Instr code[MAX_INSTRS];
extern int   code_count;

#endif /* CODEGEN_H */
