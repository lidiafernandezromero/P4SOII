/*
 * paralelo.c
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Versión paralela. Uso: ./paralelo catalogo.csv medidas.csv H N
 *
 *   H = número de hilos trabajadores
 *   N = máximo de líneas que lee cada hilo en cada acceso al fichero
 *
 * Todos los hilos comparten el catálogo (solo lectura), el lector del
 * fichero (con su mutex) y la tabla de resultados (con otro mutex).
 * Cada hilo repite: leer un bloque de N líneas, analizarlo SIN mutex y
 * sumar su resultado a la tabla compartida (una sola vez por bloque).
 *
 * Si hay un error no se imprime la tabla. Se informa del error de la línea
 * más baja, igual que la versión secuencial.
 */
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#include "args.h"
#include "bloque.h"
#include "catalogo.h"
#include "errores.h"
#include "lector.h"
#include "procesar.h"
#include "resultados.h"
#include "resultados_compartidos.h"

typedef struct {
    int N;
    const char *ruta;
    const catalogo *cat;
    lector *lec;
    resultados_compartidos *resultados_comp;
    estado_error *err;
} datos_hilo;

/*
 * Cada trabajador:
 *  1. lee un bloque (leer_bloque bloquea el mutex de lectura por dentro);
 *  2. lo analiza y actualiza los resultados (procesar_bloque);
 *  3. vuelve al paso 1 hasta fin de fichero o hasta que haya un error.
 *
 * Cuando hay un error los hilos dejan de LEER, pero terminan el bloque que
 * ya tenían: así siempre se analizan todas las líneas anteriores a la
 * errónea y se puede dar la primera.
 */
static void *trabajador(void *arg)
{
    datos_hilo *d = (datos_hilo *)arg;
    bloque b;
    resumen_fila *resumenes;
    char mensaje[ERR_MSG_LEN];
    int n;

    if (bloque_init(&b, d->N) != 0) {
        estado_error_registrar(d->err, 0, "error reservando memoria para el bloque");
        return NULL;
    }
    resumenes = malloc((size_t)d->N * sizeof(*resumenes));
    if (resumenes == NULL) {
        estado_error_registrar(d->err, 0, "error reservando memoria para los resúmenes");
        bloque_liberar(&b);
        return NULL;
    }

    while (!estado_error_hay(d->err)) {
        n = leer_bloque(d->lec, &b);
        if (n < 0) {
            long linea = lector_mensaje_error(d->lec, mensaje, sizeof(mensaje));
            estado_error_registrar(d->err, linea, mensaje);
            break;
        }
        if (n == 0)
            break;
        if (procesar_bloque(&b, d->cat, resumenes, d->resultados_comp,
                            d->err, d->ruta) != 0)
            break;
    }

    free(resumenes);
    bloque_liberar(&b);
    return NULL;
}

int main(int argc, char *argv[])
{
    int H, N, i;
    int n_creados = 0;
    int fallo = 1;                     /* hasta el final suponemos que falla */
    FILE *f = NULL;
    catalogo cat;
    resultados res;
    lector lec;
    resultados_compartidos comp;
    estado_error err;
    pthread_t *hilos = NULL;
    datos_hilo *datos = NULL;
    int cat_ok = 0, res_ok = 0, lec_ok = 0, comp_ok = 0, err_ok = 0;

    if (argc != 5) {
        fprintf(stderr, "Uso: %s catalogo.csv medidas.csv H N\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (args_entero_positivo(argv[3], &H) != 0) {
        fprintf(stderr, "Error: H debe ser un entero positivo\n");
        return EXIT_FAILURE;
    }
    if (args_entero_positivo(argv[4], &N) != 0) {
        fprintf(stderr, "Error: N debe ser un entero positivo\n");
        return EXIT_FAILURE;
    }

    if (catalogo_cargar(&cat, argv[1]) != 0)
        return EXIT_FAILURE;
    cat_ok = 1;

    f = medidas_abrir(argv[2]);
    if (f == NULL)
        goto limpiar;

    if (resultados_init(&res, cat.k) != 0) {
        perror("calloc");
        goto limpiar;
    }
    res_ok = 1;

    if (lector_init(&lec, f, argv[2]) != 0) {
        fprintf(stderr, "Error inicializando el lector\n");
        goto limpiar;
    }
    lec_ok = 1;

    if (resultados_compartidos_init(&comp, &res) != 0) {
        fprintf(stderr, "Error inicializando los resultados compartidos\n");
        goto limpiar;
    }
    comp_ok = 1;

    if (estado_error_init(&err) != 0) {
        fprintf(stderr, "Error inicializando el estado de error\n");
        goto limpiar;
    }
    err_ok = 1;

    hilos = malloc((size_t)H * sizeof(*hilos));
    datos = malloc((size_t)H * sizeof(*datos));
    if (hilos == NULL || datos == NULL) {
        fprintf(stderr, "Error reservando memoria para los hilos\n");
        goto limpiar;
    }

    for (i = 0; i < H; i++) {
        datos[i].N = N;
        datos[i].ruta = argv[2];
        datos[i].cat = &cat;
        datos[i].lec = &lec;
        datos[i].resultados_comp = &comp;
        datos[i].err = &err;
        if (pthread_create(&hilos[i], NULL, trabajador, &datos[i]) != 0) {
            estado_error_registrar(&err, 0, "error creando un hilo");
            break;
        }
        n_creados++;
    }

    /* La tabla solo se imprime cuando han terminado todos los hilos. */
    for (i = 0; i < n_creados; i++) {
        if (pthread_join(hilos[i], NULL) != 0)
            estado_error_registrar(&err, 0, "error esperando a un hilo");
    }

    if (estado_error_hay(&err))
        estado_error_imprimir(&err, stderr);
    else {
        resultados_imprimir(&res, &cat, stdout);
        fallo = 0;
    }

limpiar:
    free(hilos);
    free(datos);
    if (err_ok)  estado_error_liberar(&err);
    if (comp_ok) resultados_compartidos_liberar(&comp);
    if (lec_ok)  lector_liberar(&lec);
    if (res_ok)  resultados_liberar(&res);
    if (f != NULL) fclose(f);
    if (cat_ok)  catalogo_liberar(&cat);
    return fallo ? EXIT_FAILURE : EXIT_SUCCESS;
}
