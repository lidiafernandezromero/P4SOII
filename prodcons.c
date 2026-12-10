/*
 * prodcons.c
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Versión productor-consumidor con monitor.
 * Uso: ./prodcons catalogo.csv medidas.csv H N B
 *
 *   H = número de hilos consumidores (además del hilo principal)
 *   N = máximo de líneas de cada bloque
 *   B = capacidad del búfer circular, en bloques
 *
 * El hilo principal es el único productor: lee el fichero en bloques de hasta
 * N líneas y los inserta en el búfer (monitor_bloques, ver cola.h). Los H
 * consumidores extraen bloques, los analizan y suman el resultado a la tabla
 * compartida (con su propio mutex).
 *
 * Propiedad de los bloques (cada uno tiene un único dueño en cada instante):
 *   - B bloques en el búfer, reservados y liberados por el monitor;
 *   - 1 bloque privado del productor, reservado y liberado por main;
 *   - 1 bloque privado por consumidor, reservado y liberado por main.
 * Los bloques se intercambian por puntero al insertar y extraer, nunca se
 * copian las líneas. Memoria de líneas: (B + H + 1) x N x L, con L = 512.
 *
 * La lectura, el análisis y la actualización de estadísticas se hacen fuera
 * del mutex del búfer.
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
#include "cola.h"
#include "errores.h"
#include "lector.h"
#include "procesar.h"
#include "resultados.h"
#include "resultados_compartidos.h"

/* Lo que necesita cada consumidor. Todo se reserva en main antes de crear
 * los hilos, así un consumidor nunca se queda sin memoria a medias. */
typedef struct {
    int N;
    const char *ruta;
    const catalogo *cat;
    monitor_bloques *monitor;
    resultados_compartidos *resultados_comp;
    estado_error *err;
    bloque priv;                  /* bloque privado del consumidor */
    resumen_fila *resumenes;      /* resúmenes privados (N filas) */
} datos_consumidor;

/*
 * Consumidor: entrega su bloque ya procesado y recibe uno lleno, hasta que
 * el búfer esté cerrado y vacío. Si hay un error sigue vaciando el búfer
 * (sin sumar nada nuevo si el bloque es malo) porque los bloques que ya
 * están dentro pueden tener una línea errónea anterior a la registrada.
 */
static void *consumidor(void *arg)
{
    datos_consumidor *d = (datos_consumidor *)arg;

    d->priv.nelems = 0;           /* el primer intercambio entrega un bloque vacío */
    while (monitor_extraer(d->monitor, &d->priv) == 0)
        procesar_bloque(&d->priv, d->cat, d->resumenes, d->resultados_comp,
                        d->err, d->ruta);
    return NULL;
}

int main(int argc, char *argv[])
{
    int H, N, B, i;
    int n_creados = 0;
    int fallo = 1;
    FILE *f = NULL;
    catalogo cat;
    resultados res;
    lector lec;
    resultados_compartidos comp;
    estado_error err;
    monitor_bloques monitor;
    bloque prod;                           /* bloque privado del productor */
    pthread_t *hilos = NULL;
    datos_consumidor *datos = NULL;
    char mensaje[ERR_MSG_LEN];
    int cat_ok = 0, res_ok = 0, lec_ok = 0, comp_ok = 0, err_ok = 0;
    int mon_ok = 0, prod_ok = 0;

    if (argc != 6) {
        fprintf(stderr, "Uso: %s catalogo.csv medidas.csv H N B\n", argv[0]);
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
    if (args_entero_positivo(argv[5], &B) != 0) {
        fprintf(stderr, "Error: B debe ser un entero positivo\n");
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

    if (monitor_init(&monitor, B, N) != 0) {
        fprintf(stderr, "Error reservando memoria para el búfer de bloques\n");
        goto limpiar;
    }
    mon_ok = 1;

    if (bloque_init(&prod, N) != 0) {
        fprintf(stderr, "Error reservando memoria para el bloque del productor\n");
        goto limpiar;
    }
    prod_ok = 1;

    hilos = malloc((size_t)H * sizeof(*hilos));
    datos = calloc((size_t)H, sizeof(*datos));
    if (hilos == NULL || datos == NULL) {
        fprintf(stderr, "Error reservando memoria para los hilos\n");
        goto limpiar;
    }

    /* Bloque y resúmenes privados de cada consumidor. */
    for (i = 0; i < H; i++) {
        datos[i].N = N;
        datos[i].ruta = argv[2];
        datos[i].cat = &cat;
        datos[i].monitor = &monitor;
        datos[i].resultados_comp = &comp;
        datos[i].err = &err;
        datos[i].resumenes = malloc((size_t)N * sizeof(*datos[i].resumenes));
        if (datos[i].resumenes == NULL || bloque_init(&datos[i].priv, N) != 0) {
            fprintf(stderr, "Error reservando memoria para los consumidores\n");
            goto limpiar;
        }
    }

    /* El hilo principal crea los H consumidores... */
    for (i = 0; i < H; i++) {
        if (pthread_create(&hilos[i], NULL, consumidor, &datos[i]) != 0) {
            estado_error_registrar(&err, 0, "error creando un hilo consumidor");
            break;
        }
        n_creados++;
    }

    /* ...y después actúa de productor (si faltan consumidores no produce). */
    while (n_creados == H && !estado_error_hay(&err)) {
        int n = leer_bloque(&lec, &prod);
        if (n < 0) {
            long linea = lector_mensaje_error(&lec, mensaje, sizeof(mensaje));
            estado_error_registrar(&err, linea, mensaje);
            break;
        }
        if (n == 0)
            break;
        monitor_insertar(&monitor, &prod);     /* entrega el lleno, recibe uno vacío */
    }

    /* Fin de la producción (por fin de fichero o por error): los consumidores
     * vacían el búfer y terminan. */
    monitor_cerrar(&monitor);
    for (i = 0; i < n_creados; i++) {
        if (pthread_join(hilos[i], NULL) != 0)
            estado_error_registrar(&err, 0, "error esperando a un consumidor");
    }

    if (estado_error_hay(&err))
        estado_error_imprimir(&err, stderr);
    else {
        resultados_imprimir(&res, &cat, stdout);
        fallo = 0;
    }

limpiar:
    if (datos != NULL) {
        for (i = 0; i < H; i++) {
            free(datos[i].resumenes);
            bloque_liberar(&datos[i].priv);   /* seguro aunque no se haya creado */
        }
    }
    free(datos);
    free(hilos);
    if (prod_ok) bloque_liberar(&prod);
    if (mon_ok)  monitor_destruir(&monitor);
    if (err_ok)  estado_error_liberar(&err);
    if (comp_ok) resultados_compartidos_liberar(&comp);
    if (lec_ok)  lector_liberar(&lec);
    if (res_ok)  resultados_liberar(&res);
    if (f != NULL) fclose(f);
    if (cat_ok)  catalogo_liberar(&cat);
    return fallo ? EXIT_FAILURE : EXIT_SUCCESS;
}
