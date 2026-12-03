#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#include "resultados_compartidos.h"
#include "resultados.h"

/*
 * Inicializa la estructura que contiene los resultados compartidos.
 *
 * No reserva memoria para resultados: recibe un puntero a la tabla
 * que ya ha inicializado el programa principal.
 */
int resultados_compartidos_init(
    resultados_compartidos *comp,
    resultados *res)
{
    if (comp == NULL || res == NULL) {
        return -1;
    }

    comp->res = res;

    /* Inicializamos el mutex que protege la tabla. */
    if (pthread_mutex_init(&comp->mutex_res, NULL) != 0) {
        return -1;
    }

    return 0;
}

/*
 * Actualiza los resultados de todas las filas de un bloque.
 *
 * rf contiene los resúmenes calculados previamente por un hilo.
 * nelems indica cuántos resúmenes válidos hay.
 *
 * La función entra una sola vez en la sección crítica y actualiza
 * todos los resúmenes antes de liberar el mutex.
 */
int resultados_aplicar_bloque(
    resultados_compartidos *comp,
    const resumen_fila *rf,
    int nelems)
{
    int i;

    if (comp == NULL || comp->res == NULL || rf == NULL || nelems < 0) {
        return -1;
    }

    /* No hay nada que actualizar si el bloque está vacío. */
    if (nelems == 0) {
        return 0;
    }

    /* Protegemos el acceso a la tabla de resultados. */
    if (pthread_mutex_lock(&comp->mutex_res) != 0) {
        return -1;
    }

    /*
     * Actualizamos todos los resúmenes del bloque.
     *
     * resultados_actualizar() debe ejecutarse mientras tenemos
     * adquirido el mutex porque modifica la tabla compartida.
     */
    for (i = 0; i < nelems; i++) {
        resultados_actualizar(comp->res, &rf[i]);
    }

    /* Liberamos el mutex después de actualizar todo el bloque. */
    if (pthread_mutex_unlock(&comp->mutex_res) != 0) {
        return -1;
    }

    return 0;
}

/*
 * Destruye el mutex de los resultados compartidos.
 *
 * No libera la tabla de resultados: esa responsabilidad sigue
 * siendo del programa principal mediante resultados_liberar().
 */
void resultados_compartidos_liberar(resultados_compartidos *comp)
{
    if (comp == NULL) {
        return;
    }

    pthread_mutex_destroy(&comp->mutex_res);

    comp->res = NULL;
}