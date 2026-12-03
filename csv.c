/*
 * csv.c
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 */
#include <string.h>
#include "csv.h"

/* Separa una línea CSV por comas, conservando los campos vacíos.
 * Devuelve el número total de campos encontrados.
 */
int csv_split(char *linea, char **campos, int max_campos)
{
    /* quitamos el salto de línea del final */
    size_t len = strlen(linea);
    if (len > 0 && linea[len - 1] == '\n')
        linea[len - 1] = '\0';

    int n = 0; // Contador de campos encontrados
    char *p = linea;// Puntero al inicio del campo actual

    while (1) {
        /* Guardamos la dirección del campo si todavía hay espacio en el array. */
        if (n < max_campos)
            campos[n] = p;
        n++;

        /* Buscamos la siguiente coma para saber dónde termina el campo. */
        char *coma = strchr(p, ',');
        if (coma == NULL) 
            break;             /* No hay más comas: es el último campo. */
        *coma = '\0';           // Sustituimos la coma por el final de cadena
        p = coma + 1;          // Avanzamos al comienzo del siguiente campo
    }
    return n; // número total de campos encontrados
}

/* Lee una línea del fichero en buf.
 * Devuelve 1 si la lectura es correcta, 0 si no puede leer y -1 si es demasiado larga */
int csv_leer_linea(FILE *f, char *buf)
{
    /* Leemos como máximo LINE_MAX_LEN - 1 caracteres */
    if (fgets(buf, LINE_MAX_LEN, f) == NULL)
        return 0; // No se ha podido leer (fin del fichero o error)

    /* si fgets no ha llegado al '\n' y no estamos al final del fichero,
     * es que la línea no cabía en el buffer */
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] != '\n' && !feof(f)) //feof(f): comprueba si se ha llegado al final del fichero (f).
        return -1;

    return 1; //lectura correcta
}
