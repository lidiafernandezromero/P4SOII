#ifndef BLOQUE_H
#define BLOQUE_H

#include "csv.h"

typedef struct {
    char (*lineas)[LINE_MAX_LEN];
    long *numeros_linea;
    int capacidad;
    int nelems;
} bloque;

int bloque_init(bloque *b, int N);
void bloque_liberar(bloque *b);

#endif