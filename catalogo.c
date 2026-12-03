/*
 * catalogo.c
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Formato del fichero: ID,CODI_EOI,ESTACION,MAGNITUD,CONTAMINANTE,UNIDAD
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "catalogo.h"
#include "csv.h"

#define CAMPOS_CATALOGO 6

/* hace una copia de s con malloc (mem dinamica, como strdup) */
static char *copiar(const char *s)
{
    char *c = malloc(strlen(s) + 1);
    if (c != NULL) //devuelve NULL si malloc falla
        strcpy(c, s);
    return c;
}

/* Pasa s a entero. Usamos strtol y miramos que haya leído el campo
 * entero (fin tiene que apuntar al '\0'), si no "12abc" sería 12. */
static int convertir_id(const char *s, long *out)
{
    /* No nos sirven cadenas vacías */
    if (*s == '\0')
        return -1;
    char *fin;
    /* Ponemos errno (para det errores) a cero antes de hacer la conversión */
    errno = 0;
    long v = strtol(s, &fin, 10); //str to long. 
    //fin:puntero a final cadena / 10: base decimal

    /* tres posibles errores:
     * - errno indica que ha habido un error en la conversión
     * - fin no apunta al final de la cadena (hay caracteres que no forman parte del número)
     * - El número es negativo. */
    if (errno != 0 || *fin != '\0' || v < 0)
        return -1;

    /* Guardamos el número final en la variable recibida */
    *out = v;
    return 0;
}


/* Carga en memoria el contenido del fichero CSV.
 * Cada fila del fichero se guarda como una entrada del catálogo.  */
int catalogo_cargar(catalogo *cat, const char *ruta)
{
    /* Inicializar el catálogo vacío */
    cat->entradas = NULL;
    cat->k = 0;
  
    /* Abrimos el fichero en modo lectura */
    FILE *f = fopen(ruta, "r");
    if (f == NULL) {
        perror(ruta);
        return -1;
    }

    /* Variables para leer y procesar las filas del CSV */
    char linea[LINE_MAX_LEN];
    char *campos[CAMPOS_CATALOGO];

    size_t capacidad = 0; //cuántas entradas caben en el array
    long num_linea = 1; //contador de líneas para localizar los errores
    int r; //para el bucle

    /* la primera línea es la cabecera y la saltamos */
    if (csv_leer_linea(f, linea) != 1) {
        fprintf(stderr, "%s: línea 1: cabecera ausente o demasiado larga\n", ruta);
        goto error;
    }

    /* Leemos el fichero línea a línea hasta llegar al final*/
    while ((r = csv_leer_linea(f, linea)) == 1) { //mientras haya linea
        num_linea++;

        /*Separamos la línea por los campos con csv_split. */
        int n = csv_split(linea, campos, CAMPOS_CATALOGO);

        /* Comprobamos que la fila tenga exactamente 6 campos */
        if (n != CAMPOS_CATALOGO) {
            fprintf(stderr, "%s: línea %ld: se esperaban %d campos y hay %d\n",
                    ruta, num_linea, CAMPOS_CATALOGO, n);
            goto error;
        }

        /* los IDs tienen que ir 0, 1, 2... así que el ID de esta línea
         * tiene que ser igual al número de entradas que llevamos */
        long id;
        /*1. Comprueba que el ID del CSV se haya convertido bien a un entero*/
        /*2. Comprueba que el ID coincida con el número de entradas que llevamos*/
        if (convertir_id(campos[0], &id) != 0 || (size_t)id != cat->k) {
            fprintf(stderr, "%s: línea %ld: ID \"%s\" inválido (se esperaba %zu)\n",
                    ruta, num_linea, campos[0], cat->k);
            goto error;
        }

        /* si el array está lleno lo hacemos el doble de grande con realloc */
        if (cat->k == capacidad) {
            /*Empezamos con 256 pos y después duplicamos la capacidad cada vez que sea necesario.*/
            size_t nueva = (capacidad == 0) ? 256 : capacidad * 2; 

            /* Intentamos ampliar el espacio reservado para las entradas */
            entrada_catalogo *tmp = realloc(cat->entradas, nueva * sizeof *tmp);
            if (tmp == NULL) {
                perror("realloc");
                goto error;
            }
            /* Actualizamos el puntero y la capacidad del array */
            cat->entradas = tmp;
            capacidad = nueva;
        }
        /* obtenemos un puntero a la siguiente posición libre del array. */
        entrada_catalogo *e = &cat->entradas[cat->k];
        /* Solo necesitamos guardar los campos CODI_EOI, MAGNITUD y UNIDAD*/
        e->codi_eoi = copiar(campos[1]);
        e->magnitud = copiar(campos[3]);
        e->unidad   = copiar(campos[5]);

        cat->k++;   /* sumamos ya el num de entradas para que catalogo_liberar la libere si falla */

        /* Comprobamos que se hayan podido reservar las tres cadenas */
        if (e->codi_eoi == NULL || e->magnitud == NULL || e->unidad == NULL) {
            perror("malloc");
            goto error;
        }
    }

    /* si csv_leer_linea devuelve -1: línea demasiado larga y no se ha podido procesar */
    if (r == -1) {
        fprintf(stderr, "%s: línea %ld: línea demasiado larga\n", ruta, num_linea + 1);
        goto error;
    }

    /*todo correcto:*/
    fclose(f);
    return 0;

error:
    /* cerramos y liberamos lo que se haya reservado hasta ahora */
    fclose(f);
    catalogo_liberar(cat);
    return -1;
}

/* Libera toda la memoria dinámica utilizada por el catálogo.
 * Se liberan toas las cadenas de las entradas y el array que las contiene*/
void catalogo_liberar(catalogo *cat)
{
    /* Recorremos todas las entradas que se han cargado */
    for (size_t i = 0; i < cat->k; i++) {
        /* Liberamos las cadenas reservadas para cada entrada */
        free(cat->entradas[i].codi_eoi);   /* free(NULL) no hace nada */
        free(cat->entradas[i].magnitud);
        free(cat->entradas[i].unidad);
    }
    /* Liberamos el array de entradas */
    free(cat->entradas);
    /* Dejamos el catálogo vacío, sin punteros */
    cat->entradas = NULL;
    cat->k = 0;
}
