/*
 * paralelo.c
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Uso:
 * ./paralelo catalogo.csv medidas.csv H N
 *
 * H = numero de hilos trabajadores
 * N = maximo de lineas que lee cada hilo en cada acceso
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdint.h>

#include "args.h"
#include "bloque.h"
#include "lector.h"
#include "resultados_compartidos.h"

#include "catalogo.h"
#include "registro.h"
#include "resultados.h"
#include "csv.h"

/*
 * Estructura con los datos que necesita cada hilo.
 *
 * Todos los hilos comparten:
 *   - el catálogo;
 *   - el lector del fichero;
 *   - la tabla de resultados.
 *
 * Cada hilo tiene su propio número de bloque y su propio array
 * de resúmenes, que se reservan dentro de trabajador().
 */
typedef struct {
    pthread_mutex_t mutex;
    int error;
} estado_compartido;

typedef struct {
    int id;
    int N;

    const catalogo *cat;

    lector *lec;
    resultados_compartidos *resultados_comp;
    estado_compartido *estado;
} datos_hilo;

static void registrar_error(estado_compartido *estado,
                            const char *mensaje)
{
    pthread_mutex_lock(&estado->mutex);
    if (!estado->error) {
        estado->error = 1;
        fprintf(stderr, "%s\n", mensaje);
    }
    pthread_mutex_unlock(&estado->mutex);
}

static int hay_error(estado_compartido *estado)
{
    int error;
    pthread_mutex_lock(&estado->mutex);
    error = estado->error;
    pthread_mutex_unlock(&estado->mutex);
    return error;
}


/*
 * Función ejecutada por cada hilo.
 * Cada trabajador repite:
 * 1. Leer un bloque de hasta N líneas.
 * 2. Analizar las líneas sin mantener ningún mutex.
 * 3. Actualizar los resultados compartidos.
 * 4. Volver a leer otro bloque.
 */
void *trabajador(void *arg)
{
    datos_hilo *datos = (datos_hilo *)arg;

    bloque b;
    resumen_fila *resumenes;

    registro reg;
    reg_estado estado;

    int nelems;
    int i;
    char mensaje[256];

    /* Cada hilo reserva su propio bloque.
     * Como el bloque es privado, no necesita ningún mutex.*/
    if (bloque_init(&b, datos->N) != 0) {
        snprintf(mensaje, sizeof(mensaje),
                 "Hilo %d: error reservando el bloque", datos->id);
        registrar_error(datos->estado, mensaje);
        return NULL;
    }

    if ((size_t)datos->N > SIZE_MAX / sizeof(*resumenes)) {
        snprintf(mensaje, sizeof(mensaje),
                 "Hilo %d: el bloque es demasiado grande", datos->id);
        registrar_error(datos->estado, mensaje);
        bloque_liberar(&b);
        return NULL;
    }

    /*Reservamos un resumen por cada posible línea del bloque.
     * Estos resúmenes también son privados del hilo. */
    resumenes = malloc(datos->N * sizeof(*resumenes));

    if (resumenes == NULL) {
        snprintf(mensaje, sizeof(mensaje),
                 "Hilo %d: error reservando los resúmenes", datos->id);
        registrar_error(datos->estado, mensaje);

        bloque_liberar(&b);
        return NULL;
    }

    /*Bucle principal del trabajador.
     * leer_bloque() se encarga internamente de bloquear y desbloquear
     * el mutex de lectura.  */
    while (1) {

        if (hay_error(datos->estado))
            break;

        /* Obtenemos un bloque de hasta N líneas. */
        nelems = leer_bloque(datos->lec, &b);

        /* Si hay un error o se ha llegado al final, terminamos. */
        if (nelems < 0) {
            snprintf(mensaje, sizeof(mensaje),
                     "%s: error de lectura en la línea %ld",
                     datos->lec->ruta, datos->lec->error_linea);
            registrar_error(datos->estado, mensaje);
            break;
        }
        if (nelems == 0) {
            break;
        }

        /*
         * Analizamos las líneas del bloque.
         *
         * Esta parte se ejecuta SIN mantener ningún mutex.
         * Por tanto, otros hilos pueden leer o actualizar resultados
         * mientras nosotros procesamos nuestras líneas.
         */
        for (i = 0; i < nelems; i++) {

            /*
             * Validamos la línea y convertimos sus datos.
             *
             * validar_registro() utiliza el catálogo compartido
             * para consultar información, pero no debería modificarlo.
             */
            estado = validar_registro(
                b.lineas[i],
                datos->cat,
                &reg
            );

            /*
             * Si el registro no es válido, mostramos el error
             * y terminamos este trabajador.
             */
            if (estado != REG_OK) {
                snprintf(mensaje, sizeof(mensaje),
                         "%s: línea %ld: %s",
                         datos->lec->ruta, b.numeros_linea[i],
                         registro_error_str(estado));
                registrar_error(datos->estado, mensaje);
                free(resumenes);
                bloque_liberar(&b);
                return NULL;
            }

            /*
             * Calculamos el resumen de las 24 medidas de la fila.
             *
             * El resultado se guarda en el array privado del hilo.
             */
            resumen_calcular(&reg, &resumenes[i]);
        }

        /*
         * Cuando hemos analizado todas las filas del bloque,
         * actualizamos la tabla compartida.
         *
         * Esta función adquiere el mutex de resultados una sola vez.
         */
        if (resultados_aplicar_bloque(
                datos->resultados_comp,
                resumenes,
                nelems) != 0) {

            snprintf(mensaje, sizeof(mensaje),
                     "Hilo %d: error actualizando los resultados",
                     datos->id);
            registrar_error(datos->estado, mensaje);

            break;
        }
    }

    /* Liberamos la memoria privada del trabajador. */
    free(resumenes);
    bloque_liberar(&b);

    return NULL;
}


