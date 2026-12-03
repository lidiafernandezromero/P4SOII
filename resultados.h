/*
 * resultados.h
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Mínimo, máximo y contadores de cada ID.
 */
#ifndef RESULTADOS_H
#define RESULTADOS_H

#include <stdio.h>
#include "registro.h"
#include "catalogo.h"

/* un mínimo o un máximo, con la fecha y la hora en que se midió */
typedef struct {
    double valor;
    char   fecha[FECHA_LEN + 1];
    int    hora;                  /* de 1 a 24 */
} extremo;

/* resumen de una sola fila */
typedef struct {
    size_t id;
    int    presentes;
    int    ausentes;
    extremo min, max;             /* solo valen si presentes > 0 */
} resumen_fila;

/* lo que llevamos acumulado de un ID */
typedef struct {
    long    filas;                /* si es 0 este ID no se imprime */
    long    presentes;
    long    ausentes;
    int     hay_extremos;         /* 0 hasta que aparece la primera medida */
    extremo min, max;
} stats_id;

typedef struct {
    stats_id *v;                  /* una posición por ID del catálogo */
    size_t    k;
} resultados;

int  resultados_init(resultados *res, size_t k);
void resultados_liberar(resultados *res);

void resumen_calcular(const registro *reg, resumen_fila *rf);
void resultados_actualizar(resultados *res, const resumen_fila *rf);

/* escribe la tabla en formato TSV */
void resultados_imprimir(const resultados *res, const catalogo *cat, FILE *out);

#endif
