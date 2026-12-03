#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#include "lector.h"
#include "bloque.h"
#include "csv.h"

/*
 * Inicializa el lector.
 *
 * El fichero ya debe estar abierto cuando se llama a esta función.
 *
 * El mutex protege el acceso al fichero compartido.
 */
int lector_init(lector *lec, FILE *f, const char *ruta)
{
    if (lec == NULL || f == NULL) {
        return -1;
    }

    lec->f = f;
    lec->ruta = ruta;
    /* La cabecera ya la ha leído el programa principal. */
    lec->siguiente_linea = 2;
    lec->error = 0;
    lec->error_linea = 0;

    /* Inicializamos el mutex encargado de proteger la lectura. */
    if (pthread_mutex_init(&lec->mutex_lectura, NULL) != 0) {
        return -1;
    }

    return 0;
}

/*
 * Lee hasta la capacidad del bloque.
 *
 * Devuelve:
 *   > 0 -> número de líneas leídas.
 *     0 -> fin del fichero.
 *    -1 -> error de lectura o de sincronización.
 *
 * El mutex se utiliza únicamente durante la lectura.
 * El análisis de las líneas se hará posteriormente, fuera del mutex.
 */
int leer_bloque(lector *lec, bloque *b)
{
    int i;
    int resultado;
    int nelems = 0;

    if (lec == NULL || b == NULL) {
        return -1;
    }

    /* Reiniciamos el número de elementos del bloque. */
    b->nelems = 0;

    /*
     * Entramos en la sección crítica.
     *
     * Solo un hilo puede leer del fichero en cada momento.
     */
    if (pthread_mutex_lock(&lec->mutex_lectura) != 0) {
        return -1;
    }

    /* Si ya se había detectado un error, no seguimos leyendo. */
    if (lec->error) {
        pthread_mutex_unlock(&lec->mutex_lectura);
        return -1;
    }

    /*
     * Leemos como máximo b->capacidad líneas.
     *
     * csv_leer_linea() utiliza internamente la lectura del fichero
     * y permite detectar errores como líneas demasiado largas.
     */
    for (i = 0; i < b->capacidad; i++) {

        resultado = csv_leer_linea(lec->f, b->lineas[i]);

        /* Si se llega al final del fichero, dejamos de leer. */
        if (resultado == 0) {
            if (ferror(lec->f)) {
                lec->error = 1;
                lec->error_linea = lec->siguiente_linea;
                pthread_mutex_unlock(&lec->mutex_lectura);
                return -1;
            }
            break;
        }

        /*
         * Si se produce un error de lectura, lo registramos
         * para que los demás hilos no sigan leyendo.
         */
        if (resultado < 0) {
            lec->error = 1;
            lec->error_linea = lec->siguiente_linea;
            pthread_mutex_unlock(&lec->mutex_lectura);
            return -1;
        }

        /* Guardamos el número de línea correspondiente. */
        b->numeros_linea[i] = lec->siguiente_linea;

        lec->siguiente_linea++;
        nelems++;
    }

    /* Guardamos cuántas líneas contiene realmente el bloque. */
    b->nelems = nelems;

    /* Salimos de la sección crítica. */
    if (pthread_mutex_unlock(&lec->mutex_lectura) != 0) {
        return -1;
    }

    return nelems;
}

/*
 * Libera los recursos del lector.
 *
 * No cerramos el fichero aquí: el fichero pertenece al programa
 * principal, que será quien lo cierre con fclose().
 */
void lector_liberar(lector *lec)
{
    if (lec == NULL) {
        return;
    }

    pthread_mutex_destroy(&lec->mutex_lectura);

    lec->f = NULL;
    lec->ruta = NULL;
}
