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
 *  Archivo  : optimizer.c
 *  Desc.    : Optimizador: plegado de constantes, código muerto y gotos redundantes
 * ============================================================
 */
#include "optimizer.h"
#include "codegen.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* ── helpers ──────────────────────────────────────────────────────── */

/* Devuelve 1 si s es un literal entero (opcional signo negativo). */
static int is_number(const char *s) {
    if (!s || !*s) return 0;
    const char *p = s;
    if (*p == '-') p++;
    if (!*p) return 0;
    for (; *p; p++)
        if (!isdigit((unsigned char)*p)) return 0;
    return 1;
}

/* Devuelve 1 si s es un temporal generado (t0, t1, …). */
static int is_temp(const char *s) {
    if (!s || s[0] != 't' || !s[1]) return 0;
    for (int i = 1; s[i]; i++)
        if (!isdigit((unsigned char)s[i])) return 0;
    return 1;
}

/* ═══════════════════════════════════════════════════════════════════
   PASS 1 — Propagación de constantes + plegado de constantes
   ═══════════════════════════════════════════════════════════════════
   Mantiene un mapa variable → valor_constante.
   Reglas:
   · Al ver  v = K  (K numérico): registrar v→K (o actualizar).
   · Al ver  v = algo_no_constante: invalidar v del mapa.
   · Al ver  label: limpiar el mapa completo (punto de unión de flujo).
   · En arg1/arg2: sustituir variables conocidas por su constante.
   · Si tras sustituir ambos operandos son numéricos: plegar la operación.
*/

#define MAP_SZ 256

static void pass_const_prop(void) {
    char kname[MAP_SZ][NAME_SZ];
    char kval [MAP_SZ][NAME_SZ];
    int  cnt = 0;

    for (int i = 0; i < code_count; i++) {
        Instr *in = &code[i];

        /* Las etiquetas marcan puntos de unión: invalida todo el mapa. */
        if (strcmp(in->op, "label") == 0) { cnt = 0; continue; }
        if (strcmp(in->op, "nop")   == 0) continue;

        /* ── Sustituir arg1 y arg2 con valores conocidos ── */
        for (int c = 0; c < cnt; c++) {
            if (in->arg1[0] && strcmp(in->arg1, kname[c]) == 0)
                strncpy(in->arg1, kval[c], NAME_SZ - 1);
            if (in->arg2[0] && strcmp(in->arg2, kname[c]) == 0)
                strncpy(in->arg2, kval[c], NAME_SZ - 1);
        }

        /* ── Plegado binario aritmético / relacional ── */
        if (in->arg2[0] && is_number(in->arg1) && is_number(in->arg2)) {
            long a = strtol(in->arg1, NULL, 10);
            long b = strtol(in->arg2, NULL, 10);
            long r = 0; int fold = 1;
            if      (!strcmp(in->op, "+"))  r = a + b;
            else if (!strcmp(in->op, "-"))  r = a - b;
            else if (!strcmp(in->op, "*"))  r = a * b;
            else if (!strcmp(in->op, "/"))  { if (!b) fold = 0; else r = a / b; }
            else if (!strcmp(in->op, "<"))  r = a <  b;
            else if (!strcmp(in->op, ">"))  r = a >  b;
            else if (!strcmp(in->op, "<=")) r = a <= b;
            else if (!strcmp(in->op, ">=")) r = a >= b;
            else if (!strcmp(in->op, "==")) r = a == b;
            else if (!strcmp(in->op, "!=")) r = a != b;
            else fold = 0;
            if (fold) {
                snprintf(in->arg1, NAME_SZ, "%ld", r);
                in->arg2[0] = '\0';
                strncpy(in->op, "=", 15);
            }
        }

        /* ── Plegado unario: neg, ! ── */
        if (!in->arg2[0] && is_number(in->arg1)) {
            long a = strtol(in->arg1, NULL, 10);
            if (!strcmp(in->op, "neg")) {
                snprintf(in->arg1, NAME_SZ, "%ld", -a);
                strncpy(in->op, "=", 15);
            } else if (!strcmp(in->op, "!")) {
                snprintf(in->arg1, NAME_SZ, "%d", !a);
                strncpy(in->op, "=", 15);
            }
        }

        /* ── Actualizar mapa de constantes ── */
        if (!in->result[0]) continue;          /* sin destino (goto, print…) */

        int is_const_assign = (strcmp(in->op, "=") == 0 &&
                               !in->arg2[0] && is_number(in->arg1));
        int found = 0;
        for (int c = 0; c < cnt; c++) {
            if (strcmp(kname[c], in->result) == 0) {
                if (is_const_assign)
                    strncpy(kval[c], in->arg1, NAME_SZ - 1);
                else {
                    /* invalidar: eliminar entrada */
                    memmove(kname + c, kname + c + 1,
                            (cnt - c - 1) * sizeof(kname[0]));
                    memmove(kval  + c, kval  + c + 1,
                            (cnt - c - 1) * sizeof(kval[0]));
                    cnt--;
                }
                found = 1; break;
            }
        }
        if (!found && is_const_assign && cnt < MAP_SZ) {
            strncpy(kname[cnt], in->result, NAME_SZ - 1);
            strncpy(kval [cnt], in->arg1,   NAME_SZ - 1);
            cnt++;
        }
    }
}

/* ═══════════════════════════════════════════════════════════════════
   PASS 2 — Eliminación de código muerto (solo temporales)
   ═══════════════════════════════════════════════════════════════════
   Un temporal tN es muerto si no aparece como arg1/arg2 en ninguna
   instrucción posterior a su definición.
*/
static void pass_dead_code(void) {
    for (int i = 0; i < code_count; i++) {
        Instr *in = &code[i];
        if (strcmp(in->op, "nop") == 0) continue;
        if (!is_temp(in->result))       continue;

        int used = 0;
        for (int j = i + 1; j < code_count && !used; j++) {
            if (strcmp(code[j].arg1, in->result) == 0 ||
                strcmp(code[j].arg2, in->result) == 0)
                used = 1;
        }
        if (!used) strncpy(in->op, "nop", 15);
    }
}

/* ═══════════════════════════════════════════════════════════════════
   PASS 3 — Eliminación de goto redundante
   ═══════════════════════════════════════════════════════════════════
   Si:  goto Lx
        (NOPs opcionales)
        Lx:
   El goto es innecesario (el flujo llega ahí de todas formas).
*/
static void pass_redundant_goto(void) {
    for (int i = 0; i < code_count; i++) {
        if (strcmp(code[i].op, "goto") != 0) continue;

        /* siguiente instrucción no-NOP */
        int j = i + 1;
        while (j < code_count && strcmp(code[j].op, "nop") == 0) j++;

        if (j < code_count &&
            strcmp(code[j].op,     "label")     == 0 &&
            strcmp(code[i].result, code[j].result) == 0)
            strncpy(code[i].op, "nop", 15);
    }
}

/* ═══════════════════════════════════════════════════════════════════
   API pública
   ═══════════════════════════════════════════════════════════════════ */

int optimize(void) {
    pass_const_prop();      /* 1: propagación + plegado de constantes     */
    pass_dead_code();       /* 2: eliminación de código muerto en temps   */
    pass_redundant_goto();  /* 3: goto Lx seguido inmediatamente de Lx:  */

    int elim = 0;
    for (int i = 0; i < code_count; i++)
        if (strcmp(code[i].op, "nop") == 0) elim++;
    return elim;
}
