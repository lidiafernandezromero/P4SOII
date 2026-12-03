#ifndef RESULTADOS_COMPARTIDOS_H
#define RESULTADOS_COMPARTIDOS_H

#include <pthread.h>

#include "resultados.h"

typedef struct {
    resultados *res;
    pthread_mutex_t mutex_res;
} resultados_compartidos;

int resultados_compartidos_init(
    resultados_compartidos *comp,
    resultados *res
);

int resultados_aplicar_bloque(
    resultados_compartidos *comp,
    const resumen_fila *rf,
    int nelems
);

void resultados_compartidos_liberar(
    resultados_compartidos *comp
);

#endif