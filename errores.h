/*
 * errores.h
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Error compartido entre hilos. Si varios hilos encuentran errores, nos
 * quedamos con el de la línea más baja: es el mismo que daría la versión
 * secuencial, así la salida no depende de cómo se reparta el trabajo.
 */
#ifndef ERRORES_H
#define ERRORES_H

#include <pthread.h>
#include <stdio.h>

#define ERR_MSG_LEN 512

typedef struct {
    pthread_mutex_t mutex;
    int  hay;                     /* 1 si ya se ha registrado algún error */
    long linea;                   /* línea del error guardado (0 = sin línea) */
    char mensaje[ERR_MSG_LEN];
} estado_error;

int  estado_error_init(estado_error *e);
void estado_error_liberar(estado_error *e);

/* Registra un error. Solo sustituye al guardado si su línea es menor.
 * Los errores sin línea (memoria, hilos...) usan linea = 0. */
void estado_error_registrar(estado_error *e, long linea, const char *mensaje);

/* 1 si ya hay algún error registrado */
int  estado_error_hay(estado_error *e);

/* Escribe el mensaje guardado en out (si hay) */
void estado_error_imprimir(estado_error *e, FILE *out);

#endif
