#ifndef LECTOR_H
#define LECTOR_H

#include <stdio.h>
#include <pthread.h>

#include "bloque.h"

#define LECTOR_ERR_LARGA 1   /* línea de más de LINE_MAX_LEN - 1 bytes */
#define LECTOR_ERR_IO    2   /* error de lectura del fichero */

typedef struct {
    FILE *f;
    const char *ruta;
    pthread_mutex_t mutex_lectura;
    long siguiente_linea;
    int error;                  /* 0, LECTOR_ERR_LARGA o LECTOR_ERR_IO */
    long error_linea;
} lector;

int lector_init(lector *lec, FILE *f, const char *ruta);
int leer_bloque(lector *lec, bloque *b);
long lector_mensaje_error(lector *lec, char *buf, size_t n);
void lector_liberar(lector *lec);

#endif
