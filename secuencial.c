/*
 * secuencial.c
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Versión secuencial. Uso: ./secuencial catalogo.csv medidas.csv
 *
 * Pasos:
 *  1. cargar el catálogo
 *  2. preparar los resultados (uno por ID)
 *  3. leer el fichero de medidas una sola vez, línea a línea
 *  4. imprimir la tabla por stdout y liberar la memoria
 *
 * Los errores van siempre por stderr para no mezclarlos con la tabla.
 */
#include <stdio.h>
#include <stdlib.h>
#include "catalogo.h"
#include "csv.h"
#include "registro.h"
#include "resultados.h"

//muestra cómo se debe ejecutar el programa cuando se introducen mal los argumentos
static void uso(const char *prog)
{
    fprintf(stderr, "Uso: %s catalogo.csv medidas.csv\n", prog);
}

/*
 * Recorre el fichero de medidas y va actualizando los resultados.
 * No lo cargamos entero en memoria, vamos leyendo de línea en línea.
 * Devuelve 0 si todo ha ido bien y -1 si error.
 */
static int procesar_medidas(const char *ruta, const catalogo *cat, resultados *res)
{
    FILE *f = fopen(ruta, "r");
    if (f == NULL) {
        /*perror enseña el motivo del error por stderr*/
        perror(ruta);
        return -1;
    }

    //Variables para procesar líneas
    char linea[LINE_MAX_LEN];
    registro reg; //donde se guardará el registro interpretado del CSV.
    resumen_fila rf;  //rf: donde se guardará el resumen de una fila de medidas
    long num_linea = 1; //la cabecera cuenta como línea 1 
    int r; //resultado de leer una línea.
    int estado = 0; //0: ok. -1:Error

    /* saltamos la cabecera */
    if (csv_leer_linea(f, linea) != 1) {
        fprintf(stderr, "%s: línea 1: cabecera ausente o demasiado larga\n", ruta);
        fclose(f);
        return -1;
    }

    /* Leemos las líneas de datos una a una.
     * Mientras csv_leer_linea devuelva 1, hay una línea mas*/
    while ((r = csv_leer_linea(f, linea)) == 1) {
        num_linea++;
        /*Interpretamos la línea CSV y la convertimos en un registro.
        e: si la conversión ha sido correcta o qué error.*/
        reg_estado e = validar_registro(linea, cat, &reg);

        /* Si el registro no es válido, enseñamos el error y dejamos de procesar. */
        if (e != REG_OK) {
            fprintf(stderr, "%s: línea %ld: %s\n", ruta, num_linea,
                    registro_error_str(e));
            estado = -1;
            break;
        }
        /*Calculamos el resumen de las 24 horas de esta fila.*/
        resumen_calcular(&reg, &rf);
        /* Se actualizan los mínimos, máximos y contadores del ID*/
        resultados_actualizar(res, &rf);
    }

    /* Si csv_leer_linea devuelve -1, significa que la línea es demasiado larga.     */
    if (estado == 0 && r == -1) {
        fprintf(stderr, "%s: línea %ld: línea demasiado larga (más de %d bytes)\n",
                ruta, num_linea + 1, LINE_MAX_LEN - 1);
        estado = -1;
    }
    /* ferror comprueba si se ha producido un error de lectura del fichero.*/
    if (estado == 0 && ferror(f)) {
        perror(ruta);
        estado = -1;
    }

    fclose(f);
    return estado;
}

int main(int argc, char *argv[])
{
    /* Comprobamos que se hayan recibido dos argumentos.
     * argv[0]: nombre del programa.
     * argv[1]: catálogo.
     * argv[2]: fichero de medidas.
     */
    if (argc != 3) {
        uso(argv[0]); // Mostramos cómo ejecutar el programa.
        return EXIT_FAILURE;
    }

    /* Cargamos el catálogo utilizando la ruta del primer argumento. */
    catalogo cat;
    if (catalogo_cargar(&cat, argv[1]) != 0)
        return EXIT_FAILURE;

    resultados res; //donde guardaremos los resultados del procesamiento de las medidas
    /* Inicializamos los resultados utilizando el número de IDs del catálogo.
     * cat.k: cuántos IDs hay.
     * la función reserva e inicializa la memoria necesaria.
     */
    if (resultados_init(&res, cat.k) != 0) {
        perror("calloc"); /*error de inicialización. 
        calloc es como un malloc que además inicializa su contenido a cero.
        Si falla la inicialización, liberamos el catálogo que ya habíamos cargado. */
        catalogo_liberar(&cat);
        return EXIT_FAILURE;
    }

    /* Procesamos el fichero de medidas (segundo arg) */
    int estado = procesar_medidas(argv[2], &cat, &res);

    /* si ha habido un error no imprimimos la tabla */
    if (estado == 0)
        resultados_imprimir(&res, &cat, stdout);

    /* Liberamos toda la memoria reservada para los resultados. */
    resultados_liberar(&res);
    /* Liberamos la memoria utilizada por el catálogo. */
    catalogo_liberar(&cat);
    return (estado == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
