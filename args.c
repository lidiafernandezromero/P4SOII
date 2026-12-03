#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

#include "args.h"

/*
 * Convierte una cadena de texto a un entero positivo.
 *
 * Devuelve:
 *   0  -> conversión correcta.
 *  -1  -> argumento incorrecto.
 *
 * Ejemplos:
 *   "5"    -> correcto.
 *   "10"   -> correcto.
 *   "-2"   -> incorrecto.
 *   "abc"  -> incorrecto.
 *   "2abc" -> incorrecto.
 */
int args_entero_positivo(const char *texto, int *valor)
{
    char *fin;
    long numero;

    /* Comprobamos que los punteros no sean NULL. */
    if (texto == NULL || valor == NULL) {
        return -1;
    }

    /* Reiniciamos errno antes de llamar a strtol. */
    errno = 0;

    /* Convertimos la cadena a un long. */
    numero = strtol(texto, &fin, 10);

    /*
     * Comprobamos los posibles errores:
     *
     * - No se ha convertido ningún carácter.
     * - Quedan caracteres sin convertir.
     * - Se ha producido un desbordamiento.
     * - El número no es positivo.
     * - El número supera el máximo de un int.
     */
    if (texto == fin ||
        *fin != '\0' ||
        errno == ERANGE ||
        numero <= 0 ||
        numero > INT_MAX) {

        return -1;
    }

    /* Guardamos el resultado convertido. */
    *valor = (int)numero;

    return 0;
}