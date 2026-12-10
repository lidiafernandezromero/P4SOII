/*
 * procesar.h
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Código que comparten paralelo y prodcons.
 */
#ifndef PROCESAR_H
#define PROCESAR_H

#include <stdio.h>
#include "bloque.h"
#include "catalogo.h"
#include "errores.h"
#include "resultados.h"
#include "resultados_compartidos.h"

/* Abre el fichero de medidas y se salta la cabecera (línea 1).
 * Devuelve NULL si falla, con el mensaje ya escrito por stderr. */
FILE *medidas_abrir(const char *ruta);

/*
 * Valida y resume las líneas de un bloque (sin ningún mutex) y después
 * suma el resultado a la tabla compartida (con su mutex, una sola vez).
 *
 * resumenes: array privado del hilo con espacio para b->capacidad filas.
 * Si una línea es incorrecta se registra el error de la primera línea mala
 * del bloque y no se actualiza nada. Devuelve 0 si va bien y -1 si no.
 */
int procesar_bloque(bloque *b, const catalogo *cat, resumen_fila *resumenes,
                    resultados_compartidos *comp, estado_error *err,
                    const char *ruta);

#endif
