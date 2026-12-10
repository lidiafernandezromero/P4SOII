/*
 * cola.c
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Monitor del búfer circular (ver cola.h para el diseño y los invariantes).
 */
#include <stdlib.h>
#include "cola.h"

/* Intercambia dos bloques: solo se mueven punteros y contadores. */
static void intercambiar(bloque *a, bloque *b)
{
    bloque tmp = *a;
    *a = *b;
    *b = tmp;
}

int monitor_init(monitor_bloques *m, int B, int N)
{
    int i, creados = 0;

    if (B <= 0)
        return -1;

    m->B = B;
    m->cabeza = m->cola = m->n = 0;
    m->cerrado = 0;
    m->slots = calloc((size_t)B, sizeof(*m->slots));
    if (m->slots == NULL)
        return -1;

    for (i = 0; i < B; i++) {
        if (bloque_init(&m->slots[i], N) != 0)
            goto fallo;
        creados++;
    }
    if (pthread_mutex_init(&m->mutex, NULL) != 0)
        goto fallo;
    if (pthread_cond_init(&m->no_lleno, NULL) != 0) {
        pthread_mutex_destroy(&m->mutex);
        goto fallo;
    }
    if (pthread_cond_init(&m->no_vacio, NULL) != 0) {
        pthread_cond_destroy(&m->no_lleno);
        pthread_mutex_destroy(&m->mutex);
        goto fallo;
    }
    return 0;

fallo:
    for (i = 0; i < creados; i++)
        bloque_liberar(&m->slots[i]);
    free(m->slots);
    m->slots = NULL;
    return -1;
}

void monitor_destruir(monitor_bloques *m)
{
    if (m == NULL || m->slots == NULL)
        return;
    for (int i = 0; i < m->B; i++)
        bloque_liberar(&m->slots[i]);
    free(m->slots);
    m->slots = NULL;
    pthread_cond_destroy(&m->no_vacio);
    pthread_cond_destroy(&m->no_lleno);
    pthread_mutex_destroy(&m->mutex);
}

/*
 * while (y no if): al despertar hay que volver a comprobar la condición,
 * porque entre el signal y el momento en que este hilo recupera el mutex
 * otro hilo ha podido cambiar el estado (o el despertar puede ser espurio).
 *
 * Después de insertar hay un bloque lleno más: se despierta a UN consumidor
 * (signal), porque solo uno puede llevarse ese bloque.
 */
void monitor_insertar(monitor_bloques *m, bloque *b)
{
    pthread_mutex_lock(&m->mutex);
    while (m->n == m->B)
        pthread_cond_wait(&m->no_lleno, &m->mutex);

    intercambiar(b, &m->slots[m->cola]);
    m->cola = (m->cola + 1) % m->B;
    m->n++;

    pthread_cond_signal(&m->no_vacio);
    pthread_mutex_unlock(&m->mutex);
}

/*
 * Después de extraer queda un hueco más: se despierta a UN hilo que espere
 * espacio (signal). Solo hay un productor, así que basta uno.
 *
 * Se sale del bucle si el búfer se ha cerrado: entonces o quedan bloques
 * (se siguen entregando hasta vaciarlo) o está vacío y se devuelve -1.
 */
int monitor_extraer(monitor_bloques *m, bloque *b)
{
    pthread_mutex_lock(&m->mutex);
    while (m->n == 0 && !m->cerrado)
        pthread_cond_wait(&m->no_vacio, &m->mutex);

    if (m->n == 0) {                   /* cerrado y vacío */
        pthread_mutex_unlock(&m->mutex);
        return -1;
    }

    intercambiar(b, &m->slots[m->cabeza]);
    m->cabeza = (m->cabeza + 1) % m->B;
    m->n--;

    pthread_cond_signal(&m->no_lleno);
    pthread_mutex_unlock(&m->mutex);
    return 0;
}

/*
 * Al cerrar hay que despertar a TODOS los consumidores (broadcast): los que
 * están esperando datos no sabrían que ya no van a llegar y se quedarían
 * bloqueados para siempre. También se despierta a quien espere espacio.
 */
void monitor_cerrar(monitor_bloques *m)
{
    pthread_mutex_lock(&m->mutex);
    m->cerrado = 1;
    pthread_cond_broadcast(&m->no_vacio);
    pthread_cond_broadcast(&m->no_lleno);
    pthread_mutex_unlock(&m->mutex);
}
