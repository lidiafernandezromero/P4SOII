/*
 * csv.h
 * Práctica 4 - Sistemas Operativos 2
 * Autoras: Lidia Fernández y Maria Farelo
 *
 * Funciones para leer líneas y separarlas por comas. Las usaremos en las
 * tres versiones (secuencial, paralelo y prodcons).
 */
#ifndef CSV_H
#define CSV_H

#include <stdio.h>

/* L = 512 bytes por línea (511 caracteres como mucho + el '\0') */
#define LINE_MAX_LEN 512

/*
 * Separa la línea por comas. Cambia cada coma por un '\0' y deja en
 * campos[i] un puntero al principio de cada campo. También quita el '\n'.
 *
 * No usamos strtok porque se salta los campos vacíos: con "a,,b" strtok
 * devuelve 2 campos y nosotras necesitamos 3 (el del medio vacío).
 *
 * Devuelve cuántos campos tiene la línea, aunque sean más de max_campos
 * (en ese caso solo guarda los max_campos primeros).
 */
int csv_split(char *linea, char **campos, int max_campos);

/*
 * Lee una línea del fichero en buf (que tiene que ser de LINE_MAX_LEN).
 * Devuelve 1 si ha leído una línea, 0 si se ha acabado el fichero y -1
 * si la línea es demasiado larga y no cabe.
 */
int csv_leer_linea(FILE *f, char *buf);

#endif
