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
 *  Archivo  : optimizer.h
 *  Desc.    : Interfaz del optimizador de código intermedio
 * ============================================================
 */
#ifndef OPTIMIZER_H
#define OPTIMIZER_H

/* Aplica los 4 passes de optimización sobre code[] en codegen.
   Devuelve el número de instrucciones marcadas como NOP. */
int optimize(void);

#endif /* OPTIMIZER_H */
