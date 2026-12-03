#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "bloque.h"
#include "csv.h"

/*
 * Inicializa un bloque con capacidad para N líneas.
 *
 * Cada línea tiene espacio para LINE_MAX_LEN caracteres.
 *
 * También guardamos el número de línea original del fichero
 * para poder informar de errores indicando dónde aparecen.
 */
int bloque_init(bloque *b, int N)
{
    int i;

    /* Comprobamos los argumentos. */
    if (b == NULL || N <= 0 ||
        (size_t)N > SIZE_MAX / sizeof(*b->lineas) ||
        (size_t)N > SIZE_MAX / sizeof(*b->numeros_linea)) {
        return -1;
    }

    /* Inicializamos los campos del bloque. */
    b->capacidad = N;
    b->nelems = 0;

    /*
     * Reservamos memoria para las líneas.
     *
     * lineas es una matriz de N filas, cada una de
     * LINE_MAX_LEN caracteres.
     */
    b->lineas = malloc(N * sizeof(*b->lineas));

    if (b->lineas == NULL) {
        return -1;
    }

    /* Reservamos memoria para los números de línea. */
    b->numeros_linea = malloc(N * sizeof(*b->numeros_linea));

    if (b->numeros_linea == NULL) {
        free(b->lineas);
        b->lineas = NULL;
        return -1;
    }

    /* Inicializamos los números de línea. */
    for (i = 0; i < N; i++) {
        b->numeros_linea[i] = 0;
    }

    return 0;
}

/*
 * Libera toda la memoria reservada por un bloque.
 */
void bloque_liberar(bloque *b)
{
    if (b == NULL) {
        return;
    }

    free(b->lineas);
    free(b->numeros_linea);

    /* Dejamos los campos a cero para evitar usos accidentales. */
    b->lineas = NULL;
    b->numeros_linea = NULL;
    b->capacidad = 0;
    b->nelems = 0;
}
