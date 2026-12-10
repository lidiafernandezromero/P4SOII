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
 *    -1 -> error de lectura (el detalle se pide con lector_mensaje_error).
 *
 * Si el error aparece cuando ya hay líneas leídas en el bloque, se
 * devuelven esas líneas (para que se validen: pueden tener un error en una
 * línea anterior, y esa es la que hay que contar) y el error se devuelve en
 * la siguiente llamada.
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

    b->nelems = 0;

    if (pthread_mutex_lock(&lec->mutex_lectura) != 0) {
        return -1;
    }

    /* Si ya se había detectado un error, no seguimos leyendo. */
    if (lec->error) {
        pthread_mutex_unlock(&lec->mutex_lectura);
        return -1;
    }

    for (i = 0; i < b->capacidad; i++) {

        resultado = csv_leer_linea(lec->f, b->lineas[i]);

        if (resultado == 0) {
            if (ferror(lec->f)) {
                lec->error = LECTOR_ERR_IO;
                lec->error_linea = lec->siguiente_linea;
            }
            break;
        }

        if (resultado < 0) {
            lec->error = LECTOR_ERR_LARGA;
            lec->error_linea = lec->siguiente_linea;
            break;
        }

        b->numeros_linea[i] = lec->siguiente_linea;
        lec->siguiente_linea++;
        nelems++;
    }

    b->nelems = nelems;

    if (nelems == 0 && lec->error) {
        pthread_mutex_unlock(&lec->mutex_lectura);
        return -1;
    }

    if (pthread_mutex_unlock(&lec->mutex_lectura) != 0) {
        return -1;
    }

    return nelems;
}

/*
 * Escribe en buf el mensaje del error de lectura y devuelve su línea.
 * Es el mismo texto que da la versión secuencial.
 */
long lector_mensaje_error(lector *lec, char *buf, size_t n)
{
    long linea;
    int tipo;

    pthread_mutex_lock(&lec->mutex_lectura);
    tipo = lec->error;
    linea = lec->error_linea;
    pthread_mutex_unlock(&lec->mutex_lectura);

    if (tipo == LECTOR_ERR_LARGA)
        snprintf(buf, n, "%s: línea %ld: línea demasiado larga (más de %d bytes)",
                 lec->ruta, linea, LINE_MAX_LEN - 1);
    else
        snprintf(buf, n, "%s: línea %ld: error de lectura del fichero",
                 lec->ruta, linea);
    return linea;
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
