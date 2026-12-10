/*
 * errores.c
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 */
#include <string.h>
#include "errores.h"

int estado_error_init(estado_error *e)
{
    e->hay = 0;
    e->linea = 0;
    e->mensaje[0] = '\0';
    return pthread_mutex_init(&e->mutex, NULL) == 0 ? 0 : -1;
}

void estado_error_liberar(estado_error *e)
{
    pthread_mutex_destroy(&e->mutex);
}

void estado_error_registrar(estado_error *e, long linea, const char *mensaje)
{
    pthread_mutex_lock(&e->mutex);
    if (!e->hay || linea < e->linea) {
        e->hay = 1;
        e->linea = linea;
        strncpy(e->mensaje, mensaje, ERR_MSG_LEN - 1);
        e->mensaje[ERR_MSG_LEN - 1] = '\0';
    }
    pthread_mutex_unlock(&e->mutex);
}

int estado_error_hay(estado_error *e)
{
    int hay;
    pthread_mutex_lock(&e->mutex);
    hay = e->hay;
    pthread_mutex_unlock(&e->mutex);
    return hay;
}

void estado_error_imprimir(estado_error *e, FILE *out)
{
    pthread_mutex_lock(&e->mutex);
    if (e->hay)
        fprintf(out, "%s\n", e->mensaje);
    pthread_mutex_unlock(&e->mutex);
}