/*
 * Programa principal.
 */
int main(int argc, char *argv[])
{
    int H;
    int N;
    int i;

    FILE *f;

    catalogo cat;
    resultados res;

    lector lec;
    resultados_compartidos resultados_comp;

    pthread_t *hilos;
    datos_hilo *datos;

    char cabecera[LINE_MAX_LEN];

    int lector_inicializado = 0;
    int resultados_comp_inicializados = 0;
    int resultados_inicializados = 0;
    int catalogo_inicializado = 0;
    int estado_inicializado = 0;
    int n_creados = 0;
    int error = 0;
    estado_compartido estado_hilos;

    /*
     * Comprobamos el número de argumentos.
     *
     * Uso:
     * ./paralelo catalogo.csv XVPCA.csv H N
     */
    if (argc != 5) {
        fprintf(stderr,
                "Uso: %s catalogo.csv XVPCA.csv H N\n",
                argv[0]);

        return EXIT_FAILURE;
    }

    /* Convertimos H, el número de hilos. */
    if (args_entero_positivo(argv[3], &H) != 0) {
        fprintf(stderr, "Error: H debe ser un entero positivo\n");
        return EXIT_FAILURE;
    }

    /* Convertimos N, el número máximo de líneas por bloque. */
    if (args_entero_positivo(argv[4], &N) != 0) {
        fprintf(stderr, "Error: N debe ser un entero positivo\n");
        return EXIT_FAILURE;
    }

    /*
     * Cargamos el catálogo.
     *
     * Esta función debe ser la misma que utilizáis en secuencial.c.
     */
    if (catalogo_cargar(&cat, argv[1]) != 0) {
        fprintf(stderr, "Error cargando el catálogo\n");
        return EXIT_FAILURE;
    }

    catalogo_inicializado = 1;

    /* Abrimos el fichero de medidas. */
    f = fopen(argv[2], "r");

    if (f == NULL) {
        perror("Error abriendo el fichero de medidas");
        catalogo_liberar(&cat);
        return EXIT_FAILURE;
    }

    /*
     * Leemos y descartamos la primera línea, que contiene
     * los nombres de las columnas.
     */
    if (csv_leer_linea(f, cabecera) != 1) {
        fprintf(stderr, "Error leyendo la cabecera del fichero\n");

        fclose(f);
        catalogo_liberar(&cat);

        return EXIT_FAILURE;
    }

    /* Inicializamos la tabla de resultados. */
    if (resultados_init(&res, cat.k) != 0) {
        fprintf(stderr, "Error inicializando los resultados\n");

        fclose(f);
        catalogo_liberar(&cat);

        return EXIT_FAILURE;
    }

    resultados_inicializados = 1;

    /*
     * Inicializamos el lector compartido.
     *
     * El lector recibe el fichero ya abierto y protege su acceso
     * mediante un mutex.
     */
    if (lector_init(&lec, f, argv[2]) != 0) {
        fprintf(stderr, "Error inicializando el lector\n");

        resultados_liberar(&res);
        fclose(f);
        catalogo_liberar(&cat);

        return EXIT_FAILURE;
    }

    lector_inicializado = 1;

    /*
     * Inicializamos la estructura de resultados compartidos.
     *
     * Su mutex es independiente del mutex de lectura.
     */
    if (resultados_compartidos_init(&resultados_comp, &res) != 0) {
        fprintf(stderr, "Error inicializando resultados compartidos\n");

        lector_liberar(&lec);
        resultados_liberar(&res);
        fclose(f);
        catalogo_liberar(&cat);

        return EXIT_FAILURE;
    }

    resultados_comp_inicializados = 1;

    if (pthread_mutex_init(&estado_hilos.mutex, NULL) != 0) {
        fprintf(stderr, "Error inicializando el estado de los hilos\n");
        resultados_compartidos_liberar(&resultados_comp);
        lector_liberar(&lec);
        resultados_liberar(&res);
        fclose(f);
        catalogo_liberar(&cat);
        return EXIT_FAILURE;
    }
    estado_hilos.error = 0;
    estado_inicializado = 1;

    /* Reservamos memoria para los identificadores de los hilos. */
    if ((size_t)H > SIZE_MAX / sizeof(*hilos) ||
        (size_t)H > SIZE_MAX / sizeof(*datos)) {
        fprintf(stderr, "H es demasiado grande\n");
        pthread_mutex_destroy(&estado_hilos.mutex);
        resultados_compartidos_liberar(&resultados_comp);
        lector_liberar(&lec);
        resultados_liberar(&res);
        fclose(f);
        catalogo_liberar(&cat);
        return EXIT_FAILURE;
    }

    hilos = malloc((size_t)H * sizeof(*hilos));

    /* Reservamos memoria para los argumentos de cada hilo. */
    datos = malloc((size_t)H * sizeof(*datos));

    if (hilos == NULL || datos == NULL) {
        fprintf(stderr, "Error reservando memoria para los hilos\n");

        free(hilos);
        free(datos);

        if (estado_inicializado)
            pthread_mutex_destroy(&estado_hilos.mutex);
        resultados_compartidos_liberar(&resultados_comp);
        lector_liberar(&lec);
        resultados_liberar(&res);
        fclose(f);
        catalogo_liberar(&cat);

        return EXIT_FAILURE;
    }

    /*
     * Creamos los H trabajadores.
     *
     * Cada uno recibe una estructura con sus datos.
     */
    for (i = 0; i < H; i++) {

        datos[i].id = i;
        datos[i].N = N;
        datos[i].cat = &cat;
        datos[i].lec = &lec;
        datos[i].resultados_comp = &resultados_comp;
        datos[i].estado = &estado_hilos;

        if (pthread_create(
                &hilos[i],
                NULL,
                trabajador,
                &datos[i]) != 0) {

            fprintf(stderr,
                    "Error creando el hilo %d\n",
                    i);

            /*
             * Si falla la creación de un hilo, dejamos de crear más.
             * Los que ya se han creado se esperan a continuación.
             */
            error = 1;
            break;
        }
        n_creados++;
    }

    /*
     * Esperamos a que terminen todos los hilos creados.
     *
     * No imprimimos los resultados hasta que todos hayan terminado.
     */
    for (i = 0; i < n_creados; i++) {
        if (pthread_join(hilos[i], NULL) != 0) {
            fprintf(stderr,
                    "Error esperando al hilo %d\n",
                    i);
            error = 1;
        }
    }

    if (hay_error(&estado_hilos))
        error = 1;

    /* Solo se publica una tabla completa si todos los hilos acabaron bien. */
    if (!error)
        resultados_imprimir(&res, &cat, stdout);
    
    /* Liberamos los recursos reservados para los hilos. */
    free(hilos);
    free(datos);

    if (estado_inicializado)
        pthread_mutex_destroy(&estado_hilos.mutex);

    /* Destruimos los mutexes. */
    if (resultados_comp_inicializados) {
        resultados_compartidos_liberar(&resultados_comp);
    }

    if (lector_inicializado) {
        lector_liberar(&lec);
    }

    /* Cerramos el fichero. */
    fclose(f);

    /* Liberamos los resultados y el catálogo. */
    if (resultados_inicializados) {
        resultados_liberar(&res);
    }

    if (catalogo_inicializado) {
        catalogo_liberar(&cat);
    }

    return error ? EXIT_FAILURE : EXIT_SUCCESS;
}
