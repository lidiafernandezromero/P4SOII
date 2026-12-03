#ifndef LECTOR_H
#define LECTOR_H

#include <stdio.h>
#include <pthread.h>

#include "bloque.h"

typedef struct {
    FILE *f;
    const char *ruta;
    pthread_mutex_t mutex_lectura;
    long siguiente_linea;
    int error;
    long error_linea;
} lector;

int lector_init(lector *lec, FILE *f, const char *ruta);
int leer_bloque(lector *lec, bloque *b);
void lector_liberar(lector *lec);

#endif
