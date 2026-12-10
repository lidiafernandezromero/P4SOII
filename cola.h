/*
 * cola.h
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Monitor del búfer circular de la versión productor-consumidor.
 *
 * El monitor guarda B bloques. Los bloques no se copian: la inserción y la
 * extracción INTERCAMBIAN el bloque que aporta el hilo con el que ocupa esa
 * posición del búfer (solo se intercambian los punteros del bloque, nunca
 * sus N líneas):
 *
 *   - insertar: el productor entrega un bloque lleno y recibe uno vacío;
 *   - extraer:  el consumidor entrega un bloque ya procesado y recibe uno
 *               lleno.
 *
 * Así en cada instante cada bloque pertenece a un único hilo o al búfer, y
 * el hilo que lo tiene lo usa sin ningún mutex. En total hay B (búfer) + 1
 * (productor) + H (consumidores) bloques.
 *
 * Invariantes (siempre que el mutex está libre):
 *   0 <= n <= B
 *   las posiciones cabeza, cabeza+1, ..., cabeza+n-1 (módulo B) contienen
 *   bloques llenos; las demás contienen bloques vacíos
 *   cabeza = posición del bloque lleno más antiguo; cola = posición donde se
 *   inserta el siguiente (cola = (cabeza + n) mod B)
 *   si cerrado = 1 ya no se insertará nada más
 */
#ifndef COLA_H
#define COLA_H

#include <pthread.h>
#include "bloque.h"

typedef struct {
    bloque *slots;               /* B posiciones del búfer circular */
    int     B;
    int     cabeza, cola, n;
    int     cerrado;
    pthread_mutex_t mutex;
    pthread_cond_t  no_lleno;    /* esperar espacio: el productor */
    pthread_cond_t  no_vacio;    /* esperar datos: los consumidores */
} monitor_bloques;

/* Crea un búfer de B bloques vacíos de capacidad N líneas.
 * Devuelve 0 si va bien y -1 si no (no hay que destruirlo). */
int  monitor_init(monitor_bloques *m, int B, int N);

/* Libera los B bloques del búfer y destruye mutex y condiciones. */
void monitor_destruir(monitor_bloques *m);

/* Espera mientras el búfer esté lleno. Intercambia *b (lleno) por el bloque
 * vacío de la posición de inserción. */
void monitor_insertar(monitor_bloques *m, bloque *b);

/* Espera mientras el búfer esté vacío y no cerrado. Intercambia *b (ya
 * procesado) por el bloque lleno más antiguo y devuelve 0. Si el búfer está
 * cerrado y vacío devuelve -1 y *b no cambia. */
int  monitor_extraer(monitor_bloques *m, bloque *b);

/* El productor no insertará más: despierta a todos los consumidores. */
void monitor_cerrar(monitor_bloques *m);

#endif
